// Spans are metres, angles are radians. X east, Y north, Z up. No UE types here.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <vector>

namespace ain {
constexpr double pi = 3.14159265358979323846;
constexpr double eyeHeight = 1.65, bodyRadius = .30, bodyHeight = 1.80;
struct V {
    double x=0, y=0, z=0;
    V operator+(V b) const { return {x+b.x,y+b.y,z+b.z}; }
    V operator-(V b) const { return {x-b.x,y-b.y,z-b.z}; }
    V operator-() const {return {-x,-y,-z};}
    V operator*(double s) const { return {x*s,y*s,z*s}; }
    V operator/(double s) const { return *this*(1./s); }
};
inline V operator*(double s, V a) { return a*s; }
inline double dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline V cross(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline double length(V a){return std::sqrt(dot(a,a));}
inline V unit(V a){double n=length(a); return n>1e-12?a/n:V{};}
struct Floor { int number; double radius,z,clear; };
struct Tri { V a,b,c; double tone; };
// 装饰植被的半开区间与生态元数据；不影响世界几何与碰撞索引，供 RegionsTool 离线烘焙到 Plants.bin。
struct PlantRange { size_t first,end; V position; double height,yaw; int species; uint32_t meta=0; };
struct Part {
    std::string name;
    int floor;
    std::vector<Tri> tris;
    std::vector<PlantRange> plants{};
    void plant(size_t first,V p,double h,double yaw,int species,uint32_t meta=0){
        plants.push_back({first,tris.size(),p,h,yaw,species,meta});
    }
};
struct FaceRef { int part,index; };
struct Cell { V lo,hi; int left=-1,right=-1,first=0,count=0; };
struct World {
    std::array<Floor,100> floors{};
    std::vector<Part> parts;
    std::vector<FaceRef> faces;
    std::vector<Cell> tree;
    void begin(const std::string& name,int floor);
    void tri(V a,V b,V c,double tone);
    void quad(V a,V b,V c,V d,double tone);
    void box(V center,V fullSize,double tone,double yawRad=0);
    void cylinder(V lowerCenter,double bottomRadius,double topRadius,double height,
                  int sides,double tone,double startAngle=0);
    void beam(V a,V b,double width,double depth,double tone);
};
struct Player {
    V foot;
    double yaw=0,pitch=0,eyeZ=eyeHeight;
};
struct Input { double forward=0,right=0; bool use=false; };
constexpr V plaza{0,-4800,0}, palace{0,-4667,0}, maze{0,4836,0};
constexpr int flights=6, stepsPerFlight=100;
constexpr double tread=.335, rise=.181, landingLength=5, stairStart=4705.;
constexpr double run=stepsPerFlight*tread, levelRise=flights*stepsPerFlight*rise;
constexpr double stairEnd=stairStart+flights*run+(flights-1)*landingLength;
constexpr double southCut=4908.5, halfWidth=3.65;
constexpr V stairWell{0,(southCut+stairEnd)/2,0};
constexpr double halfDepth=(stairEnd-southCut)/2;
double floorRadius(int zeroBased);
void indexSpace(World&);
void buildCapital(World&);
void buildStair(World&);
void buildCraft(World&);
void buildContext(World&);
void buildEnvelope(World& w);
// 在道路与路肩地编完成后，统一由生态植被管线按气候/坡度/道路退让生成多层群落。
void buildFlora(World& w);
void build(World& w);
Player spawn();
bool canStand(const World&,const Player&,V candidateFoot);
void step(const World& w,Player& p,Input input,double dt);
double skyMix(const Player& p);
} // namespace ain
