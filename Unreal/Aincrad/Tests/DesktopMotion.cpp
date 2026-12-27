#include "Play/InkPlan.h"
#include <cassert>
#include <iostream>

using namespace ain;
using namespace ain::play;
static_assert(!SAO_SPATIAL_UI);
int main(){
    int samples=0;
    for(int hz:{30,60,90,120})for(double yaw:{-.72,0.,.32,1.15})for(double lean:{-.14,.0,.20}){
        Session s;Interface ui;World world;InkPlan plan;
        s.mode=Entry::Field;s.page=Page::Appearance;s.player.yaw=yaw;
        ui.draw(s);s.elapsed+=.9;ui.draw(s);
        auto panel=[&](int id){
            for(int i=0;i<ui.count;i++)if(ui.panels[i].id==id)return ui.panels[i];
            assert(false);return Pane{};
        };
        const auto initial=panel(74);
        const auto eye=s.head()+ui.plane.r.x*lean;
        auto ray=[&](double x,double y){
            const V dest=ui.plane.at({(x-800.)/ui.ppm,0,(450.-y)/ui.ppm});
            return unit(dest-eye);
        };
        const auto bad=ray(initial.x,initial.y-22);
        Command refused;
        assert(ui.selectRay(eye,bad)!=74 && !ui.pointerSlider(refused,eye,bad,true,true));
        const int frames=hz/2;
        for(int j=0;j<=frames;j++){
            double p=j*1.8/frames;
            const auto dir=ray(initial.x+initial.rail.half*(2.*p-1.),initial.y+initial.rail.y);
            Command c;
            if(j==0)assert(ui.selectRay(eye,dir)==74);
            assert(ui.pointerSlider(c,eye,dir,j==0,true));
            assert(c.order==Order::TintValue && std::abs(c.parameter-sat(p))<1.e-7);
            s.advance(world,c,1./hz);ui.draw(s);
            auto control=panel(74);
            assert(control.x==initial.x && control.y==initial.y && control.w==initial.w);
            assert(control.rail.active && control.rail.y==initial.rail.y);
            assert(std::abs(control.rail.x-initial.rail.half*(2.*sat(p)-1.))<1.e-5);
            ++samples;
        }
        const auto out=ray(initial.x-initial.rail.half*1.41,initial.y+initial.rail.y);
        Command outside;assert(ui.pointerSlider(outside,eye,out,false,true) && outside.parameter==0.);
        Command done;assert(!ui.pointerSlider(done,eye,out,false,false) && !ui.pointerOnRail);
        Command again;
        assert(ui.pointerSlider(again,eye,ray(initial.x,initial.y+initial.rail.y),true,true));
        s.page=Page::Spells;ui.draw(s);assert(!ui.pointerOnRail);
        s.elapsed+=.9;ui.draw(s);
        for(int j=0;j<2*hz;j++){
            int id=j<hz?20+(j*10/hz):-1;
            ui.changeFocus(id,s.elapsed);
            s.elapsed+=1./hz;ui.draw(s);
            plan.update(ui,s,1600,900,false,[&](InkArea a){
                if(!a.whole())assert(a.w*a.h<1600*900/20);
            });
        }
        assert(plan.full==1 && plan.patches>12 && ui.lastFocus==-1);
        int before=plan.patches;
        for(int i=0;i<10*hz;i++){
            s.elapsed+=1./hz;ui.draw(s);
            plan.update(ui,s,1600,900,false,[](InkArea){assert(false);});
        }
        assert(plan.patches==before && plan.full==1);
        s.act(Order::Map);s.act(Order::GM);ui.draw(s);
        assert(s.toolsOpen() && !ui.ready(32) && ui.ready(53) && ui.ready(93) && ui.ready(56));
        const auto held=panel(53);
        const V at=ui.position(53,held.x,held.y);
        const auto source=s.head()+X*lean;
        auto cast=unit(at-source);
        V q;
        assert(ui.selectRay(source,cast)==53 && ui.projectRay(ArmWindows::GM,source,cast,q));
        assert(ui.windows.begin(53,ui.frameFor(53).at(q)-ui.windows.base));
        assert(ui.windows.drag(turn(at-ui.windows.base,.133)-Z*.013));
        ui.windows.moving=ArmWindows::Book;
        s.elapsed+=.1;ui.draw(s);
        assert(!ui.ready(36));
        assert(length(at-ui.position(53,held.x,held.y))>.04);
        auto close=panel(56);
        cast=unit(ui.position(56,close.x,close.y)-source);assert(ui.selectRay(source,cast)==56);
        Command hide;
        assert(ui.accept(hide,56,InputType::Desktop,s.elapsed));s.act(hide.order);
        s.elapsed+=.2;ui.draw(s);assert(!ui.ready(56) && ui.ready(39) && s.mapOpen);
        auto map=panel(39);
        cast=unit(ui.position(39,map.x+map.rail.half*.5,map.y+map.rail.y)-source);
        Command zoom;
        assert(ui.pointerSlider(zoom,source,cast,true,true));
        assert(std::abs(ui.chart.zoom()-.75)<1.e-6 && zoom.order==Order::None);
        ui.pointerSlider(zoom,source,cast,false,false);
    }
    std::cout<<"PASS "<<samples<<" desktop rail samples at 12 views x 4 rates, off-edge, release, page interruption, sweep idle, drag, independent closure and curved map zoom\n";
}
