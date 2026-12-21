#pragma once
#include "People/Performance.h"
#include <cstddef>
#include <stdexcept>
#include <string>

namespace ain::studio {
using namespace ain::people;
struct Camera {
    V eye{0,5.,1.28},center{0,0,.94};
    double span=2.11,shadowSpan=1.85,radius=.091,backdrop=.252,stageSize=1.22;
    V base{};
    bool perspective=false;
    int floor=2;
    double light=-.66;
};
struct Geometry {
    struct Point {float x,y,z,tone,nx,ny,nz,pad;float u=0,v=0,m=0,extra=0;};
    std::vector<Point> points;
    std::vector<uint32_t> indices;
    void clear(){points.clear();indices.clear();}
    void append(const Mesh& mesh,V offset={},int overrideTone=-1){
        if(mesh.vertices.empty())return;
        const auto start=uint32_t(points.size());
        points.reserve(points.size()+mesh.vertices.size());
        for(const auto& v:mesh.vertices){
            auto q=v.position+offset;
            auto n=v.normal;
            float value=(overrideTone>=0?overrideTone:int(v.color&255))*(1.f/255.f);
            points.push_back({float(q.x),float(q.y),float(q.z),value,float(n.x),float(n.y),float(n.z),0});
        }
        indices.reserve(indices.size()+mesh.indices.size());
        for(auto i:mesh.indices)indices.push_back(i+start);
    }
};
struct Image {
    int width,height;
    std::vector<unsigned char> pixels;
    Image(int w,int h):width(w),height(h),pixels(size_t(w)*h){}
    void insert(const Image& a,int x,int y){
        if(x<0||y<0||x+a.width>width||y+a.height>height)throw std::out_of_range("outside proof");
        for(int i=0;i<a.height;i++)
            std::copy_n(&a.pixels[i*a.width],a.width,&pixels[(i+y)*width+x]);
    }
    void png(const std::string& path)const;
    void type(const std::string& text,double x,double y,double size,double ink=.89,
              double spacing=0.,bool center=false,bool bold=false);
};
class Renderer{
    struct Implementation;
    Implementation* impl;
public:
    Renderer(int w,int h,int samples=1,int shadowSize=2048);
    ~Renderer();
    Renderer(const Renderer&)=delete;
    void operator=(const Renderer&)=delete;
    void paint(const Geometry&,const Camera&,Image&);
};
} // namespace ain::studio
