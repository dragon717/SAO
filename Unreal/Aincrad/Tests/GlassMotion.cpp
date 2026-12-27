#include "SliderFixture.h"
#include "Play/SpatialControls.h"
#include <cassert>
#include <iostream>
using namespace ain;
using namespace ain::play;
static const Pane& panel(const Interface& ui,int id){
    for(int i=0;i<ui.count;i++)if(ui.panels[i].id==id)return ui.panels[i];
    assert(false);return ui.panels[0];
}
int main(){
    World world;world.floors[1].z=levelRise;world.begin("glass",1);
    world.quad(origin+V{-30,-30,0},origin+V{30,-30,0},origin+V{30,30,0},origin+V{-30,30,0},1.);
    indexSpace(world);
    int moves=0,shapes=0;
    for(int hz:{30,60,90,120})for(int side:{left,right}){
        Session s;s.mode=Entry::Field;s.page=Page::Hidden;s.dominant=side;
        Interface ui;ui.draw(s);
        auto place=[&](){
            auto b=ui.display(panel(ui,5));
            return ui.plane.at(glass::point(b.x,b.y,b.lift));
        };
        const auto seed=place();
        s.act(Order::Overview);ui.draw(s);
        assert(length(place()-seed)<.002);
        assert(!ui.enabledButton(14));
        for(int k=0;k<hz*.65;k++){
            s.elapsed+=1./hz;ui.draw(s);
            auto first=ui.display(panel(ui,10)),last=ui.display(panel(ui,13));
            assert(first.opacity+.00001>=last.opacity);
            if(first.opacity<.9)assert(!ui.enabledButton(10));
            for(int j=0;j<ui.count;j++){
                const auto& ink=ui.panels[j];const auto tile=ui.display(ink);
                std::vector<glass::Vertex> v;
                int triangles=0;
                glass::build(ink,tile,[&](glass::Vertex q){
                    assert(length(q.p)<1. && q.u>0 && q.u<1 && q.v>0 && q.v<1);
                    assert(std::abs(length(q.normal)-1.)<1.e-6);
                    v.push_back(q);return int(v.size())-1;
                },[&](int a,int b,int c){
                    assert(a>=0 && b>=0 && c>=0 && std::max({a,b,c})<int(v.size()));
                    ++triangles;
                });
                if(k>hz*.54){
                    assert(triangles>0 && !v.empty());
                    if(ink.id!=5 && ink.id!=90){
                        assert(std::abs(ink.radius-.5*std::min(ink.w,ink.h))<.15);
                        const auto depth=[&](V p){return arc::unwrap(p,arc::menuRadius).y;};
                        assert(depth(v.back().p)-depth(v.front().p)>.009);
                    }
                    ++shapes;
                }
            }
        }
        const V open=place();
        s.act(Order::Appearance);ui.draw(s);
        assert(length(open-place())<1.e-6);
        s.elapsed+=.50;ui.draw(s);
        assert(ui.enabledControl(74) && !Interface::button(74));
        assert(ui.locate(ui.trackX,ui.trackY-19.)==-1 && ui.locate(ui.trackX,ui.trackY+12.)==74);
        for(int mode=0;mode<2;mode++){
            assert(ui.beginSlider(side,mode?67:0));
            assert(!ui.beginSlider(1-side));
            assert(!ui.beginMove(1-side,{}));
            double maxStretch=0;
            for(int k=0;k<=hz/2;k++){
                const double f=k*2./hz;
                const double value=mode?1.1-f*1.2:f*1.2-.1;
                const V target=mode && value>=0 && value<=1?slidertest::surfacePoint(ui,74,value):
                    ui.plane.at(glass::point(ui.trackX+(value-.5)*2.*ui.travel,ui.trackY+12,0));
                Command c;const auto from=s.head();
                assert(mode?ui.slideRay(c,from,unit(target-from)):ui.slide(c,target));
                assert(c.order==Order::TintValue && std::abs(c.parameter-sat(value))<1.e-6);
                c.bodyStep=X*(.66/hz);c.physical=true;
                const auto start=s.feet();
                s.advance(world,c,1./hz);ui.draw(s);
                assert(std::abs(s.feet().x-start.x-.66/hz)<1.e-6 && s.kept.glass.mode==GlassMode::Tint);
                const auto& knob=panel(ui,74).rail;
                assert(std::abs(knob.x-(sat(value)-.5)*2.*ui.travel)<.001);
                maxStretch=std::max(maxStretch,(knob.flat+knob.radius)/knob.radius);++moves;
            }
            assert(maxStretch>1.27);
            ui.endMove();
            for(int k=0;k<hz;k++){s.elapsed+=1./hz;ui.draw(s);}
            const auto& knob=panel(ui,74).rail;assert(!knob.active && std::abs(knob.flat-6.)<.01);
            assert(std::abs(ui.thumb-(mode?0.:1.))<.0001);
            std::vector<uint8_t> bytes;Session restored;
            assert(s.save(bytes) && restored.load(bytes) && std::abs(restored.kept.glass.amount()-ui.thumb)<.0001);
        }
        const auto before=s.serial;
        assert(ui.beginSlider(side));
        for(int i=0;i<hz;i++){
            Command held;
            assert(ui.slide(held,ui.plane.at(glass::point(ui.trackX,ui.trackY+12.,0))));
            s.advance(world,held,1./hz);ui.draw(s);
        }
        assert(s.serial==before);
        s.act(Order::Back);ui.draw(s);
        assert(!ui.sliding && ui.closing && !ui.enabledControl(74));
        V glassCentre=ui.plane.at(glass::point(ui.trackX,ui.trackY,0.));
        assert(ui.blocksRay(s.head(),unit(glassCentre-s.head())));
        const V moved=s.feet();
        for(int k=0;k<hz*.41;k++){
            s.elapsed+=1./hz;ui.draw(s);
            if(ui.closing)assert(!ui.enabledButton(5) && ui.locate(571,211)==-1);
        }
        assert(!ui.closing && ui.page==Page::Hidden && length(place()-seed-moved)<.002);
        s.act(Order::Overview);ui.draw(s);s.elapsed+=.55;ui.draw(s);
        s.act(Order::Appearance);ui.draw(s);s.elapsed+=.11;ui.draw(s);
        const auto partial=ui.display(panel(ui,74));
        s.act(Order::Back);ui.draw(s);
        const auto closing=ui.display(panel(ui,74));
        assert(std::abs(closing.x-partial.x)<.001 && std::abs(closing.w-partial.w)<.001 &&
               std::abs(closing.opacity-partial.opacity)<.001);
    }
    std::cout<<"Glass: "<<shapes<<" settled meshes, "<<moves<<" direct/ray slider samples, crystal continuity, closing and spring return passed.\n";
}
