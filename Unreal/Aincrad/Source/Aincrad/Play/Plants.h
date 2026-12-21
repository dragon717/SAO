#pragma once
#include "Regions.h"
#include <cstring>

namespace ain::plants {
// Little-endian, local metres relative to play::origin. 0 broadleaf, 1 fir, 2 grass, 3 shrub.
struct Placement {
    V position;
    double height,yaw;
    int32_t species;
    uint32_t reserved=0;
};
struct PlantHeader {
    uint32_t magic=0x31544c50, count=0, checksum=0, reserved=0;
};
static_assert(sizeof(Placement)==48 && sizeof(PlantHeader)==16);
struct Placements {
    std::vector<Placement> items;
    bool load(const void* data,size_t bytes){
        PlantHeader h;
        if(!data || bytes<sizeof(h))return false;
        std::memcpy(&h,data,sizeof(h));
        auto src=static_cast<const unsigned char*>(data)+sizeof(h);
        bytes-=sizeof(h);
        if(h.magic!=PlantHeader{}.magic || h.reserved || h.count>1000000 ||
           bytes!=sizeof(Placement)*h.count || play::region_file::digest(src,bytes)!=h.checksum)return false;
        std::vector<Placement> result(h.count);
        if(bytes)std::memcpy(result.data(),src,bytes);
        for(const auto& p:result)
            if(!(length(p.position)<1e6 && p.height>0 && p.height<1000 && std::isfinite(p.yaw)
                 && p.species>=0 && p.species<=3 && !p.reserved))return false;
        items.swap(result);
        return true;
    }
};
}
