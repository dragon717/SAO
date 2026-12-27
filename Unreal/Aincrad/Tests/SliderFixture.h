#pragma once
#include "Play/GlassTiles.h"
#include <cassert>
namespace slidertest {
using namespace ain;
using namespace ain::play;
// Map known artwork coordinates to the generated front triangles. The picker
// is tested in the other direction from independently placed cameras.
inline V surfacePoint(const Interface& ui,int id,double fraction){
    const auto& p=*ui.panel(id);
    double x=p.x+(2.*fraction-1.)*p.rail.half,y=p.y+p.rail.y;
    std::vector<glass::Vertex> vertices;
    auto add=[&](const auto& vertex){vertices.push_back(vertex);return int(vertices.size())-1;};
    bool found=false;V result{};
    auto locate=[&](int i,int j,int k){
        if(found)return;
        auto& a=vertices[i];auto& b=vertices[j];auto& c=vertices[k];
        const double ax=a.u*1600.,ay=a.v*900.;
        const double bx=b.u*1600.-ax,by=b.v*900.-ay;
        const double cx=c.u*1600.-ax,cy=c.v*900.-ay;
        const double det=bx*cy-by*cx;
        if(std::abs(det)<1.e-6)return;
        const double u=((x-ax)*cy-(y-ay)*cx)/det,v=((y-ay)*bx-(x-ax)*by)/det;
        if(u<-.00001 || v<-.00001 || u+v>1.00001)return;
        result=a.p*(1.-u-v)+b.p*u+c.p*v;found=true;
    };
    glass::build(p,ui.display(p),add,locate,ui.settings.thickness,ui.settings.response);
    assert(found);return ui.frameFor(id).at(result);
}
}
