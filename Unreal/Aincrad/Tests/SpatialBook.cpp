#include "Play/SpatialControls.h"
#include "Play/GlassTiles.h"
#include <cassert>
#include <iostream>
using namespace ain;
using namespace ain::play;

static int touches=0;
void targets(const Interface& ui,const Session& s){
    for(int k=0;k<ui.count;k++){
        auto& b=ui.panels[k];
        if(!Interface::control(b.id))continue;
        const double u=(b.x-800.)/ui.ppm,v=(450.-b.y)/ui.ppm;
        V pt=ui.plane.at(arc::point(u,v,arc::menuRadius));
        assert(ui.selectTip(pt)==b.id);
        for(int eye:{-1,1}){
            V from=s.head()+X*(eye*.032);
            assert(ui.selectRay(from,unit(pt-from))==b.id);
            ++touches;
        }
    }
}
int main(){
    for(double reach:{.51,.68,.86,1.06}){
        xr::Orbit orbit;const V anchor={.22,-.11,1.56};
        const double r=xr::Orbit::lifeRadius(reach);
        assert(r>reach && r>arc::menuDepth+.10);
        orbit.update(anchor,0,.02,false);
        auto initial=orbit.meter(anchor,r);
        for(double f:{-.5,0.,.5}){
            const auto edge=initial.at(arc::point(r*xr::Orbit::lifeAngle*f,0,r));
            assert(std::abs(length(flat(edge-anchor))-r)<1e-7);
            assert(std::abs(std::atan2(edge.x-anchor.x,edge.y-anchor.y)-f*xr::Orbit::lifeAngle)<1e-7);
        }
        auto base=anchor+X*.61;
        orbit.update(base,-.22,.04,false);
        assert(length(orbit.meter(base,r).p-initial.p-X*.61)<1e-7);
        orbit.drag=0;
        for(int k=0;k<120;k++){
            const double last=orbit.lifeYaw;
            orbit.update(base,1.84,1./60.,false);
            assert(std::abs(orbit.lifeYaw-last)<.041);
        }
        assert(std::abs(orbit.lifeYaw-1.84)<.03);
    }
    for(int side:{left,right})for(int hz:{30,60,90,120}){
        Session s;s.mode=Entry::Field;s.page=Page::Arts;s.dominant=side;
        Interface ui;ui.draw(s);s.elapsed+=1.;ui.draw(s);
        const auto original=ui.plane;
        assert(ui.locate(901,209)==-1);
        assert(ui.beginMove(side,s.head()+Y*.45));
        assert(!ui.beginMove(1-side,s.head()+Y*.42));
        ui.moveTo(s.head()+Y*.45+X*.081+Z*.09);
        s.elapsed+=.025;ui.draw(s);ui.endMove();
        assert(ui.plane.p.x>original.p.x+.075 && ui.plane.p.z>original.p.z+.08);
        targets(ui,s);
        V p=ui.plane.p;
        s.headOffset=Y*.16;ui.draw(s);
        assert(length(ui.plane.p-p)<.001);
        s.player.foot=s.player.foot+X*.6;ui.draw(s);
        assert(length(ui.plane.p-p-X*.6)<.001);
        s.headOffset={};
        s.sim.boar.phase=Phase::Tell;s.sim.boar.p=s.feet()+Y*3.8;
        for(int k=0;k<hz*.28;k++){s.elapsed+=1./hz;ui.draw(s);}
        assert(s.page==Page::Arts);
        for(auto panel:{Page::Arts,Page::Actions,Page::Spells,Page::Satchel,Page::Appearance}){
            s.page=panel;ui.draw(s);s.elapsed+=.82;ui.draw(s);
            // A charge must not move a book or change its hit transform.
            assert(length(ui.plane.p-p-X*.6)<1.e-7);
            const Pose shown=ui.plane;
            for(auto phase:{Phase::Graze,Phase::Tell,Phase::Rush,Phase::Recover}){
                s.sim.boar.phase=phase;
                for(int k=0;k<hz/3;k++){s.elapsed+=1./hz;ui.draw(s);}
                assert(length(ui.plane.p-shown.p)<1.e-8 && length(ui.plane.r.y-shown.r.y)<1.e-8);
            }
            targets(ui,s);
        }
        assert(ui.enabledButton(96) && ui.enabledButton(98));
        s.page=Page::Hidden;ui.draw(s);
        assert(ui.closing && !ui.enabledButton(96) && ui.locate(765,720)==-1);
        s.elapsed+=.40;ui.draw(s);
        assert(!ui.closing && ui.count==3);
        assert(ui.enabledButton(5)&&ui.enabledButton(40+s.technique)&&ui.enabledButton(20+s.magic));
        const auto crystal=ui.plane.at(glass::point(ui.panel(5)->x,ui.panel(5)->y,0.));
        s.sim.boar.phase=Phase::Graze;ui.draw(s);assert(ui.count==1 && ui.enabledButton(5));
        assert(length(crystal-ui.plane.at(glass::point(ui.panel(5)->x,ui.panel(5)->y,0.)))<1.e-8);
    }
    std::cout<<"Spatial UI: "<<touches<<" eye rays + corresponding finger taps, head lean, page retention, no combat relocation, 4 arm lengths.\n";
}
