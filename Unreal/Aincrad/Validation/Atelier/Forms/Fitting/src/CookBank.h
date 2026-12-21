#pragma once
#include "MotionBank.h"
#include <array>
#include <vector>
#include <fstream>
#include <string>
#include <stdexcept>
namespace ain::motion::cook {
using std::vector;
inline void require(bool cond,const char* why){if(!cond)throw std::runtime_error(why);}
struct Bytes{
    vector<uint8_t> src;
    uint32_t size()const{require(src.size()<UINT32_MAX,"oversize");return uint32_t(src.size());}
    uint32_t reserve(size_t n){uint32_t i=size();require(n<UINT32_MAX-i,"range");src.resize(i+n);return i;}
    template<class T>void put(size_t i,const T& v){
        require(i<=size()&&size()-i>=sizeof(T),"offset");memcpy(src.data()+i,&v,sizeof(T));
    }
    template<class T>uint32_t append(const T& a){uint32_t i=reserve(sizeof(T));put(i,a);return i;}
    void pad(){while(size()%4)src.push_back(0);}
};
inline std::array<uint8_t,6> compress(Spin q){
    q=wire::normalized(q);
    const float f[]={q.x,q.y,q.z,q.w};unsigned m=0;
    for(unsigned i=1;i<4;i++)if(std::abs(f[i])>std::abs(f[m]))m=i;
    const float scale=(f[m]<0?-1.f:1.f)*16383.f*1.41421356237f;
    uint64_t packed=uint64_t(m)<<45;unsigned bit=0;
    for(unsigned i=0;i<4;i++)if(i!=m){
        auto x=std::clamp(std::lround(f[i]*scale)+16383l,0l,32766l);
        packed|=uint64_t(x)<<bit;bit+=15;
    }
    std::array<uint8_t,6> out{};memcpy(out.data(),&packed,6);return out;
}
inline bool near(Spin a,Spin b){
    const float s=a.x*b.x+a.y*b.y+a.z*b.z+a.w*b.w<0?-1.f:1.f;
    return wire::norm({a.x-b.x*s,a.y-b.y*s,a.z-b.z*s,a.w-b.w*s})<2.5e-11f;
}
inline bool near(Float3 a, Float3 b){
    return std::max({std::abs(a.x-b.x),std::abs(a.y-b.y),std::abs(a.z-b.z)})<=.000001f;
}
inline void tag(char(&a)[32],const std::string& t){
 require(!t.empty()&&t.size()<sizeof a,"overlong name");std::memcpy(a,t.data(),t.size());
}
struct Take{
    uint32_t id=0;uint16_t hz=60;std::string name;
    vector<Transform> data;
    vector<Cue> cues;
};
inline Bytes assemble(const vector<wire::Bone>& bones,const vector<Take>& takes){
    require(!takes.empty()&&!bones.empty(),"empty tracks");
    Bytes b;wire::Header h;
    h.joints=uint32_t(bones.size());h.takes=uint32_t(takes.size());
    require(h.joints<=wire::maxBones&&h.takes<=wire::maxClips,"count");
    b.append(h);h.bones=b.size();for(const auto& j:bones)b.append(j);
    h.entries=b.reserve(h.takes*sizeof(wire::Entry));
    for(size_t i=0;i<takes.size();i++){
        const Take& clip=takes[i];
        require(!clip.data.empty()&&clip.data.size()%h.joints==0,"bad take");
        wire::Entry e;e.id=clip.id;e.hz=clip.hz;e.frames=uint32_t(clip.data.size()/h.joints);tag(e.tag,clip.name);
        b.pad();e.tracks=b.reserve(h.joints*sizeof(wire::Track));
        e.constants=b.size();
        vector<wire::Track> info(h.joints);
        vector<wire::Bounds> boxes(h.joints);
        for(uint32_t j=0;j<h.joints;++j){
            const Transform& first=clip.data[j];
            auto& tr=info[j];auto& box=boxes[j];
            Float3 lo=first.p,hi=lo;bool same=true;
            for(uint32_t k=0;k<e.frames;k++){
                auto& a=clip.data[k*h.joints+j];
                require(wire::finite(a.p)&&std::abs(wire::norm(a.r)-1)<.0005f,"invalid key");
                same=same&&near(first.r,a.r);
                lo={std::min(lo.x,a.p.x),std::min(lo.y,a.p.y),std::min(lo.z,a.p.z)};
                hi={std::max(hi.x,a.p.x),std::max(hi.y,a.p.y),std::max(hi.z,a.p.z)};
            }
            if(!same){tr.q=e.stride;e.stride+=6;}
            else if(!near(first.r,bones[j].rest.r)){
                auto off=b.append(compress(first.r))-e.constants;
                require(off<32766,"constant table");tr.q=uint16_t(wire::fixed|off);
            }
            bool fixed=near(lo,hi);
            if(!fixed||!near(first.p,bones[j].rest.p)){
                box.origin=lo;
                box.step={(hi.x-lo.x)/65535.f,(hi.y-lo.y)/65535.f,(hi.z-lo.z)/65535.f};
                tr.box=b.append(box);
                if(fixed)tr.t=wire::stationary;
                else{tr.t=e.stride;e.stride+=6;}
            }
            b.put(e.tracks+j*sizeof(wire::Track),tr);
        }
        b.pad();e.keys=b.reserve(size_t(e.frames)*e.stride);
        auto quant=[](float x,float l,float d)->uint16_t{return d<1.e-14f?0:uint16_t(std::clamp(std::lround((x-l)/d),0l,65535l));};
        for(uint32_t k=0;k<e.frames;k++)for(uint32_t j=0;j<h.joints;j++){
            size_t frame=e.keys+size_t(k)*e.stride;
            auto& x=clip.data[k*h.joints+j];auto& t=info[j];
            if(t.q<wire::fixed)b.put(frame+t.q,compress(x.r));
            if(t.t<wire::fixed){
                auto lo=boxes[j].origin,step=boxes[j].step;
                std::array<uint16_t,3> a{quant(x.p.x,lo.x,step.x),quant(x.p.y,lo.y,step.y),quant(x.p.z,lo.z,step.z)};
                b.put(frame+t.t,a);
            }
        }
        b.pad();e.events=b.size();require(clip.cues.size()<=65535,"cue count");e.eventCount=uint16_t(clip.cues.size());
        for(auto c:clip.cues)b.append(c);
        b.put(h.entries+i*sizeof(e),e);
    }
    h.bytes=b.size();b.put(0,h);
    Bank verification;require(verification.attach(b.src.data(),b.src.size()),"archive invalid");
    return b;
}
inline void store(const std::string& file,const Bytes& bytes){
    std::ofstream f(file,std::ios::binary);
    require(f.write((const char*)bytes.src.data(),bytes.src.size()).good(),"write");
}
} // namespace ain::motion::cook
