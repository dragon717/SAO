#include "Play/Interface.h"
#include "Play/Regions.h"
#include <cassert>
#include <iostream>
#include <fstream>
using namespace ain;
using namespace ain::play;
int main(int argc,char** argv){
    std::ifstream f("LocalProof/Stream/Field.regions",std::ios::binary|std::ios::ate);
    Regions regions;
    assert(regions.open(f.tellg(),[&](uint64_t at,void* dest,size_t n){return bool(f.seekg(at).read((char*)dest,n));}));
    Session initial;
    std::vector<uint8_t> bytes;
    if(argc>1){
        std::ifstream original(argv[1],std::ios::binary);
        bytes.assign(std::istreambuf_iterator<char>(original),{});
        assert(initial.load(bytes));
    }else{
        initial.player.foot=origin+V{-5.72,6.13,0};
        initial.player.yaw=.47;initial.player.eyeZ=initial.player.foot.z+1.65;
        initial.kept.coins=56;initial.kept.ore=2;initial.kept.fruit.bites=3;
        initial.sim.blocks[2].scorched=true;initial.sim.blocks[3].free=true;
        initial.sim.health=0;initial.sim.boar.phase=Phase::Lost;
        assert(initial.save(bytes));
    }
    assert(initial.defeated());
    World world;assert(regions.collision(world,initial.player.foot));
    const auto spot=initial.feet();
    for(int way=0;way<4;way++){
        for(int dir=0;dir<8;dir++){
            Session s;assert(s.load(bytes));assert(s.defeated());
            Command cmd;cmd.physical=true;
            if(way==0)cmd.order=Order::Resume;
            if(way==1){s.mode=Entry::Field;s.page=Page::Actions;cmd.order=Order::Back;}
            if(way==2){
                s.mode=Entry::Field;s.page=Page::Actions;
                Interface ui;ui.draw(s);s.elapsed+=1.;ui.draw(s);
                assert(ui.revive && ui.accept(cmd,14,InputType::SpatialTap,s.elapsed));
            }
            if(way==3){s.mode=Entry::Field;s.page=Page::Hidden;}
            s.advance(world,cmd,1./90.);
            assert(!s.defeated() && s.sim.health==100 && s.sim.boar.phase==Phase::Graze && s.page==Page::Hidden);
            assert(length(s.feet()-spot)<.0001 && s.dominant==initial.dominant && s.magic==initial.magic);
            assert(s.kept.fruit.bites==initial.kept.fruit.bites && s.kept.ore==initial.kept.ore &&
                   s.kept.coins==initial.kept.coins && initial.kept.defeats==s.kept.defeats);
            assert(initial.sim.blocks.size()==s.sim.blocks.size());
            for(size_t i=0;i<s.sim.blocks.size();i++){
                assert(initial.sim.blocks[i].free==s.sim.blocks[i].free);
                assert(initial.sim.blocks[i].scorched==s.sim.blocks[i].scorched);
            }
            cmd={};cmd.physical=true;cmd.bodyStep=heading(dir*pi/4)/90.;
            for(int k=0;k<90;k++)s.advance(world,cmd,1./90.);
            const auto distance=dot(flat(s.feet()-spot),heading(dir*pi/4));
            if(way==0)std::cout<<int(std::round(100*distance))<<" ";
            assert(distance>.975);
            std::vector<uint8_t> saved;assert(s.save(saved));
            Session next;assert(next.load(saved)&&!next.defeated()&&length(next.feet()-s.feet())<.0001);
        }
    }
    Session partial;partial.mode=Entry::Paused;partial.sim.health=54.;
    partial.act(Order::Resume);assert(partial.sim.health==54.);
    std::cout<<"cm. PASS 4 returns x 8 directions, same position, rewards, inventory and destruction. No heal for living players.\n";
}
