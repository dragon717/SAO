#include "Vision/Battle.h"
#include "Play/BladeBrush.h"
#include "Play/Avatar.h"
#include <cassert>
#include <iostream>
#include <fstream>
#include <set>
using namespace ain;
using namespace ain::play;
int main(){
    std::ifstream stream("Art/Avatar/FieldSwordsman.bin",std::ios::binary);
    std::vector<char> body((std::istreambuf_iterator<char>(stream)),{});
    assert(stream && avatar::load(body.data(),body.size()));
    World world;world.floors[1].z=levelRise;world.begin("arena",1);
    world.quad(origin+V{-50,-50,0},origin+V{50,-50,0},origin+V{50,50,0},origin+V{-50,50,0},1.);
    indexSpace(world);
    for(int hz:{30,60,90,120}){
        double dt=1./hz;
        double gap[2]{};
        for(int guard=0;guard<2;guard++){
            Session s;s.mode=Entry::Field;s.page=Page::Hidden;
            s.sim.boar.phase=Phase::Rush;s.sim.boar.p={0,1.51,0};s.sim.boar.timer=.35;
            s.kept.fruit.stowed=true;
            Command c;c.physical=true;c.guard=guard;
            for(int k=0;k<hz*.79;k++)s.advance(world,c,dt);
            assert(std::abs(s.sim.health-(guard?97:77))<.001);
            gap[guard]=length(s.feet());
            assert(s.player.yaw==0&&s.player.pitch==-.065);
        }
        assert(gap[0]>1.31&&gap[1]<.25&&gap[1]>.18);
        Session s;s.mode=Entry::Field;s.page=Page::Hidden;s.kept.fruit.stowed=true;
        s.sim.boar.phase=Phase::Approach;s.sim.boar.p={0,1.2,0};
        xr::Loadout kit;
        assert(kit.lockAt(s,s.head(),unit(s.sim.boar.p+Z*.64-s.head())));
        s.elapsed+=.35;assert(kit.lockAt(s,s.head(),Y,true)&&!kit.locked);
        Command c;c.gripped=c.physical=c.sweep=c.swingStart=true;
        c.sweepSpeed=4.;c.root={0,.22,.67};c.previousRoot={-.05,.22,.66};
        c.point={.09,1.22,.68};c.previousPoint={-.16,1.19,.63};
        s.advance(world,c,dt);
        assert(s.sim.boar.hp==73 && s.sim.boar.wounds==1 && s.impactStop>0 && s.lastContact>0);
        int whoosh=0;for(auto& e:s.events)if(e.cue==Sound::Swipe)++whoosh;
        assert(whoosh==1);
        c.swingStart=false;for(int k=0;k<hz/7;k++)s.advance(world,c,dt);
        assert(s.sim.boar.hp==73 && s.impactStop==0);
        Session miss;miss.mode=Entry::Field;miss.page=Page::Hidden;
        c.swingStart=true;miss.advance(world,c,dt);
        assert(miss.impactStop==0 && miss.sim.boar.wounds==0 && miss.lastWind>=0);
        for(int j=1;j<=7;j++){
            Session a;a.mode=Entry::Field;a.page=Page::Hidden;a.equipped=Tool::Sword;a.technique=j;
            Command stroke;stroke.physical=stroke.gripped=stroke.press=true;
            for(int k=0;k<4*hz;k++){
                a.advance(world,stroke,dt);stroke.press=false;
                assert(a.bodyMove==0); // forward sword dashes stay first-person
            }
            assert(length(a.feet())>.2 && a.bodyMove==0 && a.attack.index<0);
        }
        for(int move:{8,9,10,12}){
            Session a;a.mode=Entry::Field;a.page=Page::Hidden;
            const V launch=V{11,-4,0};a.player.foot=origin+launch;
            Command roll;roll.physical=true;roll.roll=move;
            int external=0;
            for(int k=0;k<2*hz;k++){
                a.advance(world,roll,dt);roll.roll=0;
                if(!a.bodyMove)continue;
                assert(a.bodySpan>0 && a.bodyMove==(move==12?10:move));
                if(++external==1 || external%5==0){
                    Model g;
                    avatar::draw(g,a.feet(),a.bodyYaw,a.bodyMove,a.bodyAge/a.bodySpan,length(a.feet()-a.bodyStart),a.equipped,a.dominant);
                    size_t count=0;
                    for(const auto& part:g.w.parts)for(const auto& t:part.tris){
                        assert(std::isfinite(length(t.a)+length(t.b)+length(t.c)));++count;
                    }
                    assert(count>0);
                }
            }
            assert(external>0);
            assert(length(a.feet()-launch)>1.82 && a.bodyMove==0 && std::abs(a.player.yaw)<.001);
        }
        Session nearTray;nearTray.mode=Entry::Field;nearTray.page=Page::Hidden;
        Command forwardRoll;forwardRoll.physical=true;forwardRoll.roll=10;
        for(int k=0;k<2*hz;k++){nearTray.advance(world,forwardRoll,dt);forwardRoll.roll=0;}
        assert(length(nearTray.feet())<.72 && nearTray.permitted(nearTray.feet()) && nearTray.bodyMove==0);
        Session star;star.mode=Entry::Field;star.page=Page::Hidden;star.magic=4;star.equipped=Tool::Spell;
        Command spellCast;spellCast.physical=spellCast.gripped=spellCast.press=spellCast.hasRay=true;
        spellCast.muzzle={.23,.52,1.4};spellCast.rayOrigin=star.head();
        spellCast.ray=unit(V{2.13,12.4,4.2}-star.head());
        std::set<int> hits;
        double first=0;bool roof=false;
        for(int k=0;k<4*hz;k++){
            spellCast.release=k==hz*2;
            star.advance(world,spellCast,dt);spellCast.press=false;
            if(k>hz*1.70&&k<hz*2){
                assert(hits.empty()&&star.sim.bolts.empty()&&star.attack.casting);
                assert(ChargeState::read(star).stage==ChargeStage::Ready);
            }
            if(k==hz/2)spellCast.ray=-X;
            for(auto& e:star.events)if(e.cue==Sound::Rumble && e.id>=0 && e.id<3){
                hits.insert(e.id);
                if(!e.id){first=e.time;roof|=e.pos.z>1.;}
            }
        }
        assert(hits.size()==3 && first>2.12&&first<2.32 && roof);
        auto water=boltAt({Element::Water,{0,0,1},{0,9,1},1.,0,1,0,9},.5);
        assert(std::abs(water.z-2.175)<.00001);
        std::cout<<hz<<" Hz | knock "<<gap[0]<<" guard "<<gap[1]<<" | lock, whoosh, hit stop, misses, 7 forward moves, 4 rolls, 3 swept stars, water arc passed\n";
    }
}
