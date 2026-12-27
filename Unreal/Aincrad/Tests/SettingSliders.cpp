#include "Play/DirectContact.h"
#include "SliderFixture.h"
#include "Play/RailHit.h"
#include <cassert>
#include <cmath>
#include <cstdio>
using namespace ain;
using namespace ain::play;

int main(){
    World world;world.floors[1].z=levelRise;world.begin("controls",1);
    world.quad(origin+V{-18,-18,0},origin+V{18,-18,0},origin+V{18,18,0},origin+V{-18,18,0},1.);
    indexSpace(world);
    int controls=0,samples=0;
    for(int hand:{left,right})for(int tab=-1;tab<3;tab++){
        Session s;Interface ui;
        s.mode=Entry::Field;s.page=tab<0?Page::Appearance:Page::Hidden;s.gmOpen=tab>=0;
        ui.gmTab=std::max(0,tab);s.dominant=1-hand;ui.draw(s);s.elapsed+=1.;ui.draw(s);
        const int expected=tab==0?5:tab==2?1:2;
        assert(ui.count<=int(ui.panels.size()));
        for(int row=0;row<expected;row++){
            const int id=tab<0?(row?76:74):121+row;
            const int minus=tab<0?(row?77:73):106+2*row,plus=tab<0?(row?78:75):107+2*row;
            assert(ui.enabledControl(id) && !ui.enabledButton(id));
            assert(ui.enabledButton(minus) && ui.enabledButton(plus));
            assert(ui.panel(id)->rail.half>0 && !ui.panel(99));
            const auto rail=*ui.panel(id);
            const double half=ui.lengthToEnd(rail),y=rail.y+ui.railOffset(id);
            const auto layer=ArmWindows::layer(id);
            assert(ui.locate(layer,rail.x,y)==id && ui.locate(layer,rail.x,y-20)==id);
            for(int input=0;input<3;input++){
                const auto anchor=ui.frame(layer);
                auto point=[&](double fraction){return ui.position(id,rail.x+half*(2*fraction-1.),y);};
                assert(ui.selectTip(point(.5))==id);
                assert(ui.selectRay(s.head(),unit(point(.5)-s.head()))==id);
                assert(ui.beginSlider(hand,input+1,id));
                assert(!ui.beginSlider(1-hand,9,id));
                V device={.12,.32,1.1};
                if(input==2){
                    Command c;assert(ui.slide(c,point(0.)));assert(ui.slideDevice(c,device));
                    s.advance(world,c,.016);ui.draw(s);
                }
                for(int n=0;n<=20;n++){
                    const double pct=n/20.;
                    Command c;
                    if(input==0)assert(ui.slide(c,point(pct)));
                    if(input==1){
                        const auto raised=slidertest::surfacePoint(ui,id,pct);
                        assert(ui.slideRay(c,s.head(),unit(raised-s.head())));
                    }
                    if(input==2)assert(ui.slideDevice(c,device+anchor.r.x*(pct*half*2./rail.density())));
                    s.advance(world,c,.016);ui.draw(s);
                    const double expect=id==74?.00001:ui.range(id).quantum/(ui.range(id).hi-ui.range(id).lo)*.51;
                    assert(std::abs(ui.level(id)-pct)<=expect+.00001);
                    const auto& knob=ui.panel(id)->rail;
                    assert(std::abs(knob.x-half*(ui.level(id)*2.-1.))<.0001);
                    assert(std::abs(rail.y+knob.y-y)<.0001 && knob.active);
                    assert(length(ui.frame(layer).p-anchor.p)<.00001);
                    assert(length(s.feet())<1.e-5);
                    const V centre=slidertest::surfacePoint(ui,id,ui.level(id));
                    const auto& host=*ui.panel(id);
                    for(double lean:{-.25,0.,.25})for(double eye:{-.032,.032}){
                        const V camera=s.head()+X*(lean+eye)+Z*(lean*.45);
                        const V direction=unit(centre-camera);
                        V pixel;
                        assert(glass::railHit(host,ui.display(host),ui.settings,ui.frame(layer).local(camera),
                                              ui.frame(layer).r.local(direction),pixel));
                        assert(std::abs(pixel.x-host.x-knob.x)<.001);
                        assert(std::abs(pixel.y-host.y-knob.y)<.001);
                        assert(ui.selectRay(camera,direction)==id);
                    }
                    ++samples;
                }
                ui.endMove();ui.draw(s);
                assert(!ui.sliding && ui.activeTrack<0 && ui.level(id)>.999);
            }
            auto hit=[&](int n){
                Command c;
                if(id==74)assert(ui.accept(c,n,InputType::SpatialTap,s.elapsed));
                else assert(ui.adjust(n));
                s.advance(world,c,.016);ui.draw(s);
            };
            hit(minus);assert(ui.level(id)<1.);
            hit(plus);assert(ui.level(id)>.999);
            assert(ui.beginSlider(hand,99,id));
            s.act(Order::Back);ui.draw(s);
            assert(!ui.sliding && ui.mover==-1 && !ui.movingTouch);
            s.elapsed+=1.;ui.draw(s);
            s.page=tab<0?Page::Appearance:Page::Hidden;s.gmOpen=tab>=0;ui.draw(s);
            s.elapsed+=1.;ui.draw(s);++controls;
        }
    }
    std::printf("PASS %d settings rows x hands, %d tip/ray/pinch drag samples, six views per thumb, +/- and cancellation\n",controls,samples);
}
