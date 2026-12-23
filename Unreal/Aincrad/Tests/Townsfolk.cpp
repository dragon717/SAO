#include "People/TownLife.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <set>
using namespace ain;
using namespace ain::people;

template<class ModelType>bool openModel(const char* key,ModelType& thing){
    std::ifstream f(std::string("Art/People/")+key+".bin",std::ios::binary);
    std::vector<unsigned char> bytes((std::istreambuf_iterator<char>(f)),{});
    return f&&thing.load(bytes.data(),bytes.size());
}
int main(){
    Cast cast;
    assert(cast.load([](const char* name,auto& asset){return openModel(name,asset);}));
    town::FaceBase face[2];assert(openModel("Traveler0",face[0]) && openModel("Traveler1",face[1]));
    World world;build(world);
    Session session;session.mode=Entry::Field;
    std::set<int> seen;
    int samples=0;
    for(int slot=0;slot<8;++slot){
        const auto actor=town::castOrder[slot];const auto& head=face[town::lady(actor)?1:0];
        assert(seen.insert(int(actor)).second);const V foot=town::mark(session,slot);
        if(slot==7){
            for(int j=0;j<8;++j){
                V v=foot+heading(j*pi*.25)*.41;
                assert(session.permitted(v) && !session.sim.water(v) && canStand(world,session.player,origin+v));
            }
        }
        Person current;size_t high=0,low=~size_t(0);
        const double yaw=slot==0?1.15:slot==7?-2.433:(slot%2?-.5:.5)*pi;
        const auto actorForward=heading(yaw);
        V anvil{};double error=0.;
        for(int k=0;k<32;++k){
            const double time=k*.177;
            Motion m=slot==0&&k>=24?(k<28?Motion::Walk:Motion::Carry):Motion::Idle;
            auto pose=cast.clips.sample(m,std::fmod(time/cast.clips.duration(m),1.),foot,yaw,town::height(actor),false);
            town::stature(pose,actor,yaw,time);
            town::Life life(cast,current,head,actor,pose,time,k%2==0,foot,yaw);
            life.play(m,pose.eyes+actorForward*1.8);
            auto& b=current.pose;
            assert(valid(b.skull)&&valid(b.pelvis)&&valid(b.chest));
            for(int j:{0,1}){
                double u=length(pose.shoulder[j]-pose.elbow[j]),v=length(pose.elbow[j]-pose.wrist[j]);
                error=std::max({error,std::abs(length(b.shoulder[j]-b.elbow[j])-u),std::abs(length(b.elbow[j]-b.wrist[j])-v)});
                assert(length(current.fingers[j].joints[0]-b.wrist[j])<.0002);
            }
            if(actor==town::Local::Smith){
                if(k==0)anvil=life.stock;
                assert(length(anvil-life.stock)<1.e-8);
                double gap=life.headOfHammer.z-life.stock.z-(life.dieHeight+.079)*life.s;
                assert(gap>=-.0001&&gap<=.294);
            }
            if(actor==town::Local::Scout && m==Motion::Idle){
                assert(length(life.eyepiece-(life.telescope-life.aim.z*(.111*life.s)))<.0001);
                if(life.observation>.999)
                    assert(length(life.eyepiece-(b.eyes+b.skull.x*(.034*town::faceScale(b))))<.019);
            }
            const auto& mesh=current.parts[Fabric];size_t count=mesh.indices.size()/3;
            low=std::min(low,count);high=std::max(high,count);
            assert(count>10000 && count<96000 && mesh.indices.size()%3==0);
            for(auto i:mesh.indices)assert(i<mesh.vertices.size());
            for(auto& v:mesh.vertices)assert(length(v.position-foot)<3.1&&std::isfinite(length(v.normal)));
            ++samples;
        }
        assert(error<.0001);
        std::cout<<"PASS resident "<<int(actor)<<" triangles "<<low<<".."<<high<<" bone length drift "<<error*1000<<" mm\n";
    }
    assert(seen.size()==8);
    std::cout<<"PASS "<<samples<<" near/distant samples, eight residents, calibrated eye and bench, dry courier mark, inspect and carry poses\n";
}
