#pragma once
#include "Hands.h"

namespace ain::hands {
// All positions in the same Z-up, metre frame as Session::feet().
struct GroundPull {
    bool aiming=false,locked=false;
    V target{},direction{};
    double speed=0,progress=0;

    void reset(){ *this=GroundPull{}; }

    // True owns the hand, including the frame that clears the gesture.
    // hit(tip, ray, outPoint) tests the ground. legal(point) rechecks the lock.
    template<class Hit,class Legal>
    bool sample(const Landmarks& p,double time,int hand,V head,V feet,
                bool tracked,bool allowed,Hit hit,Legal legal){
        const bool owned=aiming || clearing;
        if(!tracked || !finite(head) || !finite(feet) || !std::isfinite(time) ||
           !usable(p) || (side!=-1 && side!=hand)){
            reset();
            clearing=owned;
            return owned;
        }
        side=hand;
        const double palm=length(p[9]-p[0]);
        const double ring=length(p[4]-p[12]),pinch=length(p[4]-p[8]);
        const bool open=ring>.48*palm && pinch>std::clamp(.50*palm,.030,.048)
                        && length(p[12]-p[9])>.56*palm;
        const double dt=time-last;
        const V relative=p[0]-head;
        const double reach=horizontal(relative);
        if((!allowed && !clearing) || (last>=0 && (dt<0 || dt>.145 ||
                                   length(relative-previous)>.055+dt*3.5))){
            reset();
            clearing=owned;
            return owned;
        }
        previous=relative;
        last=time;
        if(!armed){
            if(open){
                if(opened<0)opened=time;
                if(time-opened>=.04){armed=allowed;clearing=false;opened=-1;}
            }else opened=-1;
            return owned;
        }
        const V ray=unit(p[8]-p[5]);
        const bool straight=dot(unit(p[6]-p[5]),unit(p[8]-p[7]))>(aiming?.72:.86)
                            && length(p[8]-p[5])>.59*palm;
        // A pointing fist can put the thumb on the curled middle finger.
        // Compare two segments to reduce tip jitter. The ring must stand
        // away from the palm, with the two spare fingers relaxed forward.
        const V axis=(p[9]-p[0])/palm;
        const V normal=unit(cross(axis,p[5]-p[17]));
        const double lift=std::abs(dot((p[4]+p[12])*.5-p[9],normal))/palm;
        const double spare=dot((p[16]-p[13])+(p[20]-p[17]),axis)/(2.*palm);
        const double opposition=dot(unit(p[4]-p[2]),unit(p[12]-p[10]));
        const bool loop=opposition<(aiming?.20:0.) && lift>(aiming?.14:.22)
                        && spare>(aiming?-.04:.08);
        const bool pose=straight && loop && ring<=std::clamp(palm*(aiming?.33:.23),.012,.029)
                        && pinch>std::max(.035,.55*palm)
                        && length(p[8]-p[12])>.49*palm
                        && length(p[12]-p[9])<.82*palm;
        if(!pose || reach<.09 || reach>.93){
            if(aiming)stop();
            return owned;
        }
        if(!locked){
            V point{};
            if(ray.z>-.16 || !hit(p[8],ray,point) || !finite(point) ||
               horizontal(point-feet)<.58 || !legal(point)){
                stop();
                return true;
            }
            // Restart dwell if the user sweeps across the floor.
            if(!aiming || horizontal(point-anchor)>.12+.075*horizontal(anchor-feet)){
                started=time;
                anchor=point;
            }
            aiming=true;
            target=point;
            progress=std::clamp((time-started)/.20,0.,1.);
            if(time-started+1.e-9>=.20){
                locked=true;
                progress=1;
                direction=unit(V{target.x-feet.x,target.y-feet.y,0});
                initialReach=reach;
            }
            return true;
        }
        const double remaining=dot(target-feet,direction);
        if(!legal(target) || remaining<=.205){
            stop();
            return true;
        }
        // Radius is invariant to shared translation and turning around the head.
        const double pull=initialReach-reach;
        moving=pull>(moving?.032:.055);
        const double desired=moving?1.55*std::clamp((pull-.032)/.135,0.,1.):0.;
        speed=moving?std::min({desired,speed+4.*dt,(remaining-.20)*4.}):0.;
        return true;
    }
private:
    V previous{},anchor{};
    double last=-1,opened=-1,started=0,initialReach=0;
    int side=-1;
    bool armed=false,clearing=false,moving=false;
    void stop(){reset();clearing=true;}
    static bool finite(V v){return std::isfinite(dot(v,v));}
    static double horizontal(V v){return std::hypot(v.x,v.y);}
    static bool usable(const Landmarks& p){
        for(V v:p)if(!finite(v))return false;
        const double palm=length(p[9]-p[0]);
        if(palm<.045 || palm>.145)return false;
        for(int i=1;i<=20;++i){
            const bool base=(i%4)==1;
            const double d=length(p[i]-p[base?0:i-1])/palm;
            if(d<.035 || d>(base?1.65:.95))return false;
        }
        return true;
    }
};
} // namespace ain::hands
