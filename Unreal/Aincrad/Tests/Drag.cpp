#include "Play/WorldDrag.h"
#include <cassert>
#include <cstdio>
#include <limits>
using namespace ain;
using namespace ain::play;

static hands::Landmarks pose(V w,int side,int count){
    hands::Landmarks p{};
    p[0]=w;
    const double sign=side==left?1.:-1.;
    for(int i=1;i<=4;i++)p[i]=w+V{sign*(.025+.009*i),.01*i,.005*i};
    for(int i=0;i<4;i++){
        int k=5+i*4;
        p[k]=w+V{sign*(.03-.02*i),.084,0};
        p[k+1]=p[k]+Y*.035;
        p[k+2]=p[k+1]+(i<count?Z*(-.024):Y*.024);
        p[k+3]=p[k+2]+Y*(i<count?-.018:.018);
    }
    return p;
}
static void runCase(int hz,int hand,bool pad){
    DragInput in;
    WorldDrag drag;
    in.hand=hand;in.tracked=true;in.controller=pad;
    V w{hand==left?-.17:.17,.35,-.26};
    auto step=[&](int count){
        in.time+=1./hz;in.points=pose(w,hand,count);in.grab=count==4;in.grip=w;
        return drag.sample(in);
    };
    auto zero=[](DragOutput o){assert(length(o.delta)==0 && o.yawDelta==0);};
    assert(!step(4).active);
    assert(!step(0).consume);
    assert(step(3).active==!pad);
    assert(step(4).active);
    V total{};
    for(int i=0;i<hz;i++){
        w.y-=.20/hz;
        in.forward=heading(1.1);in.yaw=1.1;in.head.x=.08;
        auto o=step(4);total=total+o.delta;in.feet=in.feet+o.delta;
    }
    assert(length(total-Y*1.0638)<1e-8);
    for(int i=0;i<hz;i++){in.yaw+=.02;in.forward=heading(in.yaw);zero(step(4));}
    w.y+=.01;assert(step(4).delta.y<0);
    w.x-=.025;assert(step(4).yawDelta==0);
    w.x+=.025;assert(step(4).yawDelta==0);
    w.y+=.015;auto release=step(0);zero(release);assert(release.consume&&!release.active);
    in.yaw=0;in.forward=Y;
    w.y=.45;assert(step(4).active);total={};
    for(int i=0;i<hz;i++){
        w=w+V{-.15/hz,-.20/hz,0};
        auto o=step(4);assert(o.yawDelta==0);total=total+o.delta;
    }
    assert(length(total-Y*1.0638)<1.e-7);
    step(0);assert(step(4).active);total={};
    for(int i=0;i<hz;i++){
        w=w+V{.12/hz,.20/hz,0};
        auto o=step(4);assert(o.yawDelta==0);total=total+o.delta;
    }
    assert(length(total+Y*1.0638)<1.e-7);
    step(0);assert(step(4).active);
    double turn=0;for(int i=0;i<hz;i++){
        w=w+V{-.20/hz,.07/hz,0};
        auto o=step(4);assert(length(o.delta)==0);turn+=o.yawDelta;
    }
    assert(std::abs(turn-.788)<1.e-7);
    step(0);in.locked=true;in.target=in.feet+X*2;
    in.shield=true;w.y=.4;zero(step(0));assert(step(4).guarding);
    w.x-=.024;auto o=step(4);
    assert(o.delta.y<0 && o.delta.x==0 && o.yawDelta==0 && std::abs(o.shieldDelta.x+.0048)<1e-8);
    w.y-=.014;assert(step(4).delta.x==0);
    step(0);assert(step(4).active);w.y-=.025;assert(step(4).delta.x>0);
    in.blocked=true;assert(!step(4).active);in.blocked=false;assert(!step(4).active);
    step(0);assert(step(4).active);
    in.tracked=false;zero(step(4));in.tracked=true;assert(!step(4).active);
    step(0);assert(step(4).active);
    w.x+=.5;assert(!step(4).active);w.x-=.5;
    step(0);assert(step(4).active);in.time+=.35;assert(!step(4).active);
    step(0);assert(step(4).active);in.hand=1-hand;assert(!step(4).active);in.hand=hand;
    step(0);assert(step(4).active);
    if(!pad){
        in.points[15].x=std::numeric_limits<double>::quiet_NaN();
        assert(!drag.sample(in).active);
        step(0);assert(step(4).active);
        in.points[11]=in.points[10];assert(drag.sample(in).active);
        in.points[20]=in.points[19];assert(!drag.sample(in).active);
    }
    drag.cancel();in.shield=true;in.locked=false;
    w={.16,.29,-.31};in.forward=Y;in.yaw=0;step(0);step(4);
    for(int i=0;i<hz/5;i++){
        w.y+=.45/hz;w.z+=.54/hz;
        auto guard=step(4);assert(guard.guarding&&!guard.active);zero(guard);
    }
    V guardedTravel{};
    for(int i=0;i<hz/3;i++){w.y-=.49/hz;guardedTravel=guardedTravel+step(4).delta;}
    assert(guardedTravel.y>.62);
    drag.cancel();in.shield=false;in.locked=false;
    if(!pad){
        w={0.,.32,-.25};
        step(0);step(4);
        double forwardTravel=0;
        for(int i=0;i<hz;i++){
            w.y-=.19/hz;
            in.tracked=i!=hz/3;
            const auto motion=step(4);
            if(i==hz/3)zero(motion);
            forwardTravel+=motion.delta.y;
        }
        assert(forwardTravel>.898 && forwardTravel<1.05);
        step(0);drag.cancel();
        w={0,.19,-.26};double retreat=0;
        for(int i=0;i<=hz;i++){
            in.time+=1./hz;
            auto pts=pose({},hand,0);
            for(auto& pt:pts)pt=w+X*pt.x+Z*pt.y-Y*pt.z;
            in.points=pts;
            auto motion=drag.sample(in);assert(motion.yawDelta==0&&motion.delta.y<=0);
            retreat+=motion.delta.y;w.y+=.24/hz;
        }
        assert(retreat<-.98 && retreat>-1.14);
        drag.cancel();w.y=.20;
        for(int i=0;i<hz;i++){w.y+=.23/hz;zero(step(0));}
        drag.cancel();
    }
    w.y=.10;
    step(0);o=step(4);assert(o.active&&!o.guarding&&length(o.shieldDelta)==0);
    w.x+=.021;o=step(4);assert(o.active&&o.yawDelta<0);
    w.x+=2.8/hz;o=step(4);assert(o.active&&std::abs(o.yawDelta)<=3.50001/hz);
    zero(step(0));zero(step(0));
}
int main(){
    for(int hz:{30,60,90,120})for(int h:{left,right})for(bool pad:{false,true})runCase(hz,h,pad);
    std::puts("WorldDrag: 16 combinations passed");
}
