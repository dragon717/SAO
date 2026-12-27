#pragma once
#include "Play.h"

namespace ain::play::xr {
// Only the index has to reach out. The other fingers can be open, bent, or
// wrapped around a grip. A pinch and a moving weapon keep their own owner.
inline bool reaching(const hands::Landmarks& p){
    const V a=p[6]-p[5],b=p[7]-p[6],c=p[8]-p[7];
    const double arcLength=length(a)+length(b)+length(c);
    return arcLength>.032 && arcLength<.155 && length(a+b+c)>.88*arcLength &&
        dot(unit(a),unit(c))>.53 && length(p[8]-p[4])>.022;
}
inline bool validJoints(const hands::Landmarks& p,V head){
    for(const auto& q:p)if(!std::isfinite(dot(q,q))||length(q-head)>1.7)return false;
    const double span=length(p[5]-p[17]),palm=length(p[9]-p[0]);
    return span>.026 && span<.145 && palm>.032 && palm<.172 &&
        length(cross(unit(p[9]-p[0]),unit(p[5]-p[17])))>.4;
}
} // namespace ain::play::xr
