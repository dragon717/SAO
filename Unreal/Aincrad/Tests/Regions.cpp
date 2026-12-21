#include "Play/Regions.h"
#include <cstdio>
#include <cassert>
#include <fstream>
#include <chrono>
#include <map>
using namespace ain;
using namespace ain::play;
using namespace ain::play::region_file;
using ClockType=std::chrono::steady_clock;
double ms(ClockType::time_point t){return std::chrono::duration<double,std::milli>(ClockType::now()-t).count();}
int main(int argc,char** argv){
    assert(argc==2);
    std::ifstream file(argv[1],std::ios::binary|std::ios::ate);
    uint64_t size=file.tellg(),bytes=0,calls=0;
    auto read=[&](uint64_t off,void* dst,size_t n){
        bytes+=n;calls++;
        return bool(file.seekg(off).read(static_cast<char*>(dst),n));
    };
    World reference;build(reference);
    Regions stream;
    assert(stream.open(size,read));
    World local;
    std::map<int,size_t> live;
    int count=0,removed=0;size_t resident=0;
    auto drop=[&](int id){assert(live.count(id));resident-=live[id];live.erase(id);removed++;};
    V pos;
    double floorZ;
    auto add=[&](int id,bool,const std::vector<RegionTri>& ts){
        assert(!live.count(id));live[id]=ts.size();count+=int(ts.size());resident+=ts.size();
        for(auto& f:ts){
            const Tri& t=f.tri;
            V a=t.a+origin-pos,b=t.b+origin-pos,c=t.c+origin-pos;
            V n=cross(b-a,c-a);
            if(n.z<=0 || n.z<.96*length(n))continue;
            if(std::min({cross(a,b).z,cross(b,c).z,cross(c,a).z})< -1e-7)continue;
            double dz=dot(a,n)/n.z;
            if(std::abs(dz)<std::abs(floorZ))floorZ=dz;
        }
    };
    auto check=[&](V p){
        stream=Regions{};
        assert(stream.open(size,read));
        live.clear();resident=0;
        pos=p;floorZ=1e20;bytes=calls=0;
        auto start=ClockType::now();
        assert(stream.collision(local,p));
        double elapsed=ms(start);
        for(double x:{-1.,0.,1.})for(double y:{-1.,0.,1.}){
            V q=p+V{x,y,0};
            assert(canStand(reference,{},q)==canStand(local,{},q));
        }
        printf("%.1f %.1f %.2f collision %zu %.2f ms %llu KB/%llu reads, stand %d ",p.x,p.y,p.z,local.faces.size(),elapsed,bytes/1024,calls,canStand(local,{},p));
        double tick=0;int i=0;
        for(;i<300;i++){
            count=removed=0;
            int budget=i?6000:18000;
            start=ClockType::now();
            assert(stream.tick(p+Z*eyeHeight,Y,.016,add,drop,budget));
            tick+=ms(start);
            assert(count<=budget && removed<=8);
            if(!i){printf("first %d dz %.4f ",count,floorZ);fflush(stdout);assert(std::abs(floorZ)<.01);}
            if(count==0 && removed==0)break;
        }
        printf("steady %zu/%zu in %d ticks avg %.2f ms\n",resident,live.size(),i,tick/(i+1));fflush(stdout);
        assert(i<300);
    };
    check(origin);check(spawn().foot);check({0,4680,0});
    check({0,stairStart+2*(run+landingLength)+tread*35.5,rise*236});
    check({0,stairEnd+2,levelRise});check(origin);
    for(int flight=0;flight<flights;flight++)for(int step=0;step<stepsPerFlight;step++){
        V foot{0,stairStart+flight*(run+landingLength)+tread*(step+.5),rise*(flight*100+step+1)};
        assert(stream.collision(local,foot));
        assert(canStand(local,{},foot) && canStand(reference,{},foot));
    }
    Player walker{{1.1,4704,0},0,.18,eyeHeight};
    for(int sign:{1,-1}){
        walker.yaw=sign==1?0.:pi;
        int crossed=0;
        for(int i=0;i<60*69;i++){
            auto previous=walker;
            assert(stream.collision(local,walker.foot));
            step(local,walker,{1,0,false},1./60);
            assert(canStand(local,walker,walker.foot));
            if((walker.foot.z-previous.foot.z)*sign>.1)crossed++;
        }
        assert(crossed==600);
    }
    assert(length(walker.foot-V{1.1,4704,0})<.001);
    // Isolate direction and eviction from the distribution of authored geometry.
    Header h;assert(read(0,&h,sizeof(h)));
    std::vector<RegionPage> pages(h.count);
    assert(read(sizeof(h),pages.data(),pages.size()*sizeof(RegionPage)));
    auto reach=[&](V direction){
        Regions trial;
        assert(trial.open(size,read));
        std::map<int,size_t> ids;
        auto load=[&](int id,bool,const auto& faces){assert(!ids.count(id));ids[id]=faces.size();};
        auto unload=[&](int id){assert(ids.erase(id)==1);};
        V eye=origin+Z*eyeHeight;
        auto settle=[&](V at,V look){
            for(int i=0;i<200;i++){
                auto old=calls;
                assert(trial.tick(at,look,1./60,load,unload));
                if(old==calls && i>60)break;
            }
        };
        settle(eye,direction);
        auto initial=ids;
        settle(eye,-direction);
        for(auto item:initial)assert(ids.count(item.first));
        settle({0,4680,eyeHeight},Y);
        for(auto item:initial)if(pages[item.first].kind==Grass)assert(!ids.count(item.first));
        return initial;
    };
    auto north=reach(Y),south=reach(-Y);
    int ahead=0;
    for(auto item:north)if(!south.count(item.first)){
        assert(pages[item.first].box.delta(origin+Z*eyeHeight).y>0);
        ++ahead;
    }
    assert(ahead>0);
    printf("600 up, 600 down, %d north-only prefetch pages, hysteresis and teleport passed\n",ahead);
    Regions bad;
    assert(!bad.open(size-1,read));
    auto corrupt=[&](uint64_t off,void* dst,size_t n){
        if(!read(off,dst,n))return false;
        if(off>=sizeof(Header))static_cast<unsigned char*>(dst)[0]^=1;
        return true;
    };
    assert(!bad.open(size,corrupt));
    bool flip=false;
    auto damage=[&](uint64_t off,void* dst,size_t n){
        if(!read(off,dst,n))return false;
        if(flip)static_cast<unsigned char*>(dst)[n-1]^=1;
        return true;
    };
    assert(bad.open(size,damage));
    assert(bad.collision(local,origin));
    flip=true;
    assert(!bad.collision(local,spawn().foot));
    assert(canStand(local,{},origin));
    assert(!bad.tick(origin,Y,.016,add,drop));
    puts("Truncation, bad index, collision and render payload corruption rejected");
}
