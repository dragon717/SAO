#pragma once
#include "SatchelObjects.h"
#include "WeaponDraw.h"
#include <CoreGraphics/CoreGraphics.h>
#include <mutex>
#include <vector>
namespace ain::display::snapshot {
using namespace ain::play;
// Orthographic view with a small tilt. The latest bite faces the viewer,
// independent of the world pose at the time of storage.
inline CGImageRef render(int index,const Apple& fruit){
    Model model;
    if(index==0)appleMesh(model,fruit);
    else if(index<3)satchelObject(model,index,{});
    else{
        Weapon w;w.tool=index==3?Tool::Sword:Tool::Spell;w.state=Weapon::State::Waiting;
        w.axis=unit(V{.74,.0,.74});w.across=unit(V{.74,0,-.74});
        w.center=w.axis*(index==3?-.41:.0);drawWeapon(model,w);
    }
    constexpr int n=240;
    std::vector<unsigned char> pixels(n*n*4);
    std::vector<float> depth(n*n,-1.f);
    V eye=unit({.24,-1,.27});
    if(index==0&&fruit.bites){
        V bite=unit(fruit.cuts[fruit.bites-1]);
        eye=unit(bite+cross(Z,bite)*.69+V{.10,-.05,.16});
        if(length(flat(eye))<.08)eye=unit(eye-Y*.14);
    }
    V rightAxis=unit(cross(Z,eye)),up=cross(eye,rightAxis);
    V light=unit(eye*.72-rightAxis*.65+up*.93),halfway=unit(light+eye);
    double zoom=n/(index==0?.147:index<3?.117:1.022);
    auto project=[&](V v){return V{n*.5+dot(v,rightAxis)*zoom,
        n*.5+(index?0:.009*zoom)-dot(v,up)*zoom,dot(v,eye)};};
    for(const auto& part:model.w.parts)for(const auto& f:part.tris){
        V a=project(f.a),b=project(f.b),c=project(f.c),ab=b-a,ac=c-a;
        double area=ab.x*ac.y-ab.y*ac.x;
        if(std::abs(area)<1.e-7)continue;
        V normal=unit(cross(f.b-f.a,f.c-f.a)*1.e8);
        if(dot(normal,eye)<0)normal=-normal;
        int id=int(f.tone);auto p=pigment(id);
        double illumination=(.38+.88*std::max(0.,dot(normal,light))+.08*p.glow)*
            (.53+.75*(f.tone-id));
        double shine=(.16+.44*p.metal)*std::pow(std::max(0.,dot(normal,halfway)),27.)
             +.12*std::pow(1.-sat(dot(normal,eye)),3.);
        auto channel=[&](double v){return static_cast<unsigned char>(255*std::sqrt(sat(v*illumination+shine))+.5);};
        const unsigned char rgb[]={channel(p.r),channel(p.g),channel(p.b)};
        int x0=std::max(0,int(std::min({a.x,b.x,c.x}))),x1=std::min(n-1,int(std::max({a.x,b.x,c.x})));
        int y0=std::max(0,int(std::min({a.y,b.y,c.y}))),y1=std::min(n-1,int(std::max({a.y,b.y,c.y})));
        for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++){
            double dx=x+.5-a.x,dy=y+.5-a.y;
            double u=(dx*ac.y-dy*ac.x)/area,v=(dy*ab.x-dx*ab.y)/area;
            if(u<0||v<0||u+v>1)continue;
            int k=y*n+x;double z=a.z+u*ab.z+v*ac.z;
            if(z<=depth[k])continue;
            depth[k]=float(z);
            for(int j=0;j<3;j++)pixels[4*k+j]=rgb[j];
            pixels[4*k+3]=255;
        }
    }
    auto data=CFDataCreate(nullptr,pixels.data(),pixels.size());
    auto provider=CGDataProviderCreateWithCFData(data);CFRelease(data);
    auto space=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    auto im=CGImageCreate(n,n,8,32,4*n,space,static_cast<CGBitmapInfo>(kCGImageAlphaPremultipliedLast),
                          provider,nullptr,true,kCGRenderingIntentDefault);
    CGColorSpaceRelease(space);CGDataProviderRelease(provider);return im;
}
// Cache only the three visible thumbnails (675 KiB RGBA). Return retained
// references so prewarming and the HUD may run on different threads.
inline CGImageRef copyImage(int index,const Apple* current){
    struct Cache {
        std::mutex lock;
        CGImageRef images[5]{};
        Apple key{};
        ~Cache(){for(auto im:images)if(im)CGImageRelease(im);}
    };
    static Cache cache;
    Apple fruit=current?*current:Apple{};
    fruit.pose={};fruit.bites=std::clamp(fruit.bites,0,int(fruit.cuts.size()));
    std::lock_guard<std::mutex> guard(cache.lock);
    bool changed=false;
    if(index==0){
        changed=cache.key.bites!=fruit.bites;
        for(int j=0;j<fruit.bites;j++)changed|=length(cache.key.cuts[j]-fruit.cuts[j])>0;
    }
    auto& im=cache.images[index];
    if(!im||changed){
        if(im)CGImageRelease(im);
        im=render(index,fruit);
        if(index==0)cache.key=fruit;
    }
    return im?CGImageRetain(im):nullptr;
}
inline void prewarm(const Apple* fruit=nullptr){
    for(int i=0;i<3;i++)if(auto image=copyImage(i,fruit))CGImageRelease(image);
}
}
