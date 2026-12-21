#pragma once
#include "Performance.h"
#include <cstring>
#include <cmath>

namespace ain::people {
struct Hair {
private:
    struct StrandVertex { float x,y,z,nx,ny,nz,u,v; uint32_t rgb; };
    static_assert(sizeof(StrandVertex)==36);
    struct Layer {
        std::vector<StrandVertex> vertices;
        std::vector<uint32_t> indices;
    };
    Layer lod[2];
public:
    // HR01, two little-endian indexed meshes in decreasing detail.
    bool load(const void* data,size_t size) {
        if(!data || size<4 || std::memcmp(data,"HR01",4)) return false;
        auto src=static_cast<const unsigned char*>(data)+4;
        size-=4;
        auto read=[&](void* dst,size_t bytes){
            if(bytes>size) return false;
            std::memcpy(dst,src,bytes);
            src+=bytes;
            size-=bytes;
            return true;
        };
        Hair fresh;
        for(auto& layer:fresh.lod){
            uint32_t nv,ni;
            if(!read(&nv,4)||!read(&ni,4)||!nv||!ni||nv>50000||ni>120000||ni%3) return false;
            layer.vertices.resize(nv);
            layer.indices.resize(ni);
            if(!read(layer.vertices.data(),sizeof(StrandVertex)*nv)||!read(layer.indices.data(),ni*4)) return false;
            for(auto i:layer.indices) if(i>=nv) return false;
            for(const auto& v:layer.vertices){
                const float n=v.nx*v.nx+v.ny*v.ny+v.nz*v.nz;
                if(!(n>.98f && n<1.02f && v.x*v.x+v.y*v.y+v.z*v.z<.25f
                    && v.u>=0 && v.u<1 && v.v>=0 && v.v<1)) return false;
            }
        }
        if(size) return false;
        *this=std::move(fresh);
        return true;
    }
    void draw(Mesh& out,const BodyPose& p,bool detailed) const {
        const auto& layer=lod[detailed?0:1];
        const uint32_t base=uint32_t(out.vertices.size());
        out.vertices.reserve(base+layer.vertices.size());
        out.indices.reserve(out.indices.size()+layer.indices.size());
        for(const auto& v:layer.vertices){
            const V pos=p.eyes+p.skull.world(V{v.x,v.y,v.z}*p.scale);
            out.add({pos,p.skull.world({v.nx,v.ny,v.nz}),v.u,v.v,v.rgb,.55f,0});
        }
        for(auto index:layer.indices) out.indices.push_back(base+index);
    }
};
} // namespace ain::people
