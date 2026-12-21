#pragma once
#include "../Spatial/Space.h"
#include <cstdint>
namespace ain::wear {
enum class Layer : unsigned char { Cloth, Quilted, Plate };
enum class Zone : unsigned char { Chest, Back, Flank, Shoulder, Elbow, Forearm, Hip, Thigh, Knee, Shin, Hand, Head };
enum class Joint : unsigned char { Shoulder, Elbow, Knee };
enum class Strike : unsigned char { Cut, Point, Blunt };
constexpr unsigned flag(Zone z){return 1u<<unsigned(z);}
constexpr unsigned padded = flag(Zone::Chest)|flag(Zone::Back)|flag(Zone::Flank)|flag(Zone::Shoulder)|
    flag(Zone::Elbow)|flag(Zone::Forearm)|flag(Zone::Hip)|flag(Zone::Thigh)|flag(Zone::Knee)|flag(Zone::Shin);
constexpr unsigned steel = padded & ~flag(Zone::Flank);
struct Harness {
    Layer layer=Layer::Cloth;
    unsigned fitted=padded;
    Layer at(Zone z)const{
        if(!(fitted&padded&flag(z)))return Layer::Cloth;
        if(layer==Layer::Plate&&!(steel&flag(z)))return Layer::Quilted;
        return layer;
    }
};
struct Impact{
    Zone zone=Zone::Chest;
    Layer contact=Layer::Cloth;
    double received=0,blocked=0;
};
inline double clip(double q){return std::clamp(q,0.,1.);}
inline double ease(double q){q=clip(q);return q*q*(3.-2.*q);}
// The hit point is expressed in the wearer frame. Area outside a plate's
// bevel falls on the quilting, not on an invisible extension of the plate.
// Numbers are tuning parameters for game damage, not physical safety ratings.
inline Impact protect(Harness h,Zone z,Strike why,double incoming,double normalCos=1.,double gap=0.){
    bool joint=z==Zone::Elbow||z==Zone::Knee||z==Zone::Hip||z==Zone::Shoulder;
    Layer seen=h.at(z);
    const double seam=clip(gap);
    double value=std::max(0.,incoming);
    if(seen==Layer::Plate&&seam>=1.)seen=Layer::Quilted;
    if(seen==Layer::Cloth)return {z,seen,value,0};
    constexpr double textile[]={.32,.17,.295};
    constexpr double plate[]={.842,.655,.571};
    unsigned n=unsigned(why);
    double coverage=(joint?.85:1.)*(.72+.28*clip(std::abs(normalCos)));
    double extra=seen==Layer::Plate?(plate[n]-textile[n])*(1.-seam):0.;
    double absorbed=value*(textile[n]+extra)*coverage;
    return {z,seen,value-absorbed,absorbed};
}
inline Impact charge(Harness h,double facing,bool guarded){
    // An intact shield takes the contact first. Preserve the historical
    // guard chip and knockback. An unguarded tusk strikes the hip or side.
    Zone part=std::abs(facing)<.43?Zone::Flank:Zone::Hip;
    if(guarded)return {part,Layer::Cloth,3.,20.};
    return protect(h,part,Strike::Blunt,23.,std::max(std::abs(facing),std::sqrt(std::max(0.,1.-facing*facing))));
}
struct JointStop {
    double clearance; // metres along the hinge to the end of the relieving cut
    double padding;   // combined half-thickness and return flange
    double yielding;  // radians of progressive load before the stop
    double maxAngle()const{return pi-2.*std::atan2(padding,clearance);}
    double restrictAngle(double angle)const{
        double limit=maxAngle(),start=limit-yielding;
        if(angle<=start)return angle;
        // A C1 shoulder into the stop, followed by a zero slope at full load.
        double d=std::max(.0001,yielding),x=clip((angle-start)/(2.*d));
        return start+d*(2.*x-x*x);
    }
};
inline JointStop joint(Harness h,Joint j){
    auto z=j==Joint::Shoulder?Zone::Shoulder:j==Joint::Knee?Zone::Knee:Zone::Elbow;
    auto layer=h.at(z);
    if(layer==Layer::Cloth)return {.06,0.,0.};
    bool rigid=layer==Layer::Plate;
    switch(j){
        case Joint::Shoulder:return rigid?JointStop{.068,.024,.181}:JointStop{.069,.0138,.260};
        case Joint::Elbow:return rigid?JointStop{.055,.029,.122}:JointStop{.055,.017,.286};
        case Joint::Knee:return rigid?JointStop{.064,.048,.161}:JointStop{.064,.034,.377};
    }
    return {.06,0.,0.};
}
inline double limit(Harness h,Joint j,double angle){
    if(angle<=0)return 0;
    auto stop=joint(h,j);return stop.padding==0.?angle:std::min(angle,stop.restrictAngle(angle));
}
} // namespace ain::wear
