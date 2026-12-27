#pragma once
#include "GlassTiles.h"
#include "InkPlan.h"
#include "SpatialFrame.h"

namespace ain::play::glass {
inline void setTint(SAOSurface::Frame& f,const GlassChoice& choice){
    // Only the neutral undercoat is tinted. The label and luminous rim
    // stay in the printed texture when the wearer moves the slider.
    const double amount=choice.mode==GlassMode::Tint?.52*.83*choice.amount():0.;
    for(int k=0;k<3;k++){
        const double h=choice.hue-k/3.;
        f.tint[k]=float(amount*sat(std::abs(6.*(h-std::floor(h))-3.)-1.));
    }
}
inline uint64_t geometryKey(const Interface& ui){
    InkPlan::Hash key;
    for(auto layer:{ArmWindows::Map,ArmWindows::GM})if(ui.windows.get(layer).open){
        const auto& f=ui.frame(layer);
        const auto p=ui.plane.local(f.p),x=ui.plane.r.local(f.r.x);
        key.number(p.x);key.number(p.y);key.number(p.z);
        key.number(x.x);key.number(x.y);key.number(ui.windows.radius);
    }
    key.number(ui.settings.thickness);key.number(ui.settings.response);
    for(int k=0;k<ui.count;k++){
        const auto& p=ui.panels[k];
        const auto b=ui.display(p);
        key.add(b.id);key.add(ui.interactive(p));
        key.number(b.x);key.number(b.y);key.number(b.w);key.number(b.h);
        key.number(b.radius);key.number(b.lift);
        key.phase(b.hot);key.number(b.press);key.phase(b.opacity);
        if(p.rail.half>0.){
            key.number(p.rail.x);key.number(p.rail.flat);key.number(p.rail.radius);key.add(p.rail.active);
        }
    }
    return key.v;
}
struct Atlas {
    std::shared_ptr<const SAOSurface::Ink> base;
    std::shared_ptr<const SAOSurface::Patches> changes;
    template<class Draw>
    void update(InkPlan& cache,const Interface& ui,const Session& s,int w,int h,Draw draw){
        static_assert(InkPlan::capacity==std::tuple_size<SAOSurface::Patches>::value);
        std::shared_ptr<SAOSurface::Patches> edits;
        cache.update(ui,s,w,h,true,[&](InkArea area){
            auto layer=std::make_shared<SAOSurface::Ink>();
            layer->width=area.w;layer->height=area.h;layer->x=area.x;layer->y=area.y;
            draw(*layer,area);
            if(area.whole()){base=layer;changes.reset();return;}
            if(!edits){
                edits=std::make_shared<SAOSurface::Patches>();
                if(changes)*edits=*changes;
            }
            (*edits)[area.cell]=layer;
        });
        if(edits)changes=edits;
    }
};
inline std::shared_ptr<const SAOSurface::Mesh> surface(const Interface& ui){
    auto mesh=std::make_shared<SAOSurface::Mesh>();
    mesh->vertices.reserve(ui.count*310);
    mesh->indices.reserve(ui.count*1716);
    for(int k=0;k<ui.count;k++){
        const auto& ink=ui.panels[k];
        const auto tile=ui.display(ink);
        if(ArmWindows::inner(tile.id))continue;
        if((tile.opacity<.014 && tile.id!=5) || tile.w<1. || tile.h<1.)continue;
        const float first=float(mesh->tiles.size());
        // The body and toolbar are the only glass surfaces. Store internal
        // hit regions as data, not extra refracting or depth-writing lenses.
        if(ArmWindows::shell(ink.id))for(int n=0;n<ui.count;n++){
            const auto& part=ui.panels[n];
            if(!ArmWindows::houses(ink.id,part.id) || !Interface::control(part.id) || !ui.interactive(part))continue;
            const auto& r=part.rail;
            mesh->tiles.push_back({float(part.w*.5),float(part.h*.5),float(part.radius),1.f,
                float(part.hot),float(part.press),r.half>0?3.f:0.f,float(part.id),
                float(r.half),float(r.y),float(r.x),float(r.active),float(r.radius),float(r.flat),
                float(part.x-ink.x),float(part.y-ink.y)});
        }
        const float slot=float(mesh->tiles.size());
        const int id=Interface::control(tile.id) && ui.interactive(ink)?tile.id:0;
        const float kind=ArmWindows::shell(tile.id)?4.f:tile.id==5?1.f:tile.id==90?2.f:ink.rail.half>0?3.f:0.f;
        const auto& track=ink.rail;
        mesh->tiles.push_back({float(ink.w*.5),float(ink.h*.5),float(ink.radius),
            float(tile.id==5?1.:tile.opacity),float(tile.hot),float(tile.press),kind,float(id),
            float(track.half),float(track.y),float(track.x),float(track.active),float(track.radius),float(track.flat),first,slot-first});
        auto vertex=[&](const Vertex& v){
            const auto a=assembled(ui,ink,v);
            mesh->vertices.push_back({float(a.p.x),float(a.p.y),float(a.p.z),slot,float(a.u),float(a.v),
                float(v.u*1600.-ink.x),float(v.v*900.-ink.y)});
            return int(mesh->vertices.size()-1);
        };
        auto tri=[&](int i,int j,int l){
            for(int n:{i,j,l})mesh->indices.push_back(uint16_t(n));
        };
        if(ArmWindows::shell(ink.id))buildPanel(ui,ink,vertex,tri);
        else build(ink,tile,vertex,tri,ui.settings.thickness,ui.settings.response);
    }
    return mesh;
}
}
