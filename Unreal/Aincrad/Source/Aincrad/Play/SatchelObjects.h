#pragma once
#include "Draw.h"
#include <initializer_list>
namespace ain::play {
// The thumbnail camera also sets the initial 3D orientation and apparent size.
// Treat its screen basis as X, depth into the page, Z.
struct SatchelView {
    Basis frame{};
    double span=0,offset=0;
    SatchelView(int index,const Apple& fruit){
        V eye=unit({.24,-1,.27});
        if(index==0 && fruit.bites>0 && fruit.bites<=int(fruit.cuts.size())){
            V bite=unit(fruit.cuts[fruit.bites-1]);
            eye=unit(bite+cross(Z,bite)*.69+V{.10,-.05,.16});
            if(length(flat(eye))<.08)eye=unit(eye-Y*.14);
        }
        V rightAxis=unit(cross(Z,eye));
        frame={rightAxis,-eye,cross(eye,rightAxis)};
        span=index==0?.147:index<3?.117:1.022;offset=index?0.:.009;
    }
};
// Local dimensions in millimetres. Front faces -Y. Caller owns placement.
inline void satchelObject(Model& g,int index,Pose pose,double scale=1,double pull=1){
    if((index!=1&&index!=2)||scale<=0)return;
    const double t=smooth(pull),u=.001*scale;
    auto at=[&](V p){return pose.at(p*u);};
    auto cord=[&](std::initializer_list<V> pts,double r,double tone){
        auto it=pts.begin();V a=at(*it++);
        for(;it!=pts.end();++it){V b=at(*it);g.line(a,b,r*u,r*u,tone,5);a=b;}
    };
    auto disk=[&](double x,double y,double z,double r,double d,double tone){
        g.line(at({x,y,z}),at({x,y-d,z}),r*u,r*u,tone,12);
    };
    const double gold=shade(dye::Gold,.85),wax=shade(dye::Red,.69);
    if(index==1){
        const V edge[]={{-37,0,8},{-18,0,34},{12,0,43},{37,0,14},
                        {30,0,-23},{6,0,-42},{-23,0,-32},{-36,0,-13}};
        for(int side:{-1,1}){
            auto face=[&](int i){return at(edge[i]*.69+Y*(side*19.));};
            for(int i=0;i<8;i++){
                int first=i,j=(i+1)%8;
                if(side<0)std::swap(first,j);
                V a=at(edge[first]),b=at(edge[j]),p=face(first),q=face(j);
                g.tri(a,b,q,shade(i%3?dye::Glacier:dye::Ice,.5+.14*(i%4)));
                g.tri(a,q,p,shade(dye::Glacier,.51+.1*((i+1)%4)));
                g.tri(p,q,at(Y*(side*19.)),shade(dye::Glacier,.65));
            }
            double y=side*19.45;
            double white=shade(dye::Cloud,.78+.12*t);
            cord({{-21,y,2},{-7,y,1},{5,y,2},{11,y,5},{12,y,9},{9,y,12},{5,y,11},{4,y,8}},1.5,white);
            cord({{-16,y,-5},{-2,y,-5},{5,y,-7},{7,y,-11},{5,y,-14},{1,y,-14},{0,y,-12}},1.25,white);
            cord({{10,y,-3},{16,y,0},{19,y,4}},1.1,white);
        }
        return;
    }
    const double heights[]={-42,-38,-26,-9,8,23,30,44};
    const double radii[]={19,33,39,37,28,15,16,26};
    auto point=[&](int i,int k){
        double a=i*pi/8,fold=i%2?1.:-1.;
        double r=radii[k]+fold*(k>=5?3.:1.);
        return at({r*std::cos(a),r*.82*std::sin(a),heights[k]+(k==7?fold*4.:0.)});
    };
    for(int i=0;i<16;i++){
        for(int k=0;k<7;k++)
            g.quad(point(i,k),point(i+1,k),point(i+1,k+1),point(i,k+1),
                   shade(dye::Leather,.51+.035*k+.075*(i%2)));
        g.tri(at({0,0,-42}),point(i+1,0),point(i,0),shade(dye::Leather,.44));
        g.tri(at({0,0,31}),point(i,7),point(i+1,7),shade(dye::Leather,.29));
    }
    g.line(at({0,0,22}),at({0,0,28}),19*u,19*u,gold,12);
    double flick=5*std::sin(pi*t);
    for(int s:{-1,1}){
        double x=s*(28.+flick);
        cord({{0,-20,25},{x*.7,-19,35},{x,-18,34},{x,-19,28},{x*.7,-21,24},{0,-21,25}},1.7,gold);
    }
    cord({{0,-21,25},{-12,-24,15},{-18,-29,3}},1.5,gold);
    cord({{0,-21,25},{14,-27,16},{19,-31,1}},1.5,gold);
    g.box({at({14,-32,6}),pose.r},V{7,1,12}*u,shade(dye::Sand,.89));
    disk(13,-33,9,5.5,2,wax);disk(13,-35,9,2,1,gold);
    disk(-6,-30,-14,14,4,gold);disk(-6,-34,-14,11,1,shade(dye::DarkGold,.72));
    g.quad(at({-6,-36,-6}),at({-12,-36,-14}),at({-6,-36,-22}),at({0,-36,-14}),gold);
}
}
