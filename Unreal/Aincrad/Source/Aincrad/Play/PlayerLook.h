#pragma once
#include "Wear/Protection.h"
namespace ain::play {
struct PlayerLook {
    int hero;
    wear::Layer layer;
    // RoleSelection.swift uses the same six contiguous values. A corrupt
    // preference cannot select a resident or index past the outfit list.
    static constexpr PlayerLook decode(int value){
        if(value<0 || value>=6)value=0;
        return {value/3,static_cast<wear::Layer>(value%3)};
    }
};
#if AINCRAD_VISIONOS
int entranceLook();
#endif
}
