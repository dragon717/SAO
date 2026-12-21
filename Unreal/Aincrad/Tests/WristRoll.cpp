#include "Play/WristRoll.h"
#include "Vision/Battle.h"
#include <cassert>
#include <cstdio>
using namespace ain;
using namespace ain::play;
hands::Landmarks hand(int side,double roll,double yaw=0.,double x=0){
    hands::Landmarks p{};
    V centre={x,.32,1.24};p[0]=centre;
    V span=V{std::cos(roll),0,std::sin(roll)}*(side==0?-1.:1.);
    for(int k=0;k<4;k++){
        V m=turn(Y*.085+span*((1.5-k)*.024),yaw);
        p[5+k*4]=centre+m;
    }
    return p;
}
int main(){
    int checks=0;
    for(int hz:{30,60,90,120})for(int side:{0,1})for(int direction:{-1,1}){
        for(int action=0;action<6;action++){
            WristRoll w;
            int triggered=0;
            for(int k=0;k<2*hz;k++){
                double t=k/double(hz);
                auto turnAt=[&](double start){double v=std::clamp((t-start)/.26,0.,1.);return 1.24*std::sin(pi*v);};
                double angle=direction*(turnAt(.13)+(action!=1?turnAt(.45):0.));
                auto p=hand(side,action==2?0.:(action==4?.15:1.)*angle,action==3?angle:0.,.16*std::sin(t*19.));
                bool lost=action==5 && std::abs(t-.43)<.045;
                if(w.sample(p,t,side,!lost,action!=3))++triggered;
            }
            assert(triggered==(action==0?1:0));++checks;
        }
        xr::Loadout kit;Session s;s.mode=Entry::Field;s.page=Page::Hidden;
        for(int j=0;j<2;j++)for(int k=0;k<18;k++){
            Command c;s.elapsed+=1./hz;kit.motion.active=k<16;
            kit.motion.yawDelta=k<16?.08:0;kit.motion.delta={};kit.finishDrag(s,c,1./hz);
            assert(c.roll==0);
        }
        Command forwardRoll;kit.rollPending=true;kit.finishDrag(s,forwardRoll,1./hz);assert(forwardRoll.roll==10);
    }
    printf("Wrist: %d combinations. Two twist peaks fire once. Single twist, fast lateral pulls, aim, jitter, interruption and menus do not roll.\n",checks);
}
