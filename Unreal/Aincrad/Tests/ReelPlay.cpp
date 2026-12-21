#include "People/ActionTake.h"
#include <fstream>
#include <cassert>
#include <iostream>
using namespace ain;
using namespace ain::play;
int main(){
    World w;build(w);
    using A=visit::Action;
    for(auto key:{A::Roll,A::Pull,A::Skirmish,A::Loot,A::Recall,A::Cut,A::Meteor,A::Storm,A::Fire,A::Frost,A::Gale,A::Bloom,A::Vortex,A::Tornado,A::Time,A::Water}){
        Session s;visit::Take take;
        for(int n=0;n<=289;n++){
            take.to(s,w,key,n);
            if(key==A::Skirmish&&(n==67||n==85||n==112||n==133||n==176||n==221||n==254))
                std::cout<<n<<" "<<s.summary()<<"\n";
        }
        std::cout<<int(key)<<" "<<s.summary()<<"\n";
        if(key==A::Skirmish){
            assert(s.kept.chest.claimed && s.kept.coins==28 && s.kept.ore==1);
            assert(s.grants==1 && s.kept.defeats==1 && s.sim.boar.wounds==1);
        }
        if(key==A::Recall)assert(take.held.held());
        if(visit::spellFor(key)>=0){
            bool charged=false;
            for(const auto& event:s.events)if(event.cue==Sound::Charge && event.id==visit::spellFor(key))charged=true;
            assert(charged && !s.attack.casting && !s.stopped);
            assert(length(take.held.tip()-take.input.muzzle)<.001);
        }
        if(key==A::Loot)assert(s.kept.chest.claimed && s.kept.coins==28 && s.kept.ore==1);
        if(key==A::Pull)assert(s.sim.boar.hp==100 && length(s.sim.boar.p-s.feet())<1.35);
        if(key==A::Roll)assert(s.feet().y>2.93 && !s.bodyMove);
    }
}
