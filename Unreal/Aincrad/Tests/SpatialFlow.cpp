#include "SupportHand.h"
#include "Play/DirectContact.h"
#include "Play/Regions.h"
#include "Play/Plants.h"
#include <cassert>
#include <cstdio>
#include <fstream>

using namespace ain;
using namespace ain::play;
using namespace handtest;
namespace {
const Pane& pane(const Interface& ui,int id){
    for(int i=0;i<ui.count;i++)if(ui.panels[i].id==id)return ui.panels[i];
    assert(false);return ui.panels[0];
}
void direct(){
    assert(!xr::reaching(pose(left,{},Grip::Fist).h));
    assert(!xr::reaching(pose(left,{},Grip::Pinch).h));
    int trials=0;
    for(int side:{left,right})for(int hz:{30,60,90,120})for(auto grip:{Grip::Point,Grip::Open}){
        assert(xr::reaching(pose(side,{},grip).h));
        Session s;Interface ui;
        s.mode=Entry::Field;s.page=Page::Actions;s.dominant=side;
        ui.draw(s);s.elapsed=1.;ui.draw(s);
        const auto& button=pane(ui,17);
        xr::DirectContact finger;
        double time=1.;
        auto reach=[&](const Pane& b,double z,bool allowed=true){
            auto at=ui.plane.at(glass::point(b.x,b.y,z));
            return finger.sample(ui,at,time+=1./hz,allowed);
        };
        assert(reach(button,.085).focus==-1);
        auto near=reach(button,.036);
        assert(near.focus==17 && near.press==-1 && !near.captured);
        auto press=reach(button,.008);
        assert(press.press==17 && press.captured);
        assert(reach(button,-.015).press==-1);
        for(int k=0;k<hz;k++)assert(reach(button,.0).press==-1);
        const auto other=pane(ui,16);
        assert(reach(other,.003).press==-1);
        assert(reach(other,.07).press==-1);
        assert(reach(other,-.044).press==16); // crossed both faces in one sample
        finger.cancel();assert(reach(button,.002).press==-1);
        reach(button,.10);assert(reach(button,.0,false).press==-1);
        assert(reach(button,.0).press==-1);
        reach(button,.08);assert(reach(button,.004).press==17);
        Command hit;
        assert(ui.accept(hit,17,InputType::Finger,s.elapsed));
        assert(!ui.accept(hit,17,InputType::SpatialTap,s.elapsed+.01));
        s.act(hit.order);s.elapsed+=.03;ui.draw(s);s.elapsed+=.9;ui.draw(s);
        assert(reach(pane(ui,100),.002).press==-1);
        assert(ui.enabledButton(100));
        auto start=pane(ui,100);hit={};
        assert(ui.accept(hit,100,InputType::Controller,s.elapsed));
        s.act(hit.order);ui.draw(s);s.elapsed+=.6;ui.draw(s);
        assert(ui.page==Page::Hidden && ui.windows.gm.open);
        for(int tab=0;tab<3;tab++){
            assert(ui.adjust(103+tab));ui.draw(s);
            for(int i=0;i<ui.count;i++){
                auto p=ui.panels[i];
                if(!Interface::control(p.id))continue;
                assert(ui.locate(ArmWindows::layer(p.id),p.x,p.y)==p.id);
                auto at=ui.position(p.id,p.x,p.y);
                assert(ui.selectTip(at)==p.id);
                for(int eye:{-1,1}){
                    auto from=s.head()+X*(.032*eye);
                    assert(ui.selectRay(from,unit(at-from))==p.id);
                }
                for(int k=0;k<ui.count;k++){
                    auto q=ui.panels[k];if(p.id==q.id || ArmWindows::layer(p.id)!=ArmWindows::layer(q.id))continue;
                    if(ArmWindows::houses(q.id,p.id)){
                        assert(!Interface::control(q.id) && q.hit(p.x,p.y));
                    }else assert(!q.hit(p.x,p.y));
                }
            }
            for(int j=0;j<60;j++)assert(ui.adjust(106));
            if(tab==0)assert(ui.settings.blur==0.);
            if(tab==1)assert(ui.settings.reach==.36);
            if(tab==2)assert(ui.settings.duration==.8 && ui.enabledButton(120) && !ui.panel(122) && !ui.panel(108));
            assert(ui.adjust(102));
            assert(ui.settings.reach==.48 && ui.settings.duration==2.35 && ui.settings.blur==3.);
        }
        assert(ui.adjust(104));ui.draw(s);
        const bool bones=ui.settings.bones;
        assert(ui.adjust(117) && ui.settings.bones==bones);
        assert(ui.adjust(116) && ui.settings.bones!=bones && ui.settings.diagnostics);
        assert(ui.adjust(119) && !ui.settings.direct);
        assert(ui.enabledButton(101) && ui.accept(hit,101,InputType::SpatialTap,s.elapsed));
        s.act(hit.order);ui.draw(s);s.elapsed+=.9;ui.draw(s);
        assert(pane(ui,100).x==start.x);
        ++trials;
    }
    printf("PASS %d open-hand/point approaches, contact, hold, page change, withdrawal, re-entry, GM, two-eye rays\n",trials);
}
void arrival(){
    std::ifstream file("LocalProof/Stream/Field.regions",std::ios::binary|std::ios::ate);
    Regions regions;
    assert(regions.open(file.tellg(),[&](uint64_t off,void* out,size_t n){
        return bool(file.seekg(off).read((char*)out,n));
    }));
    Session base;base.kept.coins=43;
    EntryReveal wave;
    wave.confirm(base.player.foot);
    assert(wave.radius()==.32 && wave.distance(base.player.foot)==0.);
    const auto at=wave.atFoot;
    wave.ready=true;
    for(int j=0;j<180;j++){
        const auto r=wave.radius();
        wave.advance(1./90.);
        assert(wave.radius()>r && length(wave.atFoot-at)<1.e-8);
        assert(std::abs(wave.distance(at+Z*5.)-1.60)<.0001);
        for(int angle=0;angle<8;angle++)
            assert(std::abs(wave.distance(at+heading(angle*pi/4)*r)-r)<.0001);
    }
    World world;assert(regions.collision(world,base.player.foot));
    auto add=[](int,bool,const auto&){};auto drop=[](int){};
    assert(regions.tick(base.head()+origin,Y,.011,add,drop,0) && !regions.viewReady());
    int batches=0;
    while(!regions.viewReady()){
        assert(++batches<300 && regions.tick(base.head()+origin,Y,.011,add,drop,8500));
    }
    assert(batches>1);
    std::vector<uint8_t> bytes;assert(base.save(bytes));
    for(int saved:{0,1})for(int hz:{30,60,90,120}){
        Session s;if(saved)assert(s.load(bytes));
        s.arrival.enabled=true;
        Interface ui;ui.draw(s);s.elapsed+=1.;ui.draw(s);
        assert(ui.enabledButton(3) && ui.enabledButton(19));
        auto button=pane(ui,3);
        assert(ui.selectTip(ui.plane.at(glass::point(button.x,button.y,0)))==3);
        Command c;
        assert(ui.accept(c,3,InputType::Finger,s.elapsed));
        s.advance(world,c,1./hz);assert(s.mode==Entry::Starting);
        const auto events=s.serial;
        c.order=Order::Enter;
        for(int k=0;k<hz*8;k++)s.advance(world,c,1./hz);
        assert(s.mode==Entry::Starting && s.arrival.phase==.38 && s.serial==events);
        c.tracked=false;s.advance(world,c,.1);assert(s.arrival.phase==.38);
        c={};s.advance(world,c,.02);
        s.arrival.ready=true;
        for(int k=0;k<2*hz;k++)s.advance(world,c,1./hz);
        assert(s.mode==Entry::Field && s.arrival.sky()==1.);
        if(saved)assert(s.kept.coins==43);
        s.act(Order::Leave);
        assert(s.mode==Entry::Paused && !s.arrival.ready && !s.arrival.phase);
        s.act(Order::Resume);assert(s.mode==Entry::Starting);
    }
    printf("PASS %d streaming batches, fresh/resume, 8-second delayed load, interrupted tracking, retry and single reveal\n",batches);
}
void feedback(){
    Session s;Interface ui;
    s.mode=Entry::Field;s.page=Page::Hidden;s.gmOpen=true;
    ui.draw(s);s.elapsed+=1.;ui.draw(s);
    auto sample=[&](bool over,bool held){
        s.elapsed+=1./90.;ui.beginInput();
        ui.changeFocus(over?107:-1,s.elapsed);
        if(held)ui.hold(107);
        ui.draw(s);
        return pane(ui,107);
    };
    const auto idle=sample(false,false);
    Pane hover,pressed,rest;
    for(int i=0;i<14;i++)hover=sample(true,false);
    assert(hover.hot==1. && glass::depth(hover)>glass::depth(idle));
    for(int i=0;i<100;i++)pressed=sample(true,true);
    assert(pressed.press==1. && glass::depth(pressed)<glass::depth(idle));
    bool bounced=false;
    for(int i=0;i<44;i++){
        rest=sample(false,false);
        bounced|=rest.press<-.07;
        assert(rest.x==idle.x && rest.y==idle.y && rest.w==idle.w && rest.h==idle.h);
    }
    assert(bounced && !ui.feedbackMoving && rest.press==0 && rest.hot==0.);
    sample(true,true);ui.cancelFeedback();rest=sample(false,false);
    assert(rest.hot==0 && rest.press==0.);
    puts("PASS distinct approach / sustained pressure / release / spring / cancellation, fixed hit area");
}
void realFiles(const char* file){
    std::ifstream src("LocalProof/Stream/Plants.bin",std::ios::binary);
    std::vector<uint8_t> data(std::istreambuf_iterator<char>(src),{});
    ain::plants::Placements plants;
    assert(plants.load(data.data(),data.size()) && !plants.items.empty());
    assert(!plants.load(data.data(),data.size()-1));
    printf("PASS plant format: %zu entries / %zu bytes, truncated input rejected\n",plants.items.size(),data.size());
    if(!file)return;
    std::ifstream input(file,std::ios::binary);
    data.assign(std::istreambuf_iterator<char>(input),{});
    Session s;assert(s.load(data) && s.mode==Entry::Paused);
    const auto pos=s.feet();const int money=s.kept.coins,ore=s.kept.ore;
    s.arrival.enabled=true;
    s.act(Order::Resume);s.arrival.ready=true;
    for(int n=0;n<400 && s.mode!=Entry::Field;n++)s.advance(World{},Command{},1./90.);
    assert(s.mode==Entry::Field && length(s.feet()-pos)<1.e-6 && s.kept.coins==money && s.kept.ore==ore);
    const auto at=s.arrival.atFoot;
    assert(length(at-s.player.foot)<1.e-6);
    std::vector<uint8_t> saved;assert(s.save(saved));
    Session again;assert(again.load(saved) && length(again.feet()-pos)<1.e-6);
    puts("PASS actual saved journey: resume through grounded entry, position, currency, ore, v6 roundtrip");
}
void guide(){
    using G=GripGuide::Cue;
    for(int side:{left,right})for(int hz:{20,30,60,90,120}){
        GripGuide g;GripStick stick;double now=0.;
        auto step=[&](bool tracked,bool loose,V push={},double walked=0.){
            auto hand=pose(side,{},loose?Grip::Loose:Grip::Open,V{.16,.29,.73}+push);
            hand.h[0]={NAN,NAN,NAN};
            const auto fingers=tracked?FingerGrip::read(hand.h):FingerGrip{};
            now+=1./hz;
            stick.sample(fingers,{},side,now,0.,true,false,{},false);
            g.sample(side,now,fingers,stick,walked);
        };
        step(false,false);assert(g.step()==1 && g.cue==G::FindHand);
        step(true,false);assert(g.cue==G::Recognised);
        for(int k=0;k<hz;k++)step(true,false,{},.12);
        assert(g.step()==2 && g.cue==G::LooseGrip);
        step(true,true);assert(g.cue==G::Gripped);
        for(int k=0;k<hz*.19;k++)step(true,true);
        assert(g.cue==G::Calibrating && g.progress>0);
        for(int k=0;k<hz*.15;k++)step(true,true);
        assert(g.cue==G::Calibrated && stick.ready);
        for(int k=0;k<hz;k++)step(true,true,{},.3);
        assert(g.cue==G::Push && !g.done);
        for(int k=0;k<hz;k++)step(true,true,X*.09);
        assert(g.cue==G::Blocked && !g.done);
        for(int k=0;k<hz*.12;k++)step(true,true,X*.09,.7/hz);
        assert(g.done && g.cue==G::Moved);
        for(int k=0;k<hz*3;k++)step(true,true);
        assert(g.step()==0);
        g.sample(1-side,now,{},stick,0.);assert(g.step()==1);
        g.reset(side);stick.release();
        int seen=0;
        for(int k=0;k<hz*2;k++){
            step(true,true,k>hz*.31?X*.09:V{},.8/hz);
            seen|=1<<g.step();
        }
        assert(g.done && (seen&30)==30);
    }
    puts("PASS four distinct steps, low five-finger grip without wrist/forearm, blocked travel, both hands, 20/30/60/90/120 Hz");
}
}
int main(int argc,char** argv){direct();arrival();guide();feedback();realFiles(argc>1?argv[1]:nullptr);}
