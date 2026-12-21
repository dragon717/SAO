#pragma once
#include "Play.h"

namespace ain::play {
struct DragInput {
    hands::Landmarks points{};
    V head{}, forward=Y, feet{}, target{};
    double time=0, yaw=0;
    int hand=left;
    bool tracked=false, blocked=false, locked=false, shield=false;
    bool controller=false, grab=false;
    V grip{};
};
struct DragOutput {
    V delta{};
    double yawDelta=0;
    bool consume=false, active=false, guarding=false,pushing=false;
    V shieldDelta{};
    double pushReach=0;
};

class WorldDrag {
    bool armed=false, held=false, orbit=false, usingController=false;
    bool gap=false,pushReady=false,pushing=false;
    V pushOrigin{},pushAxis{};
    double pushAt=-1,pushFacing=0,delivered=0;
    int side=-1;
    double last=-1, facing=0, lateral=0, depth=0;
    V previous{}, start{}, north{}, east{};
    int axisLock=0;double intentX=0,intentY=0,carry=0;
    bool shieldRaised=false;
    // The first sample includes the intent threshold. Keep only a short
    // unconsumed stroke, never drift after the fingers open.
    double limited(double distance,double rate,double dt){
        const double step=std::clamp(distance+carry,-dt*rate,dt*rate);
        carry=std::clamp(carry+distance-step,-.034*rate,.034*rate);
        return step;
    }
    static bool finitePoint(V v){return std::isfinite(dot(v,v));}
    // Hysteresis on cumulative displacement keeps submillimetre slow motion.
    static double travel(double position,double& cursor){
        double amount=std::copysign(std::max(0.,std::abs(position-cursor)-.003),position-cursor);
        if(std::abs(amount)<1.e-10)return 0; cursor+=amount;
        return amount;
    }
public:
    void cancel(){*this=WorldDrag{};}
    DragOutput sample(const DragInput& in){
        DragOutput out{};
        out.consume=held;
        auto stop=[&](){cancel();return out;};
        if(!in.tracked && !in.blocked && last>=0 && in.time>=last && in.time-last<.195 &&
           in.hand==side && !usingController){
            // Reacquisition is not another grab. Do not apply unobserved travel.
            gap=true;pushReady=pushing=false;carry=0;return out;
        }
        if(!in.tracked || in.blocked || (in.hand!=left && in.hand!=right) ||
           !std::isfinite(in.time) || !finitePoint(in.head) ||
           (in.locked && (!finitePoint(in.feet)||!finitePoint(in.target))))return stop();
        int curled=in.grab?4:0, relaxed=in.grab?0:4;
        double minReach=.065;
        bool pushingPosture=false;
        if(!in.controller){
            const auto& p=in.points;
            for(V v:p)if(!finitePoint(v)||length(v-in.head)>1.7)return stop();
            const double palm=length(p[9]-p[0]), width=length(p[5]-p[17]);
            if(palm<.032 || palm>.172 || width<.026 || width>.145 ||
               length(cross(unit(p[9]-p[0]),unit(p[5]-p[17])))<.4)return stop();
            minReach=std::clamp(palm,.045,.10);
            curled=relaxed=0;
            int usable=0;
            for(int m=5;m<=17;m+=4){
                const V a=p[m+1]-p[m], b=p[m+2]-p[m+1], c=p[m+3]-p[m+2];
                if(length(a)<.003 || length(b)<.003 || length(c)<.003 ||
                   std::max({length(a),length(b),length(c)})>.077)continue;
                ++usable;
                const double extension=length(p[m+3]-p[m])/(length(a)+length(b)+length(c));
                const double bend=dot(unit(a),unit(c));
                if(extension<.923 && bend<.57)++curled;
                if(extension>.925 && bend>.57)++relaxed;
            }
            if(usable<3)return stop();
            V fingers=unit(p[9]-p[0]);
            V palmFace=unit(cross(fingers,p[5]-p[17]))*(in.hand==left?1.:-1.);
            // Pushing a wall presents the palm to it. Reaching for a grab
            // normally points the fingers at it instead.
            const bool thumbClear=length(p[4]-p[8])>.030;
            pushingPosture=relaxed>=3 && !in.shield && thumbClear && fingers.z>-.12 &&
                dot(palmFace,unit(flat(in.forward)))>(pushing?.33:.56);
        }
        const double dt=in.time-last;
        // The wrist is unaffected by finger flexion. Neither head translation
        // nor a game-world transform enters the displacement measurement.
        const V wrist=in.controller?in.grip:in.points[0];
        if(!finitePoint(wrist)||length(wrist-in.head)>1.7)return stop();
        if(side!=-1 && (side!=in.hand || usingController!=in.controller || dt<0 || dt>(gap?.215:.15) ||
           length(wrist-previous)>(gap?.29:.045+dt*4.5) || (held && orbit!=in.locked)))return stop();
        if(gap){
            if(held)start=start+(wrist-previous);
            last=in.time;previous=wrist;gap=false;return out;
        }
        side=in.hand;
        usingController=in.controller;
        last=in.time;
        previous=wrist;
        if(held && (relaxed>=2 || curled<2)){
            cancel();
            armed=relaxed>=3;
            return out;
        }
        if(!held){
            if(relaxed>=3)armed=true;
            if(pushingPosture && finitePoint(in.forward) && std::isfinite(in.yaw) &&
               dot(wrist-in.head,unit(flat(in.forward)))>.066){
                if(!pushReady || (!pushing && in.time-pushAt>.53)){
                    pushOrigin=wrist;pushAxis=unit(flat(in.forward));pushFacing=in.yaw;
                    pushAt=in.time;pushReady=true;delivered=0;carry=0;
                }
                const auto offset=wrist-pushOrigin;
                const double forwardTravel=dot(offset,pushAxis);
                if(forwardTravel<-.010 || length(offset-pushAxis*forwardTravel)>.047+.65*std::max(0.,forwardTravel)){
                    pushReady=pushing=false;carry=0;return out;
                }
                if(forwardTravel>=.052 && in.time-pushAt>=.041)pushing=true;
                if(pushing){
                    const V radial=unit(flat(in.target-in.feet));
                    const V direction=in.locked && length(radial)>.9?radial:heading(pushFacing);
                    const double travel=std::max(0.,forwardTravel-.025-delivered);
                    delivered+=travel;
                    out.delta=-direction*limited(travel*5.1,3.4,dt);
                    out.consume=out.active=out.pushing=true;out.pushReach=forwardTravel;
                }
                return out;
            }
            pushReady=pushing=false;
            if(!armed || curled<3)return out;
            if(!finitePoint(in.forward)||length(flat(in.forward))<.15||!std::isfinite(in.yaw))return stop();
            north=unit(flat(in.forward));
            east=cross(north,Z);
            if(dot(wrist-in.head,north)<minReach)return stop();
            held=true;
            start=wrist;axisLock=0;shieldRaised=false;intentX=intentY=carry=lateral=depth=0;
            facing=in.yaw;
            orbit=in.locked;
        }
        out.consume=out.active=true;
        const V offset=wrist-start;
        out.guarding=in.shield;
        if(in.shield){
            const double advance=dot(offset,north);
            // Raising a shield should move the actual guard. Clutching an
            // already raised shield then pulling back still moves the body.
            if(axisLock==0 && (advance>.0015 || offset.z>.012)){
                shieldRaised=true;start=wrist;intentX=intentY=carry=lateral=depth=0;
                out.active=false;out.shieldDelta=offset;return out;
            }
            if(shieldRaised && axisLock==0){
                if(advance>-.024 && std::abs(dot(offset,east))<.032){
                    out.active=false;out.shieldDelta=offset;return out;
                }
                shieldRaised=false;
            }
            out.shieldDelta=clampLength(offset*.20,.075);
        }
        if(dt<=0)return out;
        // Decide based on the first coherent 16 mm of travel. Depth wins
        // diagonals, so the natural inward arc of a pull cannot steal yaw.
        double dx=-travel(dot(offset,east),lateral);
        double dy=-travel(dot(offset,north),depth);
        if(!axisLock){
            intentX+=dx;intentY+=dy;
            if(std::max(std::abs(intentX),std::abs(intentY))<.016)return out;
            axisLock=std::abs(intentX)>1.52*std::abs(intentY)?1:2;
            dx=intentX;dy=intentY;
        }
        if(axisLock==1)dy=0;else dx=0;
        if(orbit){
            const V to=flat(in.target-in.feet);
            if(length(to)>.01){
                const V radialDir=unit(to);
                const double motion=limited((axisLock==1?dx:dy)*4.8,4.,dt);
                out.delta=(axisLock==1?cross(radialDir,Z):radialDir)*motion;
            }
        }else{
            if(axisLock==1)out.yawDelta=limited(dx*4.,3.5,dt);
            else out.delta=heading(facing)*limited(dy*5.4,4.,dt);
            facing+=out.yawDelta;
        }
        return out;
    }
};
} // namespace ain::play
