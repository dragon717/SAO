#pragma once
#include "Draw.h"
#include "Gait.h"
namespace ain::play {
struct PigFrame {
    V center{},advance{0,1,0},rightSide{1,0,0};
    double coatRange=0;
    double dip=0.,sway=0.,heave=0.,lean=0.,age=0.,clock=0.,stride=0.,fall=0.;
    Pace pace=Pace::Stand;
    Skeleton rig{};
    V position(V p)const {
        double z=p.z-.488;
        V q{p.x*std::cos(lean)-z*std::sin(lean),p.y,z*std::cos(lean)+p.x*std::sin(lean)};
        return center+rightSide*q.x+advance*q.y+Z*(q.z+.488);
    }
    Basis sideFrame()const{return {rightSide,advance,Z};}
};
struct Rib {double y,width,top,bottom;};
inline Rib profile(double y){
    // Continuous top line and underside from haunch to nasal disc.
    constexpr Rib cuts[]={{-.754,.011,.607,.532},{-.731,.084,.704,.46},{-.686,.144,.767,.431},
        {-.607,.187,.825,.401},{-.452,.217,.865,.395},{-.254,.239,.853,.358},
        {-.088,.264,.871,.318},{.127,.286,.919,.285},{.251,.291,.944,.276},
        {.373,.273,.909,.287},{.476,.239,.83,.321},{.555,.215,.759,.325},
        {.619,.199,.711,.305},{.706,.173,.619,.28},{.795,.147,.538,.256},
        {.891,.111,.468,.251},{.987,.078,.393,.263},{1.029,.071,.381,.274},
        {1.047,.031,.35,.302},{1.052,.007,.329,.312}};
    constexpr int n=sizeof(cuts)/sizeof(cuts[0]);
    int index=0;
    while(index<n-2 && y>cuts[index+1].y)index++;
    Rib a=cuts[std::max(index-1,0)],b=cuts[index],c=cuts[index+1],d=cuts[std::min(n-1,index+2)];
    double t=sat((y-b.y)/(c.y-b.y));
    auto blend=[&](double A,double B,double C,double D){
        // Match physical derivatives across unevenly spaced sections.
        double u=(C-A)*(c.y-b.y)/(c.y-a.y),v=(D-B)*(c.y-b.y)/(d.y-b.y);
        return B+t*(u+t*(3*(C-B)-2*u-v+t*(2*(B-C)+u+v)));
    };
    return {y,blend(a.width,b.width,c.width,d.width),blend(a.top,b.top,c.top,d.top),blend(a.bottom,b.bottom,c.bottom,d.bottom)};
}
inline V peltPosition(const PigFrame& pose,double y,double phi){
    Rib r=profile(y);
    double lateral=std::cos(phi),z=std::sin(phi);
    double forwardLength=y-.131*smooth((y-.60)/.45);
    return pose.position(pose.rig.skin({lateral*r.width*(1.-.086*z),forwardLength,.5*(r.top+r.bottom+(r.top-r.bottom)*z)}));
}
inline V headSite(const PigFrame& b,double x,double y,double z){
    return b.position(b.rig.skin({x,y-.131*smooth((y-.60)/.45),z}));
}
void quadruped(Model&,const PigFrame&,const Boar&);
} // namespace ain::play
