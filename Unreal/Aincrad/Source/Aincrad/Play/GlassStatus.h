#pragma once
#include "Hands.h"
namespace ain::display {
inline constexpr int GestureGlassWidth=896, GestureGlassHeight=420;
inline constexpr int HealthGlassWidth=1536, HealthGlassHeight=392;
struct GlassHand {
    int weapon=0;bool staff=false,upright=false;
    hands::Reading reading{};
    hands::Shape stable{};
    hands::Action action{};
    bool tracked=false,occupied=false,moving=false,casting=false,pinched=false;
};
struct GlassStatus {
    GlassHand left{},right{};
    bool leftDominant=false,enemy=false,targeted=false;
    int hp=0,maxHP=0,characterLevel=1;
    int charge=0,stage=0,voice=0;
    bool dragging=false,hovered=false;
    uint32_t effects=0; // Guard, time stop, charge, cooldown, burn, wet, frost, hit.
};
}
