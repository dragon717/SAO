#include "Play.h"
namespace ain::play {
namespace {
bool passBoar(const Sim& state,V p,int* which=nullptr){
    if(state.water(p))return false;
    for(size_t i=0;i<state.blocks.size();i++){
        const auto& b=state.blocks[i];
        V d=b.position-p;
        if(d.z>b.half.z+1.13 || d.z< -b.half.z)continue;
        if(std::abs(d.x)<b.half.x+.37 && std::abs(d.y)<b.half.y+.37){
            if(which)*which=int(i);
            return false;
        }
    }
    return length(flat(tray-p))>.66 && length(flat(firewood-p))>.65;
}
}
void Session::swordContact(V point,V blade,double weight){
    auto& animal=sim.boar;
    V from=feet()-animal.p;
    V side=cross(animal.facing,Z);
    double facing=dot(unit(flat(from)),animal.facing);
    double lateral=dot(unit(flat(from)),side);
    V offset=point-animal.p;
    double y=std::clamp(dot(offset,animal.facing),-.37,.57);
    double azimuth=std::atan2(std::clamp(offset.z-.56,-.23,.27),dot(offset,side));
    if(facing>.67){
        y=.538+.037*sat(weight);
        double travel=dot(blade,side)>=0?-1.:1.;
        azimuth=pi*.5-std::clamp(lateral*1.24+.41*travel,-.81,.81);
    }else if(length(flat(offset))<.139)azimuth=lateral>0?.38:pi-.38;
    auto& mark=animal.marks[animal.wounds%4];
    double diagonal=(dot(blade,side)<0?-1.:1.)*(.73+.28*sat(weight));
    if(facing>.67 && blade.z<=0)diagonal=-diagonal;
    mark={sim.now,y,azimuth,diagonal,.16+.137*sat(weight)};
    ++animal.wounds;
    hitPause(point,.033+.032*sat(weight));
    // Place the hit sparks and sound on the touched side, not at the centre
    // of the animal. The feedback event can precede Victory and Unlock.
    for(auto it=events.rbegin();it!=events.rend() && elapsed-it->time<.00001;++it){
        if(it->cue!=Sound::Hit)continue;
        it->pos=animal.p+animal.facing*y+side*(.235*std::cos(azimuth))
              +Z*((y>.51?.54:.601)+.238*std::sin(azimuth));
        it->dir=unit(side*std::cos(azimuth)+Z*std::sin(azimuth)+animal.facing*(y>.51?.53:0.));
        break;
    }
    animal.reaction=.47;
    animal.force=.65+.35*sat(weight);
    animal.sideImpulse=(std::abs(lateral)<.165?((animal.wounds%2)?1.:-1.):lateral);
    if(animal.active()){
        animal.stun=std::max(animal.stun,.173+.123*sat(weight));
        if(animal.phase==Phase::Rush||animal.phase==Phase::Tell){
            animal.phase=Phase::Recover;animal.timer=.33;
        }
    }
}
void Session::wound(double damage,V p,double radius,bool ice,V impulse){
    auto& b=sim.boar;
    if(damage<=0 || !b.active())return;
    V q=b.p+Z*std::clamp(p.z-b.p.z,0.,1.05);
    if(length(q-p)>radius+.70)return;
    b.hp=std::max(0.,b.hp-damage);
    b.flash=.162;b.push=clampLength(b.push+impulse,5.);
    if(ice){b.frozen=b.wet>.1?1.74:1.;b.burn=0;}
    emit(Sound::Hit,b.p+Z*.67,std::min(.96,damage/24.+.23),int(std::round(damage)));
    if(b.hp>0)return;
    b.phase=Phase::Down;b.timer=0;
    emit(Sound::Victory,b.p+Z*.75,1.);
    if(!kept.earned){
        kept.earned=true;kept.defeats++;kept.revision++;
        auto& chest=kept.chest;
        chest.p=flat(b.p);
        // Find a clear, supported spot near the actual last hit, not a
        // fixed world coordinate. Keep away from the standing viewer.
        for(int i=0;i<96;i++){
            V q1=flat(b.p)+radial(2.399963*i)*(.314*std::sqrt(i));
            if(!passBoar(sim,q1)||inPond(q1)||length(q1-feet())<1.20)continue;
            if(length(flat(q1-tray))<1.21 || length(flat(q1-firewood))<1.12)continue;
            chest.p=q1;break;
        }
        chest.available=true;
        emit(Sound::Unlock,chest.p,.83);
        kept.noticed=kept.worldTime;
        kept.salvage=flat(b.p)+V{-.75,.42,0};
        kept.seen=length(feet()-kept.witness)<14.;
        kept.task=Errand::Inspect;
    }
    history.clear();
}
void Session::drawCloser(const World& world,const Command& cmd,double dt){
    if(cmd.grabbing==Species::None || !(cmd.pullStrength>0) || cmd.pullStrength>1. ||
       mode!=Entry::Field || page!=Page::Hidden || stopped || defeated() ||
       !std::isfinite(dot(cmd.pullPoint,cmd.pullPoint)) || length(cmd.pullPoint-head())>1.61)return;
    const V owner=feet();
    auto advance=[&](V centre,double stop,double speed){
        V to=flat(owner-centre);double remaining=length(to)-stop;
        if(remaining<=0 || remaining>16.)return V{};
        return unit(to)*std::min(remaining,dt*speed*std::min(1.,cmd.pullStrength*1.85));
    };
    if(cmd.grabbing==Species::Boar){
        auto& b=sim.boar;
        if(b.phase==Phase::Lost||b.phase==Phase::Down||b.frozen>.01)return;
        b.flight=0;
        V goal=advance(b.p,1.09,8.8);
        // Stop at the shoreline or a blocking solid, never inflict damage for pulling.
        const int slices=std::max(1,int(std::ceil(length(goal)/.029)));
        for(int i=0;i<slices;++i){
            V p=b.p+goal/double(slices);
            if(!passBoar(sim,p) || (chestReady() && length(flat(p-kept.chest.p))<.88) ||
               !canStand(world,player,p+origin))break;
            const double distance=length(p-b.p);
            b.towed|=distance>1.e-6;
            b.stride+=distance;b.p=p;
        }
        b.push={};
        if(length(flat(owner-b.p))>.01){
            V face=unit(flat(owner-b.p));
            double angle=std::remainder(std::atan2(face.x,face.y)-std::atan2(b.facing.x,b.facing.y),2*pi);
            b.facing=turn(b.facing,std::clamp(angle,-dt*4.,dt*4.));
        }
        if(b.phase==Phase::Tell||b.phase==Phase::Rush){b.phase=Phase::Recover;b.timer=.55;b.struck=false;}
        if(b.active())b.stun=std::max(.083,b.stun);
    }else if(cmd.grabbing==Species::Splint && cmd.grabIndex>=0 && cmd.grabIndex<int(sim.logs.size())){
        auto& l=sim.logs[cmd.grabIndex];
        const V step=advance(l.p,.87,4.7);
        if(length(step)<.00001)return;
        // A log begins on the stump's top surface. Its path uses the wood's
        // own cross-section, not the boar's no-entry circle around the stump.
        double radius=.033;
        for(int i=0;i<l.n;i++)radius=std::max(radius,length(flat(l.contour[i])));
        auto open=[&](V q){
            const V ground=flat(q);
            if(sim.water(q) || length(flat(q-tray))<.368+radius ||
               (chestReady() && length(flat(q-kept.chest.p))<.51+radius) ||
               !canStand(world,player,ground+origin))return false;
            const bool onTop=l.p.z>firewood.z+.207;
            if(!onTop && length(flat(q-firewood))<.344+radius &&
               length(flat(q-firewood))<length(flat(l.p-firewood)))return false;
            for(const auto& block:sim.blocks){
                V p=block.basis().local(q-block.position);
                if(std::abs(p.x)>block.half.x+radius || std::abs(p.y)>block.half.y+radius ||
                   std::abs(p.z)>block.half.z+.255)continue;
                if(length(block.cut)>.1 && dot(block.cut,p)>block.cutOffset+radius)continue;
                return false;
            }
            return true;
        };
        const int slices=std::max(1,int(std::ceil(length(step)/.026)));
        for(int i=0;i<slices;i++){
            V q=l.p+step/double(slices);
            if(!open(q))break;
            l.p=q;l.v.x=l.v.y=0;l.settled=false;l.falling=true;
        }
    }else if((cmd.grabbing==Species::Wood || cmd.grabbing==Species::Ruin) &&
             cmd.grabIndex>=0 && cmd.grabIndex<int(sim.blocks.size())){
        auto& b=sim.blocks[cmd.grabIndex];
        if(!b.free || length(b.position-owner)>16.)return;
        const double stop=1.22+length(flat(b.half));
        const V step=advance(b.position,stop,4.65);
        if(length(step)>.0001){
            // Slow into the standoff so releasing at the end of the pull
            // cannot launch the stone through the viewer.
            const double remaining=length(flat(b.position-owner))-stop;
            const double rate=std::min(1.,std::sqrt(std::max(.0,remaining)/.54));
            const V next=flat(b.position+step);
            if(!canStand(world,player,next+origin) ||
               length(flat(next-tray))<.32+length(flat(b.half)) ||
               (chestReady()&&length(flat(next-kept.chest.p))<.53+length(flat(b.half)))){
                b.velocity=Z*std::min(0.,b.velocity.z);b.spin={};return;
            }
            b.velocity=step*(rate/std::max(.0001,dt))+Z*(.32*rate);
            b.resting=false;b.spin=unit(cross(step,Z))*(.64*rate);
        }else{
            const V toward=unit(flat(owner-b.position));
            b.velocity=b.velocity-toward*std::max(0.,dot(b.velocity,toward));
            b.spin=b.spin*std::exp(-12.*dt);
        }
    }
}
void Session::startleBoar(V impact,double radius){
    auto& animal=sim.boar;
    if(animal.phase!=Phase::Graze || animal.frozen>0 || animal.towed || radius<=.01)return;
    const V shock=impact-animal.p;
    const double weight=smooth((radius-length(shock))/(radius*.69));
    if(weight<=.01 || animal.reaction>=.21)return;
    animal.reaction=.47;animal.force=.94*weight;
    animal.sideImpulse=dot(unit(flat(shock)),cross(animal.facing,Z));
    if(weight<=.19||animal.flight>0)return;
    V away=unit(flat(-shock));
    if(length(away)<.5)away=animal.facing;
    const V flank=cross(away,Z);
    const double side=dot(away,cross(animal.facing,Z))<0?-1.:1.;
    animal.away=unit(away+flank*(side*.68));
    animal.flight=1.51;
    emit(Sound::Alert,animal.p,.49,-17);
}
void Session::bashShield(const ShieldFace& shield){
    auto& b=sim.boar;
    if(!shield.active || elapsed-lastBash<.25 || b.phase==Phase::Down || b.phase==Phase::Lost ||
       !valid(shield.face.r) || length(shield.face.p-head())>1.55)return;
    const V toward=unit(flat(b.p-feet()));
    if(length(toward)<.5 || dot(shield.face.r.y,toward)<.18)return;
    const V travel=shield.face.p-shield.previous;
    const V nose=b.p+b.facing*.68+Z*.67;
    const V shoulder=b.p+b.facing*.21+Z*.74;
    if(!shield.swept(nose+travel,nose,.269) && !shield.swept(shoulder+travel,shoulder,.443))return;
    const V towardContact=nose-shield.face.p;
    auto hit=trace(shield.face.p,unit(towardContact),length(towardContact));
    if(hit.kind!=Species::None && hit.kind!=Species::Boar)return;
    aggroBoar();
    const double power=sat(shield.strength);
    lastBash=elapsed;
    wound(6.+6.*power,b.p,.24,false,toward*(1.63+1.35*power));
    if(b.active()){
        b.phase=Phase::Recover;b.timer=.42;b.stun=.17+power*.16;
        b.reaction=.41;b.force=.72+power*.26;
    }
    emit(Sound::Block,shield.face.p,.78,-16,Element::Physical,toward);
    hitPause(shield.face.p,.034);
}
void Session::stepEnemy(const World& world,double dt,const Command& cmd){
    auto& b=sim.boar;
    b.flash=std::max(0.,b.flash-dt);
    b.reaction=std::max(0.,b.reaction-dt);
    if(!b.active()){
        if(b.phase==Phase::Down)b.timer+=dt;
        if(b.phase==Phase::Graze && b.flight>0. && b.frozen<=0 && !b.towed){
            // Brace for the pressure wave. Then bound away at ground level,
            // turning with the shoulders, and stop at water or solid objects.
            b.flight=std::max(0.,b.flight-dt);
            const double age=1.51-b.flight;
            const V side=cross(b.facing,Z);
            const double angle=std::atan2(dot(b.away,side),dot(b.away,b.facing));
            b.facing=turn(b.facing,std::clamp(angle,-dt*4.4,dt*4.4));
            double travel=5.7*dt*smooth((age-.17)/.29)*smooth(b.flight/.42);
            if(travel>.000001){
                auto clear=[&](V point){
                    return length(flat(point))<24. && length(flat(point-feet()))>1.47 &&
                        (!chestReady()||length(flat(point-kept.chest.p))>.96) &&
                        canStand(world,player,point+origin) && passBoar(sim,point);
                };
                V next=b.p+b.facing*travel;
                if(!clear(next)){
                    const double arc=dot(cross(b.facing,Z),feet()-b.p)<0?1.:-1.;
                    V turnAway=turn(b.facing,arc*.77);
                    if(clear(b.p+turnAway*travel)){
                        b.away=turnAway;next=b.p+turnAway*travel;
                    }else{
                        // A shore or blocked passage ends the dash. Plant the
                        // front feet and look along the bank, away from water.
                        const auto tangent=turn(b.facing,arc*1.05);
                        if(clear(b.p+tangent*.58)){
                            b.away=tangent;b.flight=std::min(b.flight,.59);
                            b.facing=turn(b.facing,arc*dt*3.4);
                        }else b.flight=0;
                        return;
                    }
                }
                if(int((b.stride+travel)*1.75)>int(b.stride*1.75))
                    emit(Sound::Foot,next,.27,-17);
                b.p=next;b.stride+=travel;
            }
        }
        return;
    }
    b.flight=0;
    sim.combatAge+=dt;
    b.wet=std::max(0.,b.wet-dt);
    if(b.frozen>0){b.frozen=std::max(0.,b.frozen-dt);return;}
    if(b.burn>0){
        b.burn-=dt;
        if(int((b.burn+dt)*3)!=int(b.burn*3))wound(1.5,b.p,.12);
        if(!b.active())return;
    }
    if(b.stun>0){
        b.stun-=dt;
        V displaced=b.p+b.push*dt;
        if(passBoar(sim,displaced))b.p=displaced;
        b.push=b.push*std::exp(-6.51*dt);return;
    }
    V offset=flat(feet()-b.p);
    double distance=length(offset);
    b.timer-=dt;
    V move=b.push;
    b.push=b.push*std::exp(-6.7*dt);
    if(b.phase==Phase::Approach){
        if(distance>.02)b.facing=unit(offset);
        if(distance>1.42)move=move+b.facing*2.85;
        if(distance<4. && b.timer<=0){
            b.phase=Phase::Tell;b.timer=.68;b.struck=false;
            emit(Sound::Alert,b.p,.75,0,Element::Physical,b.facing);
        }
    }else if(b.phase==Phase::Tell && b.timer<=0){
        b.timer=.61;b.phase=Phase::Rush;
        emit(Sound::Rush,b.p,.86,0,Element::Physical,b.facing);
    }else if(b.phase==Phase::Rush){
        move=move+b.facing*8.5;
        // Test the swept nose up to (but never beyond) the first obstruction.
        // At 8.5 m/s a single physics step can straddle the contact radius.
        V far=b.p+move*dt;
        if(!passBoar(sim,far)){
            double lo=0,hi=dt;
            for(int j=0;j<8;j++){
                const double mid=(lo+hi)*.5;
                if(passBoar(sim,b.p+move*mid))lo=mid;else hi=mid;
            }
            far=b.p+move*lo;
        }
        double gap=length(flat(closest(feet(),b.p,far)-feet()));
        const auto& shield=cmd.shield;
        const V nose=b.facing*.68+Z*.67;
        const bool intercept=shield.active && !b.struck && dot(shield.face.r.y,-b.facing)>.18 &&
            dot(flat(shield.face.p-feet()),-b.facing)>.10 &&
            shield.swept(b.p+nose,far+nose,.269);
        if((intercept || gap<1.33) && std::abs(feet().z-b.p.z)<1.65 && !b.struck){
            b.struck=true;
            // Keyboard guard has no tracked face. A physical shield can only
            // defend where its actual surface meets the swept snout.
            bool stoppedHere=intercept || (!shield.active && cmd.guard && dot(heading(player.yaw),-b.facing)>.47);
            lastArmourHit=wear::charge(clothing,dot(heading(player.yaw),-b.facing),stoppedHere);
            sim.health=std::max(0.,sim.health-lastArmourHit.received);
            if(useSpatialCombat){
                recoil=unit(flat(b.facing))*(stoppedHere?.21:1.42);
                recoilAge=0;recoilSpan=stoppedHere?.234:.528;
                lungeSpan=0;
                if(!stoppedHere && std::abs(dot(recoil,heading(player.yaw+pi*.5)))>1.03){
                    bodyMove=11;bodyAge=0;bodySpan=1.23;bodyStart=feet();bodyYaw=player.yaw;
                }
                hitPause(head()-Z*.31,stoppedHere?.031:.061);
            }
            emit(stoppedHere?Sound::Block:Sound::Hurt,intercept?shield.face.p:feet()+Z*1.33,.82);
            if(sim.health<=0){
                b.phase=Phase::Lost;emit(Sound::Defeat,b.p);cancel();page=Page::Actions;
                return;
            }
        }
        if(b.timer<=0){b.phase=Phase::Recover;b.timer=.85;}
    }else if(b.phase==Phase::Recover && b.timer<=0){
        b.phase=Phase::Approach;b.timer=.55;
    }
    V candidate=b.p+move*dt;
    int obstacle=-1;
    if(passBoar(sim,candidate,&obstacle) && length(flat(candidate))<25.){
        b.p=candidate;
        b.stride+=length(move)*dt;
    }else if(b.phase==Phase::Rush){
        if(obstacle>=0)area(Element::Physical,candidate+Z*.59,.97,1.04,b.facing,obstacle);
        b.stun=.24;b.timer=.85;b.phase=Phase::Recover;
    }else if(b.phase==Phase::Approach){
        V sidestep=unit(cross(Z,b.facing))*(dt*2.26);
        if(passBoar(sim,b.p+sidestep))b.p=b.p+sidestep;
        else if(passBoar(sim,b.p-sidestep))b.p=b.p-sidestep;
    }
}
int Session::treasureTarget(V point)const{
    const auto& b=kept.chest;
    if(!chestReady() || b.claimed || kept.fruit.hand>=0 || attack.casting || attack.drawing)return 0;
    if(b.opened<0)return length(point-chestHandle())<.144?3:0;
    if(b.closing>=0 || b.angle<1.87 || point.z<b.p.z+.35)return 0;
    if(length(point-chestHandle())<.108)return 4;
    if(!(b.taken&1) && length(point-b.stone())<.133)return 1;
    if(!(b.taken&2))for(int i=0;i<6;i++)
        if(length(point-b.pile(i)-Z*(.015*Chest::count(i)))<.104)return 2;
    return 0;
}
int Session::treasureRay(V from,V direction)const{
    const auto& b=kept.chest;
    V d=unit(direction);
    if(!chestReady() || b.claimed || length(from-head())>1.74 || length(d)<.9)return 0;
    double latch=dot(chestHandle()-from,d);
    if(latch>0 && from.y<b.p.y-.32 && trace(from,d,latch,true).kind==Species::None){
        int pick=treasureTarget(from+d*latch);
        if(pick==3 || pick==4)return pick;
    }
    if(b.opened<0)return 0;
    if(d.z>=-.01 || from.z<b.p.z+.52 || from.y>b.p.y+.315)return 0;
    double rim=(b.p.z+.52-from.z)/d.z;
    V q=from+d*rim-b.p;
    if(std::abs(q.x)>.431 || std::abs(q.y)>.27)return 0;
    double t=(b.p.z+.433-from.z)/d.z;
    return trace(from,d,t,true).kind==Species::None?treasureTarget(from+d*t):0;
}
bool Session::claim(int items){
    auto& box=kept.chest;
    if(items<1 || items>4 || box.closing>=0 || kept.fruit.hand>=0 || attack.casting || attack.drawing ||
       mode!=Entry::Field || !kept.earned || !chestReady() || box.claimed || length(head()-chestHandle())>2.03){
        emit(Sound::Denied,head(),.25);
        return false;
    }
    // One transaction. Time reversal never rolls the inventory back.
    V focus=(box.opened<0 || items==4)?chestHandle():items==1?box.stone():items==2?box.pile(1):box.p+Z*.51;
    if(trace(head(),focus-head(),length(focus-head()),true).kind!=Species::None)return false;
    if(box.opened<0){
        if(items!=3)return false;
        box.opened=kept.worldTime;kept.revision++;
        emit(Sound::Unlock,chestHandle(),.73);
        return true;
    }
    if(items==4){
        if(box.angle<1.87)return false;
        box.closing=kept.worldTime;kept.revision++;
        emit(Sound::Touch,chestHandle(),.52);
        return true;
    }
    items&=~box.taken;
    if(!items || kept.worldTime-box.opened<.74)return false;
    if(items&1){kept.ore++;box.stoneAt=kept.worldTime;}
    if(items&2){kept.coins+=28;box.coinsAt=kept.worldTime;}
    box.taken|=items;box.claimed=box.taken==3;
    kept.revision++;if(box.claimed)grants++;
    emit(Sound::Loot,box.p+Z*.52,.98,1);
    return true;
}
void Session::offline(double seconds){
    if(!(seconds>=0 && std::isfinite(seconds)))return;
    auto& k=kept;
    k.worldTime+=seconds;
    if(k.chest.closing>=0){
        double t=(k.worldTime-k.chest.closing)/.58;
        k.chest.angle=(1.-smooth(t))*1.878;
        if(t>=1.){k.chest.closing=k.chest.opened=-1;k.revision++;}
    }else if(k.chest.opened>=0)k.chest.angle=smooth((k.worldTime-k.chest.opened)/.74)*1.878;
    if(k.task==Errand::Waiting || k.task==Errand::Done || k.noticed<0)return;
    double t=k.worldTime-k.noticed;
    V home{-3.82,.315,0},pickup=k.salvage;
    double journey=std::max(3.,length(pickup-home)/1.32);
    if(t<2.1)return;
    V old=k.witness;
    if(t<2.1+journey){
        k.witness=home+(pickup-home)*smooth((t-2.1)/journey);
    }else if(t<3.33+journey){
        k.witness=pickup;
    }else if(t<3.33+2*journey){
        k.task=Errand::Carry;
        k.witness=pickup+(home-pickup)*smooth((t-3.33-journey)/journey);
    }else{
        k.task=Errand::Done;
        k.settled=k.noticed+3.33+2*journey;
        k.witness=home;k.revision++;
        if(mode==Entry::Field && length(old-feet())<9.6 && seconds<.26)emit(Sound::Resident,home,.48);
    }
}
void Session::resetTrial(){
    sim.boar=Boar{};lastBash=-1.;
    sim.health=100;
    sim.combatAge=0;
    attack={};cooldown=0;history.clear();stopped=false;
}
void Session::recoverTrial(){
    if(!defeated())return;
    // The defeat screen is an encounter state, not a permanent locomotion
    // lock. Leave the loaded feet, inventory, chest, terrain and ruins intact.
    resetTrial();
    lungeSpan=recoilSpan=impactStop=attackFreeze=0;
    bodyMove=0;bodyAge=bodySpan=bodyLift=0;
    waitingRelease=wasStopped=false;historyClock=rewindClock=0;
    ++kept.revision;
}
void Session::cancel(){
    if(attack.cutReady || attack.drawing)stopped=wasStopped;
    if(attack.index>=0 || attack.casting)emit(Sound::Cancel,head(),.24);
    attack={};rewindClock=0;waitingRelease=false;
}
void Session::rest(){
    cancel();
    lungeSpan=recoilSpan=impactStop=attackFreeze=0;bodyMove=0;bodyAge=bodySpan=0;
    if(kept.fruit.hand>=0){
        auto& a=kept.fruit;
        a.hand=-1;a.settled=false;a.dwell=0;a.v={};
        emit(Sound::Cancel,a.pose.p,.48);
    }
    hand={};waitOpen={true,true};waitingRelease=true;
}
void Session::act(Order o){
    if(o==Order::None || o==Order::TintValue)return;
    if(mode==Entry::Idle){
        if(o==Order::Enter){
            arrival.confirm(player.foot);
            mode=Entry::Starting;entered=elapsed;page=Page::Hidden;emit(Sound::Enter,head(),.92);
        }
        return;
    }
    if(mode==Entry::Starting)return;
    if(mode==Entry::Paused){
        if(o==Order::Resume || o==Order::Enter){
            recoverTrial();
            arrival.confirm(player.foot);entered=elapsed;
            mode=arrival.enabled?Entry::Starting:Entry::Field;
            page=Page::Hidden;emit(Sound::Restore,head(),.50);
        }
        return;
    }
    if(o==Order::Enter)return;
    if(defeated() && o!=Order::Leave){
        recoverTrial();
        if(o==Order::Resume || o==Order::Back || o==Order::Confirm){
            page=Page::Hidden;emit(Sound::Restore,head(),.50);return;
        }
    }
    if(o==Order::Open){claim();return;}
    if(o==Order::Challenge || o==Order::Restart){
        if(sim.boar.active())return;
        if(sim.boar.phase!=Phase::Graze && o!=Order::Restart)return;
        if(length(feet()-sim.boar.p)>29.){emit(Sound::Denied,head(),.19);return;}
        resetTrial();sim.boar.phase=Phase::Approach;sim.boar.timer=.8;
        page=Page::Hidden;emit(Sound::Start,sim.boar.p,.76);return;
    }
    if(o==Order::Leave){
        mapOpen=gmOpen=false;
        arrival.reset();rest();pausedAt=elapsed;mode=Entry::Paused;page=Page::Hold;
        emit(Sound::Dismiss,head(),.57);return;
    }
    if(o==Order::CloseMap || o==Order::CloseGM){
        (o==Order::CloseMap?mapOpen:gmOpen)=false;
        mapLast=mapOpen;
        emit(Sound::Dismiss,head(),.29);return;
    }
    if(o==Order::Back){
        if(page!=Page::Hidden)page=Page::Hidden;
        else if(attack.cutReady || attack.casting || attack.drawing)cancel();
        else if(mapOpen && (mapLast || !gmOpen)){mapOpen=false;mapLast=false;}
        else if(gmOpen){gmOpen=false;mapLast=mapOpen;}
        else page=Page::Actions;
        emit(Sound::Dismiss,head(),.29);return;
    }
    if(o==Order::Chop){
        V ray=unit(aim());
        Hit h=trace(head(),ray,2.87);
        if(h.kind!=Species::Splint || !chop(h.at,heading(player.yaw),h.id))emit(Sound::Miss,head()+ray*.59,.39);
        return;
    }
    if(o==Order::Confirm && page==Page::Actions){page=Page::Hidden;return;}
    if(o==Order::Swap){dominant=1-dominant;page=Page::Hidden;cancel();}
    if(o==Order::Palm){cancel();equipped=Tool::Palm;page=Page::Hidden;}
    if(o==Order::Overview)page=Page::Actions;
    if(o==Order::Spells)page=Page::Spells;
    if(o==Order::Arts)page=Page::Arts;
    if(o==Order::Satchel)page=Page::Satchel;
    if(o==Order::Appearance)page=Page::Appearance;
    if(o==Order::GM || o==Order::Map){
        mapLast=o==Order::Map;
        (mapLast?mapOpen:gmOpen)=true;
        page=Page::Hidden;
    }
    if(o==Order::ClearGlass || o==Order::AdaptiveGlass || o==Order::TintGlass){
        kept.glass.mode=o==Order::ClearGlass?GlassMode::Clear:(o==Order::AdaptiveGlass?GlassMode::Adaptive:GlassMode::Tint);
        ++kept.revision;
    }
    emit(Sound::Touch,head()+aim()*.61,.38);
}
} // namespace ain::play
