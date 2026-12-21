#pragma once
#include "Play/Play.h"
#include <cstdio>
// Frame selection only. The source is the real controller replay produced by
// Validation/Record.cpp. We keep a separate cut for fast traversal.
namespace ain::visit {
struct Sample {
    Player player{};
    double time=0,clock=0;
};
struct Route {
    std::vector<Sample> frames;
    bool read(const char* csv){
        std::FILE* in=std::fopen(csv,"rb");
        if(!in)return false;
        char buffer[384];frames.clear();
        if(!std::fgets(buffer,sizeof(buffer),in)){std::fclose(in);return false;}
        while(std::fgets(buffer,sizeof(buffer),in)){
            Sample sample;auto& p=sample.player;
            int frame=0;
            if(std::sscanf(buffer,"%d,%lf,%lf,%lf,%lf,%lf,%lf,%lf,",&frame,&sample.time,
                           &p.foot.x,&p.foot.y,&p.foot.z,&p.yaw,&p.pitch,&p.eyeZ)!=8 ||
                frame!=int(frames.size()) || !std::isfinite(p.yaw+p.pitch+p.eyeZ+sample.time) ||
                !(length(p.foot)<5300.)){std::fclose(in);return false;}
            if(!frames.empty()){
                auto& a=frames.back();
                const auto& foot=p.foot;
                double delta=sample.time-a.time;
                if(delta<=0.||delta>.13||length(foot-a.player.foot)>.51){std::fclose(in);return false;}
                double speed=36.;
                if(foot.y< -4600.)speed=5.4;
                else if(foot.y< -4360.)speed=15.;
                else if(foot.y>4700.)speed=6.8;
                else if(foot.y>4530.)speed=13.;
                else if(foot.y> -2730.&&foot.y< -2220.)speed=23.;
                const double yaw=std::abs(p.yaw-a.player.yaw);
                const double tilt=std::abs(p.pitch-a.player.pitch);
                sample.clock=a.clock+std::max({delta/speed,yaw/1.87,tilt/.93});
            }
            frames.push_back(sample);
        }
        std::fclose(in);
        return frames.size()>3;
    }
    Sample view(double progress)const{
        double at=play::sat(progress)*frames.back().clock;
        auto it=std::lower_bound(frames.begin(),frames.end(),at,[](const Sample& s,double t){return s.clock<t;});
        if(it==frames.begin())return frames.front();
        if(it==frames.end())return frames.back();
        auto& b=*it;auto& a=*(it-1);
        double f=play::sat((at-a.clock)/(b.clock-a.clock));
        auto result=a;
        result.time=a.time+(b.time-a.time)*f;result.clock=at;
        result.player.foot=a.player.foot+(b.player.foot-a.player.foot)*f;
        result.player.yaw=a.player.yaw+(b.player.yaw-a.player.yaw)*f;
        result.player.pitch=a.player.pitch+(b.player.pitch-a.player.pitch)*f;
        result.player.eyeZ=a.player.eyeZ+(b.player.eyeZ-a.player.eyeZ)*f;
        return result;
    }
};
} // namespace ain::visit
