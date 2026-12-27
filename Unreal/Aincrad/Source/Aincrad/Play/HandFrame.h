#pragma once
#include "HandPose.h"
#include "Weapon.h"

namespace ain::play::xr {
// One observation per hand per game tick. The receiver supplies local game
// metres, either the 26 OpenXR joints or a rig's 21 anatomical landmarks.
// No role, camera mode or input source participates in the grasp decision.
struct HandFrame {
    inline static constexpr std::array<int,21> indices{1,2,3,4,5,7,8,9,10,12,13,14,15,17,18,19,20,22,23,24,25};
    std::array<hands::Tracker,2> trackers{};
    std::array<Finger,2> observed{};
    std::array<hands::Action,2> events{};
    static hands::Landmarks landmarks(const std::array<V,26>& bones){
        hands::Landmarks points{};
        for(size_t i=0;i<indices.size();i++)points[i]=bones[indices[i]];
        return points;
    }
    static bool usable(const hands::Landmarks& j,V eye){
        if(!validJoints(j,eye))return false;
        for(int i=1;i<21;i++){
            const double d=length(j[i]-j[i%4==1?0:i-1]);
            if(!(d>.001 && d<.21))return false;
        }
        return true;
    }
    void begin(){observed={};events={};}
    void cancel(int side){
        events[side]=trackers[side].reset();
        observed[side]={};
    }
    void reset(){for(int side:{left,right})cancel(side);}
    // The command may be reserved by a slider, bag or weapon later. Keep
    // its immutable anatomical source for skinning until the next sample.
    hands::Action sample(const Session& s,Command& cmd,int side,const hands::Landmarks& joints,
                         V eye,double now,bool valid,bool busy=false,bool blocked=false){
        auto& tracker=trackers[side];
        auto& result=observed[side];result={};
        auto& event=events[side];
        event=tracker.sample(joints,now,valid && usable(joints,eye),busy,heading(cmd.yaw+pi/2),Z);
        cmd.itemBlocked[side]=blocked;
        if(tracker.reading.valid){
            result.valid=result.hasJoints=true;
            result.joints=joints;result.tip=joints[8];
            const V y=unit(joints[9]-joints[0]);
            const V across=unit(joints[5]-joints[17])*(side==left?1.:-1.);
            const V z=unit(cross(across,y));
            result.grasp={(joints[4]+joints[8])*.5,{unit(cross(y,z)),y,z}};
            result.bladeEnd=result.grasp.p+y*.94;
            const auto& fruit=s.kept.fruit;
            const bool touching=!blocked && s.canPlay() && s.page==Page::Hidden && !fruit.stowed &&
                fruit.hand<0 && !reaching(joints) && fruit.touches(result);
            result.held=tracker.pinched || ((fruit.hand==side || touching) && Weapon::hooks(result)>=2);
            // A curled grasp and a pinch have the same release edge. Never
            // turn missing observations into a successful inventory return.
            if(fruit.hand==side){
                if(result.held && event==hands::Action::Release)event=hands::Action::None;
                else if(!result.held && s.hand[side].valid && s.hand[side].held)event=hands::Action::Release;
            }
        }
        cmd.palms[side]=result;
        return event;
    }
};
} // namespace ain::play::xr
