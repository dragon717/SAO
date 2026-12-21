#pragma once
#include "People/Outfit.h"
namespace ain::atelier {
namespace dressform {
using namespace ain::people;
using namespace ain::people::tailoring;
struct Form {
 Mesh& mesh;
 const BodyPose& pose;
 bool lady,fine;
 double s;
 using Dye=Finish;
 Dye coat{0xbababa},shirt{0x989898},steel{0xe0e0e0,.44f},boot{0x969696,.6f},binding{0x747474},cord{0xd0d0d0};
 template<class F>void panel(int n,int m,Dye mat,F sample,bool wrap=true,double thickness=0,int side=-1){
    uint32_t start=uint32_t(mesh.vertices.size());
    auto idx=[&](int i,int j){return start+i+j*(n+1);};
    auto pos=[&](int i,int j){return mesh.vertices[idx(i,j)].position;};
    for(int j=0;j<=m;j++)for(int i=0;i<=n;i++){
        double u=double(i)/n,v=double(j)/m;
        auto q=sample(u,v);
        mesh.add({q,{},u,v,mat.rgb,mat.rough,0});
        if(i&&j)mesh.quad(idx(i-1,j-1),idx(i,j-1),idx(i,j),idx(i-1,j));
    }
    uint32_t count=(m+1)*(n+1);
    for(int j=0;j<=m;j++)for(int i=0;i<=n;i++){
        V du=pos(i==n?(wrap?1:n):i+1,j)-pos(i?i-1:(wrap?n-1:0),j);
        V dv=pos(i,std::min(m,j+1))-pos(i,std::max(0,j-1));
        auto& a=mesh.vertices[idx(i,j)];
        a.normal=unit(cross(du,dv));
        if(side>=0)a.u=10+2*side+(side?a.u:1-a.u);
        if(thickness){
            auto b=a;b.position=b.position-b.normal*(thickness*s);b.normal=b.normal*(-1.);
            mesh.add(b);
            if(i&&j)mesh.quad(idx(i-1,j)+count,idx(i,j)+count,idx(i,j-1)+count,idx(i-1,j-1)+count);
        }
    }
    if(!thickness)return;
    auto rim=[&](uint32_t a,uint32_t b){
        auto x=mesh.vertices[a],y=mesh.vertices[b],z=mesh.vertices[b+count],w=mesh.vertices[a+count];
        x.normal=y.normal=z.normal=w.normal=unit(cross(w.position-x.position,y.position-x.position));
        auto k=mesh.add(x);mesh.add(w);mesh.add(z);mesh.add(y);mesh.quad(k,k+1,k+2,k+3);
    };
    for(int i=0;i<n;i++){rim(idx(i,0),idx(i+1,0));rim(idx(i+1,m),idx(i,m));}
    if(!wrap)for(int j=0;j<m;j++){rim(idx(0,j+1),idx(0,j));rim(idx(n,j),idx(n,j+1));}
 }
 void make(double now,double swing,double flutter){
    const auto& p=pose;Basis C=p.chest,P=p.pelvis;
    Cutter kit{mesh,p,0,fine,s};
    int N=fine?48:24,L=fine?24:12;
    double w=lady?.111:.132,d=lady?.083:.093;
    auto body=[&](double a,double t,double lift){
        double x=cos(a),y=sin(a),h=smooth(t/.76),cap=smooth((t-.758)/.242);
        double width=w+(.186-w)*smooth(t/.85)-.116*cap;
        double depth=d+.022*sin(t*pi)-.024*cap;
        double fold=.002*sin(11*a+5*t)*sin(pi*t)+.003*cos(37*t+4*y)*exp(-50*(t-.16)*(t-.16));
        V q{x*(width+lift+fold),y*(depth+lift+fold),-.018*x*x*cap};
        return between(p.waist,p.neck,t)+between(P.world(q),C.world(q),h)*s;
    };
    panel(N,L,shirt,[&](double u,double v){return body(2*pi*u,v,0);});
    panel(N,9,shirt,[&](double u,double v){
        double a=u*2*pi,r=.061-.012*sin(pi*v);
        return between(body(a,.94,0),p.head+p.skull.world({.052*cos(a),.052*sin(a)-.015,.018})*s,v)+C.world(radial(a))*((r-.061)*s);
    });
    panel(N,12,coat,[&](double u,double v){
        double a=u*2*pi,r=.077+.019*v*v;
        return between(body(a,.84-.055*std::max(0.,sin(a)),.009),p.neck+C.world({r*cos(a),r*sin(a),.038-.038*sin(a)-(lady?.022:0)})*s,v);
    },true,.005);
    for(int k=0;k<2;k++){
        double sign=k?1.:-1.;
        auto front=[&](double u,double v,double lift){
            double t=(.93-.045*sin(pi*u))*v,opening=.085+.27*smooth((t-.41)*2.1);
            double angle=opening+(pi-opening)*(k?1-u:u);
            return body(pi*.5-sign*angle,t,lift);
        };
        panel(N/2,L,coat,[&](double u,double v){return front(u,v,.006);},false,.004);
        panel(4,L,cord,[&](double u,double v){return front(k?.975+.025*u:.025*u,v,.009+.0015*sin(pi*u));},false,.003);
        if(lady)panel(9,14,steel,[&](double u,double v){
            double a=pi*.5+sign*(.016+1.22*(k?u:1-u));
            double x=std::abs(cos(a));
            return body(a,.12+.12*x+(.65-.19*x)*v,.013+.009*sin(pi*v)+.004*cos(2*a));
        },false,.004);
    }
    if(!lady)for(int back=0;back<2;back++){
        auto strap=[&](double u,double v,double lift){
            double a=2.73-2.12*v;
            return body((back?-a:a)+.27*(u-.5),.89*v,lift);
        };
        panel(6,L,boot,[&](double u,double v){return strap(u,v,.016);},false,.006);
        if(fine)for(double edge:{.045,.91})panel(2,L,cord,[&](double u,double v){return strap(edge+.045*u,v,.0175);},false);
        for(double v:{.38,.45})kit.rod(strap(-.09,v,.02),strap(1.09,v,.02),.004,steel);
    }
    auto belt=[&](double a,double v,double lift){
        return p.waist+P.world({(w+.015+lift)*cos(a),(d+.013+lift)*sin(a),.056*(v-.5)-.017*cos(a)})*s;
    };
    if(lady){
        for(int row=0;row<3;row++)panel(N,5,row==1?coat:cord,[&](double u,double v){
            double a=u*2*pi;
            return body(a,.034+.054*(row+v)+.045*std::abs(cos(a)),.016-.003*v);
        },true,.005);
        kit.pad(body(pi*.5,.72,.02),C,.021,.009,.026,steel,.72,16);
    }
    panel(N,4,boot,[&](double u,double v){return belt(2*pi*u,v,0);},true,.009);
    for(double z:{.05,.89})panel(N,2,cord,[&](double u,double v){return belt(2*pi*u,z+.06*v,.002);});
    V buckle=belt(pi/2,.5,.009);
    kit.pad(buckle,P,.043,.009,.028,steel,.35,16);
    kit.pad(buckle+P.y*(.009*s),P,.032,.006,.018,binding,.35,16);
    kit.pad(buckle+P.y*(.015*s),P,.011,.005,.012,steel,.9,12);
    panel(N,14,shirt,[&](double u,double v){
        double a=u*2*pi,r=1-smooth((.36-v)*2.74);
        return between(p.hip-P.z*(.071*s),p.waist,v)+P.world({(w+.066*(1-v))*r*cos(a),(d+.016*sin(pi*v))*r*sin(a),0})*s;
    });
    for(int k=0;k<2;k++){
        double sign=k?1.:-1.;
        V A=p.ankle[k],K=p.knee[k],H=p.thigh[k],S=p.shoulder[k],E=p.elbow[k],R=p.wrist[k];
        Basis calf=orient(K-A,P.x),leg=orient(H-K,calf.x),arm=orient(S-E,C.x),fore=orient(E-R,arm.x);
        auto tube=[&](V a,V b,Basis frame,double t,double r,double aspect,double u){
            return between(a,b,t)+frame.world({r*cos(2*pi*u),r*aspect*sin(2*pi*u),0})*s;
        };
        panel(L,L,shirt,[&](double u,double v){
            double r=.052+.031*smooth(v)+.005*sin(pi*v)+.002*sin(33*v+3*sin(2*pi*u));
            return tube(K,H,leg,1.15*v-.04,r,1.13,u);
        });
        Basis bend=orient(leg.z+calf.z,calf.x);
        kit.pad(K,bend,.055,.061,.064,shirt,1,L);
        panel(14,10,lady?steel:coat,[&](double u,double v){
            double a=.19+u*(pi-.38),t=(v-.5)*1.71,r=.068*cos(t);
            return K+bend.world({r*cos(a),1.08*r*sin(a),.09*sin(t)+.013*sin(a)})*s;
        },false,.006);
        auto shin=[&](double u,double t,double lift){
            double r=.042+.021*exp(-16*(t-.66)*(t-.66))+.006*exp(-55*t*t)+.002*sin(32*t+2*sin(2*pi*u));
            return tube(A,K,calf,t,r+lift,1.12,u);
        };
        panel(L,L,boot,[&](double u,double v){return shin(u,v*1.08-.08,0);});
        panel(L,5,binding,[&](double u,double v){return shin(u,.81+.1*v,.005);},true,.006);
        panel(14,12,lady?steel:coat,[&](double u,double v){
            return shin(.055+.39*u,.135+.59*v+.088*v*sin(pi*u),.006+.005*sin(pi*u));
        },false,.005);
        Basis foot;foot.y=unit(p.toe[k]-A+calf.z*(.076*s));foot.x=unit(cross(foot.y,calf.z));foot.z=cross(foot.x,foot.y);
        auto shoe=[&](double u,double v,double lift){
            double b=sin(2*pi*u),r=1-.12*v*v-.86*pow(v,5);
            return A+foot.world({(.054+.006*b-.005*cos(5*b)+lift)*cos(2*pi*u)*r,.056+(.134+lift)*b*r-.056*pow(v,3),-.067+.101*v*(.78-.44*b)})*s;
        };
        panel(L,12,boot,[&](double u,double v){return shoe(u,v,0);});
        panel(L,3,binding,[&](double u,double v){return shoe(u,0,.003)-foot.z*(.022*(1-v)*s);});
        panel(L,1,binding,[&](double u,double v){return between(A+foot.world({0,.056,-.089})*s,shoe(u,0,.003)-foot.z*(.022*s),.001+.999*v);});
        panel(14,8,coat,[&](double u,double v){
            return shoe(.095+.31*u,.03+.53*v,.003);
        },false,.003);
        panel(L,4,cord,[&](double u,double v){return shin(u,.055+.055*v,.005);},true,.006);
        if(fine){
            for(double z:{.825,.884})panel(L,2,cord,[&](double u,double v){return shin(u,z+.008*v,.006);});
            for(double z:{.215,.61})panel(L,3,binding,[&](double u,double v){
                return tube(R,E,fore,z+.041*v,.044+.014*z,1.05,u);
            },true,.004);
        }
        kit.pad(E,fore,.045,.047,.048,shirt,1,L);
        // One continuous sleeve from elbow to the neck-side seam.
        panel(L,L,coat,[&](double u,double v){
            double t=v*1.27,a=u*2*pi,h=smooth((t-.79)/.48);
            double r=.044+.015*sin(pi*.67*t)+.0015*sin(29*t+3*cos(a));
            V base=tube(E,S,arm,std::min(1.,t),r,1.04,u);
            V crown=between(S,p.neck,.59)+C.world({.015*cos(a),.065*sin(a),-.012+.041*sign*cos(a)})*s;
            return between(base,crown,h)+C.z*((.016+.028*sign*cos(a))*sin(pi*h)*s);
        });
        panel(L,4,binding,[&](double u,double v){return tube(E,S,arm,.63+.07*v,.064,1.04,u);},true,.006);
        panel(L,14,shirt,[&](double u,double v){return tube(R,E,fore,v,.034+.014*sin(2.2*v),1.02,u);});
        for(double t:{.018,.712})panel(L,4,boot,[&](double u,double v){return tube(R,E,fore,t+.12*v,t<.1?.043:.054,1.04,u);},true,.01);
        panel(L,9,lady?steel:coat,[&](double u,double v){
            double t=.153+.54*v+.05*v*cos(2*pi*u)*sign;
            return tube(R,E,fore,t,.041+.014*t,1.05,u);
        },true,.005);
        // Parameter u runs from centre front to centre back on each leaf.
        auto tail=[&](double u,double v,double lift){
            double h=smooth(v),a=.09+(.57+.14*flutter)*smooth(v*1.9);
            a=a+(pi-a-.052*h)*u;
            double drop=(lady?.49:.59)+.147*u-.13*flutter;
            double pleat=(lady?.014:.008)*sin((lady?13:9)*pi*u+.62*v+.22*sin(now*2))*v;
            double rx=w+.012+.072*smooth(v*3)+.116*v+pleat+lift;
            double ry=d+.008+.068*smooth(v*3)+.118*v+pleat+lift;
            V q=p.waist+P.world({sign*rx*sin(a)+.085*swing*h,ry*cos(a)-(.042+.26*flutter)*h,-drop*v-.017*sign*sin(a)+.016*h*cos(pi*u*6)})*s;
            for(int j=0;j<2;j++){
                V b=j?K:H,e=j?A:K,dir=e-b;
                double t=sat(dot(q-b,dir)/std::max(.00001,dot(dir,dir)));
                V delta=q-(b+dir*t);
                double gap=((j?.076:.105-.036*t)+lift)*s-length(delta);
                if(gap>0)q=q+unit(delta)*gap;
            }
            return q;
        };
        panel(N,L,coat,[&](double u,double v){return tail(k?u:1-u,v,0);},false,.004,k);
        auto trim=[&](double lo,double hi,double top,double bottom,Dye dye){
            size_t begin=mesh.vertices.size();
            panel(hi-lo>.5?N:3,bottom-top>.5?L:3,dye,[&](double u,double v){
                return tail(lo+(hi-lo)*(k?u:1-u),top+(bottom-top)*v,.002);
            },false,.0025,k);
            for(size_t j=begin;j<mesh.vertices.size();j++){
                auto& a=mesh.vertices[j];double offset=10+2*k;
                a.u=offset+lo+(hi-lo)*(a.u-offset);a.v=top+(bottom-top)*a.v;
            }
        };
        trim(0,1,.968,.994,cord);trim(.001,.018,0,.967,cord);
        if(lady)for(double f:{.31,.66})trim(f,f+.012,0,.967,binding);
    }
 }
};
}
inline void wardrobe(ain::people::Mesh& out,const ain::people::BodyPose& p,int sex,double now,double swing,double flutter,bool fine){
 dressform::Form{out,p,sex==1,fine,p.scale}.make(now,swing,flutter);
}
}
