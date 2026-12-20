#pragma once
#include "../Source/Aincrad/Spatial/Space.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <stdexcept>

namespace tour {
using namespace ain;
struct Frame {Player p; Input input;};
struct Record {
    const World& w;
    int fps;
    Player p=spawn();
    std::vector<Frame> frames;
    Record(const World& world,int rate):w(world),fps(rate){
        if(!canStand(w,p,p.foot)) throw std::runtime_error("spawn unsupported or blocked");
        frames.push_back({p,{}});
    }
    void sample(Input cmd){
        step(w,p,cmd,1./fps);
        frames.push_back({p,cmd});
        if(!canStand(w,p,p.foot)) throw std::runtime_error("collision during trip at frame "+std::to_string(frames.size()-1));
    }
    // Emit stick axes and look angles. Only the runtime step may change position.
    void move(double x,double y,double yawDeg,double pitchDeg,double hold=0,bool use=false,double speed=3.36){
        V start=p.foot, goal=V{x,y,start.z};
        const V delta=goal-start;
        const double yaw0=p.yaw, pitch0=p.pitch;
        const double turn=std::remainder(yawDeg*ain::pi/180-yaw0,2*ain::pi),tilt=pitchDeg*ain::pi/180-pitch0;
        double seconds=std::max({hold,std::abs(turn)*1.875/1.78,std::abs(tilt)*1.875/1.24,length(delta)/speed+.52});
        int count=int(std::ceil(seconds*fps));
        double a=std::min(.39,.5*fps/count);
        auto distanceAt=[&](double t){
            if(t<a) return t*t/(2*a*(1-a));
            if(t>1-a) return 1-(1-t)*(1-t)/(2*a*(1-a));
            return (t-a*.5)/(1-a);
        };
        for(int i=1;i<=count;i++){
            double t=double(i)/count;
            double e=t*t*t*(10+t*(-15+t*6));
            p.yaw=yaw0+turn*e; p.pitch=pitch0+tilt*e;
            V axes=delta*((distanceAt(t)-distanceAt(double(i-1)/count))*fps/3.4);
            double s=std::sin(p.yaw),c=std::cos(p.yaw);
            Input cmd{axes.x*s+axes.y*c,axes.x*c-axes.y*s,use&&i==1};
            if(std::hypot(cmd.forward,cmd.right)>1.0001) throw std::runtime_error("stick out of bounds");
            sample(cmd);
        }
        double miss=std::hypot(p.foot.x-goal.x,p.foot.y-goal.y);
        if(miss>.001){
            std::fprintf(stderr,"Blocked %.4f m at %.3fs: wanted (%.3f,%.3f), reached (%.3f,%.3f,%.3f)\n",
                         miss,(frames.size()-1.)/fps,x,y,p.foot.x,p.foot.y,p.foot.z);
            throw std::runtime_error("input failed to reach waypoint");
        }
    }
    void record(const std::string& name);
    void save(const std::string& path) const{
        std::ofstream out(path);
        out<<"frame,time,x,y,z,yaw,pitch,eye,forward,right,use\n"<<std::setprecision(15);
        for(size_t i=0;i<frames.size();i++){
            const auto& sample=frames[i];
            const Player& s=sample.p;
            out<<i<<','<<double(i)/fps<<','<<s.foot.x<<','<<s.foot.y<<','<<s.foot.z<<','
               <<s.yaw<<','<<s.pitch<<','<<s.eyeZ<<','<<sample.input.forward<<','<<sample.input.right<<','<<sample.input.use<<'\n';
        }
        if(!out) throw std::runtime_error("failed to write input log");
    }
};
} // namespace tour
