#pragma once
#include "Field.h"
#include "../Source/Aincrad/Play/Gait.h"
#include <iomanip>
namespace tour {
// Curved walking path parameterized by travelled metres.
struct WalkPath {
    using V=ain::V;
    static double headingAt(double d){return -.418*std::max(0.,d-3.14);}
    static V centerAt(double d){
        double a=headingAt(d);
        return {(std::cos(a)-1.)/.418,std::min(d,3.14)-std::sin(a)/.418,0};
    }

};

inline void fieldTake(const std::string& key,int n,ain::World& world,field::Session& s){
    using namespace field;
    if(n==0){s.mode=Entry::Field;s.page=Page::Hidden;}
    Command c;
    if(key=="treasure"){
        if(n==0){
            s.kept.earned=s.kept.chest.available=true;s.kept.noticed=0;s.kept.worldTime=3;
            s.kept.chest.p={0,3,0};s.player.foot=origin+V{0,1.8,0};s.player.eyeZ=origin.z+1.65;
        }
        if(n==10)c.order=Order::Open;
        if(n==60 || n==90){
            auto& b=s.kept.chest;
            c.treasurePick=s.treasureRay(s.head(),(n==60?b.stone():b.pile(1)+Z*.07)-s.head());
            if(c.treasurePick!=(n==60?1:2))throw std::runtime_error("missed treasure ray");
        }
        s.advance(world,c,1./30.);
        if(n==91 && !s.kept.chest.claimed)throw std::runtime_error("loot not collected");
        return;
    }
    V goal{2.13,12.4,.73};
    if(key=="step" || key=="watch" || key=="turn" || key=="run" || key=="walk" || key=="trot" || key=="charge"){
        if(key=="charge"){
            if(n==22)c.order=Order::Challenge;
            if(n>=79 && n<111)c.strafe=-1.;
            c.look=true;c.yaw=0;c.pitch=-.275;
            s.advance(world,c,1./30.);
        }else{
            // Isolated gait study, carried through the same limb and skin
            // functions as gameplay. Gameplay approach and rush use a live trial.
            double speed=key=="walk"?1.19:key=="trot"?2.85:key=="run"?8.5:0.;
            double distance=n*speed/30.;
            s.elapsed=s.sim.now=n/30.;
            s.sim.boar.stride=distance;
            s.sim.boar.p={key=="turn"?0.:(key=="run" || key=="trot")?1.09:-.43,(speed==0?5.4:10.41)-distance,0};
            s.sim.boar.facing={0,-1,0};
            if(key=="walk"){
                s.sim.boar.p=V{-.82,10.41,0}-WalkPath::centerAt(distance);
                s.sim.boar.facing=-axes(WalkPath::headingAt(distance)).y;
                trackHooves(s.sim.boar,Pace::Walk,1./30.);
            }
        }
        return;
    }
    if(key=="meteor"){
        c.press=n==36;c.release=n==98;
        double progress=smooth(n/47.);
        goal={2.13*progress,12.4,3.12-2.28*progress};
        if(n==0){c.choose=4;c.book=Tool::Spell;}
    }else if(key=="ice"){
        goal={-5.44,5.-2.*std::sin(n/39.),.04};
        c.press=n==20;c.release=n==98;
        if(n==0){c.choose=1;c.book=Tool::Spell;}
    }else if(key=="drift"){
        goal={-2.13,12.4,2.1};c.press=n==35;c.release=n==159;
        if(n==0){c.choose=5;c.book=Tool::Spell;}
    }else if(key=="storm"){
        goal={.08,9.,n>=20 && n<73?7.8:5.};
        c.press=n==18;c.release=n==59;
        if(n==0){c.choose=9;c.book=Tool::Spell;}
    }else if(key=="cleave"){
        goal={-7.3+14.3*smooth((n-43)/24.),12.4,.71+2.72*smooth((n-43)/24.)};
        c.press=n==17||n==43;c.release=n==21||n==68;
        if(n==0){c.choose=8;c.book=Tool::Spell;}
    }else if(key=="impact" || key=="target"){
        if(n==8)c.order=Order::Challenge;
        c.physical=true;
        if(n==0){c.choose=0;c.book=Tool::Sword;}
        goal=s.sim.boar.p+Z*.61;
        c.press=n==25||n==73||n==100||n==125;
        c.release=n==28||n==78||n==103||n==159;
        if(n>170&&s.kept.chest.available){
            goal=goal+(s.chestHandle()-goal)*smooth((n-170)/29.);
            if(length(s.head()-goal)>1.92)c.drive=.46;
            if(n==228)c.order=Order::Open;
        }
    }else if(key=="hunt"){
        if(n==12)c.order=Order::Challenge;
        goal=s.sim.boar.p+Z*.623;
        if(n==0){c.choose=0;c.book=Tool::Sword;}
        c.press=n==32||n==72||n==95||n==137;
        c.release=n==34||n==74||n==130||n==139;
    }else throw std::runtime_error("unknown play sequence "+key);
    c.hasRay=true;c.rayOrigin=s.head();c.ray=unit(goal-c.rayOrigin);
    c.look=true;c.yaw=std::atan2(c.ray.x,c.ray.y);c.pitch=std::asin(c.ray.z);
    if(key=="target" || key=="impact"){
        auto basis=axes(c.yaw,c.pitch);
        for(int j=0;j<2;j++){
            auto& h=c.palms[j];h.valid=true;
            h.grasp={s.head()+basis.world({j?.203:-.203,.436,-.187}),basis};
            h.tip=h.grasp.p+basis.y*.086;
        }
    }
    s.advance(world,c,1./30.);
}
inline Shot playShot(const std::string& key,const field::Session& s,int n){
    using namespace field;
    if(key=="treasure"){
        V p=s.kept.chest.p;
        return fieldCamera(p+V{.38,-1.18,1.55},p+Z*.53,49.);
    }
    double t=n/30.;
    if(key=="watch" || key=="step"){
        V p=s.sim.boar.p+Z*.482;
        return fieldCamera(p+V{key=="step"?1.32:-2.06,-2.79,.26},p,43.5);
    }
    if(key=="turn"){
        double angle=2*ain::pi*n/360.;
        V p=s.sim.boar.p+Z*.474;
        V eye=p+V{3.16*std::sin(angle),-3.16*std::cos(angle),.34+.13*std::cos(angle*2.)};
        return fieldCamera(eye,p,39.6);
    }
    if(key=="run"||key=="walk"||key=="trot"||key=="charge"){
        V p=s.sim.boar.p+Z*.505;
        if(key=="charge")return fieldCamera(p+V{-.97-1.81*smooth((t-3.52)/.83),-3.61+1.13*smooth((t-3.52)/.83),1.48},p,44.);
        if(key=="walk")return fieldCamera(p+axes(.67*WalkPath::headingAt(s.sim.boar.stride)).world({2.92,-.37,.35}),p,44.);
        if(key=="run")return fieldCamera(p+V{2.105,-.78,.69},p,61.);
        return fieldCamera(p+V{2.065,-1.29,.463},p,55.);
    }
    double rise=smooth((t-1.54)/1.12)*(1.-smooth((t-3.12)/.72));
    if(key=="impact"){
        double dying=smooth((s.sim.boar.timer-.09)/.96)*(s.sim.boar.phase==Phase::Down?1.:0.);
        V spot=s.sim.boar.p*(1.-dying)+s.kept.chest.p*dying;
        V look=spot+Z*.521;
        double roll=smooth((t-1.6)/1.1)*(1.-smooth((t-5.46)/1.18));
        return fieldCamera(look+V{-2.18+.53*roll,-1.62-.41*roll,1.12+.16*dying},look,47.);
    }
    if(key=="target")return fieldCamera(s.head(),s.head()+s.aim(),84.);
    if(key=="meteor")return fieldCamera({-1.72+.53*smooth(t/6.),-.39,1.65},{.64,12.23,2.66+2.78*rise},81.);
    if(key=="ice")return fieldCamera(s.head(),{-4.57,4.21,.73},80);
    if(key=="drift")return fieldCamera({.45,-.09,1.65},{-2.,12.2,3.87},83);
    if(key=="storm"){
        // This spectator camera never feeds back into pose or aim.
        double age=s.sim.weather.t;
        auto ramp=[&](double start,double end){return smooth((age-start)/(end-start));};
        double pitch=.045+.26*smooth((t-.23)/1.53)+.054*ramp(4.,15.)-.185*ramp(28.6,32.4)
                       -.235*ramp(32.9,34.9)+.20*ramp(40.7,43.5)-.295*ramp(45.2,47.)+.16*ramp(50.,55.);
        double pan=-.16*ramp(32.7,34.8)+.37*ramp(35.5,37.6)-.43*ramp(38.1,40.3)
                   +.36*ramp(40.9,43.8)-.15*ramp(45.2,47.2);
        V p=s.head();return fieldCamera(p,p+field::forward(pan,pitch),97.+13.*ramp(1.,9.)-9.*ramp(29.,34.));
    }
    if(key=="cleave")return fieldCamera(s.head(),{0.,12.29,2.72},80);
    return fieldCamera(s.head(),s.head()+s.aim(),90);
}
} // namespace tour
