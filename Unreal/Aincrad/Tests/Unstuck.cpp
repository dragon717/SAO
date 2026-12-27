#include "Play/Boundary.h"
#include "SupportHand.h"
#include "../Source/Aincrad/InputRecovery.h"
#include <cassert>
#include <iostream>
using namespace handtest;
int main(){
    World world;world.floors[1].z=levelRise;world.begin("safe floor",1);
    world.quad(origin+V{-10,-10,0},origin+V{10,-10,0},origin+V{10,10,0},origin+V{-10,10,0},1.);
    indexSpace(world);
    // Recreate a save at a valid point only 2 mm from the boundary.
    Session edge;edge.mode=Entry::Field;edge.page=Page::Hidden;
    edge.player.foot=origin+Y*9.998;
    xr::Boundary hint;hint.open(edge.head(),0,0,{});hint.begin(1,127,edge.head(),.2);hint.finish(1,127);
    assert(hint.recover(edge,world,{},false));
    assert(edge.feet().y<9.80 && edge.feet().y>9.63);
    for(int i=0;i<96;i++)assert(canStand(world,edge.player,edge.player.foot+heading(i*pi/48.)*.19));
    int pulls=0;
    for(int side:{0,1})for(int hz:{20,30,60,90,120}){
        Session s;s.mode=Entry::Field;s.page=Page::Arts;s.kept.coins=36;s.kept.ore=3;s.sim.health=71;s.player.yaw=.43;
        const auto safe=s.player.foot;
        s.headOffset=X*2.55;
        xr::Boundary b;
        b.open(s.head(),s.player.yaw,1.,{});
        auto centre=[&](int id){
            const auto& p=*b.ui.panel(id);
            return b.ui.plane.at(glass::point(p.x,p.y,0.));
        };
        assert(b.ui.enabledButton(127) && b.ui.enabledControl(86));
        for(int id:{86,90,127}){
            for(int eye:{-1,1}){
                const auto from=s.head()+X*(.032*eye);
                assert(b.ui.selectRay(from,unit(centre(id)-from))==id);
            }
        }
        auto p=b.ui.plane;
        b.begin(4,86,centre(86),1.3);
        b.begin(5,127,centre(127),1.3);b.finish(5,127);assert(!b.confirmed);
        b.drag(4,centre(86)+p.r.x*.09+Z*.03);
        assert(length(b.ui.plane.p-p.p-p.r.x*.09-Z*.03)<1.e-6);
        b.finish(4,127);assert(!b.confirmed);
        b.begin(2,127,centre(127),1.6);b.finish(2,127,true);assert(!b.confirmed);
        b.begin(2,127,centre(127),1.7);b.finish(2,86);assert(!b.confirmed);
        b.tip(side,centre(90)-p.r.y*.09,2.,true);
        b.tip(side,centre(90),2.03,true);
        b.tip(side,centre(90)-p.r.x*.071,2.06,true);
        assert(std::abs(dot(b.ui.plane.p-p.p,p.r.x)-.019)<.00001);
        b.tip(side,{},2.09,false);assert(!b.owner);
        b.tip(side,centre(127),2.12,true);assert(!b.confirmed);
        b.tip(side,centre(127)-p.r.y*.08,2.14,true);
        b.tip(side,centre(127),2.17,true);
        assert(b.confirmed && b.recover(s,world,safe,true));
        assert(!b.active && !b.owner && length(s.headOffset)==0. && s.player.yaw==.43);
        assert(s.mode==Entry::Field && s.page==Page::Arts && s.kept.coins==36 && s.kept.ore==3 && s.sim.health==71.);
        assert(!b.recover(s,world,safe,true));
        b.open(s.head(),0.,3.,{});s.player.foot=safe+Y*10.21;
        b.begin(8,127,centre(127),3.8);b.finish(8,127);
        assert(!b.recover(s,world,safe,true) && b.failed && b.active);
        b.begin(8,127,centre(127),3.9);b.finish(8,127);
        assert(b.recover(s,world,safe+Y*9.,true));assert(length(s.feet()-Y*9)<.00001);
        for(int sign:{-1,1})for(int depth:{-1,1}){
            xr::Loadout k;Session player;player.mode=Entry::Field;player.page=Page::Hidden;player.dominant=1-side;
            double dt=1./hz,angle=0.;V foot{},lean={.092,.105,-.06};
            const V point={side?.22:-.22,.35,.72};
            int together=0;
            for(int i=0;i<hz*2;i++){
                double t=i*dt;
                V offset=Y*(depth*.086*smooth((t-.4)/.21))+X*(sign*.105*smooth((t-.64)/.42));
                auto h=pose(side,{},Grip::Loose,point+offset).h;
                for(auto& j:h)j=foot+lean+turn(j-lean,angle);
                h[0]={NAN,NAN,NAN};
                Command c;c.headOffset=lean;c.yaw=angle;player.player.foot=origin+foot;
                k.bareHand(player,c,h,{},true,false,t+.1,dt,player.head(),false);
                k.finishDrag(player,c,dt);
                assert(std::abs(k.motion.yawDelta)<=3.5*dt+1.e-7);
                if(t>.68 && t<1.06 && std::abs(k.motion.yawDelta)>.0001 && length(c.bodyStep)>.001){
                    assert(sign*k.motion.yawDelta>0.);
                    ++together;
                }
                if(t>1.25)assert(std::abs(k.motion.yawDelta)<1.e-7);
                k.stick.rotateReference(lean,k.motion.yawDelta);
                angle+=k.motion.yawDelta;foot=foot+c.bodyStep;
                if(t>.65)assert(dot(c.bodyStep,heading(angle))*depth>0.);
            }
            assert(together>=2 && std::abs(angle-sign*.408)<.01 && foot.y*depth>1.5);
            assert(foot.x*depth*sign>.25 && heading(angle).x*sign>.3);
            GripStick quick;
            assert(sign*quick.horizontal(.10*sign,dt)>0.);
            assert(sign*quick.horizontal(.06*sign,dt)<0.);
            Command stop;k.bareHand(player,stop,{}, {},false,false,2.2,dt,player.head(),false);
            assert(!k.motion.yawDelta && !length(k.motion.delta));
            ++pulls;
        }
    }
    std::cout<<"PASS draggable boundary, cancelled exit, restore without reset, both hands and "<<pulls<<" simultaneous left/right turns while walking forwards/backwards; no continued spin\n";
}
