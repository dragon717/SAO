#include "GroundPull.h"
#include <iostream>
#include <stdexcept>
using namespace ain;
using namespace ain::hands;
namespace {
void check(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}
enum Pose { Open, Ring, Pinch, Fist, Point, Two, Bent, Lost };
struct Trial {
    GroundPull pull;
    int hz,side;
    double scale,time=0,reach=.51,angle=0;
    V feet{};
    bool valid=true,allowed=true,legal=true,hit=true;
    int rays=0;
    Trial(int rate,int hand,double size):hz(rate),side(hand),scale(size){}
    Landmarks pose(Pose kind){
        Landmarks p{{{}, {-.032,.024,0},{-.044,.049,-.014},{-.039,.074,-.03},{-.020,.096,-.039},
            {-.023,.081,0},{-.023,.116,0},{-.023,.140,0},{-.023,.158,0},
            {0,.09,0},{0,.119,-.021},{0,.109,-.043},{-.010,.094,-.043},
            {.022,.08,0},{.022,.112,-.01},{.022,.125,-.028},{.022,.128,-.047},
            {.04,.07,0},{.04,.093,-.014},{.04,.105,-.03},{.04,.108,-.045}}};
        if(kind==Open || kind==Two){
            p[10]={0,.128,0};p[11]={0,.15,0};p[12]={0,.17,0};
        }
        if(kind==Open || kind==Point || kind==Two)p[4]={-.06,.091,-.026};
        if(kind==Pinch){
            p[2]={-.035,.064,-.012};p[3]={-.030,.094,-.019};
            p[7]={-.023,.123,-.024};p[8]={-.023,.114,-.040};
            p[4]=p[8]+V{-.008,0,0};
        }
        if(kind==Fist || kind==Bent){
            p[7]={-.023,.12,-.024};p[8]={-.023,.101,-.03};
        }
        if(kind==Lost)p[18]=p[17];
        for(V& v:p){
            V a{side?v.x:-v.x,.8*v.y+.6*v.z,-.6*v.y+.8*v.z};
            V b=V{0,reach,-.38}+a*scale;
            v=feet+V{b.x*cos(angle)-b.y*sin(angle),b.x*sin(angle)+b.y*cos(angle),1.65+b.z};
        }
        return p;
    }
    bool tick(Pose kind=Ring){
        time+=1./hz;
        return pull.sample(pose(kind),time,side,feet+V{0,0,1.65},feet,valid,allowed,
            [&](V origin,V ray,V& point){++rays;point=origin-ray*(origin.z/ray.z);return hit;},
            [&](V){return legal;});
    }
    void hold(Pose kind,double duration){for(int i=0;i<int(std::ceil(duration*hz));++i)tick(kind);}
    void lock(){
        hold(Open,.12);
        check(tick() && pull.aiming && !pull.locked,"candidate");
        const double start=time;
        while(time-start<.21 && !pull.locked)check(tick(),"dwell ownership");
        check(pull.locked && time-start>=.20-1e-8 && time-start<=.20+1./hz+1e-8,"lock time");
        check(pull.speed==0 && pull.progress==1,"walking before pull");
    }
    void walk(){
        lock();
        for(int i=0;i<hz/2;++i){reach-=.36/hz;tick();}
        check(pull.speed>1.2 && pull.speed<=1.55,"acceleration");hold(Ring,.10);
        check(std::abs(pull.speed-1.55)<1.e-6,"full speed");
    }
};
}
int main(){
    int runs=0;
    for(int hz:{30,60,90,120})for(int side:{0,1})for(double scale:{.72,1.,1.29}){
        Trial t(hz,side,scale);
        t.hold(Ring,.4);check(!t.pull.aiming,"cold ring");
        t.walk();
        const V fixed=t.pull.direction;
        const int rays=t.rays;
        for(int i=0;i<hz;++i){
            t.angle+=pi/hz;t.feet=t.feet+fixed*(.45/hz);
            check(t.tick() && length(t.pull.direction-fixed)<1e-8 && t.pull.speed==1.55,"turn or actor drift");
        }
        check(t.rays==rays,"recast after lock");
        for(int i=0;i<hz/2;++i){t.reach+=.33/hz;t.tick();}
        check(t.pull.locked && t.pull.speed==0,"pause");
        t.reach=.465;t.tick();check(t.pull.speed==0,"hysteresis");
        t.reach=.445;t.tick();check(t.pull.speed>0,"resume");
        check(t.tick(Open) && !t.pull.aiming && !t.pull.speed,"release");
        t.hold(Ring,.5);check(!t.pull.aiming,"premature rearm");
        t.lock();
        for(Pose pose:{Pinch,Fist,Point,Two,Bent,Lost}){
            Trial n(hz,side,scale);n.hold(Open,.15);n.hold(pose,.6);
            check(!n.pull.aiming && n.rays==0,"false candidate");
        }
        for(int reason=0;reason<9;++reason){
            Trial n(hz,side,scale);n.walk();
            Pose next=Ring;
            switch(reason){
                case 0:n.valid=false;break;
                case 1:n.allowed=false;break;
                case 2:n.legal=false;break;
                case 3:n.side=1-n.side;break;
                case 4:n.time+=.2;break;
                case 5:n.reach+=.30;break;
                case 6:next=Lost;break;
                case 7:next=Pinch;break;
                case 8:n.feet=n.pull.target;break;
            }
            check(n.tick(next) && !n.pull.aiming && !n.pull.speed,"cancel");
            n.valid=n.allowed=n.legal=true;n.hold(Ring,.4);
            check(!n.pull.aiming,"stale restart");
        }
        Trial turn(hz,side,scale);turn.lock();
        for(int i=0;i<hz;++i){
            turn.angle+=pi/hz;
            turn.feet.x+=.7/hz;
            check(turn.tick() && turn.pull.locked && turn.pull.speed==0,"turn started walk");
        }
        turn.allowed=false;
        check(turn.tick(Pinch),"UI leaked cancel");
        turn.hold(Open,.15);
        check(!turn.tick(Pinch),"UI stuck after opening hand");
        Trial noFloor(hz,side,scale);noFloor.hit=false;
        noFloor.hold(Open,.2);noFloor.hold(Ring,.5);check(!noFloor.pull.aiming,"no floor");
        ++runs;
    }
    std::cout<<runs<<" rate/hand/scale combinations passed\n";
}
