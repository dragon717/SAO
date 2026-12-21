#include "Vision/Battle.h"
#include <cassert>
#include <iostream>
using namespace ain;
using namespace ain::play;
namespace {
Finger grip(V p,bool closed=true){
    Finger h;h.valid=h.controller=true;h.grasp.p=p;h.held=closed;return h;
}
Session field(){
    Session s;s.mode=Entry::Field;s.page=Page::Hidden;
    s.kept.fruit.stowed=true;s.sim.blocks.clear();
    s.sim.boar.p={0,3.34,0};return s;
}
int events(const Session& s,Sound cue,int id){
    int n=0;for(auto& e:s.events)if(e.cue==cue && e.id==id)n++;
    return n;
}
void pull(const World& w,int hz,int mode){
    auto s=field();xr::Loadout kit;
    const bool capture=mode<=2;
    const V view=s.head(),pig=s.sim.boar.p+Z*.68;
    V point=view+unit(pig-view)*.5;
    if(mode==2 || mode==3)point.x=-.26;
    if(mode==2)kit.tether.select(s,view,unit(pig-view),0);
    if(mode==4){
        Block obstacle;obstacle.position=obstacle.base={0,1.73,1};obstacle.half={.42,.14,1};
        obstacle.material=Material::Stone;s.sim.blocks.push_back(obstacle);
    }
    double hd=1./hz;
    DragInput in;in.hand=left;in.tracked=in.controller=true;in.head=view;
    for(int k=0;k<1.2*hz;++k){
        in.time=k*hd;in.grab=k>0;in.grip=point-Y*(.207*sat(k*hd/.54));
        Command c;c.physical=true;c.yaw=0;
        kit.motion=kit.drag.sample(in);
        kit.tether.gesture(s,c,kit.motion,0,view,in.grip,in.grip,true,false,k==0,mode==5,false);
        // Turning the head after contact must never change the selected object.
        if(k>hz/3){s.player.yaw=.92;in.forward=heading(.92);}
        kit.finishDrag(s,c,hd);s.advance(w,c,hd);
        if(k>0 && capture){assert(kit.tether.busy() && c.grabbing==Species::Boar && length(c.bodyStep)==0);}
    }
    assert(s.sim.boar.hp==100 && s.sim.health==100 && !s.kept.chest.available && s.sim.boar.wounds==0);
    if(capture){assert(length(s.feet())<1.e-5 && s.sim.boar.p.y<1.52 && s.sim.boar.p.y>=1.08);}
    else{assert(s.feet().y>.83 && s.sim.boar.p.y==3.34);}
    DragOutput idle;Command c;kit.tether.gesture(s,c,idle,0,view,point,point,true,false,true,false,false);assert(!kit.tether.busy());
}
void cut(const World& world,int hz,bool staff){
    auto s=field();xr::Loadout kit;
    const V eye=s.head();
    s.equipped=staff?Tool::Spell:Tool::Sword;s.magic=8;s.technique=8;
    kit.choose(s.equipped,1,eye,Y);
    kit.selected.select(s,eye,unit(s.sim.boar.p+Z*.71-eye));
    const V base=kit.active().center;
    int shots=0;
    for(int i=0;i<hz;++i){
        const double t=i/double(hz);
        Command c;
        c.palms[1]=grip(base-X*(.42*smooth((t-.14)/.28)),i>0);
        kit.update(s,c,world,1./hz,eye,i>hz/3?X:Y,false);
        if(c.oneCut)shots++;
        s.advance(world,c,1./hz);
        assert(!s.stopped && !s.attack.cutReady && !s.attack.drawing);
    }
    assert(shots==1 && events(s,Sound::Arc,8)==1 && s.sim.boar.hp==34 && s.sim.boar.wounds==1);
    auto noCut=field();xr::Loadout still;
    noCut.equipped=s.equipped;noCut.technique=noCut.magic=8;still.choose(s.equipped,1,eye,Y);
    for(int i=0;i<hz;++i){
        Command c;V shift=X*(.025*i);c.palms[1]=grip(base+shift,i>0);
        still.update(noCut,c,world,1./hz,eye+shift,Y,false);assert(!c.oneCut);
    }
}
void punch(const World& world,int hz,bool near){
    auto s=field();s.equipped=Tool::Palm;
    if(near)s.sim.boar.p={0,1.43,0};
    xr::Loadout kit;V eye=s.head();
    for(int i=0;i<hz;i++){
        Command c;double u=smooth((i/double(hz)-.1)/.234);
        c.palms[1]=grip({.051,.23+.47*u,1.02-.28*u});
        kit.update(s,c,world,1./hz,eye,Y,false);
        s.advance(world,c,1./hz);
    }
    assert(s.sim.boar.wounds==0);
    if(near){assert(s.sim.boar.hp<100 && s.sim.boar.hp>=80 && s.lastContact>0 && events(s,Sound::Hit,-11)==1);}
    else assert(s.sim.boar.hp==100 && events(s,Sound::Hit,-11)==0);
}
void recall(const World& world,int hz,bool staff){
    auto s=field();s.equipped=Tool::Palm;xr::Loadout kit;
    const V eye=s.head(),at{.38,1.97,.07},palm=eye+X*.29+Y*.42-Z*.29;
    const int id=staff?130:129;
    kit.choose(Tool::Palm,1,eye,Y);
    auto& w=staff?kit.staff:kit.sword;
    w.select(staff?Tool::Spell:Tool::Sword,1,eye,Y);
    w.state=Weapon::State::Grounded;w.center=at;w.axis=X;w.across=Y;
    assert(kit.pickWeapon(s,eye,unit(at-eye))==id && !kit.pickWeapon(s,eye,-Y));
    kit.requestRecall(id,s.elapsed);
    for(int i=0;i<hz/3;++i){
        Command c;c.palms[1]=grip(palm,false);
        kit.update(s,c,world,1./hz,eye,Y,false);
        s.advance(world,c,1./hz);
        assert(w.grounded() && !w.held() && !w.returning());
    }
    bool arc=false;
    for(int i=0;i<hz;++i){
        Command c;c.palms[1]=grip(palm);
        kit.update(s,c,world,1./hz,eye,Y,false);
        if(w.returning()&&w.center.z>.39){arc=true;Model m;drawWeapon(m,w);assert(m.w.parts[0].tris.size()>32);}
        s.advance(world,c,1./hz);
        assert(!c.oneCut && !c.swingStart && !c.jab);
    }
    assert(w.held() && length(palm-w.center)<.001 && arc && s.equipped==w.tool && events(s,Sound::Wind,-13)==1);
}
}
int main(){
    World w;w.floors[1].z=levelRise;w.begin("trial",1);
    w.quad(origin+V{-36,-36,0},origin+V{36,-36,0},origin+V{36,36,0},origin+V{-36,36,0},1.);
    indexSpace(w);
    for(int hz:{30,60,90,120}){
        for(int mode=0;mode<6;mode++)pull(w,hz,mode);
        for(bool side:{false,true}){cut(w,hz,side);punch(w,hz,side);recall(w,hz,side);}
    }
    {
        auto s=field();xr::Loadout kit;V eye=s.head();
        auto place=[&](Weapon& item,Tool tool,double y){
            item.select(tool,1,eye,Y);item.state=Weapon::State::Grounded;item.center={0,y,.05};item.axis=X;
        };
        place(kit.sword,Tool::Sword,1.);place(kit.staff,Tool::Spell,2.);
        auto ray=unit(kit.sword.center-eye);
        assert(kit.pickWeapon(s,eye,ray,130)==130);
        Block wall;wall.position=wall.base={0,1.51,1.};wall.half={1.,.1,1.};s.sim.blocks.push_back(wall);
        assert(kit.pickWeapon(s,eye,ray,130)==0 && kit.pickWeapon(s,eye,ray)==129);
    }
    assert(Interface::button(3)&&Interface::button(8)&&Interface::button(20)&&Interface::button(48));
    for(int id:{1,2,6,7,9,60,64,74})assert(!Interface::button(id));
    std::cout<<"PASS 48 action scenes: object/world priority, boar tether, obstacle, punch, one-cut, recall, button filtering\n";
}
