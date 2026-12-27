#pragma once
#include "WristRoll.h"

namespace ain::play {
// The first element of Landmarks belongs to other interactions. Locomotion
// uses only the five four-joint finger chains, including the thumb.
struct FingerGrip {
    V centre{};
    bool tracked=false,loose=false,closed=false;
    static FingerGrip read(const hands::Landmarks& h,bool shield=false,bool maintaining=false){
        FingerGrip pose;
        const double width=length(h[5]-h[17]);
        if(!(width>.023 && width<.15))return pose;
        const V centre=(h[5]+h[9]+h[13]+h[17])*.25;
        for(int i=1;i<=20;i++)if(!(length(h[i]-centre)<.25))return pose;
        if(length(h[4]-h[1])<.012)return pose;
        int bent=0,flatFingers=0,folded=0;
        for(int k:{5,9,13,17}){
            const V a=h[k+1]-h[k],b=h[k+2]-h[k+1],c=h[k+3]-h[k+2];
            const double arc=length(a)+length(b)+length(c);
            if(!(arc>.023 && arc<.17 && length(a)>.004 && length(c)>.002))return pose;
            const double chord=length(a+b+c)/arc;
            const double alignment=dot(unit(a),unit(c));
            if(chord<.63 || alignment<-.58)++folded;
            if(chord>.978 && alignment>.94)++flatFingers;
            if(chord>.55 && (alignment<.95 || chord<.978))++bent;
        }
        pose.tracked=true;pose.closed=folded>=3;
        // Place the control in the gap inside the grip. Tracking only the
        // knuckle row would move the handle when rotating a shield in place.
        const V across=unit(h[5]-h[17]);
        const V base=centre-h[1];
        const V along=unit(base-across*dot(base,across));
        V inward=unit(cross(along,across));
        if(dot(inward,h[4]-centre)<0)inward=-inward;
        pose.centre=centre-along*(width*.20)+inward*std::clamp(width*.40,.020,.031);
        const double gap=length(h[4]-h[8]);
        if(gap<std::max(maintaining?.019:.023,width*(maintaining?.26:.32)))return pose;
        if(flatFingers>=3)return pose;
        pose.loose=(shield && folded>=3) || (folded<3 && bent>=2);
        return pose;
    }
};
struct GripStep {
    V velocity{},roll{};
    double yawDelta=0;
    bool engaged=false,calibrated=false;
};
struct GripStick {
    static constexpr double holdTime=.24;
    static constexpr double deadZone=.022,returnZone=.013,travel=.115;
    WristRoll flick;
    int hand=-1;
    bool ready=false,walking=false;
    double last=-1,centredAt=-1,course=0,sensitivity=1.;
    V centre{},filtered{};
    double cursor=0,carry=0;
    bool turning=false,freeAxis=false,closedOnly=false;
    void rotateReference(V pivot,double angle){
        if(centredAt<0)return;
        centre=pivot+turn(centre-pivot,angle);
        filtered=turn(filtered,angle);course+=angle;
        flick.first=turn(flick.first,angle);
    }
    double horizontal(double offset,double dt){
        // This is a steering input. Positive hand travel points the view
        // right, just like the forward axis points the player ahead.
        const double delta=offset-cursor;
        if(!turning && std::abs(delta)<.016)return 0.;
        turning=true;
        const double applied=std::copysign(std::max(0.,std::abs(delta)-.003),delta);
        cursor+=applied;
        // A reversal immediately cancels any unconsumed stroke.
        if(carry*applied<0.)carry=0.;
        const double requested=carry+4.*applied;
        const double angle=std::clamp(requested,-3.5*dt,3.5*dt);
        carry=std::clamp(requested-angle,-.105,.105);
        return angle;
    }
    void release(){
        last=centredAt=-1;ready=walking=false;filtered={};cursor=carry=0;turning=freeAxis=closedOnly=false;flick.cancel();
    }
    double progress()const{return ready?1.:centredAt<0?0.:sat((last-centredAt)/holdTime);}
    double fullTravel()const{return travel/std::clamp(sensitivity,.5,2.);}
    GripStep sample(FingerGrip fingers,V feet,int side,double now,double yaw,bool permitted,
                    bool locked,V targetDelta,bool canRoll,bool freeTurn=false){
        GripStep out;
        if(hand!=side){release();hand=side;}
        const bool rotate=freeTurn && !locked;
        const bool turnOnly=rotate && fingers.closed && !fingers.loose;
        if(!permitted || !fingers.tracked || (!fingers.loose && !turnOnly) || !std::isfinite(now) ||
           !std::isfinite(yaw) || !std::isfinite(dot(feet,feet))){release();return out;}
        if(last>=0 && (now<=last || now-last>.16 || closedOnly!=turnOnly || freeAxis!=rotate))release();
        closedOnly=turnOnly;freeAxis=rotate;
        const double dt=last<0?0.:now-last;
        last=now;out.engaged=true;
        // Subtract virtual walking, but not a physical reach. Head rotation,
        // height, arm visibility and a previous session's pose play no part.
        const V point=fingers.centre-feet;
        if(!ready){
            if(centredAt<0){centre=point;centredAt=now;}
            else centre=centre+(point-centre)*(1.-std::exp(-dt*15.));
            if(turnOnly || now-centredAt+1.e-7>=holdTime){
                centre=point;course=yaw;ready=true;out.calibrated=true;
            }
            return out;
        }
        const V raw=flat(point-centre);
        if(!(length(raw)<.65)){release();return {};}
        const V forward=heading(course),across=cross(forward,Z);
        if(rotate)out.yawDelta=horizontal(dot(raw,across),dt);
        if(turnOnly)return out;
        const V delta=rotate?forward*dot(raw,forward):raw;
        const double distance=length(delta);
        if(!canRoll)flick.cancel();
        const bool roll=canRoll && flick.sample(raw*(.37/travel),now);
        auto direction=[&](V v){
            if(!locked || length(flat(targetDelta))<=.12)return unit(v);
            const V north=unit(flat(targetDelta));
            return unit(north*dot(v,forward)+cross(north,Z)*dot(v,across));
        };
        if(roll)out.roll=direction(raw);
        if(distance<(walking?returnZone:deadZone)){
            walking=false;filtered={};return out;
        }
        if(!walking){filtered=delta;walking=true;}
        else filtered=filtered+(delta-filtered)*(1.-std::exp(-dt/.028));
        const double power=sat((length(filtered)-returnZone)/(fullTravel()-returnZone));
        out.velocity=direction(filtered)*(3.4*power*(.48+.52*power));
        if(rotate)out.velocity=turn(out.velocity,out.yawDelta);
        return out;
    }
};
}
