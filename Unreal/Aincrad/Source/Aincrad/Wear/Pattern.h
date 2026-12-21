#pragma once
#include "Protection.h"
#include <utility>
namespace ain::wear {
// All dimensions are metres. The two-dimensional stitch line is authoritative.
// A rendering subdivision never changes the rest lengths or the pin count.
struct Tailoring {
    double waistX=.148,waistY=.103,centre=.002,aboveHip=.104;
    double front=.444,back=.553,flare=.087,opening=.34,fold=.014;
    double sideSeam=.182,backSeam=.271;
    double turnUnder=.009,allowance=.008,sleeveEase=.006;
    int guides=9,rows=15;
    bool light=false;
    static Tailoring fitted(bool rapier){
        Tailoring d;
        if(rapier){
            d.light=true;d.waistX=.137;d.waistY=.101;d.aboveHip=.114;
            d.front=.296;d.back=.429;d.flare=.111;d.opening=.062;
            d.fold=.0178;d.sleeveEase=.005;d.sideSeam=.203;d.backSeam=.318;
        }
        return d;
    }
    bool valid()const{
        return guides>=5&&guides<=29&&rows>=7&&rows<=41&&waistX>=.09&&waistX<.28&&waistY>.06&&waistY<.19&&
          front>=.175&&front<=.74&&back>=.18&&back<=.83&&flare>=.01&&flare<.236&&opening>=0&&opening<.86&&
          fold>=0&&fold<=.04&&std::abs(centre)<.08&&aboveHip>.04&&aboveHip<.19&&sideSeam>=0&&
          sideSeam<=std::min(front,back)&&backSeam>=0.&&backSeam<=back&&turnUnder>=0&&turnUnder<.024&&allowance>=0&&allowance<.024&&sleeveEase>=.001&&sleeveEase<=.02;
    }
};
enum class EdgeKind : unsigned char { Warp, Weft, Bias, Bend, Stitch };
struct Stitch {unsigned a,b;double natural;EdgeKind type;};
struct Pin {
    double x=0,y=0;   // pattern coordinates on the sewing line
    V initial{},normal{};
    double u=0,v=0;
    int panel=0,side=0;
    double mobile=1.;
};
struct Pattern {
    Tailoring cut{};
    std::vector<Pin> vertices;
    std::vector<Stitch> links;
    size_t seams=0,anchors=0;
    unsigned at(int p,int u,int r)const{return unsigned((p*cut.rows+r)*cut.guides+u);}
    double width(int p,double s)const{
        // Ramanujan's ellipse length apportioned into front and back gores.
        double a=cut.waistX,b=cut.waistY;
        double quarter=.25*pi*(3*(a+b)-std::sqrt((3*a+b)*(a+3*b)));
        double fullness=(p%2==0?cut.opening*.54:.0);
        return (quarter+cut.flare*(pi*.5)*s)*(1.-fullness*s)+cut.fold*(cut.light?1.2:.39)*s;
    }
    Pin draft(int p,double u,double v)const{
        const auto& d=cut;
        int side=p/2;double k=side?1.:-1.;
        bool back=p%2!=0;
        double length=back?d.back:d.front;
        double join=std::min(d.front,d.back)*.748;
        double vent=back?d.backSeam:d.sideSeam;
        double drop=length+(join-length)*(back?1.-u:u);
        drop+=back?d.fold*.77*std::sin(u*pi):-.009*std::sin(pi*u);
        double y=drop*v;
        // Shared seams have the same height even on unequal panels.
        double s=y/std::max(d.front,d.back);
        double dart=back?.0:d.opening*ease((y-.019)/std::max(.12,d.front*.73));
        double slit=back?.097*ease((y-vent)/std::max(.013,d.back-vent)):0.;
        double a=back?pi*.5+(pi*.5-slit)*u:dart+(pi*.5-dart)*u;
        double flare=d.flare*std::pow(s,.86);
        double fold=d.fold*(.34+.66*ease(v))*(.54*std::sin(4*pi*u)+.23*std::sin(8*pi*u))*std::sin(u*pi);
        if(d.light&&!back)fold+=.009*std::sin(6*pi*u)*ease(3*v);
        double sx=k*std::sin(a),sy=std::cos(a);
        V n=unit({sx,sy,0});
        V start={sx*(d.waistX+flare)+n.x*fold,
                 d.centre+sy*(d.waistY+flare*.79)+n.y*fold,
                 d.aboveHip-y};
        // Walk the actual elliptical waist, not a uniform circular proxy.
        double arcLength=0;
        for(int segment=0;segment<18;segment++){
            double phi=(back?pi*.5:0.)+(segment+.5)*u*pi/36.;
            arcLength+=std::hypot(d.waistX*std::cos(phi),d.waistY*std::sin(phi))*u*pi/36.;
        }
        double extension=.5*(width(1,s)-width(1,0));
        double paperX=arcLength-.5*width(p,0)+(back?-extension:extension)+
            (back?u:u-1.)*(width(p,s)-width(p,0));
        double allowance=std::hypot(y,flare*.866);
        return {paperX,allowance,start,n,u,v,p,side,v<.0001?0.:1.};
    }
    bool build(Tailoring d){
        if(!d.valid())return false;
        cut=d;int w=d.guides,h=d.rows;
        vertices.clear();links.clear();anchors=seams=0;
        vertices.reserve(4*w*h);links.reserve(24*w*h);
        auto sew=[&](unsigned a,unsigned b,EdgeKind t){
            auto& i=vertices[a];auto& j=vertices[b];
            double len=std::hypot(j.x-i.x,j.y-i.y);
            if(t==EdgeKind::Stitch){len=0.;++seams;}
            links.push_back({a,b,len,t});
        };
        for(int p=0;p<4;p++)for(int r=0;r<h;r++)for(int i=0;i<w;i++){
            auto v=draft(p,double(i)/(w-1),double(r)/(h-1));
            vertices.push_back(v);
            if(!r)++anchors;
            auto a=at(p,i,r);
            if(i)sew(a-1,a,EdgeKind::Weft);
            if(r)sew(a-w,a,EdgeKind::Warp);
            if(i&&r){
                sew(a-1-w,a,EdgeKind::Bias);
                sew(a-1,a-w,EdgeKind::Bias);
            }
            if(i>1)sew(a-2,a,EdgeKind::Bend);
            if(r>1)sew(a-2*w,a,EdgeKind::Bend);
        }
        for(int r=1;r<h;r++){
            for(int a:{0,2})if(vertices[at(a,w-1,r)].y<=cut.sideSeam)
                sew(at(a,w-1,r),at(a+1,0,r),EdgeKind::Stitch);
            if(vertices[at(1,w-1,r)].y<=cut.backSeam)
                sew(at(1,w-1,r),at(3,w-1,r),EdgeKind::Stitch);
        }
        return true;
    }
};
}
