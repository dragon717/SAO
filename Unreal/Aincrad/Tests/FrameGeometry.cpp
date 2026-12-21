#include "Play/WeaponDraw.h"
#include <cassert>
#include <fstream>
#include <iostream>
using namespace ain;
using namespace ain::play;
size_t triangles(const Model& m){
    size_t n=0;for(auto& p:m.w.parts)n+=p.tris.size();return n;
}
int main(int argc,char** argv){
    Session s;
    if(argc>1){
        std::ifstream f(argv[1],std::ios::binary);
        assert(s.load(std::vector<uint8_t>(std::istreambuf_iterator<char>(f),{})));
        s.offline(120);
    }else{
        for(int i=0;i<Sim::width*Sim::width;i++){
            s.sim.ground[i].type=Surface(i%8);
            s.sim.ground[i].until=10;
        }
    }
    GroundRows<GroundPass::Scorch> marks;
    size_t count=0;int uploads=0;
    marks.sync(s,[&](int,const Model& m){count+=triangles(m);++uploads;});
    for(int i=0;i<90;i++)marks.sync(s,[](int,const Model&){assert(false);});
    Model all,animated,flowers,scorch;
    constexpr int end=Sim::width*Sim::width;
    drawGround(all,s,0,end,GroundPass::All);
    drawGround(animated,s,0,end,GroundPass::Animated);
    drawGround(flowers,s,0,end,GroundPass::Flowers);
    drawGround(scorch,s,0,end,GroundPass::Scorch);
    assert(count==triangles(scorch));
    assert(triangles(all)==count+triangles(animated)+triangles(flowers));
    std::cout<<"ground="<<triangles(all)<<" cached scorch="<<count<<" animated="<<triangles(animated)<<" initial uploads="<<uploads<<" unchanged uploads=0\n";
    s.sim.ground[0].type=Surface::Flame;marks.sync(s,[](int,const Model&){});
    s.sim.ground[0].type=Surface::Char;marks.sync(s,[](int,const Model&){assert(false);});
    s.sim.ground[0].type=Surface::Turf;int changes=0;
    marks.sync(s,[&](int i,const Model&){assert(i==0);++changes;});assert(changes==1);
    Weapon sword;sword.tool=Tool::Sword;sword.state=Weapon::State::Gripped;
    Model local;drawWeapon(local,sword);
    for(int i=0;i<180;i++){
        const Pose pose{{.22,.39,1.25},axes(i*pi/90.,.67*std::sin(i*.1),i*.021)};
        sword.center=pose.p;sword.across=pose.r.x;sword.axis=pose.r.z;
        Model original,fx;drawWeapon(original,sword);drawWeapon(fx,sword,dye::Inlay,0,true);
        assert(!triangles(fx) && triangles(original)==triangles(local));
        assert(length(pose.at(Z*1.0126)-sword.tip())<1.e-9);
        for(size_t k=0;k<triangles(local);k++){
            auto& a=local.w.parts[0].tris[k];auto& b=original.w.parts[0].tris[k];
            // The cylindrical core uses a world-aligned radial seam in the legacy generator.
            auto check=[&](V v,V world){
                if(k<40){
                    const V old=pose.local(world);
                    assert(std::abs(v.z-old.z)<1.e-8 && std::abs(length(flat(v))-length(flat(old)))<1.e-8);
                }else assert(length(pose.at(v)-world)<1.e-8);
            };
            check(a.a,b.a);check(a.b,b.b);check(a.c,b.c);
            assert(a.tone==b.tone);
        }
    }
    std::cout<<"180 rotations, rigid sword triangles="<<triangles(local)<<"\n";
}
