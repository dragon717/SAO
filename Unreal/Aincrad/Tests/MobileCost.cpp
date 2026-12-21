#include "Play/Draw.h"
#include "Play/SatchelCase.h"
#include <chrono>
#include <iostream>
#include <iomanip>
#include <stdexcept>
namespace f=ain::play;
using Time=std::chrono::steady_clock;
template<class Draw>void bench(const char* item,Draw draw){
    size_t count=0;double time=0;
    for(int i=0;i<20;i++){
        auto t=Time::now();
        f::Model g;draw(g,i);
        time+=std::chrono::duration<double,std::milli>(Time::now()-t).count();
        for(const auto& p:g.w.parts)count+=p.tris.size();
    }
    std::cout<<std::fixed<<std::setprecision(2)<<item<<" triangles="<<count/20<<" build_ms="<<time/20.<<'\n';
}
int main(){
    f::Session s;s.mode=f::Entry::Field;s.page=f::Page::Hidden;
    bench("Creature@9m",[&](auto& g,int i){s.sim.now=i/30.;s.sim.boar.p={0,9.,0};f::boar(g,s);});
    bench("Creature@4m",[&](auto& g,int i){s.sim.now=i/30.;s.sim.boar.p={0,4.,0};f::boar(g,s);});
    bench("Creature@1m",[&](auto& g,int i){s.sim.now=i/30.;s.sim.boar.p={0,1.,0};f::boar(g,s);});
    bench("Breakables",[&](auto& g,int){f::objects(g,s,false);});
    bench("Apple",[&](auto& g,int){f::appleMesh(g,s.kept.fruit);});
    bench("Glass tray",[&](auto& g,int){f::satchelCase(g,{},1);});
}
