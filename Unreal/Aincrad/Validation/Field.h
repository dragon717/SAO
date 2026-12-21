#pragma once
#include "../Source/Aincrad/Play/Draw.h"
#include "Views.h"
namespace tour {
namespace field=ain::play;
inline Shot fieldCamera(V eye,V aim,double angle){
    Shot s;
    s.eye=field::origin+eye;s.aim=field::origin+aim;
    s.field=angle;s.fog=.00219;s.focus=field::origin+V{0,4,6};s.radius=48.;
    s.light={-.634,-.475,.754};s.hazeStart=13.;s.exposure=.968;
    s.local=true;
    return s;
}
inline Shot fieldView(const std::string& key){
    if(key=="ground")return fieldCamera({0,0,1.65},{0,10,.976},83);
    if(key=="overview")return fieldCamera({-8,-14,13.3},{0,5.6,.5},72);
    if(key=="animal")return fieldCamera({1.23,5.4,1.38},{.24,8.79,.54},55);
    if(key=="profile")return fieldCamera({-2.56,8.1,.98},{.33,8.61,.667},54);
    if(key=="apple")return fieldCamera({.253,.385,1.29},field::tray+V{0,0,.048},31);
    if(key=="log")return fieldCamera({-1.8,.79,1.33},field::firewood+V{0,0,.241},58);
    if(key=="pillars")return fieldCamera({4.1,2.24,1.7},{0,12.4,2.72},78);
    if(key=="pond")return fieldCamera({-2,-.31,1.56},{-5.5,4.2,.86},84);
    throw std::runtime_error("No encounter camera "+key);
}
inline void placeScenery(ain::World& w){
    field::Model model;
    field::scenery(model);
    for(auto& p:model.w.parts){
        if(p.tris.empty())continue;
        p.name="Encounter."+p.name;
        for(auto& t:p.tris){t.a=t.a+field::origin;t.b=t.b+field::origin;t.c=t.c+field::origin;}
        w.parts.push_back(std::move(p));
    }
}
} // namespace tour
