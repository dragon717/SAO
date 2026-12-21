#include "People/Resident.h"
#include <cassert>
#include <limits>
#include <fstream>
#include <iomanip>
#include <iostream>
using namespace ain;
using namespace ain::play;
using namespace ain::wear;

static World floorWorld(){
    World w;w.floors[1].z=levelRise;w.begin("flat",1);
    w.quad(origin+V{-50,-50,0},origin+V{50,-50,0},origin+V{50,50,0},origin+V{-50,50,0},1.);
    indexSpace(w);return w;
}
static void combat(){
    const World w=floorWorld();
    for(int hz:{30,60,90,120})for(int kind:{0,1,2})for(int flank:{0,1})for(int shield:{0,1}){
        Session s;s.mode=Entry::Field;s.page=Page::Hidden;s.tryWardrobe=true;
        s.clothing.layer=Layer(kind);
        s.sim.boar.phase=Phase::Rush;s.sim.boar.p={0,1.51,0};s.sim.boar.timer=.35;
        s.sim.boar.facing=-Y;s.kept.fruit.stowed=true;
        s.player.yaw=flank?pi*.5:0.;
        Command c;c.physical=true;c.guard=shield;
        for(int k=0;k<hz*.83;k++)s.advance(w,c,1./hz);
        bool caught=shield&&!flank;
        double expected=23.;
        if(caught)expected=3.;
        else if(kind&&flank)expected*=(1.-.295);
        else if(kind)expected*=1.-.85*(kind==1?.295:.571);
        assert(std::abs(100.-s.sim.health-expected)<1.e-7);
        assert(std::abs(s.lastArmourHit.received+s.lastArmourHit.blocked-23.)<.00001);
        assert(std::abs(length(s.feet())-(caught?.21:1.42))<.002);
        if(hz==60)std::cout<<std::setprecision(7)<<"ram layer="<<kind<<" side="<<flank<<" guard="<<shield
                <<" loss="<<100.-s.sim.health<<" travel="<<length(s.feet())<<'\n';
    }
    for(auto t:{Strike::Cut,Strike::Point,Strike::Blunt}){
        Harness h{Layer::Plate};
        auto chest=protect(h,Zone::Chest,t,20.),flank=protect(h,Zone::Flank,t,20.);
        auto lace=protect(h,Zone::Chest,t,20.,1.,1.);
        assert(chest.received<flank.received&&flank.received<20.);
        assert(lace.contact==Layer::Quilted&&lace.received==flank.received);
        assert(protect(h,Zone::Head,t,20.).received==20.);
        h.fitted&=~flag(Zone::Chest);
        assert(protect(h,Zone::Chest,t,20.).received==20.);
        assert(protect(h,Zone::Elbow,t,-3.).received==0.);
    }
}
static void sewing(){
    for(bool lady:{false,true}){
        auto cut=Tailoring::fitted(lady);
        Pattern original;assert(original.build(cut));
        assert(original.anchors==36&&original.vertices.size()==540);
        cut.front-=.055;cut.sideSeam-=.061;cut.backSeam-=.05;
        Pattern shortSkirt;assert(shortSkirt.build(cut));
        assert(shortSkirt.seams<original.seams);
        auto end=shortSkirt.at(0,0,cut.rows-1);
        assert(shortSkirt.vertices[end].initial.z>original.vertices[end].initial.z+.054);
        cut.back=std::numeric_limits<double>::quiet_NaN();assert(!shortSkirt.build(cut));
        Cloth cloth;assert(cloth.cut(original.cut));Support support;support.hip=Z*.91;
        for(int i=0;i<120;i++)cloth.advance(support,1./120.,Y*3.);
        assert(cloth.steps==60&&cloth.optimizer.accepted>0);
        auto blown=cloth.x;
        for(int i=0;i<110;i++)cloth.advance(support,1./60.);
        double travel=0;
        for(unsigned i=0;i<blown.size();i++)travel=std::max(travel,length(blown[i]-cloth.x[i]));
        assert(travel>.002);
        cloth.measure(support);assert(cloth.anchorError<1.e-9&&cloth.seamGap<1.e-9);
        auto paused=cloth.x;cloth.advance(support,0.);assert(cloth.steps==170);
        for(size_t i=0;i<paused.size();i++)assert(!length(paused[i]-cloth.x[i]));
        support.hip.x+=6.;cloth.advance(support,1./60.);
        assert(cloth.resets==1&&cloth.steps==1);
        for(auto p:cloth.x)assert(std::abs(p.x-support.hip.x)<.53);
        cloth.reset();assert(!cloth.ready&&cloth.optimizer.trials==0);
        for(int hz:{30,60,90,120}){
            cloth.reset();
            for(int i=0;i<hz;i++)cloth.advance(support,1./hz);
            assert(cloth.steps==60);
        }
        std::cout<<"sewing "<<(lady?"rapier":"coat")<<" pins="<<original.anchors
                 <<" seams="<<original.seams<<" altered_seams="<<shortSkirt.seams<<" wind_response="<<travel<<"\n";
    }
}
static void limitSweeps(){
    for(Joint j:{Joint::Shoulder,Joint::Elbow,Joint::Knee}){
        double before=0.;
        for(int t=0;t<=18000;t++){
            double a=t*pi/18000.;
            auto soft=limit({Layer::Quilted},j,a),hard=limit({Layer::Plate},j,a);
            assert(hard+1.e-10>=before&&hard<=soft+1.e-8&&soft<=a+1.e-8);
            assert(hard<=joint({Layer::Plate},j).maxAngle()+1.e-9);
            assert(limit({Layer::Cloth},j,a)==a);
            before=hard;
        }
    }
}
static void castProof(){
    people::Cast cast;
    assert(cast.load([](const char* name,auto& asset){
        std::ifstream file(std::string("Art/People/")+name+".bin",std::ios::binary);
        std::vector<char> bytes((std::istreambuf_iterator<char>(file)),{});
        return file&&asset.load(bytes.data(),bytes.size());
    }));
    size_t samples=0,peak=0;
    for(int model:{0,1})for(int layer:{0,1,2}){
        people::Person actor;
        auto& suits=actor.wardrobe;suits.enabled=true;suits.kit.layer=Layer(layer);
        double clock=0;
        for(auto action:{people::Motion::Idle,people::Motion::Run,people::Motion::Slash,
              people::Motion::Block,people::Motion::Recoil,people::Motion::Roll,people::Motion::Pick}){
            for(int frame=0;frame<31;frame++){
                clock+=1./30.;
                cast.evaluate(actor,action,double(frame)/30.,{},0.,model,clock,false,Tool::Sword,1);
                auto& fabric=actor.parts[people::Fabric];
                assert(suits.solver.ready&&fabric.indices.size()>2000);
                assert(valid(actor.pose.chest)&&valid(actor.pose.skull));
                for(auto i:fabric.indices){
                    assert(i<fabric.vertices.size());
                    auto& vertex=fabric.vertices[i];auto p=vertex.position;
                    assert(std::isfinite(p.x+p.y+p.z+vertex.normal.x+vertex.normal.y+vertex.normal.z));
                    assert(length(p-actor.pose.hip)<3.);
                }
                peak=std::max(peak,fabric.indices.size()/3);
                ++samples;
            }
        }
        auto count=suits.solver.steps;
        cast.evaluate(actor,people::Motion::Pick,1.,{},0.,model,clock,false,Tool::Sword,1);
        assert(count==suits.solver.steps);
        cast.evaluate(actor,people::Motion::Idle,0.,{},0.,model,.2,false);
        assert(suits.solver.steps==1);
    }
    std::cout<<"cast "<<samples<<" poses, peak garment triangles "<<peak<<'\n';
}
int main(){
    combat();sewing();limitSweeps();castProof();
    std::cout<<"PASS 48 charge cases / zone & seam bypass / 54003 angle samples / pattern edits / cloth reset / resident integration\n";
}
