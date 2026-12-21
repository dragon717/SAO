#pragma once
#include "../Spatial/Space.h"
#include <cstdint>

namespace ain::hands {
enum class Shape : uint8_t { Idle, Palm, Point, Two, Fist };
// Wrist, then thumb through little finger. Four joints per finger. Metres.
using Landmarks = std::array<V,21>;
struct Reading {
    std::array<float,5> probabilities{};
    Shape shape=Shape::Idle;
    double palm=0, gap=0;
    bool valid=false;
};
Reading classify(const Landmarks& points);

enum class Action : uint8_t { None, MenuDown, ToolsUp, Close, Press, Release, Cancel };
struct Tracker {
    Reading reading{};
    bool pinched=false,armed=false;
    Shape stable=Shape::Idle;
    V tip{},pin{},wrist{},velocity{};
    double last=-1;
    Action sample(const Landmarks& points,double time,bool tracked,bool occupied, V east, V up);
    Action reset();
private:
    V start{};
    Shape proposed=Shape::Idle;
    double proposedAt=0,started=-1,refractory=0,closeAt=-1,openAt=-1;
};
} // namespace ain::hands
