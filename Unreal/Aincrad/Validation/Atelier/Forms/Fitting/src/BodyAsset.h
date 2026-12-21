#pragma once
#include "Kinematics.h"
namespace rehearsal {
enum class PartKind {Skin,Face,Hair};
enum class JointRole {
    Pelvis,Abdomen,Ribs,Chest,Neck,Skull,Clavicle,Arm,JointElbow,ForeLow,ForeHigh,Hand,
    Digit,Thigh,Knee,Shin,Foot,Toe
};
struct Channel {
    V base{};
    string name;
    JointRole role=JointRole::Pelvis;
    int side=0,digit=-1,link=0,parent=-1;
};
struct RestSide {
    V collar,arm,elbow,wrist,hip,knee,ankle,toe;
    V knuckle[5][3]{};
    double upper=0,lower=0,thigh=0,shin=0,handScale=1;
    double reach()const{return upper+lower;}
    double length()const{return thigh+shin;}
};
struct Rest {
    V hip,waist,chest,neck,head;
    RestSide side[2];
    double floor=0,leg=0,scale=1;
    bool female=false;
    double stand()const{return hip.z-floor;}
};
struct FaceDelta {uint32_t id;V d;};
struct PoseWeight {double close=0,talk=0,smile=0,focus=0;};
struct BodyAsset{
    Geometry raw;
    vector<Channel> channels;
    vector<Influence> binding;
    vector<PartKind> group;
    vector<FaceDelta> closure,mouth,smile,focus;
    vector<uint32_t> feet[2],hand[2];
    std::map<string,unsigned> index;
    size_t skinEnd=0,hairBegin=0;
    Rest rest;
    V pivot(const string& name)const{
        auto it=index.find(name);if(it==index.end())throw std::runtime_error("missing joint "+name);
        return channels.at(it->second).base;
    }
    static void classify(Channel& bone){
        using B=JointRole;
        const auto& n=bone.name;
        auto has=[&](const char* s){return n.find(s)!=string::npos;};
        bone.side=has("_R")||has("Right ")?1:0;
        const string digits[]={"Thumb","IndexFinger","MiddleFinger","RingFinger","LittleFinger"};
        for(int i=0;i<5;++i)if(n.rfind(digits[i],0)==0){
            bone.digit=i;bone.role=B::Digit;
            bone.link=n.at(digits[i].size())-'0'-(i!=0);
            ok(bone.link>=0&&bone.link<3,"finger link");return;
        }
        if(has("shoulder"))bone.role=B::Clavicle;
        else if(has("forearm01"))bone.role=B::ForeLow;
        else if(has("forearm02")||has("_wrist_")||has("cf_d_hand"))bone.role=B::ForeHigh;
        else if(has("_arm0"))bone.role=B::Arm;
        else if(has("_elbo"))bone.role=B::JointElbow;
        else if(has("cf_s_hand")||has(" wrist"))bone.role=B::Hand;
        else if(has("thigh"))bone.role=B::Thigh;
        else if(has("knee"))bone.role=B::Knee;
        else if(has("_leg0"))bone.role=B::Shin;
        else if(has(" ankle"))bone.role=B::Foot;
        else if(has(" toe"))bone.role=B::Toe;
        else if(has("neck")||n=="Neck")bone.role=B::Neck;
        else if(has("head")||n=="Head"||has("FaceRoot"))bone.role=B::Skull;
        else if(has("spine01")||has("waist01"))bone.role=B::Abdomen;
        else if(has("spine02"))bone.role=B::Ribs;
        else if(has("spine03")||has("bust")||has("bnip"))bone.role=B::Chest;
    }
    explicit BodyAsset(const string& asset){
        raw=open_asset(asset);
        const string path="../glb/"+asset+".glb";
        cgltf_options opt={};cgltf_data* d=nullptr;
        ok(cgltf_parse_file(&opt,path.c_str(),&d)==cgltf_result_success,"read actor");
        std::unique_ptr<cgltf_data,decltype(&cgltf_free)> clean(d,cgltf_free);
        ok(cgltf_load_buffers(&opt,d,path.c_str())==cgltf_result_success,"actor buffers");
        const auto& skin=*d->skins;
        channels.resize(skin.joints_count);
        for(unsigned i=0;i<channels.size();++i){
            float m[16];cgltf_node_transform_world(skin.joints[i],m);
            auto& ch=channels[i];
            ch.base={-m[12],m[14],m[13]};
            ch.name=skin.joints[i]->name;classify(ch);
            index.emplace(ch.name,i);
            if(auto* p=skin.joints[i]->parent)for(unsigned j=0;j<i;j++)if(skin.joints[j]==p)ch.parent=int(j);
        }
        rest.female=asset=="Asuna";
        auto& r=rest;
        r.waist=pivot("Spine");r.chest=pivot("Chest");r.neck=pivot("Neck");r.head=pivot("Head");
        for(int j:{0,1}){
            const string name=j?"Right ":"Left ",suffix=j?"_R":"_L";
            auto& a=r.side[j];
            a.collar=pivot(name+"shoulder");a.arm=pivot(name+"arm");
            a.elbow=pivot(name+"elbow");a.wrist=pivot(name+"wrist");
            a.hip=pivot(name+"leg");a.knee=pivot(name+"knee");
            a.ankle=pivot(name+"ankle");a.toe=pivot(name+"toe");
            a.upper=length(a.elbow-a.arm);a.lower=length(a.wrist-a.elbow);
            a.thigh=length(a.hip-a.knee);a.shin=length(a.knee-a.ankle);
            string digits[]={"Thumb","IndexFinger","MiddleFinger","RingFinger","LittleFinger"};
            for(int f=0;f<5;++f)for(int k=0;k<3;k++)
                a.knuckle[f][k]=pivot(digits[f]+std::to_string(k+(f!=0))+suffix);
            a.handScale=length(a.knuckle[2][0]-a.wrist)/.0515;
        }
        r.hip=.5*(r.side[0].hip+r.side[1].hip);r.floor=10.;
        size_t base=0;
        for(size_t k=0;k<d->meshes_count;++k){
            auto& mesh=d->meshes[k];
            string name=mesh.name;
            PartKind kind=name=="Body"?PartKind::Skin:name=="Head"?PartKind::Face:PartKind::Hair;
            if(kind==PartKind::Hair)hairBegin=base;
            for(size_t i=0;i<mesh.primitives_count;i++){
                auto& sub=mesh.primitives[i];auto* j=attribute(sub,cgltf_attribute_type_joints);
                auto* w=attribute(sub,cgltf_attribute_type_weights);
                for(uint32_t a=0;a<j->count;++a){
                    Influence entry{};
                    ok(cgltf_accessor_read_uint(j,a,entry.id,4)&&cgltf_accessor_read_float(w,a,entry.wt,4),"skin data");
                    group.push_back(kind);binding.push_back(entry);
                    auto& v=raw.points[base+a];v.x=-v.x;v.y=-v.y;v.nx=-v.nx;v.ny=-v.ny;
                    if(kind==PartKind::Skin){
                        const int side=v.x>0?1:0;r.floor=std::min(r.floor,double(v.z));
                        if(v.z<.082)feet[side].push_back(unsigned(base+a));
                        if(std::abs(v.x)>std::abs(r.side[side].wrist.x)-.02)hand[side].push_back(unsigned(base+a));
                    }
                }
                for(size_t t=0;t<sub.targets_count;t++){
                    string label=mesh.target_names[t];vector<FaceDelta>* channel=nullptr;
                    if(label=="KK Eyes_default_cl")channel=&closure;
                    if(label=="KK Mouth_a_small_op")channel=&mouth;
                    if(label=="KK Mouth_smile_op")channel=&smile;
                    if(label=="KK Eyebrows_angry_op")channel=&focus;
                    if(!channel)continue;
                    auto* pos=sub.targets[t].attributes[0].data;
                    vector<float> xyz(pos->count*3);ok(cgltf_accessor_unpack_floats(pos,xyz.data(),xyz.size())==xyz.size(),"face deltas");
                    for(uint32_t b=0;b<pos->count;++b){
                        V delta{-xyz[b*3],xyz[b*3+2],xyz[b*3+1]};
                        if(length(delta)>1.e-7)channel->push_back({uint32_t(base+b),delta});
                    }
                }
                base+=j->count;
            }
            if(kind==PartKind::Skin)skinEnd=base;
        }
        r.leg=.5*(r.side[0].length()+r.side[1].length());
        r.scale=r.leg/.84;
        ok(skinEnd>6000&&hairBegin>skinEnd&&base==raw.points.size()&&binding.size()==base&&r.floor<.02,"asset order");
    }
};
}
