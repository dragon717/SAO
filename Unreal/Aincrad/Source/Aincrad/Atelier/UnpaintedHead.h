#pragma once
#include "People/Resident.h"
namespace ain::atelier {
inline void sculptHead(people::Cast&,people::Person& out,const people::BodyPose& p,int sex,double,double smile,double blink,double lookX,double lookUp,double mouth,bool fine){
    using namespace people;
    const bool f=sex==1;
    const uint32_t skin=0xd8d8d8,ink=0x575757;
    auto& face=out.parts[Complexion];auto& eye=out.parts[Eye];
    const double mm=p.scale*.001;
    auto local=[&](V v){return p.skull.local(v-p.eyes)/mm;};
    // Regular surfaces in millimetres. Derive normals from the deformed grid.
    auto patch=[&](Mesh& m,uint32_t rgb,int nu,int nv,auto surface,bool wrap=true){
        uint32_t first=uint32_t(m.vertices.size()),stride=nu+1;
        for(int j=0;j<=nv;j++)for(int i=0;i<=nu;i++){
            double u=double(i)/nu,v=double(j)/nv;
            V point=surface(u,v);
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
    auto neck=local(p.neck);
    tube(face,skin,neck+V{0,0,-31},neck+V{0,0,24},{0,-77,-19},f?34.:40.,40,Y,14,0);
    constexpr double male[][4]={{-100,.1,-12,-12.3},{-97,16,-2,-34},{-88,32,2,-62},{-68,51,3,-103},{-47,61,5,-149},{-22,68,5,-176},{0,69,5,-184},{25,71,8,-182},{50,67,2,-171},{74,55,-14,-150},{92,34,-39,-126},{101,.1,-80,-80.3}};
    constexpr double female[][4]={{-92,.1,-11,-11.3},{-89,13,-3,-30},{-80,27,0,-53},{-62,45,3,-97},{-42,59,5,-153},{-22,67,6,-177},{0,69,5,-184},{25,71,8,-182},{50,67,2,-171},{74,55,-14,-150},{92,34,-39,-126},{101,.1,-80,-80.3}};
    const auto sections=f?female:male;
    auto section=[](double z,const auto& keys){
        int i=0;while(i<10&&z>keys[i+1][0])++i;
        double t=sat((z-keys[i][0])/(keys[i+1][0]-keys[i][0]));
        auto interp=[&](int n){
            auto slope=[&](int k){int lo=std::max(0,k-1),hi=std::min(11,k+1);return (keys[hi][n]-keys[lo][n])/(keys[hi][0]-keys[lo][0]);};
            return keys[i][n]*(1-smooth(t))+keys[i+1][n]*smooth(t)+(keys[i+1][0]-keys[i][0])*t*(1-t)*((1-t)*slope(i)-t*slope(i+1));
        };
        return V{interp(1),interp(2),interp(3)};
    };
    auto g=[](double a){return std::exp(-a*a);};
    const double nose=f?-28:-32,lip=f?-51:-57,gap=sat(mouth)*13;
    auto front=[&](double x,double z){
        auto s=section(z,sections);double d=x/s.x,a=std::abs(x),n=z-nose;
        double base=s.y-(s.y-s.z)*.5*(1-std::sqrt(std::max(0.,1-d*d)))*(.49+.51*d*d);
        double detail=(f?7:9)*g(x/7)*g(n/(n<0?5:10))+(f?5:7)*g(x/8)*g((n-12)/18)
            +2.7*g((a-8)/4)*g((n+3)/4)-1.5*g(x/9)*g((n+8)/3)
            -(f?3:4)*g((a-30)/19)*g(z/11)+(f?1:2.)*g((a-24)/20)*g((z-14)/7)
            +(f?3.5:3)*g((a-37)/19)*g((z+21)/14)
            +2*g(x/19)*g((z-lip)/10)-1.7*g(x/13)*g((z-lip+11)/4)+2*g(x/16)*g((z-lip+22)/9);
        return base+detail*smooth((1-std::abs(d))*5);
    };
    patch(face,skin,fine?224:120,fine?184:100,[&](double u,double v){
        double z=sections[0][0]+(101-sections[0][0])*v,a=u*2*pi;
        a-=.65*std::sin(a);
        auto s=section(z,sections);double x=-std::sin(a)*s.x;
        double y=std::cos(a)>0?front(x,z):(s.y+s.z)*.5+(s.y-s.z)*.5*std::cos(a);
        double jaw=gap*smooth((lip-z)/22)*smooth((y+92)/77);
        if(z>92)z+=(z-92)*(z-92)*(101-z)/81;
        return V{x,y-jaw*.22,z-jaw*.8};
    });
    double open=std::max(.003,1-sat(blink));
    for(double side:{-1.,1.}){
        // Helix, concha and antihelix in one folded ear surface.
        for(double back:{0.,1.})patch(face,skin,64,28,[&](double u,double v){
            double a=(back?2:-2)*pi*u*side,r=.003+v*.997,h=r*std::sin(a),w=r*std::cos(a)*(1+.23*h);
            double rim=4*g((r-.84)/.12)+2.7*g((r-.53)/.1)*smooth(.8-2*w)-3*g(r/.35);
            if(back)rim=std::pow(r,14)*rim-5*(1-r*r);
            return V{side*(69-7*w+3*h+rim-6*std::pow(r,14)),-75+14*w-5*h+.55*rim,-12+25*h};
        });
        tube(face,skin,{side*70,-66,-19},{side*76,-72,-13},{side*69,-68,-9},2,2,X,9);
        patch(face,0x929292,16,5,[&](double u,double v){
            double t=1-2*u,x=side*7+t*2.4,z=nose-4.5+.55*t*side+(v-.5)*(1.4-1.35*t*t);
            return V{x,front(x,z)+.25,z};
        },false);
        const double span=f?19:18;
        auto lid=[&](double k,double v){
            double x=side*(31+span*k),curve=1-k*k;
            double z=(f?1.35:2.1)*k+curve*(-4.6+open*((f?15:11.7)*v-1.4)-1.4*k*k);
            return V{x,front(x,z)+.6+curve*(2.6-.017*z*z),z};
        };
        for(double edge:{0.,1.}){
            patch(face,skin,42,9,[&](double u,double v){
                double k=(1-2*u)*side*.999,t=edge?v:1-v;
                auto q=lid(k,edge);
                q.z+=(edge?7:-6)*t*(1-.88*k*k);
                q.y=front(q.x,q.z)+(q.y-front(q.x,lid(k,edge).z))*(1-smooth(t))+.76*std::sin(pi*t)-.35*t;
                return q;
            },false);
        }
        auto strip=[&](uint32_t color,double row,double height,double lift){
            patch(eye,color,32,3,[&](double u,double v){
                double k=(1-2*u)*side;auto q=lid(k,row);
                q.z+=lift+height*(v-.5)*(.25+.75*(1-k*k));q.y+=row?1.15:.6;return q;
            },false);
        };
        {
            patch(eye,0xe0e0e0,32,10,[&](double u,double v){return lid((1-2*u)*side*.999,v);},false);
            auto disc=[&](uint32_t color,double radius,double offset,double shiftX=0.,double shiftZ=0.){
                patch(eye,color,24,8,[&](double u,double v){
                    double dx=1-2*u;
                    double k=side*(radius*dx+shiftX+lookX*4.5)/span;
                    auto lo=lid(k,0),hi=lid(k,1);
                    double mid=(f?2.7:1.)+lookUp*2.5+shiftZ;
                    double half=radius*std::sqrt(1-.999*dx*dx);
                    double low=sat((mid-half-lo.z)/(hi.z-lo.z));
                    double high=sat((mid+half-lo.z)/(hi.z-lo.z));
                    double t=.99*(low+(high-low)*v)+.01*v;
                    auto q=lid(k,t);q.y+=offset;return q;
                },false);
            };
            disc(0x474747,f?10.5:8.5,.18);
            disc(0x7e7e7e,f?9.25:7.25,.32);
            disc(0x383838,f?4.9:4.,.48);
            disc(0xededed,1.38,.62,2.7,1.9);
            strip(0x989898,0,1.1,0);
        }
        strip(ink,1,f?3.4:2.9,-.45);

        double lift=smile*1.2;
        patch(eye,f?0x848484:ink,28,4,[&](double u,double v){
            double t=side>0?1-u:u,x=side*(12+42*t);
            double arch=f?17+4*std::sin(pi*t):13+4.5*std::sin(pi*t*.83)-3*smooth((t-.68)/.32);
            double z=arch+lift+(v-.5)*(f?3.2:4.6)*(1-.95*std::pow(t,3));
            return V{x,front(x,z)+.9+.45*std::sin(v*pi),z};
        },false);
    }
    auto jawSurface=[&](double x,double z){
        double lo=z,hi=z+gap;
        for(int iter=0;iter<12;++iter){
            double mid=.5*(lo+hi);
            if(mid-gap*.8*smooth((lip-mid)/22)<z)lo=mid;else hi=mid;
        }
        return front(x,lo)-.275*(lo-z);
    };
    auto lipPoint=[&](double k,double t){
        double x=k*((f?16:18)+3*smile),r=1-.995*k*k;
        double z=lip+.47*g((std::abs(k)-.32)/.23)-.35*k*k+5*smile*k*k-gap*r*(1-t);
        return V{x,jawSurface(x,z)+.9*r+.28,z};
    };
    patch(face,0x666666,48,8,[&](double u,double v){
        double k=1-2*u;auto q=lipPoint(k,v);
        q.z+=(v-.5)*1.4*(1-.96*k*k);return q;
    },false);
    for(double edge:{0.,1.})patch(face,skin,48,10,[&](double u,double v){
        double k=1-2*u,r=1-.99*k*k,t=edge?v:1-v;
        auto q=lipPoint(k,edge);
        q.z+=(edge?1:-1)*(.54+t*(edge?4+1.1*g((std::abs(k)-.3)/.2):6))*r;
        q.y=jawSurface(q.x,q.z)+r*(.9*(1-t)+.83*std::sin(pi*t))+.24-.65*t;
        return q;
    },false);
}
}
