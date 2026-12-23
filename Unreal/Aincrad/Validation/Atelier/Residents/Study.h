#pragma once
#include "Render.h"
#include <array>
#include <map>
#include <vector>
#include <filesystem>
#include <iostream>
#include <fstream>
#include <string>
#include <algorithm>
#include <numeric>
#include <stdexcept>
namespace study {
using namespace ain;
using namespace ain::studio;
using std::string;
using std::vector;
using Path=std::filesystem::path;
using I=uint32_t;
struct Influence {int joint;double weight;};
struct Node {
    string name;
    int parent;
    V position;
    std::array<float,4> orientation;
};
struct Vertex {V position;vector<Influence> weights;V normal{};};
struct Triangle{I material,a,b,c;};
inline void ensure(bool yes,const char* msg){if(!yes)throw std::runtime_error(msg);}
struct Part {
    vector<Vertex> points;vector<Node> skeleton;vector<Triangle> faces;
    std::map<string,int> ids;
    V pivot(const string& name)const{return skeleton.at(ids.at(name)).position;}
    void load(Path file){
        std::ifstream source(file,std::ios::binary);
        ensure(bool(source),"missing mesh");
        auto read=[&](auto& a){source.read(reinterpret_cast<char*>(&a),sizeof(a));ensure(bool(source),"short file");};
        I type,version,n,m,k;
        read(type);read(version);read(n);read(m);read(k);
        ensure(type==0x4d485331&&version==1&&n<2048&&m<120000&&k<240000,"surface header");
        skeleton.resize(n);points.resize(m);faces.resize(k);
        for(I i=0;i<n;++i){
            auto& b=skeleton[i];uint16_t width;read(b.parent);read(width);
            b.name.resize(width);source.read(b.name.data(),width);
            float x[10];read(x);
            b.position={-.01*x[4],.01*x[5],.01*x[6]};
            b.orientation={x[0],-x[1],-x[2],x[3]};
            ids[b.name]=int(i);
        }
        for(auto& p:points){
            float xyz[3];uint16_t count;read(xyz);read(count);p.position={xyz[0],xyz[1],xyz[2]};
            ensure(count<48,"too many weights");
            p.weights.resize(count);
            for(auto& b:p.weights){
                uint16_t index;float w;read(index);read(w);ensure(index<n&&w>=0,"weight");
                b={int(index),double(w)};
            }
        }
        for(auto& f:faces){
            read(f);
            ensure(std::max({f.a,f.b,f.c})<m,"bad index");
        }
    }
    void normals(){
        for(auto& p:points)p.normal={};
        for(auto& f:faces){
            auto& a=points[f.a];auto& b=points[f.b];auto& c=points[f.c];
            const auto n=cross(b.position-a.position,c.position-a.position);
            for(I index:{f.a,f.b,f.c})points[index].normal=points[index].normal+n;
        }
        for(auto& p:points)p.normal=unit(p.normal*1.e5);
    }
    std::array<V,2> eyes()const{
        std::array<V,2> c{};
        for(I k=0;k<2;++k){
            V low{2,2,3},high{-2,-2,-2};
            for(auto& f:faces)if(f.material==k+3)for(auto id:{f.a,f.b,f.c}){
                V v=points[id].position;
                low={std::min(low.x,v.x),std::min(low.y,v.y),std::min(low.z,v.z)};
                high={std::max(high.x,v.x),std::max(high.y,v.y),std::max(high.z,v.z)};
            }
            c[k]=(low+high)*.5;
        }
        return c;
    }
    void add(Geometry& g,bool head=true,float tone=.823f)const{
        const auto centers=head?eyes():std::array<V,2>{};
        vector<I> remap(points.size(),~0u);
        auto vertex=[&](I k,I mat){
            if(remap[k]!=~0u)return remap[k];
            V p=points[k].position,n=points[k].normal;
            float u=0,v=0,material=0;
            if(mat==3||mat==4){
                V delta=p-centers[mat-3];
                u=float((delta.x+(mat==3?-.00024:.00024))/.00694);
                v=float((delta.z-.00026)/.00725);
                material=97;
            }
            remap[k]=I(g.points.size());
            g.points.push_back({float(p.x),float(p.y),float(p.z),mat?.78f:tone,
                                float(n.x),float(n.y),float(n.z),0,u,v,material,0});
            return remap[k];
        };
        for(auto& f:faces){
            if(f.material!=0 && (!head||(f.material!=3&&f.material!=4)))continue;
            for(auto i:{f.a,f.b,f.c})g.indices.push_back(vertex(i,f.material));
        }
    }
};
inline Camera orthographic(V target,double span,double degrees){
    Camera cam;
    cam.center=target;cam.span=span;cam.floor=0;cam.light=-.47;cam.backdrop=.245;
    cam.eye=target+V{std::sin(degrees*pi/180.),std::cos(degrees*pi/180.),0}*2.9;
    cam.shadowSpan=span*.87;cam.radius=span*.054;return cam;
}
}
