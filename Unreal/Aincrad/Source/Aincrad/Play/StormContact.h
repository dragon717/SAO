#pragma once
#include "Draw.h"
namespace ain::play::storm {
// Cool water fans and dry kicked-up fragments are different emitters.
// Neither emitter applies damage or creates collision proxies.
inline void splashCrown(Model& g,const Session& s,V p,double age,unsigned seed){
    using namespace dye;
    if(age<0||age>1.97)return;
    p.z=.028;
    double surge=smooth(age/.16)*(1-smooth((age-.16)/.64));
    double rim=.12+1.13*(1-std::exp(-age*3.6));
    constexpr int segments=64;
    auto edge=[&](int i){
        i%=segments;
        double a=i*2*pi/segments;
        // A thin sheet curls outward and tears into droplets at the lip.
        double h=(.43+.173*std::sin(5.*a+.1*seed)+.132*std::cos(9.*a+5*age)
                    +.15*noise(seed+37*i))*surge;
        V d=radial(a),root=p+d*(rim*(.69+.14*std::sin(a*6)));
        return std::pair<V,V>{root,root+d*((.34+.258*age)*surge)+Z*h};
    };
    for(int i=0;i<segments&&surge>.01;i++){
        auto l=edge(i),r=edge(i+1);
        V middle=(l.second+r.second)*.5+Z*(.088*std::sin(i*2.4)*surge);
        V f=l.first+(l.second-l.first)*.42,t=r.first+(r.second-r.first)*.42;
        g.quad(l.first,r.first,t,f,shade(Spray,.43));
        if(noise(seed+i*7)>.52*age){
            g.tri(f,t,middle,shade(Spray,.62));
            g.tri(f,l.second,middle,shade(Spray,.74));
            g.tri(t,middle,r.second,shade(Spray,.68));
            V rimLift=Z*(.018+.036*noise(seed+23*i));
            if(i%4)g.quad(l.second,r.second,r.second+rimLift,l.second+rimLift,shade(Spray,.88));
        }
    }
    for(int i=0;i<145;i++){
        double h=2.31+5.14*noise(seed+71*i),u=std::max(0.,age-.097*noise(i+seed));
        V v=radial(i*2.39996)*(1.06+4.01*noise(seed+93*i))+Z*h;
        V c=p+v*u-Z*(6.61*u*u);
        if(c.z<.036)continue;
        V axis=unit(v-Z*(13.22*u));
        V side=unit(cross(axis,s.head()-c))*(.008+.015*noise(seed+31*i))*(1-age/2);
        g.quad(c+side,c+axis*.048,c-side,c-axis*.051,shade(i%6?Spray:Foam,.66));
    }
    for(int j=0;j<3;j++){
        double q=age-.15*j;
        if(q<0||q>1.5)continue;
        double r=q*(4.5-.81*q),w=.081*(1-q/1.5);
        for(int k=0;k<54;k++){
            V d=radial(k*2*pi/54),e=radial((k+1)*2*pi/54);
            if(!s.sim.water(p+d*r)||!s.sim.water(p+e*r)||noise(k*17+j*43+seed)<.14*q)continue;
            V crest=Z*(.033+.058*(1-q/1.5));
            g.quad(p+d*r,p+e*r,p+e*(r+w)+crest,p+d*(r+w)+crest,shade(k%5?Spray:Foam,.58));
        }
    }
}
inline void spall(Model& g,V p,double t,unsigned seed,bool timber){
    using namespace dye;
    if(t<0||t>4.5)return;
    for(int i=0;i<(timber?43:64);i++){
        double q=noise(seed+i*179),k=noise(seed+i*103);
        V d=radial(i*2.39996+seed),v=d*(.67+3.66*q)+Z*(.52+3.8*k);
        double landing=(v.z+std::sqrt(v.z*v.z+19.62*p.z))/9.81;
        double u=std::min(t,landing);
        double r=(timber?.034:.078)*(.36+q)*(1-smooth((t-3.1)/1.4));
        V c=p+v*u-Z*(4.905*u*u);
        if(t>landing){
            double bounce=std::min(t-landing,.21);
            c=c+d*(bounce*.82)+Z*(bounce*(1.03-4.9*bounce));
        }
        c.z=std::max(r*.52,c.z);
        V a=radial(i*1.3+u*(3+5*k))*(r*(timber?3.4:1.25));
        V b=unit(cross(a,Z))*r*.56,top=c+Z*r*(timber?.31:1.34);
        int ink=timber?Grain:i%3?Stone:Rough;
        g.tri(c-a,c+b,top,shade(ink,.74));g.tri(c+a,c+b,top,shade(ink,.48));
        g.tri(c-a,c-b,top,shade(ink,.57));g.tri(c+a,c-b,top,shade(ink,.39));
    }
}
} // namespace ain::play::storm
