#pragma once
// ACM2. Little-endian, metres, Z up, +Y forward. This reader borrows a byte
// window. Keep the backing mapping alive while views exist. No FBX or engine SDK.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string_view>
#include <limits>

namespace ain::motion {
struct Float3 {float x=0,y=0,z=0;};
struct Spin {float x=0,y=0,z=0,w=1;};
struct Transform {Float3 p{};Spin r{};};
struct Cue {uint32_t frame;uint16_t kind,side;float value;};
namespace wire {
constexpr uint32_t magic=0x324d4341u;
constexpr uint16_t version=2,bind=65535u,stationary=65534u,fixed=32768u;
constexpr uint32_t maxBones=1024,maxClips=32768;
struct Header{
    uint32_t code=magic;
    uint16_t revision=version,headerBytes=64;
    uint32_t bytes=0,joints=0,takes=0,bones=0,entries=0;
    uint32_t marker=0x12345678u;
    uint32_t reserved[8]{};
};
struct Bone{int32_t parent=-1;char tag[32]{};Transform rest{};};
struct Entry {
    uint32_t id=0,frames=0;
    uint16_t hz=60,stride=0;
    uint32_t tracks=0,constants=0,keys=0,events=0;
    uint16_t eventCount=0,flags=0;
    char tag[32]{};
};
struct Track {uint16_t q=bind,t=bind;uint32_t box=0;};
struct Bounds {Float3 origin{},step{};};
static_assert(sizeof(Header)==64&&sizeof(Entry)==64&&sizeof(Bone)==64&&sizeof(Track)==8);
static_assert(sizeof(Cue)==12&&sizeof(Bounds)==24&&sizeof(Transform)==28);
static_assert(std::numeric_limits<float>::is_iec559);
template<class T>inline T get(const uint8_t* p){T a;std::memcpy(&a,p,sizeof(T));return a;}
inline bool finite(Float3 a){return std::isfinite(a.x)&&std::isfinite(a.y)&&std::isfinite(a.z);}
inline float norm(Spin a){return a.x*a.x+a.y*a.y+a.z*a.z+a.w*a.w;}
inline Spin normalized(Spin a){
    const float inv=1.f/std::sqrt(std::max(1.e-15f,norm(a)));
    return {a.x*inv,a.y*inv,a.z*inv,a.w*inv};
}
inline Spin blend(Spin a,Spin b,float t){
    const float w=a.x*b.x+a.y*b.y+a.z*b.z+a.w*b.w<0?-t:t;
    return normalized({(1-t)*a.x+w*b.x,(1-t)*a.y+w*b.y,(1-t)*a.z+w*b.z,(1-t)*a.w+w*b.w});
}
// Two bits select the omitted component. Three signed magnitudes have 15 bits
// each. The omitted component is nonnegative after antipodal canonicalization.
inline Spin rotation(const uint8_t* p){
    const uint64_t packed=get<uint32_t>(p)|(uint64_t(get<uint16_t>(p+4))<<32);
    const unsigned omitted=unsigned(packed>>45)&3u;
    constexpr float k=.7071067811865475f/16383.f;
    float f[4]{},s=0;unsigned j=0;
    for(unsigned i=0;i<4;i++)if(i!=omitted){
        f[i]=float(int((packed>>(15*j))&32767)-16383)*k;
        s+=f[i]*f[i];++j;
    }
    f[omitted]=std::sqrt(std::max(0.f,1.f-s));
    const Spin q{f[0],f[1],f[2],f[3]};
    return s>1.f?normalized(q):q;
}
inline Float3 translation(const uint8_t* p,Bounds box){
    return {box.origin.x+box.step.x*get<uint16_t>(p),
        box.origin.y+box.step.y*get<uint16_t>(p+2),box.origin.z+box.step.z*get<uint16_t>(p+4)};
}
inline Float3 lerp(Float3 a,Float3 b,float t){return {a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t,a.z+(b.z-a.z)*t};}
}
struct Sample {
    const uint8_t* data=nullptr;
    uint32_t bones=0,count=0;
    wire::Entry clip{};
    explicit operator bool()const{return data!=nullptr;}
    double duration()const{return data?double(clip.frames-1)/clip.hz:0.;}
    bool cue(uint32_t i,Cue& c)const{
        if(!data||i>=clip.eventCount)return false;
        c=wire::get<Cue>(data+clip.events+i*sizeof(Cue));return true;
    }
    // Decoding never walks previous keys or materializes an entire clip.
    bool sample(double seconds,Transform* out,uint32_t capacity)const{
        if(!data||!out||capacity<count||!std::isfinite(seconds))return false;
        const double position=std::clamp(seconds*clip.hz,0.,double(clip.frames-1));
        const uint32_t lo=uint32_t(position),hi=std::min(lo+1,clip.frames-1);
        const float t=float(position-lo);
        const auto* a=data+clip.keys+size_t(lo)*clip.stride;
        const auto* b=data+clip.keys+size_t(hi)*clip.stride;
        for(uint32_t i=0;i<count;++i){
            auto ch=wire::get<wire::Track>(data+clip.tracks+sizeof(wire::Track)*i);
            Transform val=wire::get<Transform>(data+bones+sizeof(wire::Bone)*i+36);
            if(ch.q!=wire::bind){
                if(ch.q&wire::fixed)val.r=wire::rotation(data+clip.constants+(ch.q&32767));
                else{
                    val.r=wire::rotation(a+ch.q);
                    if(t>0)val.r=wire::blend(val.r,wire::rotation(b+ch.q),t);
                }
            }
            if(ch.t!=wire::bind){
                const auto box=wire::get<wire::Bounds>(data+ch.box);
                if(ch.t==wire::stationary)val.p=box.origin;
                else{
                    val.p=wire::translation(a+ch.t,box);
                    if(t>0)val.p=wire::lerp(val.p,wire::translation(b+ch.t,box),t);
                }
                if(!wire::finite(val.p))return false;
            }
            out[i]=val;
        }
        return true;
    }
};
class Bank {
    const uint8_t* base=nullptr;
    wire::Header h{};
    wire::Entry getEntry(uint32_t i)const{
        return wire::get<wire::Entry>(base+h.entries+size_t(i)*sizeof(wire::Entry));
    }
public:
    bool attach(const void* bytes,size_t n){
        base=nullptr;h={};
        if(!bytes||n<sizeof(wire::Header)||n>UINT32_MAX)return false;
        auto* d=static_cast<const uint8_t*>(bytes);
        auto a=wire::get<wire::Header>(d);
        if(a.code!=wire::magic||a.revision!=wire::version||a.headerBytes!=sizeof(a)||a.marker!=0x12345678||
           n!=a.bytes||!a.joints||a.joints>wire::maxBones||!a.takes||a.takes>wire::maxClips)return false;
        auto fits=[n](uint64_t o,uint64_t len){return o<=n&&len<=n-o;};
        if(a.bones<sizeof(a)||!fits(a.bones,a.joints*sizeof(wire::Bone))||
           a.entries<a.bones+a.joints*sizeof(wire::Bone)||!fits(a.entries,a.takes*sizeof(wire::Entry)))return false;
        for(uint32_t i=0;i<a.joints;++i){
            auto b=wire::get<wire::Bone>(d+a.bones+i*sizeof(wire::Bone));
            const float q2=wire::norm(b.rest.r);
            if(b.parent>=int(i)||b.parent< -1||b.tag[31]||!b.tag[0]||
              !wire::finite(b.rest.p)||!(q2>.999f&&q2<1.001f))return false;
        }
        uint32_t last=0;
        uint64_t bound=a.entries+a.takes*sizeof(wire::Entry);
        for(uint32_t i=0;i<a.takes;++i){
            auto c=wire::get<wire::Entry>(d+a.entries+size_t(i)*sizeof(wire::Entry));
            if((i&&c.id<=last)||!c.hz||c.hz>480||!c.frames||c.tag[31]||!c.tag[0]||
               c.tracks<bound||c.stride>=wire::fixed||c.stride%6u||!fits(c.tracks,a.joints*sizeof(wire::Track))||
               c.constants<c.tracks+a.joints*sizeof(wire::Track)||c.keys<c.constants||
               !fits(c.keys,uint64_t(c.frames)*c.stride)||
               c.events<uint64_t(c.keys)+uint64_t(c.frames)*c.stride||!fits(c.events,sizeof(Cue)*c.eventCount))return false;
            for(uint32_t j=0;j<a.joints;++j){
                auto t=wire::get<wire::Track>(d+c.tracks+j*sizeof(wire::Track));
                if(t.q!=wire::bind){
                    if(t.q&wire::fixed){if(uint64_t(c.constants)+(t.q&32767)+6>c.keys)return false;}
                    else if(t.q+6>c.stride||t.q%6u)return false;
                }
                if(t.t!=wire::bind){
                    if(t.box<c.constants||uint64_t(t.box)+sizeof(wire::Bounds)>c.keys)return false;
                    if(t.t!=wire::stationary&&(t.t+6>c.stride||t.t%6u))return false;
                    auto box=wire::get<wire::Bounds>(d+t.box);
                    if(!wire::finite(box.origin)||!wire::finite(box.step)||box.step.x<0||box.step.y<0||box.step.z<0)return false;
                }
            }
            uint32_t prior=0;
            for(unsigned j=0;j<c.eventCount;++j){
                auto event=wire::get<Cue>(d+c.events+sizeof(Cue)*j);
                if(event.frame<prior||event.frame>=c.frames||!std::isfinite(event.value))return false;
                prior=event.frame;
            }
            last=c.id;bound=uint64_t(c.events)+sizeof(Cue)*c.eventCount;
        }
        base=d;h=a;return true;
    }
    uint32_t clips()const{return base?h.takes:0;}
    uint32_t joints()const{return base?h.joints:0;}
    wire::Bone bone(uint32_t i)const{
        return !base||i>=h.joints?wire::Bone{}:wire::get<wire::Bone>(base+h.bones+size_t(i)*sizeof(wire::Bone));
    }
    Sample at(uint32_t i)const{
        return base&&i<h.takes?Sample{base,h.bones,h.joints,getEntry(i)}:Sample{};
    }
    Sample find(uint32_t id)const{
        uint32_t lo=0,hi=clips();
        while(lo<hi){uint32_t m=lo+(hi-lo)/2;if(getEntry(m).id<id)lo=m+1;else hi=m;}
        return lo<clips()&&getEntry(lo).id==id?at(lo):Sample{};
    }
};
}
