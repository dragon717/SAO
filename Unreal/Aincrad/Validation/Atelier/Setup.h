#pragma once
#include "Atelier/Figure.h"
#include "Render.h"
#include <fstream>
#include <iostream>
#include <iterator>
namespace ain::studio {
using namespace ain::atelier;
inline void load(Cast& cast){
    if(!cast.load([](const char* id,auto& object){
        std::ifstream f(std::string("Art/People/")+id+".bin",std::ios::binary);
        if(!f)return false;
        std::vector<char> bytes((std::istreambuf_iterator<char>(f)),{});
        return object.load(bytes.data(),bytes.size());
    }))throw std::runtime_error("missing motion or anatomy assets");
}
inline void emit(Geometry& geom,const Figure& figure,V translate={},bool plain=false,bool first=false){
    int id=0;
    for(auto& mesh:figure.model.parts){
        if(!first || id==Fabric||id==Hands)geom.append(mesh,translate,plain?208:-1);
        ++id;
    }
}
inline void overview(const Figure& f){
    size_t n=0;double lo=5.,hi=-5.;
    for(auto& mesh:f.model.parts){
        for(auto i:mesh.indices){
            if(i>=mesh.vertices.size())throw std::runtime_error("index outside vertex array");
            auto v=mesh.vertices[i].position;
            if(!std::isfinite(length(v)))throw std::runtime_error("invalid pose");
            lo=std::min(lo,v.z);hi=std::max(hi,v.z);
        }
        n+=mesh.indices.size()/3;
    }
    std::cerr<<"tris "<<n<<" z=["<<lo<<","<<hi<<"]\n";
}
}
