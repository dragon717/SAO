#pragma once
#include "Play/SpatialControls.h"
#include "Play/WorldDrag.h"
#include "Play/WristRoll.h"
#include "Play/WeaponDraw.h"
#include "Play/CombatGestures.h"
#include "Play/WorldGrip.h"
#include "Play/Pocket.h"

namespace ain::play::xr {
struct Loadout {
    Weapon sword,staff,second;
    int heroRole=0;
    void fitBlades(int role){
        heroRole=role==1?1:0;
        sword.form=playerBlade(heroRole);
        second.form=playerBlade(heroRole,true);
    }
    Stroke edge;
    BareFist fist;
    SelectedPoint selected;
    WorldGrip tether;
    int callItem=0;
    double callUntil=-1,closedAt[2]{-9,-9};
    bool clenched[2]{};
    bool handEdge(const Finger& h,int j,double now){
        const bool closed=h.valid && (h.controller?h.held:(h.hasJoints && Weapon::hooks(h)>=3));
        bool rising=closed && !clenched[j];
        if(rising)closedAt[j]=now;
        if(h.valid)clenched[j]=closed;
        return rising;
    }
    Weapon* dropped(int id){
        return id==129?&sword:id==130?&staff:id==131?&second:nullptr;
    }
    bool clearPath(const Session& s,V from,V to,double slack=.1)const{
        if(length(to-from)>14.)return false;
        auto hit=s.trace(from,to-from,std::max(.05,length(to-from)-slack));
        return hit.kind==Species::None;
    }
    int pickWeapon(const Session& s,V eye,V ray,int systemID=0){
        if(s.mode!=Entry::Field || s.page!=Page::Hidden || s.kept.fruit.hand>=0)return 0;
        int nearest=0;double best=14.;
        for(int id:{129,130,131}){
            if(systemID && id!=systemID)continue;
            auto& w=*dropped(id);
            if(!w.grounded() || (id==131&&shield))continue;
            for(int k=0;k<=14;k++){
                const double reach=w.tool==Tool::Sword?-.16+1.17*k/14.:-.52+1.02*k/14.;
                const V at=w.center+w.axis*reach;
                const double d=length(at-eye);
                if(d>best||d<.17)continue;
                const double t=dot(at-eye,ray);
                const bool selectedBySystem=systemID==id;
                if(!selectedBySystem && (t<=0 || length(eye+ray*t-at)>.075+.012*d))continue;
                if(!clearPath(s,eye,at))continue;
                if(selectedBySystem)return id;
                nearest=id;best=d;
            }
        }
        return nearest;
    }
    void requestRecall(int id,double now){
        if(id<129 || id>131 || tether.busy() || (callItem && now<=callUntil && callItem!=id))return;
        callItem=id;callUntil=now+1.45;
    }
    bool summon(Session& s,Command& c,V eye,V forward){
        if(callItem==0 || callUntil<s.elapsed){callItem=0;return false;}
        auto* item=dropped(callItem);
        if(!item || !item->grounded()){callItem=0;return false;}
        const int j=callItem==131?1-s.dominant:s.dominant;
        if((j!=s.dominant && shield) || (j==s.dominant && equipped!=Tool::Palm &&
             (active().owned()||active().returning())) || s.kept.fruit.hand==j)return false;
        Weapon::Contact grip;
        if(!clenched[j] || s.elapsed-closedAt[j]>.22 || !Weapon::palm(c.palms[j],j,grip) ||
           !grip.closed || !clearPath(s,eye,item->center) || tether.busy())return false;
        if(j==s.dominant && s.equipped!=item->tool){
            choose(item->tool,j,eye,forward);s.cancel();s.equipped=item->tool;
        }
        if(!item->call(grip.p))return false;
        callItem=0;tether.cancel();drag.cancel();motion={};c.bodyStep={};
        s.emit(Sound::Wind,item->recallOrigin,.52,-13);return true;
    }
    bool shieldArmed=false,shieldSupplied=false;
    double freshGrab=-2;
    V shieldCentre{},shieldFront=Y,shieldUp=Z,shieldVelocity{},shieldPrevious{},shieldGround{};
    bool shieldFalling=false,shieldDropped=false,shieldSeen=false,shieldLatch=false;
    double shieldFloorTime=0;
    LetGo shieldRelease;
    Basis shieldAxes()const{
        auto rightAxis=unit(cross(shieldFront,shieldUp));
        return {rightAxis,shieldFront,unit(cross(rightAxis,shieldFront))};
    }
    V homeForward=Y;
    void supportItems(Session& s,Command& c,double dt,V eye,V forward,const World& world){
        const int j=1-s.dominant;
        const auto& hand=c.palms[j];
        if(second.tool!=Tool::Sword){
            second.select(Tool::Sword,j,eye,homeForward);
            second.holster();
        }
        if(second.side!=j){
            if(sword.side==j)std::swap(second,sword);
            second.side=j;
        }
        auto ground=[&](V p){V hit;return surfaceRay(world,p+Z*.46,-Z,hit,3.25)?hit.z:s.feet().z;};
        // The shield rests on the support side, below the ordinary drag path.
        // It has no menu button. Only open -> fingers around the actual grip
        // within the small handle volume can take it.
        V side=unit(cross(homeForward,Z))*(j?1.:-1.);
        V belt=eye+homeForward*.31+side*.329-Z*.50;
        Weapon::Contact palm;
        const bool valid=Weapon::palm(hand,j,palm);
        const V grip=palm.p;
        const bool playing=s.page==Page::Hidden && s.kept.fruit.hand!=j && c.order==Order::None;
        if(shieldFalling){
            for(double t=std::min(.15,dt);t>0;t-=1./120.){
                double h=std::min(1./120.,t);
                shieldVelocity=shieldVelocity-Z*(9.81*h);
                shieldCentre=shieldCentre+shieldVelocity*h;
                const double floor=ground(shieldCentre);
                if(shieldCentre.z<=floor+.15){
                    shieldGround=flat(shieldCentre)+Z*(floor+.141);
                    shieldCentre=shieldGround;shieldFront=-Z;shieldUp=homeForward;
                    shieldFalling=false;shieldDropped=true;shieldFloorTime=0;
                    s.emit(Sound::Drop,shieldCentre,.63,-5);break;
                }
            }
        }else if(!shield){
            if(shieldDropped && (shieldFloorTime+=dt)>=Weapon::retrieveWindow){
                shieldDropped=false;shieldArmed=false;shieldFloorTime=0;
                s.emit(Sound::Grip,belt,.32,-5);
            }
            if(!shieldDropped){shieldCentre=belt;shieldFront=homeForward;shieldUp=Z;}
            const bool near=valid && length(grip-shieldCentre)<.121 && !second.owned() && playing;
            if(!near)shieldArmed=false;
            if(near && palm.open)shieldArmed=true;
            if(near && shieldArmed && palm.closed){
                shield=true;shieldRest=grip;shieldCentre=grip;shieldSupplied=true;
                shieldArmed=shieldDropped=shieldFalling=shieldSeen=false;
                shieldRelease.reset();shieldLatch=true;
                drag.cancel();motion={};c.bodyStep={};s.emit(Sound::Grip,grip,.41,-5);
            }
        }
        if(shield && !valid){
            shieldSeen=false;shieldLatch=false;shieldRelease.reset();
        }
        if(shield && valid){
            const auto offset=grip-eye;
            const bool inView=dot(unit(offset),unit(forward))>.33 && length(offset)<1.24;
            if(palm.closed)shieldLatch=true;
            if(!hand.controller && palm.open && (!inView || !playing))shieldLatch=false;
            if(shieldSeen && dt>.0001 && dt<.12){
                const auto v=clampLength((offset-shieldPrevious)/dt,4.3);
                shieldVelocity=shieldVelocity+(v-shieldVelocity)*(1-std::exp(-dt/.07));
            }else shieldVelocity={};
            shieldPrevious=offset;shieldSeen=true;
            if(shieldRelease.sample(dt,grip,eye,playing&&(hand.controller||inView),palm.open,shieldLatch,hand.controller)){
                shield=false;shieldFalling=true;shieldLatch=shieldSeen=false;shieldCentre=grip;
                shieldVelocity.z=std::min(-.22,shieldVelocity.z);c.guard=false;
                shieldRelease.reset();drag.cancel();motion={};c.bodyStep={};
            }else{
                // Handle is at the metacarpal grip centre. The longitudinal
                // axis follows the thumb web. The boss faces along the fist,
                // including roll, independently of gaze and stance.
                shieldFront=unit(cross(palm.a,palm.x));shieldUp=palm.a;
                if(motion.active){
                    shieldCentre=shieldRest+turn(motion.shieldDelta,s.player.yaw-std::atan2(forward.x,forward.y));
                }else shieldRest=shieldCentre=grip;
                c.guard|=dot(offset,unit(flat(forward)))>.14 && grip.z>eye.z-.66;
            }
        }
        const bool permitted=s.mode==Entry::Field && s.page==Page::Hidden && !shield && s.kept.fruit.hand!=j;
        second.update(dt,permitted?hand:Finger{},eye,homeForward,permitted,ground,forward);
        if(second.owned()||shield)c.palms[j].held=false;
        if(second.swingStart && !motion.active)s.emit(Sound::Swipe,second.tip(),.46,-7);
    }
    WorldDrag drag;
    DragOutput motion;
    WristRoll wrist;
    V trail[6]{},shieldRest{},perspective{},travelDirection{};
    double intentAt=-10;
    bool rollPending=false;
    bool locked=false,shield=false,hasLoadout=false,wasDragging=false,bodyVisible=false;
    double lastLock=-10,rollAt=-10,
        waitingInput=-10,lastChosen=-10,nearArc=.66,turnAt=-10,settle=.0,dragDistance=0;
    int streak=0,heldGesture=-1;
    V dragSum{};
    Tool equipped=Tool::Palm;
    int dominant=1;
    Weapon& active(){return equipped==Tool::Spell?staff:sword;}
    const Weapon& active()const{return equipped==Tool::Spell?staff:sword;}
    void clearInput(){
        if(second.held())second.state=Weapon::State::Lost;
        shieldSeen=shieldLatch=false;shieldRelease.reset();edge.reset();fist={};selected.clear();tether.cancel();callItem=0;
        drag.cancel();wrist.cancel();rollPending=false;motion={};wasDragging=false;intentAt=-10;dragSum={};
        waitingInput=-10;streak=0;heldGesture=-1;
        if(sword.held())sword.state=Weapon::State::Lost;
        if(staff.held())staff.state=Weapon::State::Lost;
    }
    void choose(Tool t,int hand,V eye,V forwardDir,bool recall=false){
        if(equipped!=Tool::Palm){
            auto& old=active();
            if(old.state!=Weapon::State::Falling && !old.grounded())old=Weapon{};
        }
        equipped=t;dominant=hand;hasLoadout=true;streak=0;waitingInput=-10;edge.reset();fist={};
        if(t==Tool::Palm)return;
        auto& w=active();
        if(!recall && (w.grounded()||w.state==Weapon::State::Falling)){w.side=hand;return;}
        w.select(t,hand,eye,forwardDir);
        if(t==Tool::Sword)w.form=playerBlade(heroRole);
    }
    bool lockAt(Session& s,V o,V d,bool explicitToggle=false){
        if(s.elapsed-lastLock<.28)return false;
        auto& b=s.sim.boar;
        if(locked&&explicitToggle){locked=false;lastLock=s.elapsed;return true;}
        if(!b.active())return false;
        V to=b.p+Z*.64-o;
        if(length(to)>28. || (!explicitToggle&&dot(unit(to),unit(d))<std::cos(.099+std::atan2(.40,length(to)))))return false;
        auto h=s.trace(o,to,length(to)+.2);
        if(h.kind!=Species::Boar)return false;
        locked=true;lastLock=s.elapsed;
        s.emit(Sound::Touch,b.p+Z*1.1,.34);
        return true;
    }
    void finishDrag(const Session& s,Command& c,double dt){
        if(motion.active&&!wasDragging){
            dragSum={};shieldRest=shieldCentre;
        }
        if(motion.active && s.page==Page::Hidden && c.order==Order::None){
            c.guard|=motion.guarding;
            c.bodyStep=motion.delta;
            dragSum=dragSum+motion.delta;
            dragDistance+=length(motion.delta);
            if(length(motion.delta)/std::max(.001,dt)>.19){
                travelDirection=unit(flat(motion.delta));intentAt=s.elapsed;
            }
        }
        if(std::hypot(c.drive,c.strafe)>.25){
            travelDirection=unit(heading(c.yaw)*c.drive+heading(c.yaw+pi*.5)*c.strafe);intentAt=s.elapsed;
        }
        if(rollPending && s.elapsed-rollAt>=1.20 && s.mode==Entry::Field && s.page==Page::Hidden &&
           !s.stopped && s.attack.index<0 && !s.bodyMove && c.order==Order::None){
            const V v=(s.elapsed-intentAt<.95)?travelDirection:heading(c.yaw);
            double side=dot(v,heading(c.yaw+pi*.5)),front=dot(v,heading(c.yaw));
            c.roll=std::abs(side)>.62?(side>0?9:8):(front<-.5?12:10);
            rollAt=s.elapsed;drag.cancel();c.bodyStep={};
        }
        rollPending=false;
        wasDragging=motion.active;
    }
    void update(Session& s,Command& c,const World& world,double dt,V eye,V look,bool reserved){
        c.physical=true;
        if(s.mode==Entry::Field){
            fitBlades(heroRole);
            supportItems(s,c,dt,eye,look,world);
        }
        if(!s.sim.boar.active() || length(flat(s.sim.boar.p-s.feet()))>32.)locked=false;
        const bool inField=s.mode==Entry::Field;
        if(inField && (!hasLoadout || s.equipped!=equipped || s.dominant!=dominant)){
            const bool arriving=!hasLoadout;
            choose(s.equipped,s.dominant,eye,look);
            if(arriving && equipped==Tool::Sword && c.choose<0 && sword.state==Weapon::State::Waiting){
                sword.holster();
                sword.carryOnBack(eye,homeForward);
            }
        }
        auto ground=[&](V at){
            V hit{};
            if(surfaceRay(world,at+Z*.42,-Z,hit,3.64))return hit.z;
            return s.feet().z;
        };
        const bool free=inField && !reserved && s.kept.fruit.hand<0 && s.page==Page::Hidden &&
            c.order==Order::None && c.choose<0;
        if(callItem && (s.elapsed>callUntil || s.page!=Page::Hidden))callItem=0;
        for(int j=0;j<2;j++){
            auto& h=c.palms[j];
            bool rising=handEdge(h,j,s.elapsed);
            if(rising && free && j==s.dominant && !callItem && !tether.busy() &&
               (equipped==Tool::Palm || !active().owned())){
                V palmPoint=h.controller?h.grasp.p:(h.joints[5]+h.joints[17])*.5;
                const int id=pickWeapon(s,eye,unit(palmPoint-eye));
                if(id)requestRecall(id,s.elapsed);
            }
        }
        if(free && callItem>0)summon(s,c,eye,look);
        if(inField&&s.equipped!=Tool::Palm && c.choose>=0){
            waitingInput=-10;
            if(c.book==equipped && active().state==Weapon::State::Stowed)
                active().select(equipped,s.dominant,eye,look);
        }
        const auto& raw=c.palms[s.dominant];
        const bool padPress=raw.controller&&c.press,padRelease=raw.controller&&c.release;
        for(auto* w:{&sword,&staff}){
            bool chosen=equipped!=Tool::Palm && w==&active();
            if(!chosen && !w->grounded() && w->state!=Weapon::State::Falling)continue;
            const auto prior=w->state;
            w->update(dt,chosen?raw:Finger{},eye,w->tool==Tool::Sword?homeForward:look,free&&chosen,ground,look);
            if(prior!=w->state && (w->onBack()||w->held()||w->grounded())){
                s.emit(w->onBack()?Sound::Dismiss:w->grounded()?Sound::Drop:Sound::Grip,w->center,.49);
                if(w->held())freshGrab=s.elapsed;
            }
            if(w->returned)s.emit(Sound::Grip,w->center,.42,-4);
        }
        c.press=c.release=false;
        const bool unarmed=equipped==Tool::Palm || (!active().owned() && !active().returning() && active().state!=Weapon::State::Near);
        fist.apply(c,s.dominant,eye,dt,free && unarmed && !s.bodyMove && s.cooldown<=0 && !motion.active);
        if(!inField || equipped==Tool::Palm){edge.reset();return;}
        auto& w=active();
        const bool quick=equipped==Tool::Sword?s.technique==8:s.magic==8;
        if(!quick)c.cancel|=w.cancel;
        if(!quick || !w.held() || !free)edge.reset();
        if(w.state==Weapon::State::Waiting && length(w.center-eye)>1.25 && free)
            w.select(equipped,s.dominant,eye,look);
        if(!w.held() || !free){
            if(c.choose>=0)c.cancel=false;
            else if(s.attack.casting||s.attack.drawing||s.attack.cutReady)c.cancel=true;
            streak=0;return;
        }
        c.gripped=true;c.muzzle=w.tip();w.apply(c.palms[s.dominant]);
        c.palms[s.dominant].held=false; // an actual hilt blocks picking up other objects
        if(!raw.controller || !c.hasRay)selected.apply(s,c,eye);
        if(locked && !c.worldPin){
            V pos=s.sim.boar.p+Z*.61;
            c.hasRay=true;c.rayOrigin=eye;c.ray=unit(pos-eye);
        }else if(!c.hasRay){
            c.hasRay=true;c.rayOrigin=eye;
            if(equipped==Tool::Spell){
                // Forward from the knuckles, with a smaller contribution
                // from the staff tilt. This does not depend on head yaw.
                V aim=unit(cross(w.axis,w.across))+w.axis*.22-Z*.30;
                c.ray=length(aim)>.25?unit(aim):look;
            }else c.ray=look;
        }
        if(quick){
            V stroke=edge.sample(w.tip()-eye,dt,unit(c.ray),equipped==Tool::Spell?.79:1.03,.064);
            if(s.cooldown<=0 && (length(stroke)>.04 || padPress)){
                c.oneCut=true;c.cutAlong=padPress?raw.grasp.r.x*.31-Z*.054:stroke;
                c.cancel=false;
            }
            return;
        }
        if(equipped==Tool::Spell){
            c.press=w.press||padPress;c.release=w.release||padRelease;
            if(raw.controller&&padPress)c.cancel=false;
            return;
        }
        c.root=w.root();c.point=w.tip();c.previousRoot=w.previousRoot;c.previousPoint=w.previousTip;
        c.sweepSpeed=w.sweepValid?w.edgeSpeed:0.;
        c.sweep=w.sweepValid&&w.swinging;c.swingStart=w.swingStart;
        if(c.sweep){
            for(int n=5;n>0;--n)trail[n]=trail[n-1];
            trail[0]=c.point;streak=std::min(6,streak+1);
        }else if(!s.impactStop)streak=0;
        if(s.technique>0){
            // Buffer only the last 110 ms of recovery, never a second copy of
            // the current motion. The ordinary blade hits via its swept edge.
            if((w.swingStart||padPress)&&s.cooldown<=.11)waitingInput=s.elapsed+.11;
            if(waitingInput>=s.elapsed&&s.attack.index<0&&s.cooldown<=0){
                c.press=true;waitingInput=-10;
            }
        }
    }
    V cameraShift(const Session& s,const World& world){
        bodyVisible=false;
        if(!s.bodyMove || s.bodySpan<=0)return {};
        double age=s.bodyAge,span=s.bodySpan;
        double blend=smooth(age/std::min(.235,span*.24))*smooth((span-age)/std::min(.42,span*.33));
        V ahead=heading(s.bodyYaw);
        V goal=(-ahead*2.45+cross(ahead,Z)*.47+Z*.43)*blend;
        // A wall shortens the camera boom; orientation always stays with the HMD.
        double clear=1.;
        for(int k=1;k<=24;k++){
            double f=k/24.;
            V p=s.player.foot+flat(goal)*f;
            if(!canStand(world,s.player,p)||!s.permitted(p-origin)){clear=(k-1)/24.;break;}
        }
        goal=goal*clear;
        bodyVisible=length(flat(goal))>.47;
        return goal;
    }
};
} // namespace ain::play::xr
