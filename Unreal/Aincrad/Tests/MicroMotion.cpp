#include "Play/Pocket.h"
#include "Play/InkPlan.h"
#include "Vision/Battle.h"
#include <cassert>
#include <iostream>
using namespace ain;
using namespace ain::play;
namespace {
struct Harness {
    Session s;
    Interface ui;
    InkPlan printer;
    xr::Pocket bag;
    double dt;
    explicit Harness(int hz,Page page):dt(1./hz){
        s.mode=Entry::Field;s.page=page;s.arrival.enabled=true;
        s.kept.ore=1;s.kept.coins=31;s.kept.fruit.stowed=true;s.kept.fruit.bites=2;
        s.kept.fruit.cuts[0]={-.022,.029,.028};s.kept.fruit.cuts[1]={.027,.021,.019};
        ui.draw(s);s.elapsed+=1.;frame();
    }
    void frame(int id=-1,int other=-1,bool down=false){
        s.elapsed+=dt;ui.beginInput();ui.changeFocus(-1,s.elapsed);
        if(id>=0)ui.changeFocus(id,s.elapsed);
        if(other>=0)ui.changeFocus(other,s.elapsed);
        if(down)ui.hold(id);
        ui.draw(s);bag.sync(ui,s);
        printer.update(ui,s,2048,1152,true,[](InkArea a){
            assert(a.x>=0 && a.y>=0 && a.x+a.w<=2048 && a.y+a.h<=1152);
            if(!a.whole())assert(a.w*a.h<2048*1152/7);
        });
    }
    void run(double seconds,int id=-1){
        for(int i=0;i<int(std::ceil(seconds/dt));i++)frame(id);
    }
};
void book(int hz){
    Harness h(hz,Page::Spells);
    auto& ui=h.ui;auto& s=h.s;
    h.run(10.);assert(h.printer.full==1 && h.printer.patches==0);
    for(int i=20;i<=29;i++){
        auto original=*ui.panel(i);
        h.run(.19,i);
        auto updated=*ui.panel(i);
        assert(original.x==updated.x && original.y==updated.y && original.w==updated.w && original.h==updated.h);
        assert((ui.detail(updated)>0)==Interface::illustrated(i));
    }
    h.run(.3,10);h.frame(-1);
    if(h.dt<.038)assert(ui.tabPhase[0]==1.);
    h.frame(11,10);assert(ui.lastFocus==10);
    h.frame(10,11);assert(ui.lastFocus==10);
    h.frame(11,10,true);assert(ui.lastFocus==11);
    h.frame(11);double start=ui.tabPhase[1];
    h.frame(10);assert(ui.tabPhase[1]<start);
    h.run(.34);assert(!ui.tabKey() && !ui.feedbackMoving);
    int patched=h.printer.patches;
    assert(h.printer.full==1);
    h.run(1.);assert(patched==h.printer.patches);
    for(auto fraction:{.3,.7}){
        s.page=Page::Arts;h.frame();h.run(.235*fraction);
        const auto old=ui.display(*ui.panel(44));
        s.page=Page::Hidden;h.frame();
        auto closing=ui.display(*ui.panel(44));
        assert(std::abs(old.x-closing.x)<1.e-6 && std::abs(old.opacity-closing.opacity)<1.e-6);
        assert(!ui.enabledButton(10));
        h.run(.035);closing=ui.display(*ui.panel(44));
        const auto pose=ui.plane;
        s.headOffset=X*.10;s.page=Page::Arts;h.frame();
        auto opening=ui.display(*ui.panel(44));
        assert(length(ui.plane.p-pose.p)<1.e-6);
        assert(std::abs(opening.x-closing.x)<1.e-6 && std::abs(opening.opacity-closing.opacity)<1.e-6);
        s.page=Page::Satchel;h.frame();h.run(.038);s.page=Page::Spells;h.frame();h.run(.4);
        assert(ui.enabledButton(21) && !ui.enabledButton(41) && !ui.ready(7));
    }
    h.run(.2,20);assert(ui.detail(*ui.panel(20))==1.);
    s.sim.boar.phase=Phase::Tell;h.frame(20);assert(ui.detail(*ui.panel(20))<1.);
    h.run(.08,20);assert(!ui.detail(*ui.panel(20)));
    h.run(.21,10);assert(!ui.tabKey());
    s.sim.boar.phase=Phase::Rush;h.run(.25,11);assert(!ui.tabKey());
    s.sim.boar.phase=Phase::Graze;
    ui.systemReduce=true;s.page=Page::Appearance;h.frame();
    assert(ui.ready(67));s.kept.glass.mode=GlassMode::Tint;s.kept.glass.hue=.25;h.frame();
    assert(ui.swatchMark==1 && ui.swatch==67);
    ui.systemReduce=false;s.kept.glass.hue=.5;h.frame();assert(ui.swatch==69 && ui.swatchMark==0.);
    h.run(.07);double partially=ui.swatchMark;
    h.frame(69,-1,true);assert(ui.swatchMark>partially);
    h.run(.24);assert(ui.swatchMark==1.);
    h.frame(69,-1,true);assert(ui.swatchMark==1.);
    s.act(Order::GM);ui.gmTab=0;h.frame();h.run(.3);
    assert(ui.adjust(85) && ui.reduced());
    h.run(.18,11);assert(!ui.tabKey());
    s.page=Page::Arts;h.frame();assert(ui.ready(47));
    h.run(.25,41);assert(!ui.detail(*ui.panel(41)));
    s.page=Page::Hidden;h.frame();assert(!ui.closing && ui.page==Page::Hidden);
}
void competition(int hz,int j){
    Harness h(hz,Page::Satchel);
    auto& s=h.s;auto& ui=h.ui;auto& bag=h.bag;
    const auto p=xr::Pocket::centre(ui.plane,0),out=unit(s.head()-p);
    Finger pad;pad.valid=pad.controller=pad.held=true;
    pad.grasp.p=pad.tip=p+out*.17;
    bag.aim(s,ui,pad.tip,-out,j);
    assert(bag.process(s,ui,j,pad,true,false));h.frame();
    assert(ui.pocketPull==0 && ui.pocketMark==0 && ui.pocketGrip>0. && ui.pocketObject==-1);
    pad.grasp.p=pad.tip=pad.tip+out*.0941;
    assert(bag.process(s,ui,j,pad,false,false));h.frame();
    assert(s.kept.fruit.hand==j && ui.pocketCarried==0);
    s.page=Page::Satchel;h.frame();h.run(.55);
    pad.grasp.p=pad.tip=p+out*.17;
    bag.aim(s,ui,pad.tip,-out,j);
    bag.process(s,ui,j,pad,false,false);h.frame();assert(ui.canStow);
    pad.held=false;
    bag.aim(s,ui,pad.tip,ui.plane.r.x,j);
    assert(!bag.process(s,ui,j,pad,false,true) && !s.kept.fruit.stowed);
    h.frame();assert(!ui.canStow);
    bag.aim(s,ui,pad.tip,-out,j);
    assert(bag.process(s,ui,j,pad,false,true));h.frame();
    assert(s.kept.fruit.stowed && bag.returning==0 && ui.pocketCarried<0);
    const auto before=bag.visible;
    const int other=1-j;
    pad.held=true;pad.grasp.p=pad.tip=p+out*.17+ui.plane.r.x*.15;
    pad.grasp.r=axes(2.6,.23,-.17);
    bag.aim(s,ui,pad.tip,unit(p-pad.tip),other);
    assert(bag.process(s,ui,other,pad,true,false));bag.sync(ui,s);
    assert(length(bag.visible.pose.p-before.pose.p)<1.e-6 && bag.owner==other);
    const auto initial=pad.grasp.p;
    Pose previous=bag.visible.pose;
    bool complete=false;
    for(int n=1;n<=31;n++){
        pad.grasp.p=pad.tip=initial+out*(.003*n);
        assert(bag.process(s,ui,other,pad,false,false));h.frame();
        complete=s.kept.fruit.hand==other;
        if(n<=2)assert(!complete);
        Pose current=complete?s.kept.fruit.pose:bag.visible.pose;
        assert(length(current.p-previous.p)<.019);
        assert(dot(current.r.y,previous.r.y)>.971);
        if(complete)break;
        previous=current;
    }
    assert(complete && s.kept.fruit.bites==2 && bag.owner==-1);
}
void edges(){
    Harness h(120,Page::Actions);
    auto& s=h.s;auto& ui=h.ui;
    for(int i=0;i<160;i++){
        if(i==0)s.page=Page::Hidden;
        if(i==15 || i==80)s.page=Page::Actions;
        if(i==50 || i==122)s.page=Page::Hidden;
        h.frame();
        const Pane* prev=nullptr;
        for(int id=10;id<=13;id++){
            auto* p=ui.panel(id);if(!p)continue;
            auto visual=ui.display(*p);
            if(prev){
                auto prior=ui.display(*prev);
                if(prior.opacity>.02 && visual.opacity>.02)assert(visual.y-prior.y>=(prior.h+visual.h)*.5);
            }
            prev=p;
        }
    }
    Boar boar;
    for(int angle=0;angle<16;angle++)for(int cm=12;cm<=500;cm+=4){
        boar.facing=heading(angle*pi/8.);
        V centre=boar.p+Z*1.43;
        auto eye=centre-Y*(cm*.01);
        const auto meter=xr::EnemyMeter::read(boar,eye);
        assert(meter.scale<=1. && meter.scale>=0.);
        assert(std::abs(length(meter.pose.p-centre)-meter.radius*meter.scale)<.00001);
        for(int side:{-1,1})for(int k=-8;k<=8;k++){
            V v=meter.pose.at(arc::point(meter.span*k/16.,0,-meter.radius)*meter.scale);
            V from=eye+X*(side*.032);
            assert(dot(unit(v-from),unit(centre-from))>=std::cos(.262));
        }
    }
}
int inventory(int hz,int j,int index,int finish,bool controller){
    Harness h(hz,Page::Satchel);
    auto& ui=h.ui;auto& s=h.s;auto& bag=h.bag;
    Finger hand;hand.valid=true;hand.controller=controller;
    V start=xr::Pocket::centre(ui.plane,index),out=unit(s.head()-start);
    if(controller)start=start+out*.17;
    int samples=0;
    auto lift=[&](double fraction,bool press=false,bool release=false){
        hand.grasp.p=hand.tip=start+out*(fraction>0?.008+.086*fraction:0.);
        hand.grasp.r=axes(fraction*pi,fraction*.20,0.);
        hand.held=!release;
        if(controller)bag.aim(s,ui,start,-out,j);
        bool consumed=bag.process(s,ui,j,hand,press,release);
        h.frame();++samples;
        return consumed;
    };
    const int before=bag.count(s,index);const auto saved=s.kept.revision;
    assert(lift(0,true) && bag.owner==j && bag.slot==index);
    assert(ui.pocketObject<0 && ui.pocketProgress==0);
    assert(!bag.process(s,ui,1-j,hand,true,false));
    for(double mm:{7.,9.,8.,7.,9.}){
        hand.grasp.p=hand.tip=start+out*(mm/1000.);
        assert(bag.process(s,ui,j,hand,false,false));h.frame();
        assert(ui.pocketObject<0);
    }
    for(double mm:{11.,9.,7.,8.,9.}){
        hand.grasp.p=hand.tip=start+out*(mm/1000.);
        assert(bag.process(s,ui,j,hand,false,false));h.frame();
        assert(ui.pocketObject==index);
    }
    for(int stage=0;stage<3;stage++){
        const double f=stage==0?.3:stage==1?.7:.45;
        assert(lift(f));
        assert(std::abs(ui.pocketProgress-f)<1e-6 && ui.pocketObject==index);
        assert(bag.visible.index==index && valid(bag.visible.pose.r) && bag.visible.scale>0.);
        assert(bag.count(s,index)==before && s.kept.revision==saved);
    }
    if(finish<=4){
        const auto p=bag.visible.pose;
        if(finish<=1){
            if(finish==1)hand={};else hand.held=false;
            assert(bag.process(s,ui,j,hand,false,true));bag.sync(ui,s);
            assert(length(p.p-bag.visible.pose.p)<1.e-7);
            h.frame();
        }
        if(finish==2){s.page=Page::Arts;h.frame();}
        if(finish==3){s.hasTracking=false;h.frame();s.hasTracking=true;h.frame();}
        if(finish==4){s.mode=Entry::Paused;s.page=Page::Hold;h.frame();}
        if(finish<=1){
            assert(length(p.p-bag.visible.pose.p)<(controller?.225:.12)*smooth(h.dt/.145));
            double f=.45;
            while(bag.visible.index>=0){assert(ui.pocketProgress<=f+1.e-6);f=ui.pocketProgress;h.frame();++samples;assert(samples<70);}
        }
        h.run(.4);
        assert(bag.slot<0 && bag.owner<0 && bag.held<0 && bag.returning<0 && bag.visible.index<0);
        assert(ui.pocketObject<0 && ui.pocketPull<0 && ui.pocketHover<0 && ui.pocketProgress==0.);
        assert(s.kept.revision==saved && bag.count(s,index)==before);
    }else{
        if(finish==6){
            assert(lift(.45,false,true));h.frame();
            assert(bag.visible.index==index);
            auto pose=bag.visible.pose;
            assert(lift(0,true));assert(length(bag.visible.pose.p-pose.p)<.006);
        }
        assert(lift(1.));
        assert(s.page==Page::Hidden && bag.visible.index<0 && bag.count(s,index)==0 && ui.pocketCounts[index]==0);
        assert(index==0?s.kept.fruit.hand==j:bag.owner==j && bag.held==index);
        assert(ui.pocketCarried==index);
        s.page=Page::Satchel;h.frame();h.run(.55);
        hand.grasp.p=xr::Pocket::centre(ui.plane,index);
        hand.held=false;assert(bag.process(s,ui,j,hand,false,true));h.frame();
        assert(bag.visible.index==index && bag.count(s,index)==before && ui.pocketCarried<0);
        h.run(.24);assert(bag.visible.index<0 && ui.pocketCounts[index]==before);
        assert(s.kept.revision==saved+1+(index==0?1:0));
        assert(s.kept.fruit.bites==2 && s.kept.fruit.stowed && s.kept.coins==31 && s.kept.ore==1);
    }
    return samples;
}
}
int main(){
    edges();
    for(int rate:{90,120})for(int j:{left,right})competition(rate,j);
    std::cout<<"PASS both controller rays at 17 cm, missed returns, 15 cm hand switches, tabs and near enemy UI for two eyes\n";
    int cases=0,frames=0;
    for(int hz:{20,30,60,90,120}){
        book(hz);
        for(int j:{0,1})for(int i=0;i<3;i++)for(int f=0;f<7;f++)for(bool pad:{false,true}){
            frames+=inventory(hz,j,i,f,pad);++cases;
        }
    }
    std::cout<<"PASS "<<cases<<" hand/controller reservation scenarios, "<<frames
             <<" samples, 5 idle/sweep/interrupt/alert/reduce-motion passes\n";
}
