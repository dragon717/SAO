#pragma once
#include "People/Performance.h"
#include "Animation/MotionBank.h"
#include "Wear/Player.h"

namespace ain::people {
// The field consumes the same solved 60 Hz bank and T-pose as the fitting
// room. The bank is stored once, after the indexed surface, and viewed in place.
struct Traveler {
    using Triple=motion::Float3;
    using Key=motion::Transform;
    static constexpr uint32_t tag=0x31525441; // ATR1
    struct Rest {
        Triple hip,waist,ribs,nape,head,eyes;
        struct Side {Triple shoulder,elbow,wrist,hip,knee,ankle;} limb[2];
        float scale;
    };
    struct Header {
        uint32_t signature=tag,role=0,count=0,indices=0,deltas=0,bytes=0;
        Rest rest{};
    };
    struct Point {
        Triple pos,normal;
        uint32_t rgb;
        uint8_t joint[4],weight[4],part,rough,metal,reserved;
    };
    struct Shape {uint32_t index,code;Triple delta;};
    struct SkinFrame {
        BodyPose pose;
        std::array<Pose,30> bones;
        double expression[4]{};
        V glance{};
        void focus(V target){
            V local=pose.skull.local(target-pose.eyes);
            if(local.y<=.04)return;
            double horizontal=std::atan2(local.x,local.y),vertical=std::atan2(local.z,std::hypot(local.x,local.y));
            glance.x=std::clamp(horizontal,-.39,.39)*.0064;
            glance.z=std::clamp(vertical,-.24,.21)*.004;
        }
    };
    static_assert(sizeof(Header)==244 && sizeof(Point)==40 && sizeof(Shape)==20);
    Header info{};
    std::vector<Point> points;
    std::vector<uint32_t> triangles;
    std::vector<Shape> shapes;
    std::vector<uint8_t> bytes;
    motion::Bank bank;
    Traveler()=default;
    Traveler(const Traveler&)=delete;
    Traveler& operator=(const Traveler&)=delete;
    static V vec(Triple a){return {a.x,a.y,a.z};}
    static Basis basis(motion::Spin r){
        const V q{r.x,r.y,r.z};
        auto rot=[&](V a){return a+cross(q,cross(q,a)+a*r.w)*2.;};
        return {rot(X),rot(Y),rot(Z)};
    }
    bool load(const void* data,size_t n,bool surfaceOnly=false){
        if(!data || n<sizeof(Header) || n>16*1024*1024)return false;
        Header h;
        std::memcpy(&h,data,sizeof(h));
        if(h.signature!=tag || h.role>1 || !(h.rest.scale>.55 && h.rest.scale<1.25) ||
           h.count<100 || h.count>120000 || h.indices<300 || h.indices>720000 ||
           h.indices%3 || h.deltas>4*h.count || n!=sizeof(h)+h.count*sizeof(Point)+
           h.indices*sizeof(uint32_t)+h.deltas*sizeof(Shape)+h.bytes)return false;
        const auto* cursor=static_cast<const uint8_t*>(data)+sizeof(h);
        auto read=[&](auto& array,size_t count){
            array.resize(count);
            if(count)std::memcpy(array.data(),cursor,count*sizeof(array[0]));
            cursor+=count*sizeof(array[0]);
        };
        read(points,h.count);read(triangles,h.indices);read(shapes,h.deltas);
        for(const auto& v:points){
            int sum=0;
            for(int k=0;k<4;++k){if(v.joint[k]>=30)return false;sum+=v.weight[k];}
            const auto normal=vec(v.normal);
            if(sum!=255 || !(length(vec(v.pos))<2.4) || !(std::abs(dot(normal,normal)-1.)<.015) || v.part>3)return false;
        }
        for(auto i:triangles)if(i>=h.count)return false;
        for(auto& s:shapes)if(s.index>=h.count || s.code>3 || !(length(vec(s.delta))<.18))return false;
        bank={};bytes.clear();
        if(surfaceOnly){info=h;return true;}
        read(bytes,h.bytes);
        if(!bank.attach(bytes.data(),bytes.size()) || bank.clips()!=61 || bank.joints()!=42 ||
           bank.bone(0).tag!=std::string_view("pelvis") || bank.bone(40).tag!=std::string_view("tracking"))return false;
        for(unsigned k=1;k<=61;k++){
            auto take=bank.find(k);
            if(!take || take.clip.hz!=60)return false;
        }
        info=h;return true;
    }
    bool sample(unsigned id,double u,V foot,double yaw,SkinFrame& result)const{
        auto take=bank.find(id);std::array<Key,42> key{};
        if(!take || !std::isfinite(u) || !take.sample(sat(u)*take.duration(),key.data(),key.size()))return false;
        auto& p=result.pose;
        const auto& rest=info.rest;
        auto xyz=[&](int i){return vec(key[i].p);};
        auto local=[&](int i,Triple a){return xyz(i)+basis(key[i].r).world(vec(a));};
        // Gameplay drives displacement. Remove the authored planar trajectory
        // exactly once, retaining the vertical arc of the head, feet and pelvis.
        const bool tumbling=id==10 || (id>=53 && id<=55);
        const V base=foot-turn(flat(tumbling?xyz(40):local(0,rest.hip)),yaw);
        auto world=[&](V a){return base+turn(a,yaw);};
        auto& b=result.bones;
        for(unsigned k=0;k<b.size();++k){
            Basis ax=basis(key[k].r);
            b[k]={world(xyz(k)),{turn(ax.x,yaw),turn(ax.y,yaw),turn(ax.z,yaw)}};
        }
        auto joint=[&](int i,Triple at){return world(local(i,at));};
        p.hip=joint(0,rest.hip);p.waist=joint(1,rest.waist);p.ribs=joint(3,rest.ribs);
        p.neck=joint(3,rest.nape);p.head=joint(5,rest.head);p.eyes=joint(5,rest.eyes);
        p.pelvis=b[0].r;p.chest=b[3].r;p.skull=b[5].r;
        p.crown=p.head+p.skull.z*.142;
        p.scale=rest.scale;p.phase=sat(u);
        for(int side=0;side<2;++side){
            const int a=6+12*side;
            const auto& src=rest.limb[side];
            p.shoulder[side]=b[a].p;p.elbow[side]=b[a+1].p;p.wrist[side]=b[a+2].p;
            p.thigh[side]=b[a+8].p;p.knee[side]=b[a+9].p;p.ankle[side]=b[a+10].p;
            p.toe[side]=p.ankle[side]+b[a+11].r.y*.096;
            p.fingers[side]=b[a+6].r.x*(side?1.:-1.);p.palm[side]=-b[a+6].r.z;
            auto pivot=[&](int k,Triple at,V target){b[k].p=target-b[k].r.world(vec(at));};
            pivot(a,src.shoulder,p.shoulder[side]);
            for(int k:{a+1,a+2,a+3,a+4})pivot(k,src.elbow,p.elbow[side]);
            pivot(a+6,src.wrist,p.wrist[side]);
            pivot(a+8,src.hip,p.thigh[side]);pivot(a+9,src.knee,p.knee[side]);
            pivot(a+10,src.knee,p.knee[side]);
        }
        result.expression[0]=sat(xyz(38).x);result.expression[1]=sat(xyz(38).y);
        result.expression[2]=sat(xyz(38).z);result.expression[3]=sat(xyz(39).x);
        const double t=take.duration()*sat(u);
        result.glance={.00039*std::sin(1.67*t)+.00012*std::sin(4.46*t),0,.00019*std::cos(2.16*t)};
        return true;
    }
    void draw(Mesh& mesh,SkinFrame frame,const BodyPose& corrected,double floorZ,int layer)const;
};
inline void Traveler::draw(Mesh& mesh,SkinFrame frame,const BodyPose& p,double floorZ,int layer)const{
    const auto start=uint32_t(mesh.vertices.size());
    const auto& original=frame.pose;
    auto& bones=frame.bones;
    // Rebase the affected limbs after articulation limits. The solver never
    // moves the headset, tracked hands or player collision capsule.
    const V lift=p.hip-original.hip;
    for(int k=0;k<6;++k)bones[k].p=bones[k].p+lift;
    for(int side=0;side<2;++side){
        const int a=6+12*side;
        auto shift=[&](int k,V oldBase,V oldEnd,V base,V end){
            auto& joint=bones[k];
            V from=unit(oldEnd-oldBase),to=unit(end-base),ax=cross(from,to);
            double radians=std::atan2(length(ax),dot(from,to));
            auto rotate=[&](V v){return wear::rotate(v,ax,radians);};
            joint.p=base+rotate(joint.p-oldBase);
            joint.r={rotate(joint.r.x),rotate(joint.r.y),rotate(joint.r.z)};
        };
        for(int k:{a,a+1,a+5})shift(k,original.shoulder[side],original.elbow[side],p.shoulder[side],p.elbow[side]);
        for(int k:{a+2,a+3,a+4,a+6})shift(k,original.elbow[side],original.wrist[side],p.elbow[side],p.wrist[side]);
        shift(a+8,original.thigh[side],original.knee[side],p.thigh[side],p.knee[side]);
        for(int k:{a+9,a+10,a+11})shift(k,original.knee[side],original.ankle[side],p.knee[side],p.ankle[side]);
    }
    mesh.vertices.reserve(start+points.size());
    mesh.indices.reserve(mesh.indices.size()+triangles.size());
    for(const auto& v:points){
        const V src=vec(v.pos),normal=vec(v.normal);
        V pos{},n{};
        for(int k=0;k<4 && v.weight[k];++k){
            const auto& bone=bones[v.joint[k]];
            const double w=v.weight[k]/255.;
            pos=pos+bone.at(src)*w;n=n+bone.r.world(normal)*w;
        }
        if(v.part==3){
            V target=frame.glance*(v.reserved?.74:1.);
            target.y=-(src.x>0?1.:-1.)*target.x*.29+.103*target.z;
            pos=pos+p.skull.world(target*(1.-smooth((frame.expression[0]-.3)/.57)));
        }
        if(v.part==2 && info.role && src.z<1.345){
            // The long fall of the hair is supported by the back, not the
            // head alone. Keep the ends outside the quilt / cuirass in a roll.
            const double w=smooth((1.345-src.z)/.205);
            V drape=bones[3].at(src);
            pos=pos+(drape-pos)*(.87*w);
            const V top=(p.shoulder[0]+p.shoulder[1])*.5;
            const V spine=unit(top-p.hip);
            const V front=unit(cross(spine,p.chest.x));
            const double backLock=smooth((-.014-src.y)/.063);
            const double fall=smooth((1.357-src.z)/.164);
            // Offset the fall as a volume. Clamping every strand to a plane
            // destroys depth order and causes shimmering at the crossing.
            pos=pos-front*(backLock*fall*(.075+.012*layer))-
                p.chest.x*(backLock*fall*src.x*.19);
            pos.z=std::max(pos.z,floorZ+.006);
        }
        const bool fabric=v.part==0;
        mesh.add({pos,unit(n),fabric?src.x:0.,fabric?src.z:0.,v.rgb,v.rough/255.f,v.metal/255.f});
    }
    for(const auto& s:shapes){
        auto& at=mesh.vertices[start+s.index].position;
        at=at+p.skull.world(vec(s.delta))*frame.expression[s.code];
    }
    for(auto k:triangles)mesh.indices.push_back(k+start);
}
} // namespace ain::people
