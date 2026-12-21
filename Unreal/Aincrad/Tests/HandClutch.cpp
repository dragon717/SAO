#include "Play/WorldGrip.h"
#include "Play/Gait.h"
#include <cassert>
#include <iostream>

using namespace ain;
using namespace ain::play;

namespace {
enum class Trial { Reach, Sidestep, Occluded, Menu, Gap, Lost, Air, Shield, LongPush, Active, Apple };
hands::Landmarks gestureAt(V wrist,int hand,bool closed){
    hands::Landmarks p{};p[0]=wrist;
    const double sign=hand==left?1.:-1.;
    for(int j=1;j<=4;++j)p[j]=wrist+V{sign*(.025+.009*j),-.005*j,.01*j};
    for(int j=0;j<4;++j){
        int k=5+4*j;
        p[k]=wrist+V{sign*(.03-.02*j),0,.084};
        p[k+1]=p[k]+Z*.035;
        p[k+2]=p[k+1]+(closed?Y*.024:Z*.024);
        p[k+3]=p[k+2]+Z*(closed?-.018:.018);
    }
    return p;
}
void sample(const World& w,int hz,int side,Trial trial){
    Session s;s.mode=Entry::Field;s.page=Page::Hidden;s.dominant=1-side;
    s.sim.blocks.clear();s.kept.fruit.stowed=true;s.sim.boar.p={0,4,0};
    if(trial==Trial::Air)s.sim.boar.p.x=2.4;
    if(trial==Trial::Apple){
        s.kept.fruit.stowed=false;
        s.kept.fruit.pose.p={0.,1.46,.05};
        s.sim.boar.p.x=2.4;
    }
    WorldDrag drag;
    xr::WorldGrip hold;
    DragInput i;i.tracked=true;i.hand=side;i.head=s.head();
    const double dt=1./hz;
    V wrist=i.head+V{0,.35,-.18};
    double advance=0;Command c;
    int moving=0,locked=0;
    auto snap=[&](bool closed,bool stepping=false){
        i.time+=dt;i.points=gestureAt(wrist,side,closed);i.shield=trial==Trial::Shield;
        auto out=drag.sample(i);
        c={};c.physical=true;
        c.palms[side].valid=i.tracked;c.palms[side].held=closed;
        c.palms[side].grasp.p=(i.points[5]+i.points[17])*.5;
        hold.gesture(s,c,out,side,i.head,wrist,c.palms[side].grasp.p,i.tracked,false,!closed,i.shield,false);
        advance+=out.delta.y;
        if(stepping){
            auto before=s.sim.boar.track;
            s.advance(w,c,dt);
            if(s.sim.boar.towed){
                ++moving;
                assert(movingPace(s.sim.boar)==Pace::Bound);
                const auto& after=s.sim.boar.track;
                for(int k=0;k<4;k++){
                    if(before.pace==after.pace && before.feet[k].down && after.feet[k].down){
                        assert(length(before.feet[k].at-after.feet[k].at)<.00001);++locked;
                    }
                }
            }
        }else s.elapsed+=dt;
    };
    snap(false);
    if(trial==Trial::Reach || trial==Trial::LongPush || trial==Trial::Air){
        const int n=std::max(1,hz/7);
        for(int k=0;k<n;++k){wrist.y+=(trial==Trial::LongPush?.23:.08)/n;snap(false);}
        if(trial==Trial::LongPush || trial==Trial::Air){assert(advance<-.04);return;}
        assert(advance==0.);
    }
    if(trial==Trial::Sidestep || trial==Trial::Occluded){
        hold.select(s,i.head,unit(s.sim.boar.p+Z*.7-i.head),side);
        if(trial==Trial::Sidestep)for(int k=0;k<hz/2;++k){wrist.x+=.48*dt;snap(false);}
        else{
            Block b;b.position={0,2,1};b.half={1,.2,1};s.sim.blocks.push_back(b);
            assert(s.trace(i.head,s.sim.boar.p+Z*.7-i.head).kind!=Species::Boar);
        }
    }
    if(trial==Trial::Menu)s.page=Page::Satchel;
    if(trial==Trial::Apple)hold.select(s,i.head,unit(s.kept.fruit.pose.p-i.head),side);
    if(trial==Trial::Active){s.sim.boar.phase=Phase::Rush;s.sim.boar.timer=.39;}
    snap(true);
    if(trial==Trial::Gap || trial==Trial::Lost){
        i.tracked=false;
        for(int k=0;k<(trial==Trial::Gap?hz/10:hz*3/10);++k){snap(true);assert(c.pullStrength==0);}
        i.tracked=true;snap(true);
    }
    const bool towing=trial==Trial::Reach || trial==Trial::Gap || trial==Trial::Active;
    const bool apple=trial==Trial::Apple;
    for(int k=0;k<hz;++k){
        if(k<hz*2/5)wrist.y-=.30*dt;
        snap(true,towing || apple);
        if(towing)assert(c.grabbing==Species::Boar && hold.busy());
        if(!towing && !apple)assert(c.grabbing==Species::None && !hold.busy());
    }
    if(towing){
        assert(s.sim.boar.hp==100. && s.sim.boar.wounds==0 && s.sim.health==100.);
        assert(length(s.feet())<1.e-6 && advance==0 && moving>0 && locked>0);
        assert(s.sim.boar.p.y<1.45 && s.sim.boar.p.y>1.08);
    }
    if(apple)assert(s.kept.fruit.hand==side);
    if(trial==Trial::Sidestep || trial==Trial::Occluded || trial==Trial::Shield)assert(advance>.47);
    snap(false);assert(!hold.busy());
}
}
int main(){
    World w;w.floors[1].z=levelRise;w.begin("floor",1);
    w.quad(origin+V{-30,-30,0},origin+V{30,-30,0},origin+V{30,30,0},origin+V{-30,30,0},1.);
    indexSpace(w);
    int count=0;
    for(int side:{left,right})for(int hz:{30,60,90,120})
        for(int i=0;i<=int(Trial::Apple);++i){sample(w,hz,side,Trial(i));++count;}
    std::cout<<"PASS "<<count<<" bare hand trials including reach before closure, palm push, blockers, loss, hoof anchors and apple\n";
}
