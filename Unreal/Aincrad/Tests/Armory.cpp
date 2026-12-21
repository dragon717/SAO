#include "People/Resident.h"
#include "Vision/Battle.h"
#include <cassert>
#include <fstream>
#include <iostream>
using namespace ain;
using namespace ain::people;

static bool near(V a,V b){return length(a-b)<2.e-6;}
template<class A>bool readModel(const char* name,A& model){
    std::ifstream stream(std::string("Art/People/")+name+".bin",std::ios::binary);
    std::vector<char> data((std::istreambuf_iterator<char>(stream)),{});
    return stream && model.load(data.data(),data.size());
}
static void metal(){
    for(int id=0;id<3;++id)for(bool sheathed:{false,true}){
        Weapon sword;sword.form=BladeForm(id);sword.tool=Tool::Sword;
        sword.state=sheathed?Weapon::State::Sheathed:Weapon::State::Gripped;
        Model base;drawWeapon(base,sword);
        auto& ref=base.w.parts.front().tris;
        assert(ref.size()>800 && ref.size()<12800);
        double extent=-1;
        for(auto& f:ref)extent=std::max({extent,f.a.z,f.b.z,f.c.z});
        if(!sheathed)assert(std::abs(extent-sword.tip().z)<1.e-6);
        for(int j=0;j<72;++j){
            Pose pose{{-.3,.47,1.52},axes(.011*j,std::sin(.21*j),2*pi*j/72)};
            sword.center=pose.p;sword.axis=pose.r.z;sword.across=pose.r.x;
            Model drawn;drawWeapon(drawn,sword);
            auto& tris=drawn.w.parts.front().tris;
            assert(tris.size()==ref.size());
            for(size_t k=0;k<tris.size();++k){
                auto& a=ref[k];auto& b=tris[k];
                assert(near(pose.at(a.a),b.a)&&near(pose.at(a.b),b.b)&&near(pose.at(a.c),b.c));
                assert(a.tone==b.tone);
            }
        }
        std::cout<<"PASS blade "<<id<<" sheathed="<<sheathed<<" triangles="<<ref.size()<<" 72 transforms\n";
        sword.state=Weapon::State::Grounded;
        assert(sword.recall(Z*1.65,Y) && int(sword.form)==id);
        sword.holster();sword.carryOnBack(Z*1.65,Y);
        Model kit;drawWeapon(kit,sword);
        for(auto& f:kit.w.parts[0].tris)for(V v:{f.a,f.b,f.c})assert(v.y<-.155);
    }
}
static void castTest(){
    Weapon wand;wand.axis=Z;wand.across=X;wand.state=Weapon::State::Gripped;wand.tool=Tool::Spell;
    Model rigid;smith::StarStaff(rigid,wand).wood();
    auto base=rigid.w.parts[0].tris.size();
    size_t prior=0;
    assert(near(wand.tip(),Z*smith::StarStaff::top));
    for(double charge:{0.,.153,.58,1.}){
        Model all,effect;
        drawWeapon(all,wand,dye::Dew,charge);
        drawWeapon(effect,wand,dye::Dew,charge,true);
        const size_t n=effect.w.parts[0].tris.size();
        assert(all.w.parts[0].tris.size()==n+base && n>prior);
        for(auto& f:effect.w.parts[0].tris)assert(std::isfinite(length(f.a)+length(f.b)+length(f.c)));
        prior=n;
        assert(!wand.release&&!wand.cancel);
        std::cout<<"PASS staff charge "<<charge<<" static="<<base<<" live="<<n<<"\n";
    }
}
int main(){
    metal();castTest();
    Cast cast;assert(cast.load([](const char* name,auto& m){return readModel(name,m);}));
    double minimum=1.,closest=1.,maxSlip=0.;
    int cases=0;
    for(int role:{0,1}){
        Traveler hero;assert(readModel(role?"Traveler1":"Traveler0",hero));
        xr::Loadout kit;kit.fitBlades(role);
        for(int hand:{0,1})for(int magic:{0,1}){
            Person player;player.wardrobe.enabled=true;
            const auto tool=magic?Tool::Spell:Tool::Sword;
            kit.choose(tool,hand,Z*1.65,Y);
            if(!magic)assert(kit.sword.form==playerBlade(role));
            for(int n=0;n<=24;++n){
                const double u=n/24.;
                assert(cast.player(player,hero,magic?22:8,u,{},.93,n/60.,false,tool,hand));
                auto& w=player.prop;assert(w.held());
                auto& sample=player.fingers[hand];
                maxSlip=std::max(maxSlip,length(w.center-sample.grasp.p));
                const Pose shaft{w.center,{w.across,cross(w.axis,w.across),w.axis}};
                auto& vertices=player.parts[Hands].vertices;
                const size_t offset=hand?cast.arms[0].src.size():0;
                const double radius=magic?.0164:role?.0145:.0161;
                for(size_t k=offset;k<offset+cast.arms[hand].src.size();++k){
                    V v=shaft.local(vertices[k].position);
                    if(std::abs(v.z)<.065)minimum=std::min(minimum,std::hypot(v.x,v.y/.89)-radius);
                    if(role && !magic && length(v)<.083){
                        for(int s=0;s<=32;++s){
                            V hoop=smith::spline({.06,0,.09},{.118,-.018,.038},{.1,-.014,-.112},{.008,0,-.127},s/32.);
                            closest=std::min(closest,length(v-hoop)-.006);
                        }
                    }
                }
                ++cases;
            }
        }
    }
    std::cout<<"grips="<<cases<<" hand contact(mm)="<<minimum*1000<<" guard clearance(mm)="<<closest*1000
             <<" grip error(mm)="<<maxSlip*1000<<std::endl;
    assert(minimum>=-.0001 && minimum<.001 && closest>.0015 && maxSlip<.00001);
}
