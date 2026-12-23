#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
namespace neutral {
struct Point{double x,y,z;};
struct Master {
    const char *name,*code;
    double height,span,shoulders,hip,head,breadth,jaw,chin,orbit,canthus,bridge,mouth,back,frame,waist;
};
// Body width at the glenohumeral roots and arm span are different measures.
// Facial offsets are defined about the line through both eyes, in metres.
inline constexpr Master cast[]={
    {"陶艺师","A01",1.664,1.643,.236,.154,1.025,1.018,1.06,1.069,.841,.0017,.0013,1.16,1.037,1.08,1.058},
    {"信使","A02",1.623,1.622,.228,.148,1.018,1.041,1.109,1.017,.925,.0009,.0004,1.13,.999,1.038,1.018},
    {"药师","A03",1.692,1.672,.233,.150,1.053,.992,.983,1.116,.794,.0021,.0024,1.107,1.064,1.022,.984},
    {"侦察员","A04",1.731,1.748,.259,.165,1.046,1.04,1.125,1.107,.842,.0013,.0033,1.207,1.015,1.143,1.065},
    {"铁匠","K01",1.827,1.865,.307,.154,1.082,1.058,1.183,1.112,.92,.0011,.0024,1.251,1.051,1.193,1.111},
    {"果商","K02",1.761,1.748,.273,.146,1.055,1.046,1.101,1.047,.985,-.0008,.0007,1.206,1.026,1.065,1.041},
    {"卫队长","K03",1.876,1.904,.311,.157,1.116,1.001,1.158,1.153,.877,.0021,.0037,1.153,1.032,1.145,1.066},
    {"乐师","K04",1.802,1.835,.269,.148,1.079,.997,1.015,1.126,.819,.0024,.0021,1.183,1.077,1.037,.989}
};
inline double clamp(double x){return std::clamp(x,0.,1.);}
inline double ramp(double a,double b,double x){double f=clamp((x-a)/(b-a));return f*f*(3.-2.*f);}
inline double bell(double x,double c,double r){double u=(x-c)/r;return std::exp(-u*u);}
inline double blend(double a,double b,double u){return a+(b-a)*u;}
inline Point form(int i,Point v){
    const Master& m=cast[i];const bool female=i<4;
    const double floor=female?.01291263:.01335272;
    const double height=female?1.53098333:1.57492054;
    const double shoulder=female?1.25492:1.298;
    const double eye=female?1.405:1.449;
    const double mid=female?.86867:.89828;
    const double arm=female?.09729:.12119;
    const double half=female?.640521:.76035;
    const double x=std::abs(v.x),z=v.z;
    const double mask=ramp(eye-.092,eye-.034,z)*ramp(.128,.079,x);
    const double headStart=eye-.085;
    const double headScale=m.head;
    const double leg=m.height*(female?.554:.547)/(mid-floor);
    const double body=(m.height-headScale*(height-headStart)-leg*(mid-floor))/(headStart-mid);
    const auto upright=[&](double h){
        if(h<mid)return (h-floor)*leg;
        if(h<headStart)return (mid-floor)*leg+(h-mid)*body;
        return m.height+(h-height)*headScale;
    };
    double w=blend(m.hip/(female?.1474:.128),m.waist,ramp(mid-.08,mid+.111,z));
    w=blend(w,m.frame,ramp(mid+.112,shoulder-.101,z));
    w=blend(w,headScale,ramp(shoulder-.019,headStart,z));
    const double waist=bell(z,mid+.13,.093);
    const double limb=ramp(shoulder-.192,shoulder-.064,z)*ramp(.066,.18,x);
    double armWidth=(m.span-m.shoulders)/(2.*(half-arm));
    double lateral=blend(x*w,.5*m.shoulders+(x-arm)*armWidth,limb);
    double depth=blend(1.+.67*(m.frame-1.),m.waist,waist);
    depth=blend(depth,headScale,ramp(shoulder-.024,headStart,z));
    double y=v.y*depth;
    double t=blend(upright(z),upright(shoulder)+(z-shoulder)*(.63*m.frame+.37*armWidth),limb);
    // A continuous jaw-to-neck field preserves the seam on separately
    // indexed meshes. The brow, eyes and lips travel with their sockets.
    const double lower=ramp(eye-.006,eye-.076,z);
    const double front=ramp(-.021,.034,v.y);
    double headX=x*headScale*m.breadth*blend(1.,m.jaw,lower*.78);
    double headY=v.y*headScale*(1.+(m.back-1.)*ramp(-.018,-.074,v.y));
    double headZ=upright(z);
    const double aperture=bell(z,eye,.029)*ramp(.004,.012,x)*ramp(.067,.046,x)*front;
    headZ+=aperture*((m.orbit-1.)*(z-eye)+m.canthus*(x-.033)/.023);
    headZ+=(m.chin-1.)*(z-eye)*lower;
    const double nose=bell(z,eye-.028,.012)*bell(x,0,.0105)*front;
    headY+=nose*m.bridge;
    const double lips=bell(z,eye-.051,.009)*bell(x,0,.019)*front;
    headX+=lips*x*(m.mouth-1.);
    headY+=lips*.0008;
    const double connection=std::max(mask,ramp(eye-.10,eye-.069,z)*ramp(.115,.065,x));
    return {std::copysign(blend(lateral,headX,connection),v.x),blend(y,headY,connection),blend(t,headZ,connection)};
}
}
