#pragma once
#include "Play.h"
namespace ain::play::arc {
// Cylinder centre is behind the middle of the panel, on the viewer's side.
// u is arc length in metres, z is height. All picking and UVs use this map.
inline V point(double u,double z,double radius){
    double a=u/radius;
    return {radius*std::sin(a),radius*(std::cos(a)-1.),z};
}
inline V unwrap(V q,double radius){
    return {radius*std::atan2(q.x,q.y+radius),std::hypot(q.x,q.y+radius)-radius,q.z};
}
inline bool intersect(V from,V dir,double radius,V& at,double limit=3.67){
    V c=from+Y*radius;
    double a=dir.x*dir.x+dir.y*dir.y,b=c.x*dir.x+c.y*dir.y;
    if(a<1.e-8)return false;
    double d=b*b-a*(dot(flat(c),flat(c))-radius*radius);
    if(d<0)return false;
    double t=(std::sqrt(d)-b)/a;
    if(t<-.002 || t>limit)return false;
    at=from+dir*t;
    return at.y+radius>0;
}
// Reach is independent of the curvature used for UVs and hit testing.
inline constexpr double menuDepth=.48;
inline constexpr double menuRadius=.70;
} // namespace ain::play::arc
