#pragma once
#include "Play.h"

namespace ain::play {
// Only the direction expressed in the palm is shared across threads. A rigid
// translation or rotation of the entire arm leaves this vector unchanged.
inline Basis palmAxes(V wrist,V index,V middle,V ring,V little){
    V tip=unit((index+middle+ring+little)*.25-wrist);
    V lateral=unit(cross(tip,index-little));
    return {lateral,unit(cross(lateral,tip)),tip};
}
inline Basis palmAxes(const hands::Landmarks& h){
    return palmAxes(h[0],h[5],h[9],h[13],h[17]);
}
struct Forearm {
    V axis{}; // elbow -> wrist in lateral, thumb and knuckle directions
    bool sampled=false,tracked=false;
    bool valid()const{
        return tracked && axis.z>.30 && std::abs(dot(axis,axis)-1.)<.002;
    }
    V bend()const{
        return {std::atan2(-axis.x,axis.z),std::atan2(-axis.y,axis.z),0};
    }
};
#if AINCRAD_VISIONOS
// Anchor freshness belongs to all fingers. Elbow data belongs to the shield.
struct HandSignal {bool sampled=false,live=false;Forearm shield;};
HandSignal readHandSignal(int hand);
#endif
}
