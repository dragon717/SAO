#include "../Source/Aincrad/Play/Gait.h"
#include <iostream>
#include <stdexcept>
using namespace ain;
using namespace ain::play;
int main(){
 for(auto pace:{Pace::Walk,Pace::Trot,Pace::Bound}){
    double v=pace==Pace::Walk?1.19:pace==Pace::Trot?2.85:8.5;
    double worst=0,minimum=100,peak=0;
    int planted=0,air=0;
    for(int rate:{30,60,90,120}){
        for(int front:{-1,1})for(int side:{-1,1}){
            FootPose old=pigFoot(front,side,pace,0,0,0);
            for(int i=1;i<=rate*4;i++){
                auto p=pigFoot(front,side,pace,v*i/rate,0,0);
                if(p.planted && old.planted){
                    worst=std::max(worst,length(p.toe+Y*(v/rate)-old.toe));
                    planted++;
                }
                if(!p.planted)air++;
                minimum=std::min(minimum,p.toe.z);peak=std::max(peak,p.toe.z);
                if(!std::isfinite(dot(p.elbow,p.elbow))||p.toe.z<-.001 || length(p.pastern-p.toe)>.23)
                    throw std::runtime_error("invalid leg pose");
                old=p;
            }
        }
    }
    if(worst>.0001 || planted<200 || air<200)throw std::runtime_error("foot drift");
    std::cout<<v<<" m/s  contacts "<<planted<<" swing "<<air<<"  min-z "<<minimum
             <<"  lift "<<peak<<" m  max straight stance slide "<<worst<<" m\n";
 }
}
