#pragma once
#include "Play.h"
namespace ain::play {
// Measure pronation/supination around the forearm. Parallel transport the
// cross-palm vector before measuring twist, so translating or merely pointing
// the hand in a different direction does not trigger a roll.
struct WristRoll {
    V along{},across{};
    int phase=0,side=-1;
    double last=-1,first=-1,angle=0,sign=0,peak=0,rest=0,blockedUntil=-1;
    void cancel(){double until=blockedUntil;*this={};blockedUntil=until;}
    bool sample(const hands::Landmarks& p,double now,int hand,bool tracked,bool enabled){
        if(!tracked||!enabled||!std::isfinite(now)||now<blockedUntil){cancel();return false;}
        V a=unit((p[5]+p[9]+p[13]+p[17])*.25-p[0]);
        const V span=p[5]-p[17];
        V w=unit(span-a*dot(span,a));
        if(!(length(a)>.98&&length(w)>.98 && length(span)>.026 && length(span)<.145)){
            cancel();return false;
        }
        if(last<0 || now-last>.105 || now<=last || hand!=side || dot(a,along)<.71){
            cancel();along=a;across=w;last=now;side=hand;return false;
        }
        double dt=now-last;
        V k=cross(along,a);
        V moved=across+cross(k,across)+cross(k,cross(k,across))/(1.+dot(along,a));
        double delta=std::atan2(dot(a,cross(moved,w)),dot(moved,w));
        last=now;along=a;across=w;
        if(std::abs(delta)>.19+dt*18.){phase=0;angle=0;return false;}
        if(phase && now-first>.77){phase=0;angle=0;rest=0;}
        angle+=delta;
        if(phase==0){
            // The first deliberate twist is ~46 degrees. Resting offsets
            // bleed off very slowly, ignoring one-time changes to grip.
            if(std::abs(delta)/dt<.88)angle*=std::exp(-dt*7.);
            if(std::abs(angle)>=.81){phase=1;first=now;sign=std::copysign(1.,angle);peak=std::abs(angle);}
            return false;
        }
        double progress=sign*angle;
        if(phase==1){
            peak=std::max(peak,progress);
            if(peak-progress>.58 && now-first>.039){phase=2;rest=progress;}
        }else{
            rest=std::min(rest,progress);
            if(progress-rest>=.73 && now-first>.13){
                blockedUntil=now+1.25;cancel();return true;
            }
        }
        return false;
    }
};
} // namespace ain::play
