#pragma once
#include "People/Performance.h"
#include <cstdint>
#include <cstring>

namespace ain::people {
enum class Motion:uint8_t { Idle,Talk,Ready,Walk,Carry,Jog,Run,Slash,Block,Roll,Recoil,Pick,Count };
inline Basis frame(V right,V up){
    auto f=unit(cross(up,right));
    if(length(f)<.98)return {};
    auto u=unit(up);
    return {unit(cross(f,u)),f,u};
}
struct MotionLibrary {
    struct Triple {float x,y,z;V value()const{return {x,y,z};}};
    struct Shot{std::array<Triple,33> joint;};
    struct Track {float duration=0,dx=0,dy=0;std::vector<Shot> keys;};
    std::array<Track,size_t(Motion::Count)> tracks;
    bool ready=false;
    bool load(const void* data,size_t n){
        if(!data || n<12)return false;
        static_assert(sizeof(Shot)==396);
        const auto* b=static_cast<const uint8_t*>(data);
        auto take=[&](void* out,size_t count){
            if(n<count)return false;
            std::memcpy(out,b,count);b+=count;n-=count;return true;
        };
        uint32_t head[3];
        if(!take(head,12)||head[0]!=0x31305041||head[1]!=tracks.size()||head[2]!=33)return false;
        decltype(tracks) built;
        for(auto& track:built){
            uint32_t count=0;
            if(!take(&count,4)||count<2||count>600||!take(&track.duration,4)||!take(&track.dx,4)||!take(&track.dy,4))return false;
            if(!(track.duration>0. && track.duration<21.) || !std::isfinite(track.dx+track.dy))return false;
            track.keys.resize(count);
            if(!take(track.keys.data(),count*sizeof(Shot)))return false;
            for(const auto& k:track.keys)for(auto v:k.joint)
                if(!(length(v.value())<8.))return false;
        }
        if(n)return false;
        tracks=std::move(built);ready=true;return true;
    }
    double duration(Motion m)const{return ready?tracks[size_t(m)].duration:1.;}
    BodyPose sample(Motion m,double t,V foot={},double yaw=0,double scale=1.,bool mirror=false)const{
        BodyPose p;
        if(!ready || m>=Motion::Count || !std::isfinite(t+yaw+scale))return p;
        const auto& keys=tracks[size_t(m)].keys;
        const double q=sat(t)*(keys.size()-1);
        const size_t i=std::min(size_t(q),keys.size()-2);
        const double alpha=q-i;
        return decode([&](int id){return keys[i].joint[id].value()*(1.-alpha)+keys[i+1].joint[id].value()*alpha;},m,t,foot,yaw,scale,mirror);
    }
    BodyPose roll(double phase,V foot,double yaw,double scale,bool mirror)const{
        if(!ready || !std::isfinite(phase+yaw+scale))return {};
        // Skip the airborne dive. Swing each segment about its parent so that
        // the crouch can flow into hand support without shrinking the limbs.
        double q=sat(phase),a=0,b=0,w=0;
        Motion from=Motion::Roll,to=Motion::Roll;
        if(q<.18){from=Motion::Ready;w=smooth(q/.18);}
        else if(q<.36){b=.242;w=smooth((q-.18)/.18);}
        else if(q<.78){a=b=.242+(.62-.242)*(q-.36)/.42;}
        else{a=.62+.16*(q-.78)/.22;to=Motion::Ready;w=smooth((q-.78)/.22);}
        auto read=[&](Motion clip,double time,int id){
            const auto& keys=tracks[size_t(clip)].keys;
            double f=time*(keys.size()-1);size_t k=std::min(size_t(f),keys.size()-2);
            return keys[k].joint[id].value()*(1.-(f-k))+keys[k+1].joint[id].value()*(f-k);
        };
        std::array<V,33> v{};
        for(int id=0;id<33;++id){
            int parent=id-1;
            if(id>=7&&id<31){
                int j=(id-7)%12;
                if(j==0)parent=0;
                if(j==4||j==5)parent=3;
                if(j>=8)parent=id-j+7;
            }
            V l=read(from,a,id),r=read(to,b,id);
            if(id==0){v[id]=Z*(l.z*(1-w)+r.z*w);continue;}
            if(id<31){l=l-read(from,a,parent);r=r-read(to,b,parent);}
            v[id]=(id<31?v[parent]:V{})+unit(l*(1-w)+r*w)*(length(l)*(1-w)+length(r)*w);
        }
        return decode([&](int id){return v[id];},Motion::Roll,q,foot,yaw,scale,mirror);
    }
    template<class Read>static BodyPose decode(Read read,Motion m,double t,V foot,double yaw,double scale,bool mirror){
        BodyPose p;
        auto vector=[&](int id){
            V v=read(id);
            if(mirror)v.x=-v.x;
            return turn(v,yaw);
        };
        auto bone=[&](int id){return foot+vector(id)*scale;};
        p.scale=scale;p.phase=sat(t);p.hip=bone(0);
        p.waist=bone(1)*.67+bone(2)*.33;p.ribs=bone(3);
        p.neck=bone(4);p.head=bone(5);
        p.skull=frame(vector(31)*(mirror?-1.:1.),vector(32));
        p.eyes=p.head+p.skull.world({0,.069,.081})*scale;
        p.crown=p.eyes+p.skull.world({0,-.08,.106})*scale;
        for(int j=0;j<2;j++){
            int base=7+12*(mirror?1-j:j);
            p.thigh[j]=bone(base);p.knee[j]=bone(base+1);p.ankle[j]=bone(base+2);p.toe[j]=bone(base+3);
            p.shoulder[j]=bone(base+5);p.elbow[j]=bone(base+6);p.wrist[j]=bone(base+7);
            p.fingers[j]=unit(bone(base+9)-p.wrist[j]);
            p.palm[j]=unit(cross(p.fingers[j],bone(base+8)-bone(base+10)))*(j? -1.:1.);
        }
        p.pelvis=frame(p.thigh[1]-p.thigh[0],p.waist-p.hip);
        p.chest=frame(p.shoulder[1]-p.shoulder[0],p.neck-p.waist);
        p.stride=m==Motion::Run||m==Motion::Jog?1.:m==Motion::Walk||m==Motion::Carry?.55:0.;
        return p;
    }
};
} // namespace ain::people
