#pragma once
#include "Play.h"
#include <functional>
#include <utility>

namespace ain::play {
struct RegionTri { Tri tri; int shade; };
namespace region_file {
// Little-endian macOS -> iOS/visionOS. No pointers, bools or ABI-sized lengths.
enum Kind : uint32_t { Solid, Slab, Ground, Skyline, Structure, Detail, Leaves, Grass };
struct Header {
    uint32_t magic=0x524e4941, version=1, count=0, checksum=0;
    uint64_t bytes=0;
    V anchor=origin;
};
struct Bounds {
    V lo{1e20,1e20,1e20},hi{-1e20,-1e20,-1e20};
    void extend(V p){
        lo={std::min(lo.x,p.x),std::min(lo.y,p.y),std::min(lo.z,p.z)};
        hi={std::max(hi.x,p.x),std::max(hi.y,p.y),std::max(hi.z,p.z)};
    }
    V delta(V p)const{
        return {std::clamp(p.x,lo.x,hi.x)-p.x,std::clamp(p.y,lo.y,hi.y)-p.y,
                std::clamp(p.z,lo.z,hi.z)-p.z};
    }
    bool valid()const{
        return length(lo)<1e6 && length(hi)<1e6 && lo.x<=hi.x && lo.y<=hi.y && lo.z<=hi.z;
    }
};
struct RegionPage {
    Bounds box;
    uint64_t offset=0;
    uint32_t count=0, checksum=0;
    Kind kind=Solid;
    uint32_t reserved=0;
};
struct Facet { V a,b,c; }; // retain double precision at tread and slab edges
struct Point { float x,y,z; V vec()const{return {x,y,z};} };
struct Paint { Point a,b,c; float tone; int32_t shade; };
static_assert(sizeof(Header)==48 && sizeof(RegionPage)==72 && sizeof(Facet)==72 && sizeof(Paint)==44);
inline uint32_t digest(const void* src,size_t bytes){
    auto p=static_cast<const unsigned char*>(src);
    uint32_t h=2166136261u;
    for(size_t i=0;i<bytes;i++)h=(h^p[i])*16777619u;
    return h;
}
constexpr uint32_t capacity=1500;
}
class Regions {
    using Reader=std::function<bool(uint64_t,void*,size_t)>;
    Reader readAt;
    std::vector<region_file::RegionPage> pages;
    std::vector<unsigned char> live;
    std::vector<region_file::Paint> paint;
    std::vector<RegionTri> output;
    std::vector<region_file::Facet> solids;
    std::vector<std::pair<double,int>> wanted;
    V centre{},last{},velocity{};
    bool indexed=false,started=false,locked=false;
    size_t visual=0;
    template<class T> bool load(const region_file::RegionPage& page,std::vector<T>& buffer){
        buffer.resize(page.count);
        size_t bytes=page.count*sizeof(T);
        return readAt(page.offset,buffer.data(),bytes) && region_file::digest(buffer.data(),bytes)==page.checksum;
    }
    template<class Add>
    bool loadVisualPage(int id,Add&& add){
        using namespace region_file;
        const RegionPage& p=pages[id];
        if(!load(p,paint))return false;
        output.clear();
        for(auto& f:paint){
            output.push_back({{f.a.vec(),f.b.vec(),f.c.vec(),f.tone},f.shade});
        }
        add(id,p.kind!=Ground && p.kind!=Slab && p.kind!=Grass,output);
        live[id]=1;
        return true;
    }
public:
    // R4 确定性加载锁：一旦锁定（locked=true），已装载区块进入永久稳态（SETTLED），
    // 禁止在视野内执行 drop 卸载或随相机朝向随机逐帧增删页，彻底消除闪烁与 Pop-in。
    void setLocked(bool on){ locked=on; }
    bool isLocked()const{ return locked; }
    size_t pageCount()const{ return pages.size(); }
    size_t visualStart()const{ return visual; }
    const region_file::RegionPage& pageInfo(size_t i)const{ return pages[i]; }
    bool isPageLive(size_t i)const{ return i<live.size() && live[i]!=0; }
    // R4 确定性全视域一次性预装：在电影开拍第 0 帧之前或《起始之城》全息展开之前，
    // 按【世界坐标米】锚点（与 RegionPage::box 及 tick() 的 eye 参数严格同系！切勿再减 origin）
    // 一次性将范围内的全部最终稳态几何页装载完毕并可选直接锁定，杜绝“边走边补、随机蹦出”。
    template<class Add>
    bool preloadSphere(V anchor,double detailRadiusM,double groundRadiusM,Add&& add,int* outAdded=nullptr,bool lockAfter=true){
        using namespace region_file;
        if(!readAt || !(length(anchor)<1e6))return false;
        int added=0;
        for(size_t i=visual;i<pages.size();i++){
            if(live[i])continue;
            const RegionPage& p=pages[i];
            const double dist=length(p.box.delta(anchor));
            bool want=(p.kind==Slab || p.kind==Skyline);
            if(p.kind==Ground) want=want || dist<=groundRadiusM;
            else if(p.kind==Structure || p.kind==Detail || p.kind==Leaves || p.kind==Grass)
                want=want || dist<=detailRadiusM;
            if(!want)continue;
            if(!loadVisualPage(int(i),add))return false;
            ++added;
        }
        if(lockAfter)locked=true;
        if(outAdded)*outAdded=added;
        return true;
    }
    // Use a fresh instance per scene. Reader must remain valid for its entire lifetime.
    bool open(uint64_t bytes,Reader reader){
        using namespace region_file;
        Header h;
        if(readAt || !reader || bytes<sizeof(h) || !reader(0,&h,sizeof(h)) ||
           h.magic!=Header{}.magic || h.version!=Header{}.version || h.bytes!=bytes ||
           !(length(h.anchor-origin)<1e-9) || !h.count || h.count>250000)return false;
        uint64_t cursor=sizeof(h)+sizeof(RegionPage)*h.count;
        if(cursor>bytes)return false;
        pages.resize(h.count);
        if(!reader(sizeof(h),pages.data(),h.count*sizeof(RegionPage)) ||
           digest(pages.data(),h.count*sizeof(RegionPage))!=h.checksum)return false;
        visual=0;
        for(const auto& p:pages){
            if(p.offset!=cursor || !p.count || p.count>capacity || p.kind>Grass || !p.box.valid())return false;
            if(p.kind==Solid && &p!=pages.data()+visual++)return false;
            cursor+=p.count*(p.kind==Solid?sizeof(Facet):sizeof(Paint));
            if(cursor>bytes)return false;
        }
        if(cursor!=bytes || !visual || visual==pages.size())return false;
        live.resize(h.count);
        readAt=std::move(reader);
        return true;
    }
    // Absolute metres. The 10 m sphere includes a standing cylinder and hand reach
    // throughout the inner 2.5 m. Keep the previous valid world on a read error.
    bool collision(World& world,V foot){
        using namespace region_file;
        if(!readAt || !(length(foot)<1e6))return false;
        if(indexed && length(foot-centre)<2.5)return true;
        World next;
        for(int i=0;i<100;i++)next.floors[i]={i+1,floorRadius(i),levelRise*i,100.};
        next.begin("Streaming.Collision",1);
        auto& tris=next.parts.front().tris;
        for(size_t i=0;i<visual;i++){
            const RegionPage& p=pages[i];
            if(length(p.box.delta(foot))>10.)continue;
            if(!load(p,solids))return false;
            for(const auto& f:solids){
                Bounds b;b.extend(f.a);b.extend(f.b);b.extend(f.c);
                if(length(b.delta(foot))<=10.)tris.push_back({f.a,f.b,f.c,0.});
            }
        }
        indexSpace(next);
        world=std::move(next);centre=foot;indexed=true;
        return true;
    }
    template<class Add,class Drop>
    bool tick(V eye,V forward,double dt,Add&& add,Drop&& drop,int budget=6000,bool cinematic=false){
        using namespace region_file;
        if(!readAt || !(length(eye)<1e6) || !(length(forward)<1e6))return false;
        // R4 稳态锁：一旦锁定为 SETTLED，严禁在镜头内执行任何新增、卸载或随机增删页操作，
        // 保证已渲染完成的世界画面 100% 稳定零闪烁、零 Pop-in。
        if(locked)return true;
        V motion=eye-last;
        if(started && dt>0 && dt<.5 && length(motion)<4.){
            velocity=velocity+(clampLength(motion/dt,8.)-velocity)*(1.-std::exp(-dt*6.));
        }else velocity={};
        last=eye;started=true;
        V look=unit(forward+velocity*.55);
        wanted.clear();
        // Radii in metres. Large architecture is the skyline itself. It is never
        // drawn twice or swapped for a coplanar proxy at a distance threshold.
        constexpr double radius[]={0.,0.,480.,1400.,96.,38.,9.,5.};
        constexpr double longRange[]={0.,0.,1900.,1900.,370.,166.,56.,26.};
        int drops=0;
        for(size_t i=visual;i<pages.size();i++){
            const RegionPage& p=pages[i];
            V d=p.box.delta(eye);
            double distance=length(d),r=cinematic?longRange[p.kind]:radius[p.kind];
            double ahead=std::max(0.,dot(unit(d),look));
            if(live[i]){
                if(p.kind!=Slab && distance>r*1.55+1. && (cinematic||drops<8)){
                    drop(int(i));live[i]=0;++drops;
                }
                continue;
            }
            if(p.kind!=Slab && distance>r*(1.+.45*ahead))continue;
            double score=distance/(1.+.85*ahead);
            if(p.kind==Slab)score=-100.;
            else if(p.kind==Ground && distance<4.)score=-80.+distance;
            else if(p.kind==Grass || p.kind==Leaves)score+=5.;
            else if(p.kind==Skyline)score=std::min(score,23.+score*.015);
            wanted.emplace_back(score,int(i));
        }
        std::sort(wanted.begin(),wanted.end());
        int adds=0;
        for(auto item:wanted){
            int id=item.second;
            const RegionPage& p=pages[id];
            if(int(p.count)>budget || (!cinematic && adds>=16))break;
            if(!loadVisualPage(id,add))return false;
            budget-=int(p.count);++adds;
        }
        return true;
    }
};
}
