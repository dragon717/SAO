#pragma once
#include "Space.h"
namespace ain::land {
// Consecutive ground waypoints on the walk from the south wall to the tower.
// Geometry, scenery exclusion, player trials and time-lapse use this same road.
inline constexpr V route[]={
    {0,-4480,0},{0,-4250,0},{-124,-3910,0},{-98,-3640,0},{115,-3210,0},
    {157,-2820,0},{197,-2510,0},{73,-2210,0},{-165,-1750,0},{-373,-1190,0},
    {-446,-720,0},{-233,-60,0},{-127,433,0},{143,855,0},{248,1373,0},
    {392,1861,0},{305,2284,0},{153,2671,0},{173,3027,0},{-86,3600,0},
    {-145,3931,0},{-132,4243,0},{-112,4410,0},{-53,4501,0},{0,4580,0},
    {0,4640,0}
};
inline double axis(double y){
    V previous=route[0];
    for(V p:route){
        if(y<=p.y) {
            double dy=p.y-previous.y;
            return dy>0?previous.x+(p.x-previous.x)*(y-previous.y)/dy:0;
        }
        previous=p;
    }
    return 0;
}
inline double ramp(double v){
    double t=std::clamp(v,0.,1.);
    return t*t*(3-2*t);
}
inline double lakeShape(double x,double y){
    double u=x-1040,v=y+2488;
    double t=std::atan2(v/528.,u/813.);
    return std::hypot(u/813.,v/528.)/(1.+.075*std::cos(t*5)+.035*std::cos(t*13));
}
inline double field(double x,double y){
    double shoulder=std::abs(x-axis(y));
    double border=ramp((y+4478)/157.)*ramp((4638-y)/88.);
    double road=5.52+2.8*std::cos(y*.0114)+1.5*std::sin(y*.0251);
    double base=12.8+6.6*std::sin(.0131*x+.009*y)+5.8*std::cos(.014*y-.009*x);
    double mountains=ramp((y+1700)/2170.)*ramp((4598-y)/1006.)*ramp((shoulder-43)/313.);
    base+=mountains*(19.3+10*std::cos(x*.025+y*.011)+21*std::abs(std::sin(x*.0054+y*.0071)));
    double shore=ramp((lakeShape(x,y)-.89)/.22);
    base=1.46+(base-1.46)*shore;
    double fade=ramp((shoulder-7.)/113.);
    double h=road+(base-road)*fade;
    // The public path stays above water. The east bank tapers to a low
    // pebble bar, leaving a view across the lake without a camera cut.
    double cove=ramp((y+3000.)/290)*ramp((-y-2050.)/300)*ramp((x-axis(y)-7)/79.);
    h=h*(1-cove)+(1.86+.37*std::sin(y*.1))*cove;
    // The encounter yard lies on the first floor, west of the north road.
    // Blend the level patch back into the surveyed valley before the road.
    double clearing=1.-ramp((std::hypot(x+92.,y+4336.)-36.)/22.);
    return border*std::max(.61,h)*(1-clearing)+9.40*clearing;
}
} // namespace ain::land
