#pragma once
#include "People/Resident.h"
namespace ain::atelier {
inline void portrait(people::Cast&,people::Person& out,const people::BodyPose& p,int sex,double now,double smile,double blink,double lookX,double lookZ,double sway,bool fine){
    using namespace people;
    const bool f=sex==1;
    const uint32_t skin=0xd8d8d8,hair=0xa3a3a3,ink=0x606060;
    auto& face=out.parts[Complexion];auto& eye=out.parts[Eye];auto& locks=out.parts[Locks];
    const double mm=p.scale*.001;
    auto local=[&](V v){return p.skull.local(v-p.eyes)/mm;};
    // Regular surfaces in millimetres. Derive normals from the deformed grid.
    auto patch=[&](Mesh& m,uint32_t rgb,int nu,int nv,auto surface,bool wrap=true){
        uint32_t first=uint32_t(m.vertices.size()),stride=nu+1;
        for(int j=0;j<=nv;j++)for(int i=0;i<=nu;i++){
            double u=double(i)/nu,v=double(j)/nv;
            V point=surface(u,v);
            if(&m!=&locks && point.y>-55){
                double mask=smooth((point.y+55)/44);
                double jaw=smooth((-point.z-20)/59)*mask;
                point.x*=1+(f?-.067:.068)*jaw;
                point.z+=(f?4:-3)*jaw;
                point.y+=(f?-1.:2.2)*jaw;
            }
            uint32_t k=m.add({p.eyes+p.skull.world(point)*mm,{},u,v,rgb});
            if(i&&j)m.quad(k-stride-1,k-stride,k,k-1);
        }
        for(int j=0;j<=nv;j++)for(int i=0;i<=nu;i++){
            auto k=first+j*stride+i;
            auto at=[&](int offset){return m.vertices[k+offset].position;};
            auto a=at(i<nu?1:wrap?1-nu:0)-at(i?-1:wrap?nu-1:0);
            auto b=at(j<nv?int(stride):0)-at(j?-int(stride):0);
            m.vertices[k].normal=unit(cross(a,b));
        }
    };
    auto tube=[&](Mesh& m,uint32_t rgb,V a,V b,V c,double width,double thick,V axis,int steps,double taper=1.){
        patch(m,rgb,fine?10:6,steps,[&](double u,double t){
            auto dir=unit((b-a)*(1-t)+(c-b)*t);
            auto across=unit(cross(dir,axis)),depth=cross(dir,across);
            double r=(taper==0?.92+.045*std::cos(2*pi*t):.57+.55*std::sin(pi*t))*(1-taper*std::pow(t,3)*.985);
            return a*((1-t)*(1-t))+b*(2*t*(1-t))+c*(t*t)+r*(across*(width*std::cos(2*pi*u))+depth*(thick*std::sin(2*pi*u)));
        });
    };
    auto oval=[&](Mesh& m,uint32_t rgb,V center,V size){
        patch(m,rgb,fine?24:14,fine?14:9,[&](double u,double v){
            double angle=(v-.5)*(pi-.002),r=std::cos(angle);
            return center+V{-size.x*r*std::sin(2*pi*u),size.y*r*std::cos(2*pi*u),size.z*std::sin(angle)};
        });
    };
    auto neck=local(p.neck);
    tube(face,skin,neck+V{0,0,-28},neck+V{0,0,25},{0,-76,-19},f?35.:39.,39,Y,10,0);
    // Anatomical sections from chin to crown. Width, front and occiput.
    constexpr double sections[][4]={{-101,1,-4,-6},{-98,16,1,-32},{-89,30,4,-65},{-68,49,6,-115},{-47,60,7,-155},{-22,68,6,-177},{0,69,5,-184},{25,71,8,-182},{50,67,2,-171},{74,55,-14,-150},{92,34,-39,-126},{101,1,-80,-83}};
    auto section=[](double z,const auto& keys){
        int i=0;while(i<10&&z>keys[i+1][0])++i;
        double t=sat((z-keys[i][0])/(keys[i+1][0]-keys[i][0]));
        auto interp=[&](int n){
            auto slope=[&](int k){int lo=std::max(0,k-1),hi=std::min(11,k+1);return (keys[hi][n]-keys[lo][n])/(keys[hi][0]-keys[lo][0]);};
            return keys[i][n]*(1-smooth(t))+keys[i+1][n]*smooth(t)+(keys[i+1][0]-keys[i][0])*t*(1-t)*((1-t)*slope(i)-t*slope(i+1));
        };
        return V{interp(1),interp(2),interp(3)};
    };
    auto relief=[&](double x,double z){
        auto bell=[](double a){return std::exp(-a*a);};
        double ax=std::abs(x);
        return (f?7.:11.)*bell(x/(f?8:10))*bell((z+(f?28:32))/10)+(f?4:6)*bell(x/8)*bell((z+15)/23)
          +3*bell((ax-7)/5)*bell((z+35)/5)-3*bell((ax-31)/18)*bell(z/11)
          +2*bell((ax-35)/20)*bell((z+20)/13)+2*bell(x/21)*bell((z+55)/8);
    };
    auto front=[&](double x,double z){
        auto s=section(z,sections);double d=x/s.x;
        return s.y-(s.y-s.z)*.5*(1-std::sqrt(std::max(0.,1-d*d)))*(.49+.51*d*d)+relief(x,z);
    };
    patch(face,skin,fine?112:72,fine?90:54,[&](double u,double v){
        double z=-101+202*v,a=u*2*pi,x=-std::sin(a);auto s=section(z,sections);

        return V{x*s.x,std::cos(a)>0?front(x*s.x,z):(s.y+s.z)*.5+(s.y-s.z)*.5*std::cos(a),z};
    });
    double open=1-sat(blink<0?1-std::abs(std::remainder(now+1.13,3.8))/.11:blink);
    for(double side:{-1.,1.}){
        oval(face,skin,{side*68,-69,-13},{10,16,28});
        oval(face,0xb7b7b7,{side*74,-65,-12},{5,10,18});
        tube(face,skin,{side*76,-56,-22},{side*84,-80,13},{side*72,-54,3},3,3,X,12);
        const double span=f?19:17.5;
        auto lid=[&](double k,double v){
            double x=side*(31+span*k),curve=1-k*k;
            double z=(f?1.2:3.3)*k-4*curve+open*(v*(f?16:11.8)-1)*curve;
            return V{x,front(x,z)+1.3+curve*(1.3+1.5*std::sin(v*pi)),z};
        };
        auto strip=[&](uint32_t color,double row,double height,double lift){
            patch(eye,color,32,3,[&](double u,double v){
                double k=(1-2*u)*side;auto q=lid(k,row);
                q.z+=lift+height*(v-.5)*(.25+.75*(1-k*k));q.y+=1;return q;
            },false);
        };
        if(open>.025){
            patch(eye,0xf6f6f6,32,10,[&](double u,double v){return lid((1-2*u)*side*.999,v);},false);
            auto disc=[&](uint32_t color,double radius,double offset){
                patch(eye,color,24,8,[&](double u,double v){
                    double dx=1-2*u;
                    double k=side*(radius*dx+lookX*4.5)/span;
                    auto lo=lid(k,0),hi=lid(k,1);
                    double mid=(f?2.7:1.)+lookZ*2.5;
                    double half=radius*std::sqrt(1-.999*dx*dx);
                    double low=sat((mid-half-lo.z)/(hi.z-lo.z));
                    double high=sat((mid+half-lo.z)/(hi.z-lo.z));
                    double t=.99*(low+(high-low)*v)+.01*v;
                    auto q=lid(k,t);q.y+=offset;return q;
                },false);
            };
            disc(ink,f?10:7.6,.24);disc(0x828282,f?9:6.5,.42);disc(0x454545,f?4.3:3.4,.62);
            strip(0x989898,0,1.1,0);
        }
        strip(ink,1,f?3.3:2.6,0);
        strip(0xb5b5b5,1,1.4,4);
        double lift=smile*1.2+std::sin(now)*.5;
        patch(eye,f?0x848484:ink,28,4,[&](double u,double v){
            double t=side>0?1-u:u,x=side*(12+42*t);
            double arch=f?17+5*std::sin(pi*t):11+10*std::min(t/.69,1.)-5*smooth((t-.69)/.31);
            double z=arch+lift+(v-.5)*(f?3.4:5.8)*(1-.95*std::pow(t,3));
            return V{x,front(x,z)+.9+.45*std::sin(v*pi),z};
        },false);
    }
    double gap=smooth((smile-.55)/.45);
    auto mouth=[&](double k){
        double x=k*((f?17:20)+smile*3);
        double z=(f?-53:-57)+(1+smile*5)*k*k;
        return V{x,front(x,z),z};
    };
    patch(face,0x777777,36,5,[&](double u,double v){
        double k=1-2*u;auto q=mouth(k);
        q.z+=(1-.97*k*k)*(1.6*(v-.5)-gap*5*(1-v));
        q.y=front(q.x,q.z)+.9;return q;
    },false);
    if(gap>.01)patch(face,0xe8e8e8,30,3,[&](double u,double v){
        double k=(1-2*u)*.84;auto q=mouth(k);
        q.z-=gap*3*(1-v)*(1-k*k);
        q.y=front(q.x,q.z)+1.1;return q;
    },false);
    for(double sign:{-1.,1.})patch(face,sign>0?0xc4c4c4:0xd1d1d1,32,5,[&](double u,double v){
        double k=1-2*u;auto q=mouth(k);
        double h=(1-.97*k*k);
        q.z+=h*(sign>0?.64+v*(2.4+.8*std::sin(std::abs(k)*7)):-.65-5*gap-(1-v)*(f?4.1:3.3));
        q.y=front(q.x,q.z)+.45+h*1.5*std::sin(pi*v);return q;
    },false);
    patch(locks,hair,64,24,[&](double u,double v){
        double a=2*pi*u,t=.001+v*(1.9-.71*std::cos(a));
        return V{81*std::sin(a)*std::sin(t),-85+108*std::cos(a)*std::sin(t),5+108*std::cos(t)};
    });
    for(double side:{-1.,1.}){
        for(int i=0;i<8;i++){
            double a=.85+i*.31,dx=side*std::sin(a),dy=std::cos(a);
            V normal{dx,dy,0};
            tube(locks,hair,{dx*25,-85+dy*30,101},{dx*111,-85+dy*143,62},{dx*(82+6*std::sin(i*4.)),-85+dy*110-13,-46+dy*29+11*std::sin(i*5.)},19,10,normal,14);
            if(!f)tube(locks,hair,{dx*15,-85+dy*19,107},{dx*95,-85+dy*107,110},{dx*(100+10*std::sin(i*5.)),-85+dy*129-19,38+22*std::sin(i*8.)},17,8,normal,11);
        }
        tube(locks,hair,{side*30,-55,93},{side*84,11,54},{side*66,-28,-48},15,10,Y,16);
        if(f){
            for(int i=0;i<3;i++){
                auto end=local(p.neck+p.chest.world({side*(89.+i*8),108.+i*5,-105.-i*17})*mm);
                tube(locks,hair,{side*(61+i*4),-13,38},{side*79,1+i*4.,-89},end,10,7,Y,18);
            }
            // Three interwoven tresses follow the temple into the nape.
            for(int strand=0;strand<3;strand++){
                auto weave=[&](double t){
                    double a=1.10+t*2.05,phase=10*pi*t+strand*2*pi/3;
                    double r=5*std::sin(phase*2);
                    return V{side*(89+r)*std::sin(a),-84+(119+r)*std::cos(a),27-50*t+8*std::cos(phase)};
                };
                patch(locks,hair,fine?9:6,fine?96:56,[&](double u,double t){
                    auto tangent=unit(weave(t+.001)-weave(t-.001));
                    V axis=unit(cross(tangent,Z));
                    return weave(t)+6.1*(axis*std::cos(2*pi*u)+cross(tangent,axis)*std::sin(2*pi*u));
                });
            }
        }
    }
    if(!f)for(double side:{-1.,1.}){
        tube(locks,hair,{-32*side,-72,92},{28*side,-60,125},{78*side,-85,101},14,8,Z,14);
        tube(locks,hair,{side*20,-60,92},{side*80,-72,86},{side*103,-98,55},13,7,Z,14);
        tube(locks,hair,{side*50,-45,60},{side*100,-41,23},{side*100,-71,-17},13,7,Y,14);
        tube(locks,hair,{side*60,-101,32},{side*79,-127,-49},{side*89,-157,-65},16,9,X,14);
    }
    for(int i=-4;i<=4;i++){
        double k=i/4.,x=k*64+(f?7:0)+5*std::sin(i*3.7),z=std::abs(i)<=1?(i==0?-7:9):19+6*std::sin(i*6.9);
        if(std::abs(i)==4)z=-21;
        if(f){
            double target=i<1?-67+(i+4)*14:32+i*9;
            double tip=i<1?11+7*std::sin(2*i):21-5*i;
            if(i==-4||i==4)tip=-52;
            tube(locks,hair,{24+k*34,-57,91},{target*.44+17,49-25*k*k,64},{target,17-38*k*k,tip},i==0?17:14,9,Y,18);
            continue;
        }
        tube(locks,hair,{(f?-22.:9.)+k*28,-56,92},{x*.81+(f?13:-11),38-22*k*k+5*std::sin(i*5.),74},{x+(f?-8.:5.)+k*7,14-36*k*k,z+5*std::sin(i*5.)},i==0?19:14,9,Y,18);
    }
    if(f){
        for(double side:{-1.,1.}){
            tube(locks,hair,{side*4,-194,-21},{side*54,-223,14},{side*44,-204,-41},18,9,Y,14);
            tube(locks,hair,{side*5,-201,-24},{side*39,-246,-62},{side*63,-226,-136},12,5,Y,16);
        }
        oval(locks,hair,{0,-205,-24},{15,10,15});
    }
    if(f)for(int i=-8;i<=8;i++){
        double k=i/8.,wave=std::sin(i*4.3),d=1-k*k;
        V end=local(p.waist+p.chest.world({k*126+sway*84+11*std::sin(i*1.7),-164-34*d+wave*13,11+61*k*k+wave*33+19*std::cos(i*1.5)})*mm);
        V control=local(p.neck+p.chest.world({k*114+sway*21+13*std::cos(i*1.7),-183-28*d,-96})*mm);
        tube(locks,hair,{k*75,-117-64*d,33},control,end,22,15,Y,24);
    }
}
}
