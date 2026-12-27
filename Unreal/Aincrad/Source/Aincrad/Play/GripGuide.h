#pragma once
#include "GripStick.h"

namespace ain::play {
struct GripGuide {
    enum class Cue { Hidden, FindHand, Recognised, LooseGrip, Gripped, Occupied,
                     Calibrating, Calibrated, Push, Blocked, Moved };
    Cue cue=Cue::Hidden;
    int hand=-1,progress=0;
    bool done=false;
    double since=-1,travel=0;
    int step()const{
        switch(cue){
            case Cue::Hidden:return 0;
            case Cue::FindHand:case Cue::Recognised:return 1;
            case Cue::LooseGrip:case Cue::Gripped:return 2;
            case Cue::Moved:case Cue::Push:case Cue::Blocked:return 4;
            default:return 3;
        }
    }
    unsigned key()const{return unsigned(cue)*32+unsigned(progress);}
    void reset(int side){*this={};hand=side;}
    void show(Cue next,double now,double amount=0.){
        if(next!=cue){cue=next;since=now;}
        progress=std::clamp(int(amount*12.),0,12);
    }
    void sample(int side,double now,const FingerGrip& fingers,const GripStick& stick,double walked){
        if(hand!=side)reset(side);
        if(done){if(now-since>2.1)show(Cue::Hidden,now);return;}
        if(!fingers.tracked){travel=0;show(Cue::FindHand,now);return;}
        if(cue==Cue::Hidden || cue==Cue::FindHand)show(Cue::Recognised,now,1.);
        if(stick.walking && stick.ready && fingers.loose)travel+=std::max(0.,walked);
        const bool passed=travel>=.045;
        if(cue==Cue::Recognised && now-since<.24)return;
        if(!fingers.loose && !passed){travel=0;show(Cue::LooseGrip,now);return;}
        if(step()<2 || cue==Cue::LooseGrip)show(Cue::Gripped,now,1.);
        if(cue==Cue::Gripped && now-since<.15)return;
        if(!stick.ready && !passed){
            show(stick.centredAt<0?Cue::Occupied:Cue::Calibrating,now,stick.progress());return;
        }
        if(step()<4 && cue!=Cue::Calibrated)show(Cue::Calibrated,now,1.);
        if(cue==Cue::Calibrated && now-since<.25)return;
        if(passed){done=true;show(Cue::Moved,now,1.);return;}
        show(stick.walking && walked<=.00001?Cue::Blocked:Cue::Push,now,travel/.045);
    }
};
}
