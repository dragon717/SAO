#include "SupportHand.h"
#include "Play/Regions.h"
#include <cassert>
#include <fstream>
#include <iostream>
using namespace handtest;
namespace {
struct Fixture {
    const World& world;
    Session s;
    xr::Loadout kit;
    int side;
    double dt,t=0.;
    Fixture(const World& w,int hand,int hz):world(w),side(hand),dt(1./hz){
        s.mode=Entry::Field;s.page=Page::Hidden;s.dominant=1-side;s.kept.fruit.stowed=true;
        for(int i=0;i<hz;i++)step();
        assert(kit.stick.ready);
    }
    Command step(V bend={},V grip={0.,.41,.89},Grip shape=Grip::Loose,
                 bool tracked=true,double yaw=0.,Order order=Order::None,Basis carry={}){
        auto sample=pose(side,bend,shape,{},carry);
        Weapon::Contact contact;
        assert(Weapon::palm(sample.finger(),side,contact));
        auto shift=s.feet()+grip-contact.p;
        for(auto& j:sample.h)j=j+shift;
        auto h=sample.finger();
        assert(xr::validJoints(sample.h,s.head()) && hands::classify(sample.h).valid);
        Command c;c.physical=c.look=true;c.yaw=yaw;c.order=order;
        if(tracked)c.palms[side]=h;
        t+=dt;
        kit.bareHand(s,c,sample.h,sample.arm,tracked,s.bodyMove!=0,t,dt,s.head());
        kit.finishDrag(s,c,dt);
        kit.update(s,c,world,dt,s.head(),heading(yaw),false);
        s.advance(world,c,dt);
        return c;
    }
    void equip(){
        const auto belt=s.head()-s.feet()+Y*.31+X*(side?.329:-.329)-Z*.50;
        step({},belt,Grip::Open);
        step({},belt,Grip::Fist);
        assert(kit.shield);
        for(int k=0;k<.4/dt;k++)step();
        assert(kit.stick.ready && kit.shield);
    }
    void rush(){
        auto& b=s.sim.boar;b.phase=Phase::Rush;b.p=s.feet()+Y*2.72;b.timer=.61;b.facing=-Y;
    }
};
int count(const Session& s,Sound cue){
    int n=0;for(auto& e:s.events)if(e.cue==cue)++n;return n;
}
}
int main(){
    std::ifstream f("LocalProof/Stream/Field.regions",std::ios::binary|std::ios::ate);
    Regions regions;
    assert(regions.open(f.tellg(),[&](uint64_t pos,void* out,size_t n){return bool(f.seekg(pos).read((char*)out,n));}));
    World world;assert(regions.collision(world,origin));
    int parries=0,misses=0,hits=0,empty=0,lifts=0,dodges=0;
    for(int hz:{30,60,90,120})for(int side:{left,right}){
        Fixture setup(world,side,hz);
        for(auto shape:{Grip::Open,Grip::Fist,Grip::Pinch}){
            for(int k=0;k<hz*.25;k++){
                auto c=setup.step({},V{side==left?.31:-.31,.26+.55*k/hz,1.2},shape);
                assert(!length(c.bodyStep) && !c.roll);
            }
        }
        for(int k=0;k<hz/4;k++)setup.step();
        assert(!length(setup.s.feet()) && !setup.kit.shield);
        {
            // A deliberate open -> close pulls a boar. A loose grip alone
            // calibrates the lever without attracting the selected target.
            Fixture pull=setup;
            pull.s.sim.boar.p={0,3.5,0};
            auto aim=unit(pull.s.sim.boar.p+Z*.65-pull.s.head());
            const V near=pull.s.head()+aim*.48;
            pull.step({},near,Grip::Open);
            for(int k=0;k<hz/4;k++){
                auto c=pull.step({},near);
                assert(c.grabbing==Species::None && !length(c.bodyStep));
            }
            pull.kit.tether.select(pull.s,pull.s.head(),aim,side);
            pull.step({},near,Grip::Open);
            for(int k=0;k<hz*.48;k++){
                auto c=pull.step({},near-aim*(k*.18/hz),Grip::Fist);
                assert(c.grabbing==Species::Boar && !length(c.bodyStep) && !c.roll);
            }
            assert(pull.s.sim.boar.p.y<3.15 && !length(pull.s.feet()));
        }
        setup.equip();
        {
            Fixture swap=setup;
            auto& kit=swap.kit;
            kit.sword.state=Weapon::State::Gripped;
            const V foot=swap.s.feet();
            swap.step(X*.21,{0.,.44,.85},Grip::Loose,true,0.,Order::Swap);
            swap.side=1-side;
            auto next=swap.step(X*.35);
            assert(kit.shield && !kit.second.owned() && kit.sword.owned());
            assert(kit.sword.side==swap.s.dominant && kit.second.side==swap.side);
            assert(!next.roll && !next.shield.bash && !length(swap.s.feet()-foot));
            for(int k=0;k<hz/3;k++)swap.step({});
            assert(!length(swap.s.feet()-foot));
        }
        {
            Fixture orbit=setup;
            orbit.rush();orbit.kit.locked=true;
            orbit.s.sim.boar.p=Y*3.12;orbit.s.sim.boar.phase=Phase::Tell;
            orbit.s.sim.boar.timer=2.;
            for(int i=0;i<hz/3;i++){
                auto c=orbit.step({},{.073,.41,.83},Grip::Loose,true,.94);
                assert(c.bodyStep.x>0. && !c.roll);
            }
            double radius=length(flat(orbit.s.feet()-orbit.s.sim.boar.p));
            assert(std::abs(radius-3.12)<.035);
        }
        for(int mode=0;mode<5;mode++){
            Fixture trial=setup;
            trial.rush();trial.s.act(Order::Arts);
            V at{mode==1?.66:0.,mode==4?.457:.41,mode==2?.13:.89};
            for(int k=0;k<hz*.33;k++){
                auto c=trial.step(mode==4?Y*.155:V{},at,Grip::Loose,true,mode==0?1.64:0.,Order::None,
                    mode==3?axes(1.5):Basis{});
                if(!k && mode==4)assert(c.bodyStep.y>0.);
            }
            const bool blocked=mode==0||mode==4;
            assert(trial.s.page==Page::Arts && trial.s.sim.boar.struck);
            assert(count(trial.s,Sound::Block)==int(blocked) && count(trial.s,Sound::Hurt)==int(!blocked));
            assert(trial.s.sim.health==(blocked?97.:77.));
            if(blocked)++parries;else ++misses;
        }
        for(bool connect:{false,true}){
            Fixture trial=setup;
            trial.s.sim.boar.p={connect?0.:1.2,1.34,0};
            const auto before=trial.s.sim.boar.hp;
            for(int k=0;k<hz*.46;k++){
                auto c=trial.step({},{0.,.365,.48+.32*smooth(k*trial.dt/.19)});
                if(k==1)assert(c.bodyStep.y<0.);
            }
            assert(trial.s.feet().y<-.03 && (trial.s.sim.boar.hp<before)==connect);
            assert(count(trial.s,Sound::Hit)==int(connect));
            if(connect)++hits;else ++empty;
        }
        {
            Fixture trial=setup;
            for(int rep=0;rep<50;rep++){
                bool bashing=false;
                for(int k=0;k<hz*.60;k++){
                    const double t=k*trial.dt;
                    double lift=.28*(smooth(t/.16)-smooth((t-.26)/.25));
                    auto c=trial.step({},{0.,.43,.58+lift});
                    bashing|=c.shield.bash;
                    assert(c.shield.active && !c.roll && length(c.bodyStep)==0);
                }
                assert(bashing);++lifts;
            }
            assert(length(trial.s.feet())<1.e-6);
        }
        {
            Fixture trial=setup;
            for(int k=0;k<hz;k++){
                auto c=trial.step({},{.078,.41,.92},Grip::Loose,true,k?.99:0.,k==3?Order::Spells:Order::None);
                assert(dot(trial.kit.shieldFront,Y)>.998 && !c.shield.bash && c.bodyStep.x>0 && std::abs(c.bodyStep.y)<.0001);
            }
            assert(trial.s.page==Page::Spells && trial.s.feet().x>.93);
            const V p=trial.s.feet();
            trial.step({}, {},Grip::Loose,false);
            for(int k=0;k<hz/3;k++)trial.step(X*.35);
            assert(length(trial.s.feet()-p)<.0001 && trial.kit.shield);
        }
        {
            Fixture trial=setup;
            for(int k=0;k<hz*.36;k++){
                const V lift=Z*(.28*smooth(k*trial.dt/.16));
                auto h=pose(side,{},Grip::Loose,{0.,.38,.64});
                for(auto& joint:h.h)joint=joint+lift;
                Command c;c.headOffset=lift;c.palms[side]=h.finger();
                trial.kit.supportItems(trial.s,c,trial.dt,trial.s.head()+lift,Y,world);
                assert(!c.shield.bash);
            }
            trial.s.bodyMove=9;trial.s.bodySpan=1.18;
            for(int k=0;k<hz*.36;k++){
                auto c=trial.step({},V{0.,.48,1.13}-Z*(k*trial.dt*.87));
                assert(trial.kit.shield && !c.shield.bash && !c.roll);
            }
        }
        for(int dir=0;dir<8;dir++){
            Fixture trial=setup;
            trial.s.player.foot=origin+V{7.,-4.,0.};
            trial.s.act(Order::Arts);
            V way=heading(pi*dir/4),start{};
            int rolls=0;
            for(int k=0;k<hz*2;k++){
                double t=k*trial.dt;
                auto pulse=[&](double at){return .378*std::sin(pi*sat((t-at)/.184));};
                auto c=trial.step({},V{0,.41,.92}+way*((pulse(.08)+pulse(.37))*.30),Grip::Loose,true,t>.60?1.24:0.);
                if(c.roll){start=trial.s.bodyStart;++rolls;}
                assert(std::abs(trial.s.player.yaw-c.yaw)<1.e-9 && !trial.s.player.pitch);
            }
            const V moved=flat(trial.s.feet()-start);
            assert(rolls==1 && length(moved)>1.77 && dot(unit(moved),way)>.99);++dodges;
        }
    }
    std::cout<<"Shield tests: "<<parries<<" blocked, "<<misses<<" exposed, "
             <<hits<<" retreat hits, "<<empty<<" misses, "<<lifts<<" stationary strikes, "
             <<dodges<<" rolls with head under player control.\n";
}
