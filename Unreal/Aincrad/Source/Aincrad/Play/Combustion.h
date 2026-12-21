#pragma once
#include "Play/SpellAim.h"
#include "Play/Draw.h"
namespace ain::play::heat {
struct Lobe{
    V center;
    double radius,height,frame,gain,yaw;
    bool burst,dust;
};
struct Radiance{
    V center{};double energy=0,radius=0;
    bool lightning=false;
};
struct Combustion{
    std::vector<Lobe> cloud;
    Radiance light{};
    void update(const Session& s,V viewer,bool full){
        cloud.clear();light={};double best=0;
        const double t=s.sim.now;
        auto ignite=[&](V p,double power,double reach,bool arc=false){
            double rank=power/(.6+dot(p-viewer,p-viewer));
            if(rank>best){light={p,power,reach,arc};best=rank;}
        };
        auto gas=[&](V p,double radius,double height,double phase,double gain,double yaw,bool explosion,bool dust=false){
            if(std::abs(gain)<.004||radius<.014||height<.012)return;
            V v=viewer-p;
            if(length(v)>60.)return;
            double scaled=length(V{v.x/radius,v.y/radius,v.z/height});
            if(scaled<1.05)return;
            // A near impact under the player never occludes both eyes.
            gain*=smooth((scaled-1.05)/.46);
            if(!full && cloud.size()>=12)return;
            cloud.push_back({p,radius,height,phase,gain,yaw,explosion,dust});
        };
        auto core=[&](V p,double size,double local){
            if(size<=.01)return;
            gas(p+Z*(1.93*size),size*2.16,size*2.89,
                std::fmod(local*35.,64.),.82,.8,false);
            if(full)gas(p+V{.23,-.08,2.16}*size,size*1.97,size*2.93,
                std::fmod(32.+local*31.,64.),.62,3.55,false);
            ignite(p,4530.*size,8.*size);
        };
        const auto& a=s.attack;
        if(a.casting && a.tool==Tool::Spell){
            if(a.index==0){
                const double power=smooth(a.charge/.74);
                gas(a.origin+Z*(.126+.024*power),.14+.043*power,.181+.046*power,
                    std::fmod(t*29.,64.),1.,.29,false);
                ignite(a.origin,55.+power*158.,2.74);
            }else if(a.index==4 && a.charge>=1.03){
                auto star=makeMeteor(a,0);V path=star.end-star.start;
                auto hit=s.trace(star.start,path,length(path));
                double f=.54*smooth((a.charge-1.4)/.25);
                V point=hit.kind==Species::None?flat(star.end):hit.at;
                core(star.start+(point-star.start)*(f*f),smooth((a.charge-1.03)/.48),t);
            }
        }
        for(auto& b:s.sim.bolts){
            if(b.age<b.delay || b.age>=b.duration+b.delay)continue;
            V at=boltAt(b,b.age);
            if(b.element==Element::Meteor)core(at,b.index==0?1.:.84,t);
            if(b.element==Element::Fire){
                gas(at+Z*.207,.42,.47,std::fmod(t*37.,64.),1.04,.47,false);
                V behind=unit(b.start-b.end);
                for(int k=1;k<4;++k)gas(at+behind*(.23*k)+Z*.11,.38-.052*k,.31,
                    std::fmod(t*43.+k*7.,64.),.68-.109*k,k*.49,false);
                ignite(at,612.,4.11);
            }
        }
        for(auto it=s.events.rbegin();it!=s.events.rend();++it){
            const auto& event=*it;
            const double age=s.elapsed-event.time;
            if(age>5.33)break;
            if(age<0)continue;
            if(event.cue==Sound::Thunder && event.element==Element::Water && age<.43){
                const double echo=(age-.226)/.062;
                ignite(event.pos+Z*.78,35700.*(std::exp(-age*15.4)+.34*std::exp(-echo*echo)),8.3,true);
            }
            const bool nova=event.cue==Sound::Rumble && event.element==Element::Meteor;
            const bool flare=event.cue==Sound::Ignition && event.element==Element::Fire;
            if(!nova&&!flare)continue;
            const double r=nova?(event.id==0?4.38:3.38):1.92;
            const double duration=nova?2.74:1.73;
            double f=sat(age/duration);
            const V p=event.pos;
            const bool ground=p.z<1.05;
            const double intensity=nova?(ground?72800.:52600.):3380.;
            ignite(p+Z*(ground?1.04:-.53)+unit(viewer-p)*.52,intensity*std::exp(-age*4.78),nova?14.:5.);
            // Stone dust follows the broken arch. A ground hit instead
            // sends a low, expanding front across the road.
            if(nova && age<2.32){
                const int pieces=full?(ground?9:5):(ground?3:1);
                const double edge=smooth(age/.96),amp=smooth(age/.13)*(1.-smooth((age-1.09)/1.22));
                for(int j=0;j<pieces;j++){
                    const double w=noise(j*23+int(event.serial));
                    V dir=ground?radial(j*2.4+event.serial*.7):unit(V{j%2?1.:-1.,(w-.5)*.42,.0});
                    V q=p+dir*((ground?2.8+4.6*w:1.1+2.7*w)*edge);
                    q.z=ground?.23+(.18+w*.91)*edge:std::max(.61,p.z+.22*w-3.9*edge*edge);
                    double span=(.96+1.59*w)*(.39+.76*edge);
                    gas(q,span,span*(ground?.38:.68),21.+38.*sat(age/2.32),-(ground?.87:.52)*amp,
                        event.serial*.738+j*2.39,true,true);
                }
            }
            // Lift the soot out of the detonation as it cools. Never turn the
            // outer edge into opaque fragments that can hide the active fight.
            if(nova && age>.39){
                const double rise=smooth((age-.39)/4.72);
                const double d=smooth((age-.39)/.63)*(1.-smooth((age-2.24)/2.9));
                const V drift=V{.71,-.28,.22}*age;
                const double angle=event.serial*1.37;
                gas(p+drift+Z*(r*(.76+2.24*rise)),r*(1.1+.64*rise),r*1.29,23.+39.*rise,-.57*d,angle,true);
                if(full)for(int j=0;j<3;++j){
                    const double yaw=angle+j*2.094;
                    V pos=p+drift+radial(yaw)*(r*(.35+.36*rise))+Z*r*(.59+(.79+.16*j)*rise);
                    gas(pos,r*.875,r*(1.02+.35*rise),20.+40.*rise,-.41*d,yaw,true);
                }
            }
            if(f<1.){
                const double spread=nova?(ground?1.32:event.id==0?.89:.72):1.;
                const double tall=nova?(ground?.71:event.id==0?1.22:.83):.95;
                gas(p+Z*(r*(.209+.48*f)),r*spread,r*tall,f*63.,1.-smooth((f-.71)/.29),event.serial*2.39,true);
                if(full&&nova){
                    for(int j=0;j<3;j++){
                        double delay=.034*j+.031,sec=age-delay;
                        if(sec<=0.)continue;
                        auto d=radial(event.serial*.79+j*2.0944);
                        V at=p+d*((.26+.34*noise(j+31))*r*smooth(sec/.48))+Z*(r*((ground?.14:.35)+.41*f));
                        gas(at,r*(ground?.75:.44),r*(ground?.57:.83),sat(sec/2.47)*63.,.77*(1.-smooth((f-.52)/.48)),j*2.39,true);
                    }
                }
            }
        }
        if(s.sim.spreads>0){
            int count=0;
            for(int j=0;j<Sim::width*Sim::width;j++){
                const auto& cell=s.sim.ground[j];
                if(cell.type!=Surface::Flame||cell.until<=t)continue;
                V p{(j%Sim::width-Sim::extent)*Sim::patch,4+(j/Sim::width-Sim::extent)*Sim::patch,0};
                const double radius=.33+.41*noise(11871*j);
                if(length(p-viewer)>34. || (!full && noise(j*3684)<.51))continue;
                const double gain=smooth((cell.until-t)/1.6);
                const double height=radius*(.69+.72*noise(731*j)+.13*std::sin(t*3.+j*1.77));
                p=p+radial(j*2.39)*.132;
                gas(p+Z*(height*.84),radius*.89,height,std::fmod(t*30.+noise(j)*64.,64.),gain,j*2.39,false);
                if(++count>=(full?57:9))break;
            }
        }
        std::sort(cloud.begin(),cloud.end(),[&](const Lobe& x,const Lobe& y){
            return length(x.center-viewer)>length(y.center-viewer);
        });
    }
};
} // namespace ain::play::heat
