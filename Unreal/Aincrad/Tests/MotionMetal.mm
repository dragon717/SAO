// Drive production Core Graphics, mesh, patch publication and Metal upload
// from a fixed input trace. The test camera and the depth/ID copies match
// SpatialMetal. Never use the Mac frame times to infer headset comfort.
#define SAO_ENTRY_REEL 1
#include "SpatialMetal.mm"
#include "Play/Pocket.h"
#include <chrono>
#include <numeric>
#if defined(SAO_INK_REFERENCE)
#include "MotionReference.h"
#else
struct Printer {
    InkPlan plan;
    glass::Atlas atlas;
    ain::display::InkMap patch;
    uint64_t lastShape=0;
    int shapes=0;
    void update(Test& test,SAOSurface::Frame& frame,const Interface& ui,const Session& game){
        auto key=glass::geometryKey(ui);
        if(!frame.mesh || key!=lastShape){
            frame.mesh=glass::surface(ui);lastShape=key;shapes++;
        }
        atlas.update(plan,ui,game,2048,1152,[&](SAOSurface::Ink& ink,InkArea area){
            auto& map=area.whole()?test.map:patch;
            if(!area.whole())map.prepare(2048,1152,true,area);
            map.typeset(ui,game,true);
            map.exportBGRA(ink.bgra);map.exportMask(ink.letters);
        });
        frame.ink=atlas.base;frame.patches=atlas.changes;
        glass::setTint(frame,game.kept.glass);
    }
};
#endif
namespace {
struct Trace {
    Test test;Printer printer;
    Session game;
    Interface ui;
    xr::Pocket bag;
    SAOSurface::Frame frame;
    int steps=0,errors=0;
    std::vector<double> cpu,gpu;
    void step(int id,bool held=false,bool skip=false){
        @autoreleasepool {
            auto now=std::chrono::steady_clock::now();
            game.elapsed+=1./90.;
            ui.beginInput();ui.changeFocus(-1,game.elapsed);
            if(id>=0){ui.changeFocus(id,game.elapsed);if(held)ui.hold(id);}
            ui.draw(game);bag.sync(ui,game);test.camera(ui,game);
            printer.update(test,frame,ui,game);
            double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-now).count();
            if(!skip){
                double before=test.gpuTime;
                test.render(frame);
                gpu.push_back((test.gpuTime-before)*1000.);
            }
            cpu.push_back(ms);steps++;
        }
    }
    // A reference redraw is intentionally outside the timing and counters.
    void check(const char* name){
#if !defined(SAO_INK_REFERENCE)
        @autoreleasepool {
            test.map.typeset(ui,game,true);
            Pixels expected;test.map.exportBGRA(expected);
            auto verify=[&](id<MTLTexture> texture,const Pixels& data,int bpp){
                Pixels out(data.size());
                [texture getBytes:out.data() bytesPerRow:2048*bpp fromRegion:MTLRegionMake2D(0,0,2048,1152) mipmapLevel:0];
                size_t mismatch=0,first=out.size(),large=0;
                int maxDiff=0;
                for(size_t k=0;k<out.size();k++){
                    int diff=std::abs(int(data[k])-int(out[k]));
                    if(diff){
                        ++mismatch;first=std::min(first,k);maxDiff=std::max(maxDiff,diff);
                        if(diff>2)++large;
                    }
                }
                if(mismatch)printf("diff %s bpp=%d n=%zu over2=%zu max=%d first=%zu,%zu\n",name,bpp,mismatch,large,maxDiff,first/bpp%2048,first/bpp/2048);
                if(mismatch)errors++;
            };
            verify(test.renderer.ink,expected,4);
            verify(test.renderer.letters,test.map.letters,1);
        }
#else
        (void)name;
#endif
    }
    static double mean(const std::vector<double>& v){
        return std::accumulate(v.begin(),v.end(),0.)/std::max<size_t>(1,v.size());
    }
    static double p95(std::vector<double> v){
        std::sort(v.begin(),v.end());return v.empty()?0.:v[v.size()*95/100];
    }
    void report(const char* name){
        auto& p=printer.plan;
#if defined(SAO_INK_REFERENCE)
        const int masks=p.full;const auto maskBytes=p.pixels;
#else
        const int masks=p.maskUploads;const auto maskBytes=p.maskPixels;p.maskUploads=0;p.maskPixels=0;
#endif
        printf("%s ticks=%d draws=%d full=%d patch=%d uploads=%d bytes=%llu surfaces=%d cpu=%.5f p95CPU=%.5f gpu=%.5f p95GPU=%.5f\n",
            name,steps,test.count*2,p.full,p.patches,p.full+p.patches+masks,(unsigned long long)(p.pixels*4+maskBytes),printer.shapes,
            mean(cpu),p95(cpu),mean(gpu),p95(gpu));
        cpu.clear();gpu.clear();steps=0;test.count=0;test.gpuTime=0;
        p.full=p.patches=printer.shapes=0;p.pixels=0;fflush(stdout);
    }
    void run(){
        auto many=[&](int n,int hit=-1){for(int k=0;k<n;k++)step(hit);};
        game.mode=Entry::Field;game.arrival.enabled=true;game.page=Page::Spells;
        game.kept.ore=2;game.kept.coins=27;game.kept.fruit.stowed=true;
        many(90);report("warm");
        many(getenv("SAO_SHORT_CHECK")?5:900);assert(!printer.plan.full && !printer.plan.patches && !printer.shapes);
        report("idle");
        for(int i=0;i<3;i++){
            many(20,10+i);check("tabs-in");
            many(17);check("tabs-rest");
        }
        for(int i=0;i<8;i++)many(3,10+i%3);
        many(28);check("tabs-final");report("tabs");
        for(int k=0;k<2;k++){
            game.page=k?Page::Arts:Page::Spells;
            many(32);
            for(int j=0;j<(k?9:10);j++)many(5,(k?40:20)+j);
            many(20,k?42:27);check("skill");
            many(24);check("skill-rest");
        }
        report("sweep");
        for(int i=0;i<9;i++){game.page=i%3==0?Page::Arts:i%3==1?Page::Satchel:Page::Spells;many(8,10+i%3);}
        many(50);check("reversed");report("pages");
        game.page=Page::Satchel;many(55);
        auto at=xr::Pocket::centre(ui.plane,1);auto dir=unit(game.head()-at);
        Finger hand;hand.valid=true;hand.grasp.p=hand.tip=at;
        for(int i=0;i<90;i++){
            if(i==12)hand.held=true;
            hand.grasp.p=at+dir*(.07*smooth((i-12)/28.));hand.tip=hand.grasp.p;
            if(i==44)hand.held=false;
            if(i<=44)bag.process(game,ui,left,hand,i==12,i==44);
            step(-1);
            if(i==8 || i==12 || i==30 || i==45 || i==89)check("satchel");
        }
        report("bag");
        game.page=Page::Appearance;many(56);
        for(int i=0;i<18;i++){if(i==0 || i==8){game.kept.glass.mode=GlassMode::Tint;game.kept.glass.hue=i?.5:.25;++game.kept.revision;}step(i<8?67:69);}
        many(20);check("swatch");
        for(int i=0;i<34;i++)step(i%2==0?67:68,i%3==1);
        many(38);check("swatch-rest");report("palette");
#if !defined(SAO_INK_REFERENCE)
        const auto start=printer.plan.full;
        for(int j=0;j<91;j++){
            game.kept.glass.strength=.08+.75*smooth(j/90.);
            ++game.kept.revision;step(74,true);
        }
        many(24);check("tint-slider");assert(printer.plan.full==start);
        report("slider");
        game.page=Page::Spells;many(64);
        for(int k=0;k<34;k++)step(k<10?20:k<20?11:23,false,true);
        step(23);check("skipped");
        many(32);check("skipped-rest");
        auto lastMesh=frame.mesh;auto lastInk=frame.ink;auto lastParts=frame.patches;
        many(35);
        assert(lastMesh==frame.mesh && lastInk==frame.ink && lastParts==frame.patches);
        report("recovery");
        game.sim.boar.phase=Phase::Approach;game.page=Page::Hidden;many(32);
        const auto old=frame.ink;game.act(Order::Swap);step(-1);check("handedness");
        assert(old!=frame.ink);
        report("swap");
        game.sim.boar.phase=Phase::Graze;
        game.kept.fruit=Apple{};game.act(Order::Map);many(40);
        check("map-open");report("map-open");
        many(getenv("SAO_SHORT_CHECK")?5:900);
        assert(!printer.plan.full && !printer.plan.patches && !printer.shapes);
        report("map-idle");
        ui.chart.focus(LiveMap::Fruit);step(-1);check("map-focus");
        for(int i=0;i<90;i++){
            game.kept.witness.x+=.014;game.player.yaw+=.003;step(-1);
        }
        check("map-walk");
        ui.chart.overview();step(-1);check("map-floor");
        ui.chart.nearMe();step(-1);check("map-reset");
        assert(!printer.plan.full);report("map-updates");
        game.act(Order::GM);ui.gmTab=3;many(15);check("gm-open");
        assert(ui.adjust(50));step(-1);check("gm-on");
        game.contactReport.stage=ContactStage::Touch;game.contactReport.side=right;
        step(-1);check("gm-touch");
        game.kept.fruit.hand=right;game.kept.fruit.pose.p.z+=.17;
        step(-1);check("gm-held");
        game.kept.fruit.hand=-1;game.kept.fruit.stowed=true;
        step(-1);check("gm-stored");
        assert(ui.adjust(103));step(-1);check("gm-glass");
        const auto id=121;
        assert(ui.beginSlider(right,0,id));
        for(int i=0;i<=30;i++){
            Command c;const auto& rail=*ui.panel(id);
            ui.slideX(c,rail.x+rail.rail.half*(i/15.-1.));step(id,true);
        }
        ui.endMove();many(25);check("gm-rail");report("gm-changes");
        const auto* handle=ui.panel(53);
        const V from=ui.position(53,handle->x,handle->y)-ui.windows.base;
        assert(ui.beginMove(right,from,0,53));
        for(int i=1;i<=50;i++){ui.moveTo(turn(from,i*.005));step(-1);}
        ui.endMove();many(24);check("gm-drag");
        assert(!printer.plan.full && !printer.plan.patches);
        report("gm-drag");
        many(getenv("SAO_SHORT_CHECK")?5:900);
        assert(!printer.plan.full && !printer.plan.patches && !printer.shapes);report("gm-idle");
#endif
        printf("comparison failures %d\n",errors);fflush(stdout);assert(!errors);
    }
};
}
int main(int argc,char** argv){@autoreleasepool {
    assert(argc>=3);
    auto trace=std::make_unique<Trace>();
    trace->test.start(argv[1],argv[2]);trace->run();
}}
