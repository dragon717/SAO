#include "../Source/Aincrad/Play/Gait.h"
#include <iostream>
#include <stdexcept>
using namespace ain;
using namespace ain::play;
int main(){
    double worst=0,angle=0;
    for(int rate:{30,60,90,120}){
        Boar b;
        Skeleton previous;
        auto headingAt=[](double d){return -.418*std::max(0.,d-3.14);};
        auto centerAt=[&](double d){
            double a=headingAt(d);
            return V{(std::cos(a)-1.)/.418,std::min(d,3.14)-std::sin(a)/.418,0};
        };
        double last=0;
        for(int i=0;i<=rate*6;i++){
            double d=i*1.19/rate;
            b.p=centerAt(d);b.facing=heading(headingAt(d));b.stride=d;
            trackHooves(b,Pace::Walk,1./rate);
            auto rig=support(Pace::Walk,d,i/double(rate),0,{},0,&b.track);
            for(int k=0;k<4;k++){
                auto a=previous.legs[k],b=rig.legs[k];
                auto pos=[&](double at,const FootPose& f){
                    return centerAt(at)+axes(headingAt(at)).world(f.toe);
                };
                if(a.planted && b.planted){
                    worst=std::max(worst,length(pos(last,a)-pos(d,b)));
                    angle=std::max(angle,std::abs(a.yaw+headingAt(last)-b.yaw-headingAt(d)));
                }
            }
            previous=rig;last=d;
        }
    }
    if(worst>1.e-6 || angle>1.e-6)throw std::runtime_error("curved support lost");
    double pivotSlip=0.;
    for(double arc:{-2.1,-1.2,.8,1.77,2.4}){
        std::array<V,4> prev{};
        for(int i=0;i<=102;i++){
            Pivot pivot(arc,i/120.);
            auto pose=support(Pace::Stand,0,.363,0,pivot.offsets,0,nullptr,&pivot);
            int contacts=0;
            for(int k=0;k<4;k++){
                V world=axes(pivot.angle).world(pose.legs[k].toe);
                if(world.z<1.e-8){
                    ++contacts;
                    if(i && prev[k].z<1.e-8)pivotSlip=std::max(pivotSlip,length(world-prev[k]));
                }
                prev[k]=world;
            }
            if(contacts<2)throw std::runtime_error("pivot airborne");
        }
    }
    if(pivotSlip>1.e-6)throw std::runtime_error("pivot contact drift");
    std::cout<<"pivot contact drift m "<<pivotSlip<<" | min two supporting hooves verified\n";
    auto initial=support(Pace::Stand,0,.363,0);
    StepShift step(.79);
    auto take=support(Pace::Stand,0,.363,0,step.offsets,step.transfer);
    double shift=take.chest.x-initial.chest.x;
    if(shift<.05 || take.legs[3].load<.95 || take.legs[2].load>.18)
        throw std::runtime_error("weight did not transfer before lift");
    double first=0,second=0,high=-1,late=-1,firstTop=0,lastTop=0;
    for(int i=0;i<1000;++i){
        double t=i/1000.;
        auto run=support(Pace::Bound,t*spanFor(Pace::Bound),t*.27,0);
        if(run.chest.z>high){high=run.chest.z;firstTop=t;}
        if(run.pelvis.z>late){late=run.pelvis.z;lastTop=t;}
        StepShift a(.79+t),b(2.74+t);
        first=std::max(first,a.offsets[2].z);
        second=std::max(second,b.offsets[2].z);
    }
    if(first<.065 || second>.052 || second<.037 || StepShift(3.12).offsets[2].z>.0001 ||
       StepShift(3.12).transfer<.75 || StepShift(3.19).ear<.85)
        throw std::runtime_error("return step or settling");
    if(lastTop-firstTop<.09 || lastTop-firstTop>.27)throw std::runtime_error("rigid bounding trunk");
    std::cout<<"fore/rear peak by stride "<<firstTop<<" / "<<lastTop
             <<" | outward and return lift mm "<<first*1000<<" / "<<second*1000<<"\n";
    double peak=0;
    for(int i=0;i<900;i++){
        auto s=support(Pace::Stand,0,i/100.,0);
        peak=std::max(peak,s.inhale);
        if(s.skin({0,.917,.28}).z<0)throw std::runtime_error("nose underground");
    }
    if(peak<.96)throw std::runtime_error("no snout motion");
    std::cout<<"arc support slip m "<<worst<<" yaw drift rad "<<angle<<" | pre-lift chest right mm "<<shift*1000
             <<" | relative load LF/RF "<<take.legs[2].load<<" / "<<take.legs[3].load<<"\n";
}
