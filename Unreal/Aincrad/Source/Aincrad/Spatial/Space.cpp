#include "Frontier.h"
#include "Space.h"
namespace ain {
void World::begin(const std::string& name,int floor) {
    parts.push_back({name,floor,{}});
}
void World::tri(V a,V b,V c,double t) {
    if(length(cross(b-a,c-a))>1.e-10) parts.back().tris.push_back({a,b,c,t});
}
void World::quad(V a,V b,V c,V d,double t) {
    tri(a,b,c,t); tri(a,c,d,t);
}
namespace {
void block(World& w,V c,V u,V v,V h,double tone) {
    const V p[]={c-u-v,c+u-v,c+u+v,c-u+v};
    for(int i=0;i<4;++i){
        V a=p[i],b=p[(i+1)%4];
        w.quad(a-h,b-h,b+h,a+h,tone);
    }
    w.quad(p[0]+h,p[1]+h,p[2]+h,p[3]+h,tone);
    w.quad(p[3]-h,p[2]-h,p[1]-h,p[0]-h,tone);
}
}
void World::box(V center,V size,double tone,double yaw) {
    V x{std::cos(yaw),std::sin(yaw),0},y{-x.y,x.x,0};
    block(*this,center,x*(size.x*.5),y*(size.y*.5),{0,0,size.z*.5},tone);
}
void World::beam(V a,V b,double width,double depth,double tone) {
    V axis=unit(b-a),right=unit(cross(std::abs(axis.z)<.999?V{0,0,1}:V{0,1,0},axis));
    block(*this,(a+b)*.5,right*(width*.5),cross(axis,right)*(depth*.5),(b-a)*.5,tone);
}
void World::cylinder(V a,double r,double s,double height,int count,double tone,double angle) {
    V b=a+V{0,0,height};
    auto radial=[&](int i) { double t=angle+2*pi*(i%count)/count; return V{std::cos(t),std::sin(t),0}; };
    for(int i=0;i<count;++i){
        V u=radial(i),v=radial(i+1);
        tri(a,a+v*r,a+u*r,tone);
        tri(b,b+u*s,b+v*s,tone);
        quad(a+u*r,a+v*r,b+v*s,b+u*s,tone);
    }
}
namespace {
// Project a ray from the stairWell centre to the polygonal slab perimeter. Inserting
// all four corner rays keeps the rectangular stairWell open all the way through.
void upperPlate(World& w) {
    const Floor& f=w.floors[1];
    const V top{0,0,f.z}, thickness{0,0,w.floors[1].z-w.floors[0].clear};
    std::vector<V> boundary;
    auto rim=[&](int i) {
        const double a=2*pi*(i%256)/256.;
        return V{std::cos(a)*f.radius,std::sin(a)*f.radius,0};
    };
    for(int i=0;i<256;++i){
        V a=rim(i),b=rim(i+1),u=b-a;
        boundary.push_back(a);
        std::vector<double> splits;
        for(double sx:{-1.,1.}) for(double sy:{-1.,1.}){
            V d{sx*halfWidth,sy*halfDepth,0};
            double denom=cross(u,d).z;
            if(std::abs(denom)<1e-12) continue;
            double t=cross(stairWell-a,d).z/denom;
            if(t>0 && t<1 && dot(a+u*t-stairWell,d)>0) splits.push_back(t);
        }
        std::sort(splits.begin(),splits.end());
        for(double t:splits) boundary.push_back(a+u*t);
    }
    auto edge=[&](V p){
        V d=p-stairWell;
        return top+stairWell+d*(1./std::max(std::abs(d.x)/halfWidth,std::abs(d.y)/halfDepth));
    };
    w.begin("F02.Plate",2);
    for(size_t i=0;i<boundary.size();++i){
        V a=boundary[i],b=boundary[(i+1)%boundary.size()];
        V c=edge(a),d=edge(b);
        a=a+top; b=b+top;
        w.quad(c,a,b,d,.64);
        w.quad(c-thickness,d-thickness,b-thickness,a-thickness,.39);
        w.quad(a-thickness,b-thickness,b,a,.69);
        w.quad(d-thickness,c-thickness,c,d,.44);
    }
}
}
void build(World& w) {
    w=World{};
    for(int i=0;i<100;++i) w.floors[i]={i+1,floorRadius(i),levelRise*i,100.};
    w.begin("F01.Plate",1);
    double r=w.floors[0].radius, slab=levelRise-w.floors[0].clear;
    w.cylinder({0,0,-slab},r,r,slab,256,.58);
    upperPlate(w);
    buildEnvelope(w);
    buildContext(w);
    buildCapital(w);
    buildStair(w);
    buildCraft(w);
    frontier::buildVerge(w);
    // 在地形、道路与路肩全部生成完毕后再构建生态植被群落，确保避让与贴地高度精确一致。
    buildFlora(w);
    indexSpace(w);
}
} // namespace ain
