#pragma once
#include "Draw.h"
#include "Weapon.h"

namespace ain::play::smith {
// One local frame shared by decoration, scabbards, the rigid mesh cache,
// floor probes and skin contact. +Z points from the hand to the attack tip,
// +X lies in the cutting plane. Dimensions below are in metres.
using namespace dye;
inline V lerpPoint(V a,V b,double q){return a+(b-a)*q;}
inline V spline(V a,V b,V c,V d,double t){
    const double u=1.-t;
    return a*(u*u*u)+b*(3*u*u*t)+c*(3*u*t*t)+d*(t*t*t);
}
struct Row {double z,r,tone;};
struct Bench {
    Model& mesh;
    Pose frame;
    const Weapon& hand;
    const double gold=shade(Brass,.79),old=shade(DarkGold,.62),lit=shade(Gold,.9),
                 silver=shade(Silver,.84),cold=shade(Steel,.74),steel=shade(Iron,.62),
                 dark=shade(Carbon,.38),blue=shade(Deep,.68),turquoise=shade(Inlay,.8),glass=shade(Ice,.78),
                 ivory=shade(Teeth,.85),blood=shade(Velvet,.69),fire=shade(RubyCut,.86);
    Bench(Model& g,const Weapon& w):mesh(g),frame{w.center,{w.across,cross(w.axis,w.across),w.axis}},hand(w){}
    void facet(V a,V b,V c,double surface){
        mesh.tri(frame.at(a),frame.at(b),frame.at(c),surface);
    }
    void plate(V a,V b,V c,V d,double surface){
        mesh.quad(frame.at(a),frame.at(b),frame.at(c),frame.at(d),surface);
    }
    void mill(V center,V u,V v,int n,std::initializer_list<Row> rows)const{
        const V d=unit(cross(u,v));
        auto radial=[&](int i){
            const double a=2*pi*i/n;
            return u*std::cos(a)+v*std::sin(a);
        };
        for(int i=0;i<n;++i){
            V l=radial(i),r=radial(i+1);
            for(auto row=rows.begin();row+1<rows.end();++row){
                const auto& next=*(row+1);
                V p=center+d*row->z,q=center+d*next.z;
                if(row->r==0.)mesh.tri(frame.at(p),frame.at(q+r*next.r),frame.at(q+l*next.r),row->tone);
                else if(next.r==0.)mesh.tri(frame.at(p+l*row->r),frame.at(p+r*row->r),frame.at(q),row->tone);
                else mesh.quad(frame.at(p+l*row->r),frame.at(p+r*row->r),
                               frame.at(q+r*next.r),frame.at(q+l*next.r),row->tone);
            }
        }
    }
    void collar(double height,double radius,double half,double surface,int n=12){
        mill(Z*height,X,Y,n,{{-half,radius*.76,old},{-.64*half,radius,surface},
            {.64*half,radius,surface},{half,radius*.76,0}});
    }
    // Parallel-transport the edge of the section, so a curved guard does
    // not roll 180 degrees at its crest. Curves are defined in local space.
    template<class Path,class Radius>
    void sweep(Path path,Radius size,V hint,int steps,int facets,double face,double bevel,double flatness=1.){
        V last[12]{},current[12]{};
        for(int i=0;i<=steps;++i){
            double t=i/double(steps);
            V tangent=unit(path(std::min(1.,t+.001))-path(std::max(.0,t-.001)));
            V a=unit(hint-tangent*dot(hint,tangent));
            if(length(a)<.5)a=unit(cross(tangent,std::abs(tangent.z)>.88?Y:Z));
            V b=unit(cross(tangent,a));hint=a;
            V p=path(t);double radius=size(t);
            for(int k=0;k<facets;++k){
                double angle=(k+.5)*2*pi/facets;
                current[k]=p+(a*(flatness*std::cos(angle))+b*std::sin(angle))*radius;
            }
            for(int k=0;k<facets;++k){
                int next=(k+1)%facets;
                if(i)plate(last[k],last[next],current[next],current[k],
                    (k==facets-1 || k==facets/2-1 || k==0)?bevel:face);
                if(!i)facet(p,current[next],current[k],face);
                if(i==steps)facet(p,current[k],current[next],face);
            }
            std::copy_n(current,facets,last);
        }
    }
    void wire(V a,V b,double radius,double color,int sides=5){
        sweep([&](double t){return lerpPoint(a,b,t);},[&](double){return radius;},Y,1,sides,color,color);
    }
    void arc(V a,V b,V c,V d,double w,double h,double surface,double edge,int n=14,double thin=.66){
        sweep([&](double t){return spline(a,b,c,d,t);},
          [&](double t){return w+(h-w)*smooth(t);},Y,n,6,surface,edge,thin);
    }
    void hoop(V center,V u,V v,double radius,double r,double surface,double edge,int n=32,double start=0.,double end=2*pi){
        auto path=[&](double t){double h=start+(end-start)*t;return center+(u*std::cos(h)+v*std::sin(h))*radius;};
        sweep(path,[&](double){return r;},cross(u,v),n,6,surface,edge,.76);
    }
    void gem(V p,V u,V v,V normal,double surface,double rim,int n=8){
        auto corner=[&](int k){double a=k*2*pi/n;return u*std::cos(a)+v*std::sin(a);};
        for(int k=0;k<n;++k){
            auto a=corner(k),b=corner(k+1);
            auto x=p+a*.66+normal*.77,y=p+b*.66+normal*.77;
            facet(p+normal,x,y,surface);
            plate(p+a,p+b,y,x,k%3==0?rim:surface);
            facet(p-normal*.68,p+b,p+a,k%2?surface:rim);
        }
    }
    void binding(double z,double half,double radius,int turns,double core,double rib,double thread){
        mill(Z*z,X,Y*.873,14,{{-half,.0,core},{-half,radius*.94,core},{-.83*half,radius,core},
            {.77*half,radius*1.019,core},{half,.96*radius,core},{half,.0,0}});
        for(int k=0;k<turns*12;++k){
            auto stitch=[&](int i,double v,double lift){
                double a=i*(pi/6.);
                double progress=(i/12.+v-.5)/turns;
                double axial=z+half*(2.*std::clamp(progress,-.019,1.018)-1.);
                double crease=.00065*std::sin(2.*a+.63*axial/half)+.00031*std::sin(7.*a+31.*axial);
                axial+=crease*std::sin(pi*sat(progress));
                const double ease=smooth(progress/.060)*smooth((1.-progress)/.060);
                double d=(radius+lift*ease)*(1.-.044*std::cos((axial-z)/half*pi));
                return V{std::cos(a)*d,std::sin(a)*d*.89,axial};
            };
            const double base[]={0.,.075,.54,.864,.925,.978,1.};
            const double offset[]={.00048,.00108,.00163,.00156,.00182,.00175,.00048};
            for(int j=0;j<6;j++){
                const double leftU=base[j],rightU=base[j+1],a=offset[j],b=offset[j+1];
                const double color=j==4?thread:j==5||j==0?core:rib;
                plate(stitch(k,leftU,a),stitch(k+1,leftU,a),stitch(k+1,rightU,b),stitch(k,rightU,b),color);
            }
        }
    }
};
}
