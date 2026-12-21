#pragma once
#include "Colour.h"
#include "People/Resident.h"
#include <fstream>
#include <cassert>
#include <iostream>
namespace studioPhoto {
using namespace ain;
using namespace ain::studio;
using namespace ain::people;

struct Portrait {
    Cast cast;
    std::string files;
    explicit Portrait(const std::string& directory):files(directory){
        assert(cast.load([&](const char* name,auto& asset){return read(name,asset);}));
    }
    template<class A>bool read(const char* name,A& asset){
        std::ifstream file(files+"/"+name+".bin",std::ios::binary);
        std::vector<char> data((std::istreambuf_iterator<char>(file)),{});
        return file && asset.load(data.data(),data.size());
    }
    static void add(Geometry& g,V point,V n,unsigned rgb,float rough=.64f){
        g.points.push_back({float(point.x),float(point.y),float(point.z),.63f,
                            float(n.x),float(n.y),float(n.z),rough,0,0,0,float(rgb)});
    }
    static void surface(Geometry& g,const Mesh& mesh,unsigned color=0){
        auto start=unsigned(g.points.size());
        for(auto& v:mesh.vertices)add(g,v.position,v.normal,color?color:v.color,v.rough);
        for(auto k:mesh.indices){assert(k<mesh.vertices.size());g.indices.push_back(k+start);}
    }
    static void prop(Geometry& g,const Model& gear){
        for(const auto& part:gear.w.parts)for(const auto& t:part.tris){
            const auto mat=pigment(int(t.tone));
            const auto b=[](double x){return unsigned(255.*std::pow(sat(x),.455));};
            const unsigned rgb=(b(mat.r)<<16)+(b(mat.g)<<8)+b(mat.b);
            const auto n=unit(cross(t.b-t.a,t.c-t.a));
            for(V p:{t.a,t.b,t.c}){
                g.indices.push_back(unsigned(g.points.size()));add(g,p,n,rgb,mat.metal>.4?.35f:.66f);
            }
        }
    }
    static void draw(Geometry& g,const Person& actor,int role,const Model& gear){
        g.clear();
        for(int i=0;i<PartCount;++i){
            unsigned rgb=i==Hands?(role==1?0xe8c7b0:0xd5b39d):0;
            surface(g,actor.parts[i],rgb);
        }
        prop(g,gear);
    }
};
}
