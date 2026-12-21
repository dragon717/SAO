#include "../Source/Aincrad/Play/Gait.h"
#include <iostream>
using namespace ain;
using namespace ain::play;
int main(){
    World world;build(world);
    for(int rate:{30,60,90,120}){
        Session s;s.mode=Entry::Field;s.page=Page::Hidden;
        auto& b=s.sim.boar;
        std::array<V,4> last{};
        Skeleton prev;
        double worst=0,maxReach=0,largest=0,priorYaw=pi;

        int contacts=0;
        for(int n=0;n<rate*5.36;n++){
            Command c;
            if(n==22*rate/30)c.order=Order::Challenge;
            if(n>=79*rate/30 && n<111*rate/30)c.strafe=-1.;
            c.look=true;c.yaw=0;c.pitch=-.275;
            s.advance(world,c,1./rate);
            Pivot pivot=visiblePivot(b);
            auto rig=support(movingPace(b),b.stride,s.sim.now,0,pivot.offsets,0,&b.track,&pivot);
            double yaw=std::atan2(b.facing.x,b.facing.y)+pivot.angle;
            largest=std::max(largest,std::abs(std::remainder(yaw-priorYaw,2*pi)));
            priorYaw=yaw;
            for(int k=0;k<4;k++){
                auto f=rig.legs[k];
                auto pos=b.p+axes(yaw).world(f.toe);
                if(f.planted && prev.legs[k].planted && f.toe.z<1.e-8 && prev.legs[k].toe.z<1.e-8){
                    worst=std::max(worst,length(last[k]-pos));
                    ++contacts;
                }
                last[k]=pos;
                maxReach=std::max(maxReach,length(f.hip-f.toe));
            }
            prev=rig;
        }
        if(largest>.12 || worst>1.e-6 || maxReach>.75 || contacts<300)return 1;
        std::cout<<rate<<" Hz: support samples "<<contacts<<" slip m "<<worst<<" max hip-hoof m "<<maxReach<<" max turn/frame deg "<<largest*180/pi<<"\n";
    }
}
