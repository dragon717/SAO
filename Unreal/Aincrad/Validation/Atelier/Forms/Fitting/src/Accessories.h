#pragma once
#include "Interaction.h"
namespace rehearsal {
inline void fruit(Shapes& g,ToolFrame t,double r,double bite){
    int n=36;double s=r*1.023;
    auto skin=[&](double a,double lat){
        double rib=.972+.031*std::cos(5*a)*square(std::sin(lat));
        V d{rib*std::cos(a)*std::cos(lat),rib*std::sin(a)*std::cos(lat),std::sin(lat)*.98};
        d.z-=.201*std::pow(std::max(0.,d.z),12);
        d.z+=.096*std::pow(std::max(0.,-d.z),12);
        d.x*=1.+.135*std::sin(lat);d.y*=1.+.135*std::sin(lat);
        V center={-.071,-.958,.396};
        V v=d-center;double w=std::max(0.,.571-length(v));
        d=d+safe(v,Y)*(bite*w);
        return std::pair<V,double>{t.at(s*d.x,s*d.y,s*d.z),.395+.46*clamp(16.*bite*w)};
    };
    for(int i=0;i<n;++i)for(int k=0;k<20;++k){
        double a=twopi*i/n,b=twopi*(i+1)/n,lo=pi*(k/20.-.5),hi=pi*((k+1)/20.-.5);
        auto v=skin(a,lo),w=skin(b,lo),x=skin(b,hi),y=skin(a,hi);
        g.squareFace(v.first,w.first,x.first,y.first,(v.second+w.second+x.second+y.second)*.25);
    }
    g.line(t.at(0,0,r*.72),t.at(.004,0,r*1.215),.00184,.241);
    auto leaf=shaftFrame(t.at(.012,.001,r*1.16),unit(t.x+Z*.31),t.y);
    g.ellipsoid(leaf,{.0056,.0011,.0121},.655,10,8);
}
inline void accessory(Shapes& g,const Prop& o){
    const ToolFrame& t=o.t;double a=o.param;
    switch(o.kind){
        case Thing::Apple:fruit(g,t,o.size,a);break;
        case Thing::Crystal:g.gem(t,o.size,1.07);break;
        case Thing::Plinth:{
            double h=t.p.z;
            g.prism(t,-h,-h+.033,.148,.139,.441,10);
            g.prism(t,-h+.033,-h+.089,.13,.084,.624,10);
            g.prism(t,-h+.089,-.079,.055,.044,.51,10);
            g.prism(t,-.079,-.03,.055,.107,.659,10);
            g.prism(t,-.03,0.,.113,.112,.711,12);
            break;
        }
        case Thing::Pouch:{
            // Hollow case with mouth clearance. All four walls meet the floor,
            // but the centre is open. The rear edge carries the lid hinge.
            constexpr double W=.103,D=.087,th=.006;
            g.box(t.offset(0,0,-.091),{2*W,2*D,.012},.253);
            g.box(t.offset(0,0,-.034+.037*a),{2*W-.012,2*D-.012,.012},.301);
            for(double k:{-1.,1.}){
                g.box(t.offset(k*W,0,-.002),{th,D*2+.004,.174},.398);
                g.box(t.offset(0,k*D,-.002),{2*W+.006,th,.174},.425);
                for(double y:{-D,D})g.line(t.at(k*W,y,-.089),t.at(k*W,y,.085),.0051,.535);
                g.line(t.at(k*W,-D,.084),t.at(k*W,D,.084),.0048,.592);
                g.line(t.at(-W,k*D,.084),t.at(W,k*D,.084),.0048,.592);
                g.box(t.offset(.067*k,D+.004,-.001),{.016,.007,.163},.283);
                g.orb(t.at(.067*k,D+.008,-.061),.0045,.829);
                g.orb(t.at(.067*k,D+.008,.054),.0045,.829);
            }
            g.box(t.offset(0,-.134,-.007),{.101,.098,.134},.275);
            g.line(t.at(-W,-D,.088),t.at(W,-D,.088),.0091,.667);
            Q q=Q::about(t.x,1.597*a);
            ToolFrame lid{t.at(0,-D,.091),t.x,q(t.y),q(t.z)};
            g.box(lid.offset(0,D,.0),{2.*W+.012,2.*D+.012,.013},.574);
            g.orb(lid.at(-.117,.143,.056),.012,.849);
            g.line(lid.at(-.102,.143,.003),lid.at(-.117,.143,.056),.005,.609);
            g.box(lid.offset(0,2.*D+.009,-.024),{.079,.012,.06},.366);
            g.box(lid.offset(0,2.*D+.016,-.032),{.043,.008,.026},.847);
            g.orb(lid.at(0,2.*D+.021,-.032),.007,.318);
            break;
        }
        case Thing::Target:{
            g.gem(t,o.size,.729);
            for(int k:{-1,1})for(int i=0;i<5;i++){
                double phi=twopi*i/5+k*a*pi;
                auto point=t.at(.114*std::cos(phi),.114*std::sin(phi),k*.043);
                g.gem(shaftFrame(point,t.z,t.x),.014,.97);
            }
            break;
        }
        case Thing::Shield:{
            g.handle(t,-.072,.072,.011);
            for(double k:{-1.,1.})g.line(t.at(0,0,k*.072),t.at(0,-.092,k*.072),.008,.438);
            ToolFrame face=shaftFrame(t.at(0,-.079,0),-t.y,t.x);
            g.prism(face,0.,.018,o.size*.973,o.size,.74,40);
            g.prism(face,.018,.029,o.size,o.size*.979,.851,40);
            g.prism(face,.029,.053,o.size*.931,o.size*.329,.364,40);
            g.prism(face,.049,.061,.083,.079,.749,24);
            g.ellipsoid(face.offset(0,0,.054),{.065,.065,.04},.657);
            for(int j=0;j<12;++j){
                double phi=j*twopi/12;
                V v=face.x*std::cos(phi)+face.y*std::sin(phi);
                g.orb(face.p+v*.212+face.z*.03,.007,.838);
                if(j%3==0)g.line(face.p+v*.076+face.z*.055,face.p+v*.191+face.z*.035,.006,.745);
            }
            break;
        }
        default:break;
    }
}
}
