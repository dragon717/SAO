#pragma once
#include "Render.h"
namespace ain::studio {
struct Plate {
    int width,height;
    std::vector<unsigned char> pixels;
    Plate(int w,int h):width(w),height(h),pixels(size_t(w)*h*4,255){}
    void rectangle(int x,int y,int w,int h,uint32_t rgb){
        if(x<0||y<0||x+w>width||y+h>height||w<0||h<0)throw std::runtime_error("bad drawing bounds");
        for(int row=y;row<y+h;row++)for(int col=x;col<x+w;col++){
            auto z=&pixels[(row*width+col)*4];z[0]=rgb>>16;z[1]=rgb>>8;z[2]=rgb;z[3]=255;
        }
    }
    void insert(const Plate& a,int x,int y){
        if(x<0||y<0||x+a.width>width||y+a.height>height)throw std::out_of_range("outside plate");
        for(int i=0;i<a.height;i++)
            std::copy_n(&a.pixels[4*i*a.width],4*a.width,&pixels[4*((i+y)*width+x)]);
    }
    void png(const std::string& path)const;
    void type(const std::string& text,double x,double y,double size,uint32_t rgb=0xebe9dc,
              double spacing=0.,bool center=false,bool bold=false);
};
class Workshop{
    struct Implementation;
    Implementation* impl;
public:
    Workshop(int w,int h,int samples=1,int shadowSize=2048);
    ~Workshop();
    Workshop(const Workshop&)=delete;
    void operator=(const Workshop&)=delete;
    void paint(const Geometry&,const Camera&,Plate&);
};
}
