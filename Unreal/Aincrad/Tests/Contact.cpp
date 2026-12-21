#include "../Source/Aincrad/Play/Gait.h"
#include <iostream>
#include <stdexcept>
#include <iomanip>
using namespace ain;
using namespace ain::play;
int main(){
    Skeleton ordinary=support(Pace::Stand,0,.363,0);
    std::array<V,4> shift{};shift[2]={-.094,.164,0};
    auto moved=support(Pace::Stand,0,.363,0,shift);
    auto distance=[](V a,V b){return length(a-b);};
    for(int i=0;i<4;++i)if(distance(moved.legs[i].toe,ordinary.legs[i].toe+shift[i])>.00001)
        throw std::runtime_error("Other contact moved");
    auto actual=distance(moved.chest,ordinary.chest);
    if(actual<.022 || moved.pelvis.x*moved.chest.x>=0)throw std::runtime_error("Chest is isolated from feet");
    std::cout<<std::fixed<<std::setprecision(5)<<"Changed LF only. XYZ (-94,164,0) mm. Change in mm: other hooves 0 | chest "
        <<1000*actual<<" | pelvis "<<1000*distance(moved.pelvis,ordinary.pelvis)
        <<" | shoulder "<<1000*distance(moved.legs[2].hip,ordinary.legs[2].hip)
        <<" | dorsal skin "<<1000*distance(moved.skin({-.21,.25,.73}),ordinary.skin({-.21,.25,.73}))<<"\n";
    for(auto pace:{Pace::Walk,Pace::Trot,Pace::Bound}){
        double maxError=0,highest=-1.e6,lowest=1.e6,leftmost=1.e6,rightmost=-1.e6,tilt=0.;
        for(int j=0;j<=600;j++){
            auto s=support(pace,spanFor(pace)*j/600.,j/600.,0.);
            for(int k=0;k<4;k++){
                auto f=s.legs[k];bool front=k>=2;
                maxError=std::max({maxError,std::abs(length(f.hip-f.elbow)-(front?.238:.263)),std::abs(length(f.elbow-f.joint)-(front?.224:.252)),
                   std::abs(length(f.joint-f.pastern)-.157),std::abs(length(f.toe-f.pastern)-.11)});
            }
            highest=std::max(highest,s.chest.z);lowest=std::min(lowest,s.chest.z);
            leftmost=std::min(leftmost,s.chest.x);rightmost=std::max(rightmost,s.chest.x);tilt=std::max(tilt,std::abs(s.rollF));
        }
        std::cout<<"pace "<<int(pace)<<" | peak-to-peak chest travel mm  lateral "<<(rightmost-leftmost)*1000<<" height "<<(highest-lowest)*1000
            <<" | roll deg "<<tilt*180/pi<<" | peak bone length error mm "<<maxError*1000<<"\n";
        if(maxError>.002 || (highest-lowest)<.022 || (rightmost-leftmost)<.017)throw std::runtime_error("kinematics");
    }
}
