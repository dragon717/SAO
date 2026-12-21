#pragma once
#include "Draw.h"
namespace ain::play::storm {
// All coordinates are local metres. This function is mirrored in the
// surface vertex shader, including the low ripples behind each gust.
inline double frontAt(V offset,double t){
    double z=.41*offset.x+.26*offset.y+2.35*t+.31*std::sin(offset.y*.58+t*.83);
    double crest=.5+.5*std::cos(z);
    return crest*crest*crest*(.78+.22*std::cos(z*2.1+offset.x*.21));
}
inline V cloudCentre(const Session& s){
    const auto& w=s.sim.weather;
    return w.eye+w.cloudDirection*(16.*smooth(w.t/7.));
}
inline double returnStroke(double age){
    if(age<0||age>.94)return 0;
    double echo=(age-.226)/.071;
    return std::exp(-age*6.2)+.47*std::exp(-echo*echo);
}
inline V fallVector(double t){
    return {.205+.054*std::sin(t*.87)+.027*std::sin(t*1.73),-.068+.043*std::cos(t*.75),1};
}
} // namespace ain::play::storm
