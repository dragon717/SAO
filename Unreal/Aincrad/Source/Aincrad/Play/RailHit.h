#pragma once
#include "GlassTiles.h"
namespace ain::play::glass {
// Use the rendered triangles and interpolate the artwork coordinates at the
// nearest hit. A ray at a raised part must not hit the cylinder behind it.
inline bool railHit(const Pane& ink,const Pane& tile,const SpatialSettings& settings,
                    V origin,V direction,V& pixel){
    if(ink.rail.half<=0 || tile.opacity<=.94)return false;
    std::vector<Vertex> vertices;vertices.reserve(960);
    double closest=3.67;
    bool found=false;
    auto add=[&](const Vertex& v){vertices.push_back(v);return int(vertices.size()-1);};
    auto triangle=[&](int i,int j,int k){
        const Vertex& a=vertices[i];const Vertex& b=vertices[j];const Vertex& c=vertices[k];
        const V u=b.p-a.p,v=c.p-a.p,s=origin-a.p,h=cross(direction,v);
        const double det=dot(u,h);
        if(std::abs(det)<1.e-12)return;
        const double x=dot(s,h)/det;
        if(x<-.00001 || x>1.00001)return;
        const V q=cross(s,u);
        const double y=dot(direction,q)/det;
        if(y<-.00001 || x+y>1.00001)return;
        const double t=dot(v,q)/det;
        if(t<0. || t>closest)return;
        closest=t;found=true;
        pixel={1600.*(a.u*(1.-x-y)+b.u*x+c.u*y),900.*(a.v*(1.-x-y)+b.v*x+c.v*y),0.};
    };
    build(ink,tile,add,triangle,settings.thickness,settings.response);
    return found;
}
}
