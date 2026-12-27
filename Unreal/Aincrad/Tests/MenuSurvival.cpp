#include "Vision/Battle.h"
#include "Play/Regions.h"
#include <cassert>
#include <fstream>
#include <iostream>

using namespace ain;
using namespace ain::play;

struct Result {
    V delta{};
    int start=-1,contact=-1;
    double hp=0;
    bool rolled=false;
};
static Result playCharge(const World& world,Session s,int hz,int source,int dir){
    const V originFeet=s.feet();
    const auto page=s.page;
    Result result;
    for(int tick=0;tick<2*hz;tick++){
        Command c;c.physical=true;
        if(source==0 && tick<hz)c.bodyStep=X*(dir*2./hz);
        if(source==1 && tick<hz)c.strafe=dir;
        if(source==2 && tick==0)c.roll=dir>0?9:8;
        s.advance(world,c,1./hz);
        assert(s.page==page && s.mode==Entry::Field);
        result.rolled|=s.bodyMove!=0;
        if(result.contact<0 && s.sim.boar.struck)result.contact=tick;
        if(result.contact<0 && result.start<0 && std::abs(s.feet().x-originFeet.x)>.00001)result.start=tick;
    }
    result.delta=s.feet()-originFeet;result.hp=s.sim.health;
    return result;
}
int main(){
    std::ifstream f("LocalProof/Stream/Field.regions",std::ios::binary|std::ios::ate);
    Regions regions;
    assert(regions.open(f.tellg(),[&](uint64_t pos,void* out,size_t n){return bool(f.seekg(pos).read((char*)out,n));}));
    Session initial;initial.mode=Entry::Field;initial.page=Page::Hidden;
    World world;assert(regions.collision(world,initial.player.foot));
    // The release edge follows the original press across a page change.
    for(bool worldPress:{false,true}){
        WorldButton button;Command down,up;
        button.route(down,true,false,worldPress);
        button.route(up,false,true,!worldPress);
        assert(down.press==worldPress && up.release==worldPress && !button.owned);
    }
    for(int mainHand:{left,right}){
        Session s=initial;s.dominant=mainHand;
        s.equipped=Tool::Spell;s.attack.tool=Tool::Spell;s.attack.casting=true;
        s.attack.index=s.magic=4;s.attack.charge=.23;s.kept.ore=1;s.act(Order::Satchel);
        Interface ui;ui.draw(s);s.elapsed+=1.;ui.draw(s);
        xr::Pocket pocket;
        Finger hand;hand.valid=hand.held=true;hand.grasp.p=xr::Pocket::centre(ui.plane,1);
        assert(pocket.process(s,ui,1-mainHand,hand,true,false));
        hand.grasp.p=hand.grasp.p+unit(s.head()-hand.grasp.p)*.106;
        assert(pocket.process(s,ui,1-mainHand,hand,false,false));
        assert(pocket.held==1 && s.attack.casting && s.attack.charge==.23);
    }
    int dodged=0,still=0;
    for(int hz:{30,60,90,120}){
        auto trial=initial;trial.act(Order::Challenge);
        Command idle;idle.physical=true;
        for(int i=0;i<hz*10 && trial.sim.boar.phase!=Phase::Tell;i++)trial.advance(world,idle,1./hz);
        assert(trial.sim.boar.phase==Phase::Tell);
        for(int input=0;input<3;input++)for(int dir:{-1,0,1}){
            if(!dir&&input!=0)continue;
            auto ref=playCharge(world,trial,hz,input,dir);
            for(auto page:{Order::None,Order::Arts,Order::Spells,Order::Satchel,Order::Back,Order::Appearance,Order::Map,Order::GM}){
                auto s=trial;s.act(page);
                if(page==Order::GM)s.act(Order::Map);
                assert((s.page==Page::Hidden)==(page==Order::None || s.toolsOpen()));
                assert(page!=Order::GM || (s.gmOpen && s.mapOpen));
                auto r=playCharge(world,s,hz,input,dir);
                assert(r.start==ref.start && r.contact==ref.contact && length(r.delta-ref.delta)<.00001);
                if(dir){
                    assert(r.start>=0 && dir*r.delta.x>1.8 && r.contact<0 && r.hp==100 && r.rolled==(input==2));
                    ++dodged;
                }else{
                    assert(r.start<0 && !r.rolled && r.contact>=0 && r.hp==77);
                    ++still;
                }
            }
        }
        for(auto page:{Order::Arts,Order::Spells,Order::Satchel,Order::Back,Order::Appearance,Order::Map,Order::GM}){
            Session s=initial;
            s.sim.boar.phase=Phase::Approach;s.sim.boar.p={0,1.2,0};
            xr::Loadout kit;
            kit.motion.active=true;kit.motion.delta=X*(1./hz);
            Command c;c.physical=c.gripped=c.sweep=c.swingStart=true;c.order=page;
            c.sweepSpeed=4.;c.root={0,.22,.67};c.previousRoot={-.05,.22,.66};
            c.point={.09,1.22,.68};c.previousPoint={-.16,1.19,.63};
            kit.finishDrag(s,c,1./hz);s.advance(world,c,1./hz);
            assert((s.page!=Page::Hidden || s.toolsOpen()) && s.feet().x>.009*(90./hz) && s.sim.boar.wounds==1);
            Session punch=initial;punch.sim.boar.p={0.,1.5,0};
            Command jab;jab.order=page;jab.physical=jab.jab=true;jab.punchSpeed=2.35;
            jab.fistFrom={0.,.48,.66};jab.fistTo={0.,.74,.66};
            punch.advance(world,jab,1./hz);
            assert(punch.sim.boar.hp<100. && punch.page==s.page);
            const V spot=s.feet();
            s.act(Order::Leave);
            s.advance(world,c,1./hz);
            assert(s.mode==Entry::Paused && !s.toolsOpen() && length(s.feet()-spot)<1e-6);
        }
    }
    std::cout<<"Menu survival: "<<dodged<<" dodges, "<<still<<" idle hits, 28 moving counterattacks and pause controls.\n";
}
