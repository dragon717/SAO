#include "Vision/Battle.h"
#include "Play/Gait.h"
#include "Play/Combustion.h"
#include <cassert>
#include <iostream>
using namespace ain;
using namespace ain::play;
namespace {
enum class Target { Log, SplitX, SplitY, Wall, Stone, Crate, Fixed, Boar, Empty };
Session encounter(int hand){
    Session s;s.mode=Entry::Field;s.page=Page::Hidden;s.dominant=1-hand;
    return s;
}
void grab(const World& w,int hand,int hz,Target which){
    auto s=encounter(hand);
    const double dt=1./hz;
    const bool split=which==Target::SplitX || which==Target::SplitY;
    const bool block=which==Target::Stone || which==Target::Crate || which==Target::Fixed;
    const int index=which==Target::Crate?55:8;
    if(block){
        assert(index<int(s.sim.blocks.size()));
        assert(s.sim.blocks[index].material==(which==Target::Crate?Material::Oak:Material::Stone));
        if(which!=Target::Fixed){
            s.area(Element::Physical,s.sim.blocks[index].position,.6,1,-Y);
            for(int i=0;i<hz*5/2;i++)s.advance(w,{},dt);
            assert(s.sim.blocks[index].free);
        }
    }
    if(split)assert(s.chop(s.sim.logs[0].p,which==Target::SplitX?X:Y,0));
    const V original=s.feet(),eye=s.head();
    const V aim=which==Target::Empty?eye+V{0,5,1.}:
        which==Target::Boar?s.sim.boar.p+Z*.68:block?s.sim.blocks[index].position:s.sim.logs[split?1:0].p;
    auto hit=s.trace(eye,aim-eye,15.);
    if(!block&&which!=Target::Boar&&which!=Target::Empty)assert(hit.kind==Species::Splint);
    if(block)assert(hit.id==index);
    const bool air=which==Target::Fixed||which==Target::Empty;
    const V before=split?s.sim.logs[1-hit.id].p:V{};
    const V start=eye+V{hand?.26:-.26,.36,-.17};
    xr::Loadout kit;
    DragInput packet;packet.head=eye;packet.tracked=true;packet.controller=true;packet.hand=hand;
    double request=0;
    for(int n=-1;n<2*hz;++n){
        if(n==0)kit.tether.select(s,eye,unit(aim-eye),hand);
        if(which==Target::Wall && n==hz/8){
            Block barrier;barrier.position=barrier.base=unit(flat(aim))*1.04+Z*.72;
            barrier.half={.23,.22,.72};barrier.material=Material::Stone;
            s.sim.blocks.push_back(barrier);
        }
        packet.time+=dt;packet.grab=n>=0;packet.grip=start-Y*(.12*sat((n*dt)/.4));
        kit.motion=kit.drag.sample(packet);
        Command c;c.physical=true;
        kit.tether.gesture(s,c,kit.motion,hand,eye,packet.grip,packet.grip,true,false,n<0,false,false);
        kit.finishDrag(s,c,dt);
        if(n>=0 && !air){
            assert(kit.tether.busy() && c.grabbing==hit.kind && c.grabIndex==hit.id);
            assert(length(c.bodyStep)==0 && kit.motion.yawDelta==0);
        }
        request+=length(c.bodyStep);s.advance(w,c,dt);
    }
    const double playerTravel=length(flat(s.feet()-original));
    assert(s.sim.boar.hp==100 && s.sim.health==100 && s.sim.boar.wounds==0);
    if(air){
        assert(request>.61 && request<.65 && playerTravel>.40 && !kit.tether.busy());
        if(hand==left && hz==60)std::cout<<"World pull requested "<<request<<" m, moved "<<playerTravel<<" m\n";
        return;
    }
    assert(playerTravel<1.e-6);
    if(block){
        double d=length(flat(s.sim.blocks[index].position));
        const auto& object=s.sim.blocks[index];
        assert(d>1.1 && d<length(flat(aim))-1.);
        assert(d>=1.2+length(flat(object.half)) && length(flat(object.velocity))<.07);
        for(int k=0;k<hz/2;k++)s.advance(w,{},dt);
        assert(length(flat(object.position))>=1.15+length(flat(object.half)));
    }else if(which==Target::Boar){
        assert(length(flat(s.sim.boar.p))<1.35 && !s.kept.earned);
    }else{
        auto& log=s.sim.logs[hit.id];
        const double gap=length(flat(log.p));
        if(which==Target::Wall)assert(gap>1.30 && gap<2.38);
        else assert(std::abs(gap-.87)<.005);
        assert(log.p.z>=.25 && log.p.z<.32);
        if(split)assert(length(before-s.sim.logs[1-hit.id].p)<.001);
        if(hand==left && hz==60)std::cout<<"Timber "<<int(which)<<", separation "<<gap<<" m\n";
    }
}
void response(const World& w,int hz){
    for(Element e:{Element::Fire,Element::Gust,Element::Meteor}){
        auto s=encounter(left);
        auto& b=s.sim.boar;const V at=b.p;
        s.area(e,b.p+V{.4,1.8,.4},.65,.46,-Z);
        assert(b.flight>0 && b.hp==100);
        for(int k=0;k<hz;++k)s.advance(w,{},1./hz);
        assert(length(flat(b.p-at))>1. && length(b.p-s.feet())>1.46);
    }
    auto s=encounter(right);heat::Combustion volumetric;
    s.emit(Sound::Thunder,{.44,3.,1.},.72,0,Element::Water,-Z);
    volumetric.update(s,s.head(),false);
    assert(volumetric.light.energy>1. && volumetric.light.lightning && volumetric.cloud.empty());
    s.elapsed+=.54;volumetric.update(s,s.head(),false);assert(volumetric.light.energy==0.);
}
}
int main(){
    World w;build(w);
    for(int rate:{30,60,90,120}){
        for(int hand:{left,right})for(int i=0;i<=int(Target::Empty);++i)grab(w,hand,rate,Target(i));
        response(w,rate);
    }
    std::cout<<"PASS 72 in-world grip trials, 12 animal reactions and 4 local light envelopes\n";
}
