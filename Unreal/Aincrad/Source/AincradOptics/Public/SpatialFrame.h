#pragma once
#include <cstdint>
#include <vector>
#include <array>
#include <memory>

// Shared by the UE view extension, visionOS present hook, and Metal tests.
// One immutable snapshot travels all the way to the two eyes of a drawable.
namespace SAOSurface {
struct Vertex {
    float x,y,z,index;
    float u,v,localX,localY;
};
struct Tile {
    float halfW,halfH,radius,opacity;
    float focus,press,kind,interaction;
    float span,railY,knobX,active,knobRadius,flat,pad0,pad1;
};
static_assert(sizeof(Vertex)==32 && sizeof(Tile)==64);
struct Mesh {
    std::vector<Vertex> vertices;
    std::vector<uint16_t> indices;
    std::vector<Tile> tiles;
};
struct Ink {
    int width=0,height=0,x=0,y=0;
    std::vector<uint8_t> bgra,letters;
};
// One latest replacement per independently changing cell, relative to
// the immutable base. Both eyes and skipped frames see the same revision.
using Patches=std::array<std::shared_ptr<const Ink>,68>;
struct Frame {
    std::shared_ptr<const Mesh> mesh;
    std::shared_ptr<const Ink> ink;
    std::shared_ptr<const Patches> patches;
    float blur=3,blurMix=.82f,bend=1,response=1;
    float tint[3]{};
    float phase=1,sky=1,radius=.32f,width=.15f;
    bool portal=false,arriving=false,hasGrid=false,rescue=false;
};
// Columns of a local-metres to clip-space matrix. All four homogeneous
// components are retained for perspective-correct UVs and reversed depth.
struct Eye {
    float matrix[16]{};
    float relative[16]{}; // clip to world metres relative to the fixed foot position
};
using Snapshot=std::shared_ptr<const Frame>;
}
