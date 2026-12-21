#pragma once
#include "Play/Play.h"

namespace ain::people {
using namespace ain::play;
// Body landmarks are absolute game metres, +Y forward, +X wearer's right.
// Side 0 = left, side 1 = right. Right-handed bases are (right,forward,up).
struct BodyPose {
    V hip{},waist{},ribs{},neck{},head{},crown{},eyes{};
    V shoulder[2]{},elbow[2]{},wrist[2]{},thigh[2]{},knee[2]{},ankle[2]{},toe[2]{};
    Basis chest{},pelvis{},skull{};
    V fingers[2]{},palm[2]{}; // unit directions toward middle MCP, and palm-facing
    double scale=1,phase=0,stride=0;
};
struct Vertex {
    V position{},normal{};
    double u=0,v=0;
    uint32_t color=0xffffff; // RGB in sRGB
    float rough=.64f,metal=0;
};
struct Mesh {
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;
    void clear(){vertices.clear();indices.clear();}
    uint32_t add(Vertex a){vertices.push_back(a);return uint32_t(vertices.size()-1);}
    void tri(uint32_t i,uint32_t j,uint32_t k){
        indices.push_back(i);indices.push_back(j);indices.push_back(k);
    }
    void quad(uint32_t a,uint32_t b,uint32_t c,uint32_t d){tri(a,b,c);tri(a,c,d);}
};
} // namespace ain::people
