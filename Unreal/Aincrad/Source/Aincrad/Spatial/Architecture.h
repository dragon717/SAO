#pragma once
#include "Space.h"
namespace ain::arch {
constexpr V east{1,0,0}, north{0,1,0}, up{0,0,1};
inline V spoke(double a){return {std::cos(a),std::sin(a),0};}

// A meridional section revolved about Z. Cornices and bases have real returns.
inline void course(World& w,V p,double radius,double h,double tone,int sides=24){
    w.cylinder(p,radius,radius,h,sides,tone);
}
inline void column(World& w,V p,double r,double h,double value=.69){
    course(w,p,1.42*r,.36*r,value*.87,8);
    course(w,p+up*(.36*r),1.24*r,.39*r,value,16);
    w.cylinder(p+up*(.75*r),r,.80*r,h-r*1.61,16,value);
    course(w,p+up*(r*.92),r*1.07,r*.135,.38,16);
    course(w,p+up*(h-r*.86),r*.97,r*.24,.45,16);
    w.cylinder(p+up*(h-.62*r),.93*r,1.32*r,r*.38,16,value);
    w.box(p+up*(h-.12*r),{r*2.72,r*2.72,.24*r},.81);
}
// True extruded circular voussoirs; U is the tangent across an opening.
inline void band(World& w,V p,V u,double inside,double outside,double depth,
          double a,double b,int n,double t,double gap=0){
    V half=cross(up,u)*(.5*depth);
    auto point=[&](double r,double f){ return p+u*(r*std::cos(f))+up*(r*std::sin(f)); };
    for(int i=0;i<n;i++){
        double start=a+(b-a)*(i+gap)/n, end=a+(b-a)*(i+1-gap)/n;
        V q=point(inside,start),r=point(outside,start),s=point(outside,end),d=point(inside,end);
        double val=t*(1.+.038*std::cos(i*7.4));
        w.quad(q-half,r-half,s-half,d-half,val);
        w.quad(q+half,d+half,s+half,r+half,val);
        w.quad(r-half,r+half,s+half,s-half,val*.98);
        w.quad(q-half,d-half,d+half,q+half,val*.85);
        if(gap || i==0) w.quad(q-half,q+half,r+half,r-half,val);
        if(gap || i==n-1) w.quad(d-half,s-half,s+half,d+half,val);
    }
}
inline void disk(World& w,V p,double r,double z,double value,int sides){
    for(int i=0;i<sides;i++)
        w.tri(p+up*z,p+spoke(2*pi*i/sides)*r+up*z,p+spoke(2*pi*(i+1)/sides)*r+up*z,value);
}
inline void circle(World& w,V p,double r,double width,double z,double value,int sides=96){
    for(int i=0;i<sides;i++){
        V u=spoke(2*pi*i/sides),v=spoke(2*pi*(i+1)/sides);
        w.quad(p+u*r+up*z,p+u*(r+width)+up*z,p+v*(r+width)+up*z,p+v*r+up*z,value);
    }
}
inline void pinnacle(World& w,V p,double base,double h){
    w.cylinder(p,base,base*.35,h*.78,12,.32);
    course(w,p+up*(h*.76),base*.43,h*.06,.76,12);
    w.cylinder(p+up*(h*.82),base*.34,.012,h*.18,10,.56);
}
inline void tree(World& w,V p,double h,double r,int seed,bool spruce=false){
    auto& part=w.parts.back();
    const auto first=part.tris.size();
    w.cylinder(p,r*.096,r*.07,h*.67,7,.28,seed);
    if(spruce){
        for(int k=0;k<3;k++){
            double base=k*.204+.12;
            double rr=r*(1-k*.211);
            w.cylinder(p+up*(base*h),rr,.015,h*(.50-k*.014),8,.27+.031*k+.033*std::cos(seed*8.5),seed*.59);
        }
    }else{
        for(int i=0;i<4;i++){
            double a=seed+i*pi*2/3;
            V c=p+up*(h*(.57+.061*i))+spoke(a)*(i==3?0:r*.42);
            double rr=r*(.51+.17*std::abs(std::sin(7.71*i+seed)));
            w.cylinder(c-up*(h*.152),rr*.34,rr,h*.135,7,.335+.047*std::sin(i+seed),a);
            w.cylinder(c-up*(h*.017),rr,rr*.59,h*.161,7,.366+.036*std::cos(i+seed),a);
            w.cylinder(c+up*(h*.144),rr*.59,.01,h*.107,7,.42,a);
        }
    }
    part.plant(first,p,h,seed*2.4,spruce?1:0);
}
inline void lightpost(World& w,V p,double h){
    double s=h/4.2;
    course(w,p,.29*s,.22*s,.22,8);
    w.cylinder(p+up*(.22*s),.19*s,.11*s,.61*s,8,.24);
    course(w,p+up*(.83*s),.081*s,2.27*s,.18,8);
    for(int k:{0,1})course(w,p+up*((2.96+.77*k)*s),.29*s,.11*s,.29,8);
    w.cylinder(p+up*(3.07*s),.21*s,.27*s,.67*s,8,.90);
    for(int i=0;i<4;i++){
        V d=spoke(pi*(i+.5)/2);
        w.beam(p+(d*.22+up*3.06)*s,p+(d*.28+up*3.74)*s,.04*s,.04*s,.21);
    }
    w.cylinder(p+up*(3.84*s),.36*s,.07*s,.26*s,8,.19);
    course(w,p+up*(4.1*s),.055*s,.10*s,.35,8);
}
inline void roof(World& w,V top,double width,double depth,double height,double yaw,double tone){
    V a=spoke(yaw)*(width*.5),b=spoke(yaw+pi/2)*(depth*.5),c=top+up*height;
    w.quad(top-a-b,c-b,c+b,top-a+b,tone);
    w.quad(c-b,top+a-b,top+a+b,c+b,tone*.93);
    w.tri(top-a-b,top+a-b,c-b,tone*1.29);
    w.tri(top+a+b,top-a+b,c+b,tone*1.29);
    w.quad(top-a+b,top+a+b,top+a-b,top-a-b,tone*.81);
}
inline void edgeGuard(World& w,const Floor& f){
    w.begin(f.number==1?"F01.Boundary":"F02.Boundary",f.number);
    auto p=[&](int j){return spoke(2*pi*(j%640)/640)*(f.radius-1.60)+up*f.z;};
    for(int j=0;j<640;++j){
        V a=p(j),b=p(j+1);
        w.beam(a+up*.48,b+up*.48,.48,.96,.56);
        w.beam(a+up*1.03,b+up*1.03,.62,.14,.38);
        w.box(a+up*.56,{.80,.80,1.12},.64);
    }
}
} // namespace ain::arch
