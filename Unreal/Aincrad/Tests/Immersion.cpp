#include "Play/Pocket.h"
#include "Vision/ImmersiveArt.h"
#include <iostream>
#include <stdexcept>
#include <fstream>

using namespace ain;
using namespace ain::play;
namespace {
int tests=0;
void expect(bool ok,const char* text){++tests;if(!ok)throw std::runtime_error(text);}
void panes(){
    xr::Orbit orbit;
    const V head={.23,-.34,1.16};orbit.update(head,.7,.011,false);
    for(double yaw:{-.74,-.3,.0,.6}){
        orbit.offset=yaw;orbit.update(head,.7,.011,false);
        const Pose p=orbit.diagnostic;
        for(double x:{-.187,-.08,0.,.035,.187}){
            V pt=p.at(arc::point(x,.031,orbit.range)),result{};
            expect(orbit.contains(pt),"arc touch");
            expect(orbit.intersects(head,unit(pt-head),result)&&length(pt-result)<.0001,"curved eye ray");
            expect(std::abs(arc::unwrap(p.local(result),orbit.range).x-x)<.0001,"arc uv");
        }
    }
    V hp=orbit.health.p;
    V pinch=orbit.diagnostic.p;
    expect(orbit.begin(1,pinch,pinch),"drag begin");orbit.move(1,pinch+X*.13,head);
    orbit.update(head,.7,.011,false);
    expect(length(orbit.diagnostic.p-pinch)>.086 && length(hp-orbit.health.p)<1.e-8,"gesture pane/blood coupling");
    expect(!orbit.begin(0,pinch,pinch),"second hand stole window");
    V f=unit(orbit.health.p-head);
    expect(std::abs(std::asin(f.z)-xr::Orbit::lifeElevation)<1.e-8,"meter floating overhead");
    {
        Session game;Interface menu;
        game.mode=Entry::Field;game.page=Page::Actions;menu.draw(game);
        const Pose anchor=menu.plane;
        expect(std::abs(dot(anchor.p-game.head(),anchor.r.y)-.48)<1.e-6,"menu beyond reach");
        game.headOffset=anchor.r.y*.22+anchor.r.x*.08;
        game.elapsed+=1;menu.draw(game);
        expect(length(menu.plane.p-anchor.p)<1.e-8,"lean pushed menu away");
        const V spells=anchor.at(arc::point(-226./Interface::ppm,136.5/Interface::ppm,arc::menuRadius));
        Command tap;
        expect(menu.selectTip(spells)==10 && menu.accept(tap,10,InputType::Finger,game.elapsed)
               && tap.order==Order::Spells,"direct finger tap");
        game.page=Page::Spells;menu.draw(game);
        expect(length(menu.plane.p-anchor.p)<1.e-8,"tab jump during lean");
        game.page=Page::Hidden;menu.draw(game);
        game.page=Page::Actions;menu.draw(game);
        expect(length(menu.plane.p-anchor.p)<1.e-8,"interrupted close moved glass");
        game.page=Page::Hidden;menu.draw(game);game.elapsed+=.6;menu.draw(game);
        game.page=Page::Actions;menu.draw(game);
        expect(length(menu.plane.p-anchor.p-game.headOffset)<1.e-8,"fresh opening should recenter");
    }
    Session s;Interface ui;s.mode=Entry::Field;s.page=Page::Satchel;ui.draw(s);s.elapsed+=1.;ui.draw(s);
    for(int i=0;i<3;i++){
        V centre=xr::Pocket::centre(ui.plane,i);
        expect(xr::Pocket::locate(ui.plane,centre)==i,"wrong slot press");
        expect(xr::Pocket::project(ui.plane,s.head(),unit(centre-s.head()))==i,"wrong slot ray");
        expect(ui.selectRay(s.head(),unit(centre-s.head()))==7 && ui.selectTip(centre)==7,"surface disagrees with hit area");
    }
}
void inventory(){
    Session original;original.mode=Entry::Field;original.page=Page::Satchel;
    original.kept.fruit.stowed=true;original.kept.fruit.bites=1;original.kept.fruit.cuts[0]={.023,.014,.017};
    original.kept.ore=1;original.kept.coins=28;
    for(int j=0;j<2;j++)for(int slot=0;slot<3;slot++)for(int action=0;action<4;action++){
        Session s=original;Interface ui;ui.draw(s);s.elapsed+=1.;ui.draw(s);
        xr::Pocket bag;
        auto hand=Finger{};hand.valid=true;hand.held=true;
        V from=xr::Pocket::centre(ui.plane,slot);
        V normal=unit(s.head()-from);
        auto move=[&](double d){hand.grasp={from+normal*d,{}};hand.tip=hand.grasp.p;};
        move(.0);
        int before=bag.count(s,slot);
        expect(bag.process(s,ui,j,hand,true,false)&&bag.slot==slot,"cannot grasp slot");
        expect(!bag.process(s,ui,1-j,hand,true,false),"double reservation");
        move(.041);
        expect(bag.process(s,ui,j,hand,false,false)&&bag.progress>.1&&bag.progress<1,"partial pull");
        expect(bag.count(s,slot)==before,"debited preview");
        if(action==0 || action==1){
            hand.valid=action!=0;hand.held=false;
            expect(bag.process(s,ui,j,hand,false,action==1)&&bag.slot<0 && bag.owner<0,"loss/release cleanup");
            expect(s.kept.fruit.stowed && bag.count(s,slot)==before && s.page==Page::Satchel,"partial pull lost item");
            continue;
        }
        move(.098);
        expect(bag.process(s,ui,j,hand,false,false)&&s.page==Page::Hidden,"withdrawal");
        expect(bag.count(s,slot)==0,"item present twice");
        std::vector<uint8_t> bytes;
        expect(s.save(bytes),"save held item");
        Session next;expect(next.load(bytes),"reload held");
        expect(next.kept.coins==28 && next.kept.ore==1&&next.kept.fruit.bites==1,"changed on save");
        if(slot==0){
            expect(!s.kept.fruit.stowed&&s.kept.fruit.hand==j && length(s.kept.fruit.pose.p-hand.grasp.p)<.0001,"existing apple not transferred");
            s.page=Page::Satchel;ui.draw(s);s.elapsed+=1.;ui.draw(s);move(0);
            hand.held=false;
            expect(bag.process(s,ui,j,hand,false,true)&&s.kept.fruit.stowed&&s.kept.fruit.hand==-1,"put away apple");
            expect(s.save(bytes)&&next.load(bytes)&&next.kept.fruit.stowed&&next.kept.fruit.bites==1,"stored bite not durable");
        }else{
            expect(bag.held==slot && bag.owner==j,"no 3D item");
            hand.valid=action==2;hand.held=false;
            expect(bag.process(s,ui,j,hand,false,action==2)&&bag.count(s,slot)==before,"return unbalanced");
            expect(s.kept.ore==1 && s.kept.coins==28,"duplicated asset");
        }
    }
}
void gaze(){
    Session s;s.mode=Entry::Field;s.page=Page::Hidden;s.equipped=Tool::Spell;s.magic=4;
    Command c;c.hasRay=true;c.rayOrigin=s.head();
    c.ray=unit(V{2.12,12.4,2.1}-s.head());
    auto reticle=xr::aim(s,c,xr::Source::Selection);
    expect(reticle.valid&&reticle.contact,"missing target");
    auto h=s.trace(c.rayOrigin,c.ray,spell(s.magic).reach);
    expect(length(h.at-reticle.point)<1.e-7,"cast aim mismatch");
    s.page=Page::Actions;expect(!xr::aim(s,c,xr::Source::Finger).valid,"reticle over menu");
    World w;w.floors[1].z=108.6;w.begin("test",1);
    w.quad(origin+V{-3,-3,0},origin+V{3,-3,0},origin+V{3,4,0},origin+V{-3,4,0},1.);
    indexSpace(w);V landing;
    expect(xr::groundHit(w,s,s.head(),unit(Y*2.-s.head()),landing)&&length(landing-Y*2.)<.001,"walkable floor");
    w.box(origin+V{0,1.,1.},{1,.3,2.},1.);indexSpace(w);
    expect(!xr::groundHit(w,s,s.head(),unit(Y*2.-s.head()),landing),"pull through wall");
    for(double height:{1.09,1.65,1.88})for(double yaw:{0.,.98,pi*.5}){
        V rawHand={.17,.28,height-.39},rawEye={0,0,height},offset={-89,137,1.65-height};
        V converted=turn(rawHand,yaw)+offset;
        V recovered=turn(converted-offset,-yaw);
        V p=V{0,0,1.65}+turn(recovered-rawEye,yaw);
        expect(std::abs(p.z-1.26)<1.e-7,"added eye height twice");
    }
}
}
int main(int argc,char** argv){
    panes();inventory();gaze();
    if(argc>1){
        std::ifstream input(argv[1],std::ios::binary);
        std::vector<uint8_t> old((std::istreambuf_iterator<char>(input)),std::istreambuf_iterator<char>());
        Session restored;expect(restored.load(old),"read previous game save");
        auto foot=restored.player.foot;
        auto yaw=restored.player.yaw;
        restored.act(Order::Resume);
        std::vector<uint8_t> bytes;expect(restored.save(bytes),"re-save previous run");
        Session next;expect(next.load(bytes),"v6 migration round-trip");
        expect(length(next.player.foot-foot)<1.e-7 && std::abs(next.player.yaw-yaw)<1.e-7,"relocated player");
        expect(next.kept.ore==restored.kept.ore && next.kept.coins==restored.kept.coins &&
               next.kept.fruit.bites==restored.kept.fruit.bites && next.dominant==restored.dominant,"lost inventory or preference");
        std::cout<<"PASS legacy save -> v6: position, view angle, inventory, bites and handedness retained"<<std::endl;
    }
    std::cout<<"PASS "<<tests<<" checks: ray/tip/arc, drag, HP, pull cancellation, both hands, no duplicates, v6, food cuts, aim, walls, seated coordinates\n";
}
