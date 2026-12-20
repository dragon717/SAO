#pragma once
#include "Space.h"

namespace ain {
// Procedurally animated, non-colliding details. The world clock is measured in
// seconds, independent of playback rate. No camera pose enters this generator.
enum class Transient : unsigned char { Feather, Tip, Shard };

template<class Emit>
void plazaMotion(double clock,double registerTime, Emit&& emit) {
    const V up{0,0,1};
    auto ramp=[](double t){t=std::clamp(t,0.,1.);return t*t*(3.-2.*t);};
    if(registerTime>=5.15 && registerTime<11.2){
        for(int i=0;i<86;i++){
            double q=i*4.77135;
            double phase=registerTime-5.15-1.431*(.5+.5*std::sin(q*21.21));
            double life=2.85+.97*std::cos(q*.913);
            if(phase<=.001 || phase>=life-.001) continue;
            double z=phase/life;
            double width=(.058+.031*std::cos(q*1.52))*ramp(z*6)*ramp((1.-z)*3.6);
            V c=spawn().foot+V{std::sin(q*1.713)*4.26+.53*std::sin(q+phase*.83),
                                6.4+3.18*std::sin(q*.81)+.32*std::cos(q+phase),
                                .44+z*(5.20+2.15*std::sin(q*4.26))+.19*std::cos(q*13.)};
            if(std::abs(std::sin(q*1.713)*4.26)>.98)c.y+=3.16;
            V axis=unit({.47*std::sin(q+phase*1.5),.58*std::cos(q*.31+phase*1.82),1.});
            V u=unit(cross(axis,{1,0,0})),v=cross(axis,u);
            auto point=[&](int k){
                double a=q+phase*1.94+k*ain::pi*.5;
                return c+(u*std::cos(a)+v*std::sin(a))*width;
            };
            for(int k=0;k<4;k++){
                emit(point(k),point(k+1),c+axis*width*1.43,Transient::Shard);
                emit(point(k+1),point(k),c-axis*width*1.43,Transient::Shard);
            }
        }
    }
    // Two loose groups bank around the clock. A short downstroke gives
    // way to a glide. Outer primaries lag the elbow through the reversal.
    for(int i=0;i<13;i++){
        double a=clock*(i<8?.401:-.368)+(i<8?1.593:7.817)+i*.162+std::sin(i*2.54)*.24;
        double height=10.71+.43*(i%7)+3.1*std::sin(.72*clock+.67*i);
        double radius=25.13+4.48*std::sin(i*1.34)+1.71*std::sin(clock*.56+i);
        double span=.371+.073*std::sin(i*3.21);
        V radial{std::cos(a),std::sin(a),0};
        V c=plaza+radial*radius+up*height;
        V fwd=unit(cross(up,radial)*(i<8?1.:-1.)+up*(.17*std::cos(.72*clock+.67*i)));
        V side=unit(cross(fwd,up)+up*(.32*std::cos(1.31*clock+i*3.4)));
        V axis=unit(cross(side,fwd));
        double effort=ramp((std::cos(clock*2.39+i*3.22)+.17)*1.58);
        double phase=clock*(23.8+.34*(i%3))+i*7.16;
        double stroke=.15+effort*.75*std::sin(phase);
        double tip=.23+effort*.89*std::sin(phase-.61);
        V front=c+fwd*(.36*span),tail=c-fwd*(.48*span);
        for(int sign:{-1,1}){
            V dir=side*sign;
            V shoulder=c+dir*(span*.11);
            V elbow=shoulder+(dir*std::cos(stroke)+axis*std::sin(stroke))*(span*.42)+fwd*(.081*span);
            V primary=elbow+(dir*std::cos(tip)+axis*std::sin(tip))*(span*.51)-fwd*(.305*span);
            V back=elbow-fwd*(.34*span);
            V fork=tail+dir*(span*.207)-fwd*(span*.17);
            emit(front,shoulder,tail,Transient::Feather);
            emit(shoulder,fork,tail,Transient::Tip);
            emit(front,elbow,shoulder,Transient::Feather);
            emit(shoulder,elbow,back,Transient::Feather);
            emit(shoulder,back,tail,Transient::Feather);
            emit(elbow,primary,back,Transient::Tip);
        }
    }
}
} // namespace ain
