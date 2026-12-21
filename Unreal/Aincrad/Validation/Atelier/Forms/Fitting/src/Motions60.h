#pragma once
#include "Convert.h"
#include "MappedBank.h"
namespace rehearsal {
enum class Source : int { Cast, Spin, Block, Crouch, Draw, Sheathe, Strike };
struct Original {
    array<Xform,65> transforms;
    array<Q,65> rotated;
    V point(int j)const{return transforms.at(j).p;}
};
struct Shelf{
    mo::MappedBank source;
    array<Xform,65> tpose{};
    array<int,65> parent{};
    std::map<string,int> names;
    bool load(const char* file){
        if(!source.open(file))return false;
        auto& bank=source.view();
        if(bank.joints()!=65||bank.clips()<7)return false;
        for(int j=0;j<65;j++){
            auto b=bank.bone(j);
            parent[j]=b.parent;
            names[b.tag]=j;
            auto a=unpack(b.rest);
            tpose[j]=b.parent<0?a:tpose[b.parent]*a;
        }
        return names.at("RightArm")==8&&names.at("LeftFoot")==62;
    }
    Original read(Source id,double phase)const{
        auto clip=source.view().find(unsigned(id));
        std::array<mo::Transform,65> pose;
        ok(clip.sample(clip.duration()*clamp(phase),pose.data(),pose.size()),"no source clip");
        Original f;
        for(int j=0;j<65;j++){
            auto a=unpack(pose[j]);auto pa=parent[j];
            f.transforms[j]=pa<0?a:f.transforms[pa]*a;
            f.rotated[j]=f.transforms[j].r*tpose[j].r.inverse();
        }
        return f;
    }
};
}
