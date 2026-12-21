#pragma once
#include "Costume.h"
namespace rehearsal {
// Small, spatial effects to expose the action's release and trajectory in
// motion review. Nothing follows screen space or moves the source weapon.
struct Marks{
    Shapes pen;
    unsigned first;
    Marks(Geometry& g):pen{g},first(unsigned(g.points.size())){}
    void tint(unsigned rgb){
        for(unsigned i=first;i<pen.g.points.size();i++){
            auto& v=pen.g.points[i];
            v.extra=float(rgb);v.pad=-1.;
        }
        first=unsigned(pen.g.points.size());
    }
    void ring(V origin,V x,V y,double radius,double line,unsigned color,double start=0,double length=twopi,int n=37){
        if(radius<=.001||line<.00021)return;
        for(int i=0;i<=n;i++){
            double a=start+length*i/n;
            V p=origin+(x*std::cos(a)+y*std::sin(a))*radius;
            if(i)pen.line(last,p,line,1.,5);
            last=p;
        }
        tint(color);
    }
    void spark(V p,V direction,double length,double width,unsigned c){
        if(length<.0003||width<.0003)return;
        pen.prism(shaftFrame(p,direction,X),0,length,width,.0001,1.01,5);
        tint(c);
    }
    V last{};
    void apply(const Scene& s){
        int id=s.id;double u=s.phase;
        const auto& f=s.rig;auto& right=f.arms[1].hand;
        V gem=s.props[0].t.at(0.,0.,.689);
        if((id>=22&&id<=31)||id==61){
            constexpr unsigned energy[]={0xff993f,0x74dbff,0x84e9da,0xef99d7,0xffbe5a,0x9777ee,
                 0x91dfdf,0xd5b777,0x93caff,0x73b1fe,0x77ccfa};
            double charged=s.wave,progress=s.hit;
            unsigned c=energy[id==61?10:id-22];
            V left=f.arms[0].hand.at(.104,0,0);
            auto& g=s.props[0].t;
            if(charged>.01){
                ring(gem,g.x,g.y,.073+.022*charged,.0029*charged,c,0.,twopi,22);
                for(int k=0;k<12;k++){
                    double angle=s.time*6.42+twopi*k/12;
                    auto p=gem+g.v(.114*std::cos(angle),.114*std::sin(angle),.078*std::sin(angle*3.));
                    spark(mix(gem,p,charged),gem-p,.034,.006*charged,c);
                }
            }
            double alpha=std::sin(pi*progress);
            double pulse=hump(.272,.545,.673,.971,u);
            if(pulse<=.008)return;
            V center=left+Y*(.033+.236*progress);
            if(id==22||id==26){
                auto core=id==22?center:gem+Y*.063;
                pen.orb(core,.076*pulse,1.);tint(0xffde98);
                for(int i=0;i<25;i++){
                    double t=i*2.3993,u0=std::sin(s.time*18+t*.76);
                    V d=unit({std::cos(t),std::sin(t),.34+std::sin(t*1.489)});
                    V p=core+d*((.075+.011*u0+.095*progress)*pulse);
                    spark(p,unit(d+Z*.551),(.026+.051*alpha+.024*u0)*pulse,.015*pulse,c);
                }
            }else if(id==23){
                V contact=g.at(0,0,-.577);
                V origin=flat(contact)+Y*.216+Z*.014;
                pulse*=ramp(.463,.567,u);
                ring(origin,X,Y,.309*progress,.005*pulse,c);
                for(int k=0;k<14;k++){
                    double a=twopi*k/14.;
                    V d=radial(a);double h=.139+.084*std::cos(a*4.);
                    spark(origin+d*(.286*progress),d*.424+Z,h*pulse,.036*pulse,c);
                }
            }else if(id==24||id==30){
                double half=id==30?.141:.287;
                V at=id==30?gem:left;
                for(int k:{-1,0,1}){
                    V start=at-X*half+Z*(.052*k);
                    for(int j=1;j<=12;++j){
                        double r=j/12.,q=std::sin(pi*r);
                        V end=at+V{(r*2.-1.)*half,.052*q,.036*k+q*(.080+std::sin(35*r+12*s.time)*.009)};
                        pen.line(start,end,(k?.00197:.0042)*pulse,.96,6);
                        start=end;
                    }
                }
                tint(c);
            }else if(id==25){
                for(int floret=0;floret<11;floret++){
                    double a=twopi*floret/11.+2.2*s.time;
                    V d=radial(a);
                    auto k=shaftFrame(left+Z*(.059+.053*progress)+d*(.092*pulse),d+Z*.41,Z);
                    pen.ellipsoid(k,{.018*pulse,.028*pulse,.053*pulse},1.,9,6);
                }
                tint(c);
            }else if(id==27||id==29){
                for(int k=0;k<3;k++){
                    auto a=Q::orient(k*pi/3.-s.time*2.7,k*.65,.21);
                    ring(center,a.x(),a.z(),(.097+.031*k)*pulse,.0033*pulse,c,k,twopi*(id==29?.81:1.));
                }
                pen.orb(center,.055*pulse,.98);tint(id==27?0x744fa4:0xffdeb0);
            }else if(id==28){
                for(int k=0;k<6;k++){
                    double x=k/5.,a=k*.481+u*16.;
                    ring({-.312,.492,.184+.926*x},X,unit(Y+Z*.165),(.087+.172*x)*pulse,.003*pulse,c,a,pi*1.56,22);
                }
            }else if(id==31){
                for(int j=0;j<14;++j){
                    double r=(j+.5)/14;
                    V v=mix(left,gem,r)+Z*(.118*std::sin(pi*r)+.034*std::sin(r*6.+u*21.));
                    pen.orb(v,.017*pulse*(1.+.22*std::sin(j*3.1)),1.,8);
                }
                tint(c);
            }else if(id==61){
                for(int n=0;n<98;++n){
                    double a=std::fmod(n*.754877666+s.time*1.217,1.);
                    double b=std::fmod(n*.569840291,1.);
                    V p={1.38*(b-.5),.489*std::sin(n*2.31)+.027,.085+1.86*(1.-a)};
                    pen.line(p,p+V{.012,.008,-.062}*pulse,.00155,1.,5);
                }
                tint(c);
                for(int j=0;j<8;j++){
                    double t=std::fmod(j*.49+s.time*1.79,1.);
                    ring({.534*std::sin(j*3.319),.379*std::cos(j*1.754),.011},X,Y,(.011+t*.127)*pulse,.0024*(1.-t)*pulse,c,0,twopi,12);
                }
            }
        }
        if((id==38||id==50)&&s.wave>.05){
            V a=s.props[0].t.p,b=id==38?f.arms[0].hand.at(.104,0,0):right.grasp;
            for(int n=0;n<19;n++){
                double t=std::fmod(s.time*2.47+n*.5421,1.);
                V p=mix(a,b,t)+V{.072*std::cos(n*4.9),.038*std::sin(n),.084*std::sin(n*3.55)}*s.wave;
                spark(p,unit(b-a+Z*.021),.023,.0052*s.wave,0x84dfec);
            }
            ring(a,X,Z,.091*s.wave,.0024,0x77c9ff,0,twopi,19);
        }
        if(id==43&&s.hit>.088){
            auto& t=s.props[0].t;
            ring(t.at(0,-.172,0),t.x,t.z,.253*(1.15-s.hit*.33),.005*s.hit,0xf8d888);
        }
        if(id==17&&s.hit>.08){
            V p=s.props[0].t.at(0.,0.,1.038);
            ring({p.x,p.y,.012},X,Y,.295*s.hit,.007*s.hit,0xe78b55);
        }
    }
};
}
