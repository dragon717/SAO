#include "Play.h"
namespace ain::play {
namespace {
double skin(V p){
    double a=std::atan2(p.y,p.x);
    double r=std::hypot(p.x,p.y);
    double crown=std::exp(-r*r/.000141);
    V q=p;
    q.z=(p.z>0?p.z+.0082*crown:p.z-.0048*crown)*1.074;
    q.x*=1.-p.z*2.93;
    q.y*=1.-p.z*2.93;
    return length(q)-appleRadius*(1.+.022*std::cos(a*5.)*sat(r/.012));
}
double cutAt(V v){
    // Ellipsoidal bite with a softly scalloped edge. Centres are encoded in
    // apple space, so a handoff or rotation cannot move the exposed flesh.
    return length(v)-.0262+.00136*std::cos(v.x*402.)*std::cos(v.y*331.)*std::cos(v.z*258.);
}
bool onTray(V p){return std::abs(p.x-tray.x)<Apple::trayX && std::abs(p.y-tray.y)<Apple::trayY;}
double floorFor(const Session& s,V p,FruitSupport* support=nullptr){
    double h=0.;
    FruitSupport source=FruitSupport::Ground;
    auto above=[&](double z,FruitSupport surface){
        if(z>h){h=z;source=surface;}
    };
    if(onTray(p))above(tray.z,FruitSupport::Tray);
    if(length(flat(p-firewood))<.295)above(firewood.z,FruitSupport::Stump);
    for(const auto& b:s.sim.blocks){
        V v=p-b.position;
        if(std::abs(v.x)<b.half.x && std::abs(v.y)<b.half.y && v.z>0)
            above(b.position.z+b.half.z,FruitSupport::Block);
    }
    if(support)*support=source;
    return h+appleRadius;
}
bool obstructed(const Session& s,V p){
    if(p.z<appleRadius-.002)return true;
    if(onTray(p)&&p.z<tray.z+appleRadius-.001 && p.z>tray.z-.12)return true;
    if(length(flat(p-tray))<.139 && p.z<tray.z)return true;
    for(const auto& b:s.sim.blocks){
        V q=b.basis().local(p-b.position);
        V d{std::max(0.,std::abs(q.x)-b.half.x),std::max(0.,std::abs(q.y)-b.half.y),std::max(0.,std::abs(q.z)-b.half.z)};
        if(dot(d,d)<appleRadius*appleRadius && dot(q,b.cut)<b.cutOffset+appleRadius)return true;
    }
    return false;
}
V sweepFruit(const Session& s,V p,V dest){
    V v=dest-p;
    int ticks=std::clamp(int(std::ceil(length(v)/.014)),1,128);
    V at=p;
    for(int i=1;i<=ticks;i++){
        V q=p+v*(double(i)/ticks);
        if(obstructed(s,q)){
            // Slide along a lip rather than tunnelling through the tray.
            V over{q.x,q.y,std::max(q.z,floorFor(s,q))};
            if(over.z>at.z+.021 || obstructed(s,over))break;
            at=over;
        }else at=q;
    }
    return at;
}
}
FruitSupport Session::fruitSupport()const{
    if(kept.fruit.stowed)return FruitSupport::None;
    const auto p=kept.fruit.pose.p;
    FruitSupport source{};
    const double h=floorFor(*this,p,&source);
    return std::abs(p.z-h)<=.002?source:FruitSupport::None;
}
double Apple::density(V p)const{
    double s=skin(p);
    for(int i=0;i<bites;i++)s=std::max(s,-cutAt(p-cuts[i]));
    return s;
}
bool Apple::flesh(V p)const{
    for(int i=0;i<bites;i++)if(std::abs(cutAt(p-cuts[i]))<.0024 && skin(p)<.00012)return true;
    return false;
}
V Apple::onSkin(V direction)const{
    double lo=0,hi=.067;
    for(int k=0;k<13;k++){
        const double r=(lo+hi)*.5;
        if(density(direction*r)>0.)hi=r;else lo=r;
    }
    return direction*((lo+hi)*.5);
}
bool Apple::touches(const hands::Landmarks& joints,V* hit)const{
    for(int k:{8,4,12,16,20}){
        const auto p=joints[k];
        if(!(length(p-pose.p)<.075))continue;
        if(density(pose.local(p))<=.012){
            if(hit)*hit=p;
            return true;
        }
    }
    return false;
}
bool Apple::touches(const Finger& f,V* hit)const{
    if(!f.valid || !(length(f.grasp.p-pose.p)<.173))return false;
    if(f.hasJoints && touches(f.joints,hit))return true;
    if(hit)*hit=f.grasp.p;
    return length(f.grasp.p-pose.p)<(f.hasJoints?.060:reach);
}
void Session::stepObjects(const Command& cmd,double dt,bool edges){
    auto& a=kept.fruit;
    auto take=[&](int i){
        const auto& palm=hand[i];
        bool switchOwner=a.hand>=0 || a.handoffWindow>0;
        a.handoffWindow=0;a.waitingFor=-1;
        a.hand=i;
        a.offset={palm.grasp.local(a.pose.p),palm.grasp.r.inverse().combine(a.pose.r)};
        a.v={};a.settled=false;a.dwell=0;
        if(page!=Page::Hidden)page=Page::Hidden;
        emit(switchOwner?Sound::Handoff:Sound::Grip,a.pose.p,.7,i);
    };
    auto drop=[&](bool loss){
        if(a.hand<0)return;
        a.hand=-1;a.dwell=0;
        if(loss)a.v={};
        a.settled=false;
        emit(loss?Sound::Cancel:Sound::Release,a.pose.p,.41);
    };
    std::array<bool,2> rising{},enteredSurface{},contacts{};
    if(edges){
        contactReport={};
        for(int i:{left,right}){
            const Finger old=hand[i];
            Finger current=cmd.palms[i];
            if(!current.valid || !valid(current.grasp.r) || !std::isfinite(dot(current.grasp.p,current.grasp.p)) ||
               length(current.grasp.p-head())>1.73){
                waitOpen[i]=true;current={};
            }else if(!current.held)waitOpen[i]=false;
            const bool gripping=current.held;
            if(cmd.itemBlocked[i] && gripping)waitOpen[i]=true;
            if(waitOpen[i] || cmd.itemBlocked[i])current.held=false;
            rising[i]=current.held && !old.held;
            V contact{};
            if(!a.stowed && current.valid){
                contacts[i]=a.touches(current,&contact);
                enteredSurface[i]=cmd.physical && current.held && old.held && old.valid &&
                    (current.hasJoints || current.controller) && contacts[i] && !a.touches(old) &&
                    length(current.grasp.p-old.grasp.p)<.23;
                if(contacts[i] || (contactReport.side<0 && length(a.pose.p-current.grasp.p)<.26)){
                    auto& info=contactReport;
                    info.side=i;info.point=contact;info.touching=contacts[i];info.gripping=gripping;
                    info.stage=cmd.itemBlocked[i]?ContactStage::Occupied:waitOpen[i]?ContactStage::Unarmed:
                        (attack.casting || attack.drawing)?ContactStage::Blocked:contacts[i]?ContactStage::Touch:ContactStage::Reach;
                }
            }
            hand[i]=current;
        }
        // A fresh grasp on the other hand wins over a same-sample release.
        for(int i:{dominant,1-dominant}){
            // A pinch may start just outside the apple. Crossing its skin
            // while still pinched is also a grab, but never steals a held
            // item or re-arms a hand that reappeared closed.
            const bool contactEdge=a.hand<0 && enteredSurface[i] && page==Page::Hidden;
            if((!rising[i] && !contactEdge) || i==a.hand || !hand[i].valid)continue;
            const bool near=length(hand[i].grasp.p-a.pose.p)<Apple::reach || contacts[i];
            if(!a.stowed && near && !attack.casting && !attack.drawing){
                take(i);
                break;
            }
        }
        if(a.hand>=0 && (!hand[a.hand].valid || !hand[a.hand].held)){
            bool lost=!hand[a.hand].valid;
            int other=1-a.hand;
            if(!lost && hand[other].valid && waitOpen[other] && !cmd.itemBlocked[other] &&
               length(hand[other].grasp.p-a.pose.p)<Apple::reach){
                // New tracker arrived closed. Keep the apple supported above
                // that hand only while it is actually underneath the object.
                a.handoffWindow=.22;a.waitingFor=other;a.v={};
            }
            drop(lost);
        }
        if(a.stowed)contactReport.stage=ContactStage::Stowed;
        else if(contactReport.side<0 && !hand[0].valid && !hand[1].valid)contactReport.stage=ContactStage::Untracked;
        if(cmd.order==Order::None && page==Page::Hidden && !cmd.interact && a.hand<0){
            int pick=cmd.treasurePick;
            for(int i:{dominant,1-dominant})if(!pick && rising[i])pick=treasureTarget(hand[i].grasp.p);
            if(pick)claim(pick);
        }
        if(cmd.interact && a.hand<0){
            if(chestReady() && length(chestHandle()-head())<2.03)claim();
            else if(!a.stowed && length(kept.fruit.pose.p-head())<1.45 && hand[dominant].valid &&
                    length(hand[dominant].grasp.p-a.pose.p)<.11 && hand[dominant].held)take(dominant);
            else if(sim.boar.phase==Phase::Graze)act(Order::Challenge);
        }
        if(cmd.trade && a.hand>=0){
            int i=1-a.hand;
            if(hand[i].valid && hand[i].held && length(a.pose.p-hand[i].grasp.p)<.115)take(i);
        }
    }
    if(cmd.grabbing==Species::Fruit && cmd.pullStrength>0 && !a.stowed && a.hand<0 &&
       page==Page::Hidden && mode==Entry::Field && !stopped && length(cmd.pullPoint-head())<1.57){
        const int i=1-dominant;
        if(hand[i].valid){
            a.settled=false;
            a.pose.p=sweepFruit(*this,a.pose.p,a.pose.p+clampLength(cmd.pullPoint-a.pose.p,dt*7.));a.v={};
            if(length(a.pose.p-hand[i].grasp.p)<.126){
                a.pose.p=hand[i].grasp.p;take(i);waitOpen[i]=false;
            }
        }
    }
    if(a.hand>=0){
        const auto& palm=hand[a.hand].grasp;
        V before=a.pose.p;
        // Keep world contact on acquisition. Roll the apple into the palm
        // over the next few substeps, then track that palm without lag.
        const auto& fingers=hand[a.hand];
        V pad,normal;
        if(cmd.physical && Apple::palmAnchor(fingers,pad,normal)){
            const Basis orientation=palm.r.combine(a.offset.r);
            const V socket=palm.local(a.inPalm(fingers,orientation).p);
            a.offset.p=a.offset.p+clampLength(socket-a.offset.p,1.12*dt);
        }
        V dest=palm.at(a.offset.p);
        if(length(dest-a.pose.p)>.81){drop(true);return;}
        a.pose.p=sweepFruit(*this,a.pose.p,dest);
        contactReport.obstructed=length(dest-a.pose.p)>.003;
        if(length(dest-a.pose.p)>.205){drop(true);contactReport.stage=ContactStage::Blocked;return;}
        contactReport.side=a.hand;contactReport.stage=ContactStage::Held;
        contactReport.point=palm.p;contactReport.gripping=true;
        a.pose.r=palm.r.combine(a.offset.r);
        if(cmd.rollApple){
            a.offset.r=a.offset.r.combine(axes(dt*2.43,.16*dt,.67*dt));
            a.pose.r=palm.r.combine(a.offset.r);
        }
        a.v=a.v*.77+clampLength((a.pose.p-before)/std::max(.0001,dt),4.2)*.23;
        double dist=length(a.pose.p-mouth());
        if(dist>.164){a.dwell=0;a.armed=true;}
        if(dist<.092 && a.armed && length(head()-a.pose.p)>.176)a.dwell+=dt;
        else a.dwell=0;
        if(edges && cmd.bite && a.dwell>=.181 && a.bites<int(a.cuts.size())){
            V contact=unit(a.pose.r.local(head()-Z*.119-a.pose.p))*.046;
            bool exists=false;
            for(int k=0;k<a.bites;k++)if(length(contact-a.cuts[k])<.026)exists=true;
            if(!exists){
                a.cuts[a.bites++]=contact;
                a.armed=false;
                a.dwell=0;kept.revision++;
                emit(Sound::Bite,a.pose.p,.87,a.bites);
            }
        }
    }else if(!a.settled){
        if(a.handoffWindow>0 && a.waitingFor>=0){
            auto& receiver=hand[a.waitingFor];
            if(receiver.valid && length(receiver.grasp.p-a.pose.p)<.126){
                a.handoffWindow-=dt;
                if(a.handoffWindow>0)return;
            }
            a.handoffWindow=0;a.waitingFor=-1;
        }
        V before=a.pose.p;
        a.v.z-=9.81*dt;
        V dest=a.pose.p+a.v*dt;
        double h=floorFor(*this,dest);
        if(dest.z<h && before.z>=h-.012){
            if(a.v.z<-.35)emit(Sound::Drop,dest,std::min(.80,-a.v.z*.21));
            a.v.z=-a.v.z*.23;a.v.x*=.72;a.v.y*=.72;
            dest.z=h;
            if(length(a.v)<.093){a.settled=true;a.v={};}
        }
        a.pose.p=sweepFruit(*this,before,dest);
        if(length(a.pose.p-dest)>.001){a.v=a.v*(-.17);contactReport.obstructed=true;}
        if(a.pose.p.z<=.0485 && length(a.v)<.06){a.settled=true;a.v={};}
        if(!a.settled)a.pose.r=a.pose.r.combine(axes(a.v.x*dt*9.,a.v.y*dt*10.));
    }
}
} // namespace ain::play
