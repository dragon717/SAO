#pragma once
#include "Vision/Battle.h"

// Build joints in metres, including the elbow end of the forearm. Rotate
// wrist and fingers as one unit or independently carry the arm through space.
namespace handtest {
using namespace ain;
using namespace ain::play;
enum class Grip { Loose, Relaxed, Fist, Open, Pinch, Point };
struct PoseSample {
    hands::Landmarks h{};
    Forearm arm{};
    Finger finger()const{
        Finger f;f.valid=f.hasJoints=true;f.joints=h;f.grasp.p=(h[4]+h[8])*.5;
        f.tip=h[8];return f;
    }
};
inline PoseSample pose(int side,V angle={},Grip shape=Grip::Loose,V wrist={0,.33,1.11},Basis carry={}){
    PoseSample sample;auto& h=sample.h;
    const V tip=unit(V{std::tan(angle.x),1.,-std::tan(angle.y)});
    const V east=unit(cross(tip,Z)),radial=unit(cross(east,tip));
    const V inward=side==left?east:-east;
    for(int i=1;i<=4;i++)h[i]=inward*(.014*i)+radial*(.023+.009*i)+tip*(.009*i);
    for(int i=0;i<4;i++){
        const int m=5+i*4;
        h[m]=tip*.083+radial*((1.5-i)*.022);
        const bool straight=shape==Grip::Open || (shape==Grip::Point && !i);
        const bool curved=shape==Grip::Fist || (shape==Grip::Point && i);
        const double bend=straight?0.:curved?1.32:shape==Grip::Relaxed?.28:.43;
        for(int n=0;n<3;n++){
            double a=straight?0.:(curved?.8:.18)+bend*n;
            const double segment=n==0?.036:n==1?.024:.018;
            h[m+n+1]=h[m+n]+(tip*std::cos(a)+inward*std::sin(a))*segment;
        }
    }
    if(shape==Grip::Pinch)h[4]=h[8]+radial*.01;
    for(auto& p:h)p=wrist+carry.world(p);
    V elbow=wrist-carry.y*.264;
    sample.arm={palmAxes(h).local(unit(wrist-elbow)),true,true};
    return sample;
}
}
