#include "Play/ContactInk.h"
#include "Play/InkPlan.h"
#include "Play/GlassTiles.h"
#include "Vision/Battle.h"
#include "Play/DirectContact.h"
#include "SupportHand.h"
#include <cassert>
#include <iostream>
#include <fstream>

using namespace ain;
using namespace ain::play;
namespace {
struct Game {
    World world;Session s;Interface ui;
    Game(){
        world.floors[1].z=levelRise;world.begin("floor",1);
        world.quad(origin+V{-18,-18,0},origin+V{18,-18,0},origin+V{18,18,0},origin+V{-18,18,0},1.);
        indexSpace(world);
        s.mode=Entry::Field;s.page=Page::Actions;s.arrival.enabled=true;
        ui.draw(s);s.elapsed+=1.;ui.draw(s);
    }
    void press(int id){
        auto p=ui.panel(id);assert(p && ui.ready(id));
        auto hit=ui.position(id,p->x,p->y+p->rail.y);
        if(ui.selectTip(hit)!=id)std::cerr<<"Requested "<<id<<" but tip got "<<ui.selectTip(hit)<<" on "<<ui.touchLayer(hit)<<"\n";
        assert(ui.selectTip(hit)==id);
        for(int side:{-1,1}){
            const auto eye=s.head()+X*(side*.032);
            assert(ui.selectRay(eye,unit(hit-eye))==id);
        }
        Command c;
        if(!ui.adjust(id))assert(ui.accept(c,id,InputType::Finger,s.elapsed));
        s.advance(world,c,.02);ui.draw(s);s.elapsed+=.4;ui.draw(s);
    }
};
size_t count(const Model& m){size_t n=0;for(auto& part:m.w.parts)n+=part.tris.size();return n;}
void navigate(){
    Game h;auto& s=h.s;auto& ui=h.ui;
    h.press(31);assert(s.gmOpen && s.page==Page::Hidden && ui.gmTab==3 && !ui.inspectItems());
    h.press(50);assert(ui.inspectItems());
    h.press(103);assert(ui.gmTab==0 && !ui.panel(50));h.press(49);
    h.press(52);assert(s.mapOpen && s.gmOpen && s.page==Page::Hidden && ui.chart.selected==LiveMap::Fruit);
    auto& m=ui.chart;const auto foot=s.feet();
    for(int i:{0,1,2,4,11})assert(m.points[i].present);
    assert(!m.points[LiveMap::Cache].present);
    assert(length(m.points[LiveMap::Fruit].world-origin-s.kept.fruit.pose.p)<.0001);
    h.press(34);assert(m.span==LiveMap::farSpan && !m.following);
    h.press(33);assert(m.following && length(m.centre-s.player.foot)<.001);
    h.press(35);assert(m.selected==LiveMap::Fruit);
    h.press(38);assert(m.span<LiveMap::startSpan);
    h.press(37);assert(std::abs(m.span-LiveMap::startSpan)<1.e-6);
    assert(ui.beginSlider(1,34,39));
    auto rail=*ui.panel(39);
    for(int k=0;k<=24;k++){
        Command c;double f=k/24.;
        assert(ui.slideX(c,rail.x+(2.*f-1.)*rail.rail.half) && c.order==Order::None);
        s.elapsed+=.02;ui.draw(s);assert(std::abs(m.zoom()-f)<1.e-6);
    }
    ui.endMove();
    h.press(33);auto p=m.pin(LiveMap::Fruit);
    assert(length(m.pin(LiveMap::PlayerMark)-p)>25.);
    auto at=ui.position(32,LiveMap::cx+p.x,LiveMap::cy+p.y);
    V uv;assert(ui.mapPoint(at,uv) && length(uv-p)<1.e-6);
    for(int i:{-1,1}){
        V eye=s.head()+X*(i*.032);
        assert(ui.mapRay(eye,unit(at-eye),uv) && length(uv-p)<1.e-6);
    }
    assert(ui.mapGrab(0,uv));assert(!ui.mapGrab(1,uv));
    ui.mapRelease();assert(m.selected==LiveMap::Fruit);
    auto before=m.centre;
    assert(ui.mapGrab(0,uv));assert(m.pan(uv+X*60));ui.mapRelease();
    assert(m.centre.x<before.x && length(s.feet()-foot)<.00001);
    assert(ui.mapGrab(1,{}));ui.endMove();assert(!m.panning && ui.mover<0);
    h.press(33);
    InkPlan plan;
    auto frame=[&](){
        s.elapsed+=.02;ui.draw(s);
        plan.update(ui,s,2048,1152,true,[](InkArea a){if(!a.whole())assert(a.w*a.h<2048*1152/4);});
    };
    for(int i=0;i<500;i++)frame();
    assert(plan.full==1 && !plan.patches);
    auto prev=m.revision;
    s.sim.boar.p=s.sim.boar.p+X;s.kept.witness=s.kept.witness-Y;s.player.yaw+=.44;
    for(int i=0;i<7;i++)frame();
    assert(m.revision>prev && plan.full==1 && plan.patches>0);
    assert(length(m.points[LiveMap::Scout].world-origin-s.kept.witness)<.0001);
    // In water the actual resident is projected onto dry land.
    s.kept.witness={-5.54,3.90,0};
    for(int i=0;i<7;i++)frame();
    assert(length(m.points[LiveMap::Scout].world-origin-people::town::mark(s,0))<.0001);
    assert(std::abs(m.points[LiveMap::Scout].world.x-origin.x+2.43)<.0001);
    s.kept.fruit.stowed=true;s.kept.chest.available=s.kept.earned=true;s.kept.chest.p=Y*3.;s.kept.noticed=-10;
    for(int i=0;i<7;i++)frame();
    assert(!m.points[LiveMap::Fruit].present && m.points[LiveMap::Cache].present);
    s.kept.chest.claimed=true;s.kept.chest.taken=3;
    for(int i=0;i<7;i++)frame();assert(!m.points[LiveMap::Cache].present);
    h.press(54);assert(s.gmOpen && !s.mapOpen && ui.ready(52));
    h.press(52);assert(s.page==Page::Satchel);
    h.press(13);h.press(102);assert(!ui.inspectItems());
    h.press(56);assert(!s.toolsOpen());
    h.press(5);h.press(30);assert(s.mapOpen && !s.gmOpen && ui.ready(32));
    h.press(54);assert(s.page==Page::Hidden && !s.toolsOpen() && !ui.panel(55));
    std::cout<<"PASS map + GM via both eyes, fingertip, drag exclusion, 25 zoom positions, live residents, items and 10s stationary\n";
}
void orbit(){
    int samples=0;
    for(int hand:{left,right})for(double radius:{.36,.48,.58})for(int id:{36,53}){
        Game h;auto& s=h.s;auto& ui=h.ui;
        s.dominant=hand;ui.settings.reach=radius;
        s.act(Order::Map);s.act(Order::GM);ui.gmTab=3;
        auto frame=[&](){s.elapsed+=1./90.;ui.draw(s);};
        for(int k=0;k<32;k++)frame();
        assert(s.page==Page::Hidden && s.gmOpen && s.mapOpen && !ui.ready(36) && ui.ready(53));
        if(id==36)h.press(93);
        assert(ui.ready(id) && ui.windows.stacked);
        int faces=0;
        for(int k=0;k<ui.count;k++)if(ArmWindows::shell(ui.panels[k].id))++faces;
        assert(faces==2);
        const int other=id==36?53:36,close=id==36?54:56;
        auto centre=[&](int control,double depth=0.){
            auto p=ui.panel(control);assert(p);
            return ui.position(control,p->x,p->y+p->rail.y,depth);
        };
        auto pivot=ui.windows.base,start=centre(id,.006);
        assert(!ui.ready(other));
        const double fixed=ui.windows.get(ArmWindows::layer(other)).yaw;
        assert(ui.selectTip(start)==id);
        xr::DirectContact tip;
        assert(tip.sample(ui,centre(id,.08),s.elapsed-.012,true).press==-1);
        assert(tip.sample(ui,start,s.elapsed,true).press==id);
        assert(ui.beginMove(hand,start-pivot,0,id));
        assert(!ui.beginMove(1-hand,start-pivot,0,id) && !ui.beginSlider(1-hand,1,39));
        InkPlan plan;
        auto publish=[&](){plan.update(ui,s,2048,1152,true,[](InkArea){});};
        publish();
        for(int i=1;i<=72;i++){
            const double angle=(id==36?-1.:1.)*i*.045;
            const V dest=turn(start-pivot,angle)-Z*(.026*i/72.);
            ui.moveTo(dest);frame();publish();
            assert(!ui.ready(other) && ui.windows.get(ArmWindows::layer(other)).yaw==fixed);
            assert(length(centre(id,.006)-pivot-dest)<1.e-5);
            assert(ui.selectTip(centre(id))==id && ui.selectTip(centre(close))==close);
            for(int eye:{left,right}){
                auto from=s.head()+X*(eye?.032:-.032);
                auto point=centre(close);
                assert(ui.selectRay(from,unit(point-from))==close);
                assert(ui.blocksRay(from,unit(point-from)));
            }
            assert(std::abs(length(flat(centre(id)-pivot))-radius)<1.e-6);
            ++samples;
        }
        assert(plan.full==1 && plan.patches==0);
        ui.endMove();
        const auto released=centre(id);
        s.headOffset={.15,-.07,.03};s.player.yaw=1.73;
        for(int j=0;j<900;j++)frame();
        assert(length(released-centre(id))<1.e-6 && ui.windows.get(ArmWindows::layer(other)).yaw==fixed);
        s.player.foot=s.player.foot+X*1.2;
        frame();assert(length(released+X*1.2-centre(id))<1.e-6);
        // Every generated vertex is on the same axis, with only the real
        // glass thickness and crown varying radially. UV strips are disjoint.
        for(int j=0;j<ui.count;j++){
            const auto& p=ui.panels[j];const auto l=ArmWindows::layer(p.id);
            if(l==ArmWindows::Book)continue;
            auto vertex=[&](const glass::Vertex& v){
                const auto u=glass::assembled(ui,p,v);
                const auto at=ui.plane.at(u.p);
                const auto radial=length(flat(at-ui.windows.base));
                assert(std::abs(radial-radius)<.019);
                const double x=u.u*ui.windows.width();
                assert(x>=0. && x<=600.);
                return 0;
            };
            if(ArmWindows::shell(p.id))glass::buildPanel(ui,p,vertex,[](int,int,int){});
        }
        h.press(id==36?92:93);assert(!ui.ready(id) && ui.ready(other));
        h.press(id==36?93:92);assert(ui.ready(id) && !ui.ready(other));
        assert(length(released+X*1.2-centre(id))<1.e-6);
        h.press(close);assert(!ui.ready(id) && ui.ready(other));
        s.act(id==36?Order::Map:Order::GM);frame();
        assert(length(released+X*1.2-centre(id))<1.e-6);
        assert(ui.beginMove(hand,centre(id)-ui.windows.base,109,id));
        s.hasTracking=false;frame();
        assert(ui.mover==-1 && !ui.movingTouch && !ui.windows.any());
        s.hasTracking=true;frame();
        assert(ui.ready(close) && ui.windows.moving==ArmWindows::Book);
        s.act(Order::Leave);frame();assert(!s.toolsOpen() && !ui.windows.any());
    }
    std::cout<<"PASS "<<samples<<" stacked window poses, each hand and three radii, 10s lean, world translation, actual glass vertices, both-eye close after drag, pause and loss\n";
}
void covered(){
    for(int front:{36,53}){
        Game h;auto& ui=h.ui;auto& s=h.s;
        s.act(Order::Map);s.act(Order::GM);
        if(front==36)s.act(Order::Map);
        auto frame=[&](){s.elapsed+=1./90.;ui.draw(s);};
        for(int i=0;i<34;i++)frame();
        assert(ui.ready(front));const auto pose=ui.frameFor(front);
        s.act(Order::Appearance);
        for(int i=0;i<34;i++)frame();
        assert(s.mapOpen && s.gmOpen && !ui.ready(front) && ui.ready(74));
        assert(ui.beginSlider(left,91,74));
        for(int i=0;i<=60;i++){
            auto p=*ui.panel(74);Command c;
            assert(ui.slideX(c,p.x+(i/30.-1.)*p.rail.half));
            s.advance(h.world,c,1./90.);frame();
            assert(ui.moving(left) && ui.sliding && ui.movingTouch==91);
        }
        ui.endMove();assert(ui.beginMove(right,Y*.47,74));
        for(int i=0;i<30;i++){
            ui.moveTo(Y*.47+X*(i*.001));frame();assert(ui.moving(right));
        }
        ui.endMove();
        s.act(Order::Back);for(int i=0;i<35;i++)frame();
        assert(ui.ready(front) && length(ui.frameFor(front).p-pose.p)<1.e-6);
    }
    std::cout<<"PASS 182 uninterrupted foreground slider and window samples above covered tools\n";
}
void mapRefresh(){
    Game h;auto& s=h.s;auto& ui=h.ui;
    h.press(30);auto& m=ui.chart;
    m.overview();double wait=.1;
    auto frame=[&](){s.elapsed+=wait;ui.draw(s);};
    frame();
    const unsigned before=m.revision;
    s.kept.witness=s.kept.witness+X*2.;
    s.kept.fruit.pose.p=s.kept.fruit.pose.p+X*5.;
    frame();
    assert(before==m.revision && length(m.points[LiveMap::Fruit].world-origin-s.kept.fruit.pose.p)<.001);
    m.next();assert(m.selected==LiveMap::Fruit);
    assert(length(flat(m.centre-(s.player.foot+origin+s.kept.fruit.pose.p)*.5))<.001);
    m.nearMe();
    Block block{};block.position={3.,5.,1.};block.half={.5,.5,.5};s.sim.blocks.push_back(block);
    frame();
    InkPlan plan;
    auto publish=[&](int expect){
        int patches=0;
        plan.update(ui,s,2048,1152,true,[&](InkArea a){
            if(!a.whole()){patches++;assert(ui.panels[a.cell].id==expect);}
        });
        assert(patches==(expect>0?1:0));
    };
    publish(0);s.sim.blocks.back().position.y+=.4;frame();publish(32);frame();publish(0);
    m.focus(LiveMap::Tower);frame();
    auto uv=m.pin(LiveMap::Tower);
    assert(ui.mapGrab(left,uv));ui.mapRelease(true);assert(!m.panning && ui.mover<0);
    assert(ui.mapGrab(left,{}));assert(!m.pan({370.,0.,0.}));ui.endMove();
    assert(m.selected==LiveMap::Tower && !m.panning);
    std::cout<<"PASS map position precision at full floor, invisible movers, separate block patch, invalid ray cancellation\n";
}
void apple(int side,int hz,bool controller,bool first){
    Game h;auto& s=h.s;s.page=Page::Hidden;auto& a=s.kept.fruit;
    const auto p=a.pose.p;
    auto step=[&](double d,bool grab,bool valid=true,bool busy=false){
        Command c;c.physical=true;
        Finger& hand=c.palms[side];
        hand.valid=valid;hand.hasJoints=!controller;hand.controller=controller;hand.held=grab;
        hand.grasp.p=p-Y*d;hand.tip=hand.grasp.p;
        hand.joints.fill(hand.grasp.p);hand.joints[8]=hand.tip;
        c.itemBlocked[side]=busy;s.advance(h.world,c,1./hz);
    };
    assert(s.fruitSupport()==FruitSupport::Tray);
    step(.20,false);step(.18,first);step(.112,first);step(.049,true);step(.043,true);
    assert(a.hand==side && s.contactReport.stage==ContactStage::Held);
    step(.16,true);assert(a.hand==side && length(a.pose.p-p)>.08);
    step(.16,false);assert(a.hand<0);
    a.pose.p=p;a.settled=true;a.v={};step(.044,false);
    assert(a.hand<0 && s.contactReport.stage==ContactStage::Touch);
    step(.043,true,true,true);assert(a.hand<0 && s.contactReport.stage==ContactStage::Occupied);
    step(.043,true);assert(a.hand<0 && s.waitOpen[side]);
    step(.18,false,false);step(.045,true);assert(a.hand<0 && s.waitOpen[side]);
    step(.045,false);step(.045,true);assert(a.hand==side);
    step(.04,false,false);assert(a.hand<0);
    a.pose.p=p;a.settled=true;a.v={};step(.18,false);
    a.stowed=true;step(.055,true);assert(a.hand<0 && s.contactReport.stage==ContactStage::Stowed);
    a.stowed=false;step(.2,false);step(.2,true);step(.135,true);assert(a.hand<0);
    Model wired;ContactInk ink{wired,s.head()};ink.shape(s);
    assert(count(wired)>100);
    const auto old=count(wired);ink.fruit(a,s.contactReport);assert(count(wired)>old);
}
}
int main(){
    navigate();orbit();covered();mapRefresh();
    for(int side:{left,right})for(int hz:{20,30,60,90,120})for(bool pad:{false,true})for(bool first:{false,true})apple(side,hz,pad,first);
    std::cout<<"PASS 40 hand / controller apple encounters, open and closed approaches, obstruction, loss, neutral recovery, stowed fruit and collision outlines\n";
}
