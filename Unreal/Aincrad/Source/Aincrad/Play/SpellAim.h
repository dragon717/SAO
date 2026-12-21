#pragma once
#include "Play.h"
namespace ain::play {
// Reference-space metres: source local -Z becomes forward Y, +Y becomes Z.
// Keep the original first-frame target independent of subsequent wrist motion.
inline V spellAim(const Session& s,V source,V ray){
    ray=unit(ray);
    const auto h=s.trace(source,ray,42.);
    if(h.kind!=Species::None)return h.at;
    V d=unit(flat(ray));
    if(length(d)<.01)d=heading(s.player.yaw);
    return s.feet()+d*23.+Z*.15;
}
inline Bolt makeMeteor(const Attack& attack,int i){
    V side=unit(cross(attack.direction,Z));
    V floor=flat(attack.target)+side*(i==0?0.:(i==1?-2.95:3.05));
    V start=floor+Z*(std::max(0.,attack.target.z)+27.*6.3/13.+i);
    if(i>0)start=start-side*(4.8-i*1.3);
    return {Element::Meteor,start,floor-Z*.22,i==0?1.:.83,0,.60+.14*i,i==2?.84:.22*i,i};
}
inline V boltAt(const Bolt& bolt,double age){
    double u=sat((age-bolt.delay)/std::max(.0001,bolt.duration));
    if(bolt.element==Element::Meteor)u*=u;
    V p=bolt.start+(bolt.end-bolt.start)*u;
    if(bolt.element==Element::Water)p=p+Z*(4.7*bolt.duration*bolt.duration*u*(1-u));
    return p;
}
inline double brushRadius(Element e,double power){
    switch(e){
        case Element::Fire:return 1.3+power*2.;
        case Element::Water:return 1.18+power*1.84;
        case Element::Gust:return 3.6+power*4.;
        case Element::Frost:case Element::Bloom:return 2.4;
        case Element::Meteor:return 3.4+power*4.;
        case Element::Vortex:return 10.;
        default:return 0;
    }
}
} // namespace ain::play
