#pragma once
#include "Goldsmith.h"
#include "Charge.h"
namespace ain::play::smith {
// Fitted brass meridian and a moving pair of gimbals. Neither the optical
// rings nor the sparks contribute to the grounded tool's collision radius.
struct StarStaff:Bench {
    using Bench::Bench;
    static constexpr double top=.4907412;
    void wood(){
        const double warm=shade(BarkFace,.67),umber=shade(Bark,.62);
        // Fluted hardwood tapers from the brass shoe into the winding.
        for(int j=0;j<16;++j){
            auto at=[&](int i,int k){
                double f=k/12.,a=2*pi*i/16.+.30*std::sin(f*5.)+f*.63;
                double width=.0119+.0047*f+.0014*std::cos(f*12.)+.00067*std::sin(3*a);
                return V{std::cos(a)*width,std::sin(a)*width,-.484+.837*f};
            };
            for(int k=0;k<12;++k)plate(at(j,k),at(j+1,k),at(j+1,k+1),at(j,k+1),
                j%4?shade(BarkFace,.38+.148*noise(43*j+k/5)):warm);
        }
        mill({},X,Y,12,{{-.52,0.,gold},{-.516,.012,old},{-.498,.015,blue},{-.48,.014,old},
            {-.474,.017,gold},{-.471,.017,steel},{-.464,.013,0}});
        binding(0.,.083,.0152,10,shade(Leather,.36),umber,old);
        for(double z:{-.362,-.094,.094,.315,.346})collar(z,z>.10?.022:.018,.0068,gold);
        mill({},X,Y,16,{{.302,.018,steel},{.333,.021,old},{.341,.029,blue},{.361,.022,old},
            {.367,.029,gold},{.376,.019,cold},{.383,0.,0}});
        for(int k=0;k<5;++k){
            double a=k*2*pi/5;
            auto path=[&](double t){
                double theta=a+.79*std::sin(t*pi);
                return V{std::cos(theta)*.0172,std::sin(theta)*.0172,.101+.208*t};
            };
            sweep(path,[](double t){return .00092+.00077*std::sin(pi*t);},Z,11,5,old,gold);
        }
        for(double s:{1.,-1.}){
            // Two swept wings flank the globe, with an open teardrop on
            // each side. The smaller offset hairspring leaves real air.
            V a{0,0,.341},b{.117*s,0,.584};
            auto rib=[&](double t){return spline(a,{.026*s,0,.414},{.169*s,0,.414},b,t);};
            sweep(rib,[](double t){return .001+.016*std::pow(std::sin(pi*(.11+.89*t)),.87);},Y,22,8,old,gold,.74);
            arc({.015*s,0,.364},{.057*s,0,.434},{.125*s,0,.44},{.119*s,0,.545},.0065,.0013,cold,lit,18);
            for(double side:{-1.,1.}){
                auto inlay=[&](double t){
                    return rib(t)+Y*side*(.003+.011*std::sin(pi*(.11+.89*t)));
                };
                sweep(inlay,[](double t){return .00028+.0036*std::sin(pi*t);},Y,16,5,blue,turquoise,.55);
                gem({.121*s,.013*side,.489},X*.009,Z*.018,Y*(.004*side),blue,turquoise);
            }
            gem({0.,s*.025,.352},X*.012,Z*.023,Y*(s*.006),blue,glass);
        }
        const V sun{0.,0.,top};
        hoop(sun,X,Z,.102,.0048,old,gold,48);
        for(int i=0;i<24;++i){
            double phi=2*pi*i/24.;V d=X*std::cos(phi)+Z*std::sin(phi);
            V e=-X*std::sin(phi)+Z*std::cos(phi);
            if(i%6==0)gem(sun+d*.102,e*.0091,d*.026,Y*.0071,gold,ivory,6);
            else wire(sun+d*.096,sun+d*(i%3?.091:.085),.0014,gold,4);
        }
        gem(sun+Z*.101,X*.006,Z*.015,Y*.008,blue,glass);
        gem(sun+Z*.129,X*.002,Z*.014,Y*.002,gold,ivory);
    }
    void light(int tint,double charge){
        const double t=hand.clock,q=sat(charge),ready=smooth((q-.88)/.12);
        const double gathered=smooth((q-.2)/.33);
        const V hub{0.,0.,top};
        // Eight fixed dial markers light from the lower pivot outwards before
        // the inner orbit closes. These are emitter inlays, not extra shots.
        if(q>.005){
            const double start=smooth(q/.14);
            for(double sign:{-1.,1.})for(int k=0;k<4;++k){
                const double angle=-pi*.5+sign*(1+k)*pi/12.;
                const V dir=X*std::cos(angle)+Z*std::sin(angle);
                const V along=unit(cross(dir,Y));
                const double f=smooth((start-k*.17)/.39);
                if(f<.001)continue;
                gem(hub+dir*.094,along*.0036*f,dir*.0092,Y*.0044*f,shade(Quartz,.87),shade(Glacier,.78),4);
            }
            for(double s:{-1.,1.}){
                gem({0.,s*.031,.352},X*(.009*start),Z*(.019*start),Y*s*.0036,shade(tint,.66),shade(Quartz,.82));
            }
        }
        // A stable muzzle is independent from the rotation of the cut stone.
        staffChannel(mesh,frame.p,frame.at(hub),frame.r.x,frame.r.y,tint,q,t);
        for(int k=0;k<2;++k){
            double theta=t*(k?-.72:.57)+(k?.47:1.35)+(k?1.:-1.)*(q*.95+ready*.13);
            if(k==0)theta*=1.-gathered*.91;
            V u=X*std::cos(theta)+Y*std::sin(theta);
            V v=unit(Z+cross(u,Z)*(k?.61:-.57));
            double r=k?.081:.068;
            hoop(hub,u,v,r,.0026,old,k?silver:gold,32);
            if(q>.03)hoop(hub,u,v,r+.003,.0013,shade(tint,.52),shade(tint,.72),24,-.5*pi,2*pi*q-.5*pi);
            if(!k && gathered>.003){
                hoop(hub,X,Z,.073+.004*ready,.0043*gathered,shade(tint,.82),shade(Quartz,.76),
                     48,-.5*pi,2*pi*gathered-.5*pi);
                for(int i=0;i<12;++i){
                    double a=2*pi*i/12+t*.64;
                    V d=X*std::cos(a)+Z*std::sin(a);
                    wire(hub+d*.084,hub+d*(.084+.008*gathered),.0017,shade(i%3?Quartz:Flare,.73),4);
                }
            }
        }
        double spin=.67*t+.46*q;
        V u=X*std::cos(spin)+Y*std::sin(spin),v=cross(Z,u);
        const double height=.043+.008*q,width=.028+.007*q;
        auto a=[&](int i,double z,double r){
            double angle=(i+.5*z)*pi/5.;
            return hub+(u*std::cos(angle)+v*std::sin(angle))*(width*r)+Z*(height*z);
        };
        for(int i=0;i<10;++i){
            for(double s:{-1.,1.}){
                V p=a(i,0,1.),b=a(i+1,0,1.),c=a(i,.55*s,.74),d=a(i+1,.55*s,.74);
                auto stone=q>.002?shade(tint,.24+.108*(i%4)+.24*q):i%3==0?turquoise:blue;
                facet(p,c,b,stone);
                facet(b,c,d,shade(i%4==0?Silver:q>.035?tint:Quartz,.33+.25*q));
                facet(c,d,hub+Z*(height*s),i%3?stone:shade(Glacier,.47+.31*q));
            }
        }
        for(int i=0;i<3;++i){
            double f=i*2.0944+t*(.51+.16*i)+.72*q;
            V d=X*std::cos(f)+Y*std::sin(f),e=cross(Z,d);
            V p=hub+d*(.057+.006*i-.02*gathered)+Z*((i-1)*.028+.009*std::sin(1.7*f));
            gem(p,d*.006,e*.005,Z*(.009+.006*q),shade(q>.1?tint:Inlay,.47+.36*q),silver,5);
        }
        for(int j=0;j<7;++j){
            double f=t*(.72+.13*j)+j*1.7;
            V p=hub+(X*std::cos(f)+Y*std::sin(f))*(.041+.005*(j%4))+Z*(.041*std::sin(1.4*f));
            gem(p,X*.0016,Y*.0016,Z*.0026,shade((j%2)?Lamp:Quartz,.58+.24*q),ivory,4);
        }
        if(q>.02){
            // Two rays climb from the grip first. A comet and an aperture
            // open only after they reach the central gem.
            for(int k:{-1,1}){
                double r=.023+.088*q;
                V marker=hub+X*double(k)*r;
                double radius=.0019+.003*ready;
                gem(marker,X*radius,Z*(radius*2.6),Y*radius,shade(Flare),gold,4);
            }
            if(ready>.001){
                const double span=.023+.064*ready;
                for(double s:{-1.,1.}){
                    const V bright=hub+Z*.013-Y*.037;
                    facet(bright-Z*.002,bright+Z*.002,bright+X*(s*span),shade(Flare,.81));
                    facet(bright-X*.002,bright+X*.002,bright+Z*(s*span*.52),shade(Lamp,.84));
                }
            }
        }
        if(hand.release&&!hand.cancel)mesh.band(frame.at(hub),frame.r.x,frame.r.y,.092,.004,shade(Flare,.87),32);
    }
};
}
