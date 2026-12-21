#pragma once
#include "Play/Weapon.h"
namespace ain::play::xr {
// Samples live in head-relative space. Teleportation, impact displacement and
// chest motion cannot turn a stationary hand into a cut or a punch.
struct Stroke {
    V last{},path{};
    bool valid=false,fired=false;
    double quiet=0,age=0;
    void reset(){*this={};}
    V sample(V p,double dt,V normal,double limit,double distance){
        if(!valid || !(dt>0 && dt<.114) || !std::isfinite(dot(p,p)) || length(p-last)>dt*12.+.087){
            reset();valid=true;last=p;return {};
        }
        V step=p-last;last=p;
        if(length(normal)>.9)step=step-normal*dot(normal,step);
        if(length(step)<limit*dt){
            quiet+=dt;
            if(quiet>.064){path={};age=0;fired=false;}
            return {};
        }
        quiet=0;
        if(length(path)>.006 && dot(unit(path),unit(step))<-.42){
            if(age>.11)fired=false;
            path={};age=0;
        }
        age+=dt;
        if(age>.18 && !fired){path={};age=dt;}
        path=path+step;
        if(fired || length(path)<distance)return {};
        fired=true;
        return path;
    }
};
struct BareFist {
    Stroke stroke;
    void apply(Command& c,int hand,V eye,double dt,bool permitted){
        const auto& h=c.palms[hand];
        if(!permitted || !h.valid || (!h.controller && (!h.hasJoints || Weapon::hooks(h)<3)) ||
           (h.controller && !h.held)){
            stroke.reset();return;
        }
        V knuckles=h.controller?h.grasp.p+h.grasp.r.y*.041:
            (h.joints[5]+h.joints[9]+h.joints[13]+h.joints[17])*.25+unit(h.joints[9]-h.joints[0])*.032;
        V segment=knuckles-eye-stroke.last;
        V path=stroke.sample(knuckles-eye,dt,{},.80,.036);
        const double speed=length(segment)/std::max(.001,dt);
        // After a punch starts, continue checking each segment until contact
        // or deceleration. A hit disarms this stroke in the gameplay layer.
        if(!stroke.fired || speed<.82 || speed>13. || dot(knuckles-eye,segment)<-.002)return;
        c.jab=true;c.punchSpeed=speed;c.fistTo=knuckles;
        c.fistFrom=knuckles-(length(path)>.02?path:segment);
    }
};
struct SelectedPoint {
    bool active=false;
    V world{};
    double until=0;
    int target=-1;
    Species kind=Species::None;
    void clear(){*this={};}
    void select(const Session& s,V from,V dir){
        if(length(from-s.head())>1.74 || length(dir)<.9)return;
        dir=unit(dir);
        Hit h=s.trace(from,dir,42.);
        kind=h.kind;target=h.id;
        world=kind==Species::None?from+dir*23.:h.at;
        until=s.elapsed+12.;active=true;
    }
    void apply(const Session& s,Command& cmd,V eye){
        if(!active)return;
        if(s.mode!=Entry::Field||s.page!=Page::Hidden||s.elapsed>until||length(world-eye)>50.){
            clear();return;
        }
        if(s.attack.casting)until=s.elapsed+2.;
        if(kind==Species::Boar){
            if(s.sim.boar.phase==Phase::Lost||s.sim.boar.phase==Phase::Down){clear();return;}
            world=s.sim.boar.p+Z*.67;
        }
        if(length(world-eye)<.18){clear();return;}
        cmd.hasRay=true;cmd.rayOrigin=eye;cmd.ray=unit(world-eye);
        auto visible=s.trace(eye,cmd.ray,length(world-eye));
        cmd.pinnedTarget=visible.kind==Species::None?world:visible.at;
        cmd.worldPin=true;
    }
};
} // namespace ain::play::xr
