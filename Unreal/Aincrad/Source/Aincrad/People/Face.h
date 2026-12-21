#pragma once
#include "Performance.h"
#include <cstring>

namespace ain::people {
struct Face {
private:
    struct Point {float x,y,z,nx,ny,nz,u,v,dz,dy,pull,lower,upper,rgb;};
    struct Sample {float leftBlink,rightBlink,leftPull,rightPull;};
    struct Layer {std::vector<Point> points; std::vector<uint32_t> indices;};
    Layer layers[4];
    float centers[2][3]{};
    std::vector<Sample> clips[2];
    static Sample sample(const std::vector<Sample>& clip,double time){
        double frame=std::fmod(std::abs(time)*30,clip.size()-1);
        size_t i=size_t(frame);
        auto a=clip[i],b=clip[i+1];
        float t=float(frame-i);
        return {a.leftBlink+(b.leftBlink-a.leftBlink)*t,a.rightBlink+(b.rightBlink-a.rightBlink)*t,
                a.leftPull+(b.leftPull-a.leftPull)*t,a.rightPull+(b.rightPull-a.rightPull)*t};
    }
public:
    bool load(const void* data,size_t size){
        if(!data||size<4||std::memcmp(data,"FC01",4))return false;
        auto src=static_cast<const unsigned char*>(data)+4;
        size-=4;
        auto read=[&](void* dst,size_t n){
            if(size<n)return false;
            std::memcpy(dst,src,n);src+=n;size-=n;return true;
        };
        Face fresh;
        for(auto& clip:fresh.clips){
            uint32_t n;
            if(!read(&n,4)||n<2||n>5000)return false;
            clip.resize(n);
            if(!read(clip.data(),sizeof(Sample)*n))return false;
            for(auto s:clip)if(!(std::abs(s.leftBlink)+std::abs(s.rightBlink)+std::abs(s.leftPull)+std::abs(s.rightPull)<8))return false;
        }
        if(!read(fresh.centers,sizeof(centers)))return false;
        for(auto& c:fresh.centers)for(float x:c)if(!(std::abs(x)<10))return false;
        for(auto& layer:fresh.layers){
            uint32_t n,m;
            if(!read(&n,4)||!read(&m,4)||!n||!m||n>40000||m>160000||m%3)return false;
            layer.points.resize(n);layer.indices.resize(m);
            if(!read(layer.points.data(),n*sizeof(Point))||!read(layer.indices.data(),m*4))return false;
            for(auto i:layer.indices)if(i>=n)return false;
            for(auto v:layer.points){
                float norm=v.nx*v.nx+v.ny*v.ny+v.nz*v.nz;
                if(!(norm>.95f&&norm<1.05f&&v.rgb>=0&&v.rgb<=16777215&&
                    v.x*v.x+v.y*v.y+v.z*v.z<1600&&std::abs(v.u)+std::abs(v.v)<8&&
                    std::abs(v.dz)+std::abs(v.dy)+std::abs(v.pull)+std::abs(v.lower)+std::abs(v.upper)<10))return false;
            }
        }
        if(size)return false;
        *this=std::move(fresh);return true;
    }
    // Hair can reuse this displacement for the brow strands. Local metres.
    static double browLift(double time,double smile){
        double beat=std::max(0.,std::sin(time*1.19+.8));
        return .00064*beat*beat*beat*beat+.00024*smile+.00012*std::sin(time*1.66);
    }
    void draw(Mesh& skin,Mesh& eyes,const BodyPose& p,double time,double smile,double lookRight,double lookUp,bool detailed,double closure=-1.,double rest=.035,const V* focusWorld=nullptr)const{
        if(clips[0].empty()||!std::isfinite(time*30))return;
        auto idle=sample(clips[0],time),happy=sample(clips[1],time);
        smile=sat(smile);
        Basis gaze[2];
        double blink[2],pull[2];
        const double brow=100*browLift(time,smile);
        const double breath=std::sin(1.66*time);
        for(int side=0;side<2;++side){
            const auto& c=centers[side];
            double yaw=.32*std::clamp(lookRight,-1.,1.)-.018*(side?1:-1);
            double pitch=.225*std::clamp(lookUp,-1.,1.);
            if(focusWorld){
                V local=p.skull.local(*focusWorld-p.eyes)-V{c[0],c[1],c[2]}*(.01*p.scale);
                if(local.y>.04){
                    yaw=std::clamp(std::atan2(local.x,local.y),-.39,.39);
                    pitch=std::clamp(std::atan2(local.z,std::hypot(local.x,local.y)),-.28,.27);
                }
            }
            // Optical axis relative to the aperture, which sits below the mesh pivot.
            gaze[side]=axes(yaw,pitch-.094);
            double raw=side?idle.rightBlink:idle.leftBlink;
            double baseline=std::clamp(rest,0.,.065);
            blink[side]=closure>=0?sat(closure):sat(baseline+(1-baseline)*std::max(-.018,raw)*1.055);
            pull[side]=(1-smile)*(side?idle.rightPull:idle.leftPull)+smile*(side?happy.rightPull:happy.leftPull);
        }
        for(int part=0;part<2;++part){
            auto& out=part?eyes:skin;
            const auto& layer=layers[(detailed?0:2)+part];
            uint32_t base=uint32_t(out.vertices.size());
            out.vertices.reserve(base+layer.points.size());out.indices.reserve(out.indices.size()+layer.indices.size());
            for(auto v:layer.points){
                V pos{v.x,v.y,v.z},normal{v.nx,v.ny,v.nz};
                bool r=v.x>0;
                double close=blink[r],lift=pull[r]*v.pull;
                uint32_t rgb=uint32_t(v.rgb);
                if(!part){
                    double track=gaze[r].y.z+.094;
                    pos.x+=(r?.34:-.34)*lift;
                    pos.y+=close*v.dy-.14*lift;
                    pos.z+=close*v.dz+.61*lift+(1-close)*(
                        (.095*pull[r]+.26*track)*v.lower+(.84*track+.19*brow)*v.upper);
                    if(v.y>-.6&&v.z>.35&&v.z<4.6){
                        double x=(std::abs(v.x)-3.1)/2.2,z=(v.z-1.95)/.92;
                        pos.z+=brow*std::exp(-x*x-z*z);
                    }
                    if(v.y>-.4&&v.z<-.7&&v.z>-6.){
                        double x=(std::abs(v.x)-4.)/1.75,z=(v.z+2.95)/1.52;
                        double cheek=pull[r]*std::exp(-x*x-z*z);
                        pos.z+=.17*cheek;pos.y+=.084*cheek;
                    }
                    if(v.z<-4.&&v.y>-.3){
                        double x=v.x/2.25,z=(v.z+7.45)/1.9;
                        pos.y+=(.024+.011*breath)*std::exp(-x*x-z*z);
                    }
                }else if(v.dz==1||v.dz==2){
                    int side=v.dz==1?0:1;
                    auto c=centers[side];
                    V pivot{c[0],c[1],c[2]};
                    pos=pivot+gaze[side].world(pos-pivot);normal=gaze[side].world(normal);
                    pos.y-=.15*smooth((blink[side]-.63)/.37);
                    // Occlusion follows the socket, independently of pupil rotation.
                    double shade=1.-.26*smooth((pos.z-pivot.z+.16)*2.1)
                                      -.24*smooth((std::abs(pos.x-pivot.x)-.56)*1.36);
                    auto channel=[&](int shift){return uint32_t(((rgb>>shift)&255)*shade+.5);};
                    rgb=(channel(16)<<16)|(channel(8)<<8)|channel(0);
                }
                out.add({p.eyes+p.skull.world(pos*(.01*p.scale)),p.skull.world(normal),v.u,v.v,rgb,part?(v.dz==0?.46f:.17f):.58f,0});
            }
            for(auto index:layer.indices)out.indices.push_back(base+index);
        }
    }
};
}
