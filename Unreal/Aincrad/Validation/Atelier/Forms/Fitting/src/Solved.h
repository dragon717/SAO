#pragma once
#include "Trial.h"
namespace rehearsal {
struct ReadyTrack {
    // 6 body transforms, 12 channels per limb pair, 4 props, 4 controls.
    static constexpr int channels=42;
    using Buffer=std::array<mo::Transform,channels>;
    using States=std::array<int,12>;
    static std::string label(unsigned i){
        static const char* core[]={"pelvis","abdomen","ribs","chest","neck","head"};
        static const char* halves[]={"upperArm","elbow","forearm","wristTwist","fingerCurl","collar","grip","fingerShape",
                                  "thigh","knee","shin","ankle"};
        static const char* cues[]={"prop0","extent0","prop1","extent1","prop2","extent2","prop3","extent3",
                              "expression","expression2","tracking","pulse"};
        if(i<6)return core[i];
        if(i<30)return std::string(i<18?"left.":"right.")+halves[(i-6)%12];
        return cues[i-30];
    }
    static States switches(const Scene& s){
        States mode{};
        for(int j:{0,1}){
            mode[j]=s.rig.legs[j].planted;
            mode[j+2]=int(s.rig.arms[j].hand.fingers.item);
        }
        for(int j=0;j<4;j++){
            mode[4+2*j]=int(s.props[j].kind);
            mode[5+2*j]=s.props[j].held;
        }
        return mode;
    }
    static Buffer encode(const Scene& scene){
        const auto& f=scene.rig;Buffer out{};
        int i=0;
        auto x=[&](Xform a){out.at(i++)=packed(a);};
        auto push=[&](V p,Q q=Q{}){x({q,p});};
        for(auto t:{f.root,f.abdomen,f.ribs,f.chest,f.neck,f.head})x(t);
        for(int j:{0,1}){
            auto& arm=f.arms[j];auto& L=f.legs[j];auto& h=arm.hand;auto& c=h.fingers;
            push(arm.chain.a,arm.upper);push(arm.chain.m,arm.elbow);push(arm.chain.b,arm.fore);
            push({arm.twist,arm.ulnar,arm.flex},arm.proximal);push({c.amount,c.match,c.spread},arm.distal);
            x(arm.collar);push(h.grasp,h.attitude);push({c.slant,c.radius,c.point});
            push(L.chain.a,L.thigh);push(L.chain.m,L.knee);push(L.chain.b,L.shin);x(L.foot);
        }
        for(auto& prop:scene.props){
            push(prop.t.p,attitude(prop.t));push({prop.size,prop.param,prop.length});
        }
        push({f.face.close,f.face.talk,f.face.smile});push({f.face.focus,scene.yaw,0});
        push(scene.track);push({scene.hit,scene.wave,scene.fall});
        ok(i==channels,"wrong pose field count");
        return out;
    }
    static Scene unpackPose(const Rest& rest,int take,double u,const States& states,const Buffer& in){
        int i=0;
        auto next=[&](){return unpack(in.at(i++));};
        auto part=[&](V& point,Q& rot){auto a=next();point=a.p;rot=a.r;};
        Scene scene;scene.id=take;scene.phase=u;scene.time=(score.at(take-1).frames-1)*u/60.;
        auto& f=scene.rig;
        f.root=next();f.abdomen=next();f.ribs=next();f.chest=next();f.neck=next();f.head=next();
        f.pelvis=f.root(rest.hip);f.sternum=f.chest(rest.chest);f.nape=f.chest(rest.neck);
        f.skull=f.head(rest.head);
        f.mouth=f.head({0.,rest.female?.066:.070,rest.female?1.354:1.397});
        f.sight=f.head({0.,.057,rest.female?1.405:1.449});
        for(int j:{0,1}){
            auto& arm=f.arms[j];auto& h=arm.hand;auto& c=h.fingers;auto& L=f.legs[j];
            part(arm.chain.a,arm.upper);part(arm.chain.m,arm.elbow);part(arm.chain.b,arm.fore);
            V d;
            part(d,arm.proximal);arm.twist=d.x;arm.ulnar=d.y;arm.flex=d.z;
            part(d,arm.distal);c.amount=d.x;c.match=d.y;c.spread=d.z;
            arm.collar=next();part(h.grasp,h.attitude);
            auto a=next().p;c.slant=a.x;c.radius=a.y;c.point=a.z;c.item=Item(states[j+2]);
            h.wrist=arm.chain.b;h.frameF=h.attitude.x()*sign(j);h.thumb=h.attitude.y();h.down=-h.attitude.z();
            h.axis=unit(h.thumb*std::cos(c.slant)+h.frameF*std::sin(c.slant));
            h.edge=unit(h.frameF*std::cos(c.slant)-h.thumb*std::sin(c.slant));
            arm.flexAxis=unit(cross(arm.chain.m-arm.chain.a,arm.chain.b-arm.chain.m))*sign(j);
            part(L.chain.a,L.thigh);part(L.chain.m,L.knee);part(L.chain.b,L.shin);L.foot=next();
            L.planted=states[j]!=0;
        }
        for(int j=0;j<4;++j){
            auto p=next();V extra=next().p;
            scene.props[j]={Thing(states[4+2*j]),states[5+2*j],toolAt(p.p,p.r),extra.x,extra.y,extra.z};
        }
        V a=next().p,b=next().p;
        f.face={a.x,a.y,a.z,b.x};scene.yaw=b.y;
        scene.track=next().p;V effects=next().p;
        scene.hit=effects.x;scene.wave=effects.y;scene.fall=effects.z;
        ok(i==channels,"pose read");
        return scene;
    }
};
struct Playback {
    mo::MappedBank file;
    const Rest& r;
    explicit Playback(const Rest& target):r(target){
        ok(file.open(r.female?"../clips/Asuna-61.acm":"../clips/Kirito-61.acm"),"no solved motion data");
        auto& b=file.view();
        ok(b.joints()==ReadyTrack::channels&&b.clips()==score.size(),"wrong pose schema");
        for(int j=0;j<ReadyTrack::channels;j++)ok(b.bone(j).tag==ReadyTrack::label(j),"wrong pose layout");
        for(unsigned i=1;i<=b.clips();i++){
            auto entry=b.find(i);
            ok(entry&&entry.clip.hz==60&&entry.clip.frames==unsigned(score[i-1].frames),"time mismatch");
            ReadyTrack::States last{};unsigned mask=0;
            for(int q=0;q<entry.clip.eventCount;++q){
                mo::Cue bit{};
                ok(entry.cue(q,bit)&&bit.kind==1&&bit.side<last.size(),"unknown control");
                int high=bit.side<2?1:bit.side<4?int(Item::Plant):bit.side%2?2:int(Thing::Bracket);
                int low=(bit.side>=4&&bit.side%2)?-1:0;
                ok(bit.value>=low&&bit.value<=high&&std::floor(bit.value)==bit.value,"invalid control");
                if(bit.frame==0)mask|=1u<<bit.side;
            }
            ok(mask==0xfff,"incomplete initial state");
        }
    }
    Scene read(int id,double u)const{
        auto clip=file.view().find(id);ReadyTrack::Buffer buf;
        ok(bool(clip)&&std::isfinite(u),"invalid take");u=clamp(u);
        ok(clip.sample(clip.duration()*u,buf.data(),buf.size()),"bad playback");
        auto tick=uint32_t(std::floor(u*(clip.clip.frames-1)+1.e-7));
        ReadyTrack::States pose{};
        for(uint32_t v=0;v<clip.clip.eventCount;v++){
            mo::Cue c{};if(!clip.cue(v,c)||c.frame>tick)break;
            pose[c.side]=int(c.value);
        }
        return ReadyTrack::unpackPose(r,id,u,pose,buf);
    }
};
}
