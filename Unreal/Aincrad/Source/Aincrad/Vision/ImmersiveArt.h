#pragma once
#include "Play/SpatialControls.h"
#include "Play/Charge.h"

namespace ain::play::xr {
enum Color : int { Thumb=101,Index,Middle,Ring,Little,Wrist,SlateGrid,IceGrid,Safety,Target,Contact,Magic,Alert,LightSky,Horizon,Night,Teal };
inline Pigment light(int index){
    static constexpr Pigment swatches[]={
        {1,.046,.045,0,1.7},{1,.62,.025,0,1.65},{.045,1,.207,0,1.33},
        {.035,.721,1,0,1.7},{.635,.08,1,0,1.72},{.911,.97,1,0,1.04},
        {.009,.026,.058,0,.62},{.14,.51,.74,0,1.26},{1,.537,.093,0,1.35},
        {.235,.91,1,0,1.52},{.71,1,.829,0,1.35},{1.,.73,.26,0,1.57},{1,.15,.075,0,1.23},
        {.232,.51,.827,0,.80},{.711,.85,.946,0,.90},{.011,.035,.093,0,.74},{.052,.36,.47,0,1.35}};
    return swatches[std::clamp(index-int(Thumb),0,int(Teal-Thumb))];
}
inline void handLines(Model& g,const std::array<V,26>& p,V eye){
    // Move the overlay only along each eye-to-joint sight line, just enough
    // to remain on the visible side of the composited hand. Physics always
    // uses the unmodified skeletal samples.
    auto at=[&](int n){return p[n]+unit(eye-p[n])*std::min(.026,length(eye-p[n])*.041);};
    auto joint=[&](int n,double radius,int color){
        const V c=at(n);
        for(int i=0;i<6;i++){
            V a=c+radial(i*pi/3)*radius,b=c+radial((i+1)*pi/3)*radius;
            g.tri(a,b,c+Z*radius,shade(color,.87));
            g.tri(b,a,c-Z*radius,shade(color,.71));
        }
    };
    joint(1,.0061,Wrist);
    for(int f=0;f<5;f++){
        int start=f==0?2:6+(f-1)*5;
        int count=f==0?4:5,prior=1;
        for(int k=0;k<count;k++){
            int n=start+k;
            double radius=k==count-1?.0051:.0041;
            if(length(p[prior]-p[n])<.186){
                g.line(at(prior),at(n),k==0?.00124:.00172,.00161,shade(Thumb+f,k==0?.47:.75),5);
            }
            joint(n,radius,Thumb+f);
            prior=n;
        }
    }
}
inline void reticle(Model& g,const Session& s,const Guide& a,const hands::GroundPull& pull){
    if(pull.aiming){
        V p=pull.target+Z*.019;
        g.band(p,X,Y,.14,.006,shade(Teal),48);
        if(pull.progress>.005)g.band(p,X,Y,.151,.014,shade(pull.locked?Contact:Target),48,
                    pi*.5,pi*.5+2*pi*pull.progress);
        g.band(p,X,Y,.029,.008,shade(Contact),18);
        if(pull.locked){
            V end=p-pull.direction*.26,perp=unit(cross(pull.direction,Z));
            for(double side:{-1.,1.})g.line(end,end-pull.direction*.09+perp*(side*.067),.009,shade(Contact));
        }
        return;
    }
    if(!a.valid)return;
    V toward=unit(s.head()-a.point);
    V rightAxis=unit(cross(Z,toward));
    if(length(rightAxis)<.8)rightAxis=X;
    V upAxis=unit(cross(toward,rightAxis));
    const double distance=length(s.head()-a.point),r=std::clamp(distance*.0097,.009,.216);
    if(distance<.24)return;
    V p=a.point+toward*(.008+r*.27);
    int color=!a.contact?Wrist:(s.equipped==Tool::Spell?Magic:Contact);
    for(int j=0;j<4;j++){
        double angle=j*pi*.5+.114;
        g.band(p,rightAxis,upAxis,r,.137*r,shade(color),8,angle,angle+1.342);
    }
    g.ball(p,{r*.18,r*.18,r*.18},shade(color,.82),8,5);
    chargeRing(g,p,rightAxis,upAxis,r,s);
    if(a.source==Source::Selection)g.band(p,rightAxis,upAxis,r*1.36,.072*r,shade(Target),24);
    if(a.radius<=0)return;
    if(s.equipped==Tool::Sword){
        V dir=unit(flat(a.ray));if(length(dir)<.5)return;
        V side=unit(cross(dir,Z));
        for(int k=-6;k<=6;k++)g.band(s.feet()+Z*.027,dir,side,a.radius,.015,shade(IceGrid,.56),4,
                (k-.35)*.108,(k+.35)*.108);
    }else if(a.contact && (s.attack.casting || s.magic==4 || s.magic==1 || s.magic==3)){
        V spot=flat(a.point)+Z*.036;
        for(int k=0;k<24;k++){
            double phi=k*pi/12;
            g.band(spot,X,Y,a.radius,.009+a.radius*.003,shade(Magic,.57),4,phi,phi+.156);
        }
    }
}
// A small local coordinate grid is available before any streamed page.
// Amber indicates a play-space boundary, ice blue is the entrance.
inline void safetyFloor(Model& g,bool boundary){
    const int color=boundary?Safety:IceGrid;
    const double radius=boundary?1.42:3.74;
    for(int i=-12;i<=12;i++){
        double u=radius*i/13.,v=std::sqrt(radius*radius-u*u);
        double width=(i%4==0?.0041:.0018);
        double value=shade(color,i%4==0?.59:.28);
        g.quad({u-width,-v,.003},{u+width,-v,.003},{u+width,v,.003},{u-width,v,.003},value);
        g.quad({-v,u-width,.003},{v,u-width,.003},{v,u+width,.003},{-v,u+width,.003},value);
    }
    g.band({},X,Y,radius,.016,shade(color),96);
    if(boundary){
        for(int k=0;k<32;k++){
            V b=radial(k*pi/16)*radius;
            g.line(b,b+Z*1.62,.0018,.0004,shade(color,.42),4);
        }
        for(int k=1;k<=6;k++)g.band(Z*(k*.215),X,Y,radius,.004,shade(color,.32),96);
    }else{
        g.band({},X,Y,1.31,.009,shade(Target,.65),96);
        g.band({},X,Y,1.44,.006,shade(IceGrid,.42),96);
        for(int i=0;i<64;i++){
            V a=radial(i*pi/32);
            g.line(a*1.33,a*(i%4==0?1.46:1.39),.003,.003,shade(Teal,.75),4);
        }
    }
}
inline void skyShell(Model& g,bool dark){
    constexpr int cells=48,bands=27;
    for(int i=0;i<cells;i++){
        auto point=[&](int k,int j){
            double t=-pi*.5+pi*j/bands;
            return (radial(2*pi*k/cells)*std::cos(t)+Z*std::sin(t))*2390.;
        };
        for(int j=0;j<bands;j++){
            const double e=(j+.5)/bands;
            int key=dark?(e>.46&&e<.55?SlateGrid:Night):(e<.56?Horizon:LightSky);
            double l=dark?.20+.41*std::exp(-std::pow((e-.5)*8.,2)):.8-.48*std::abs(e-.5);
            g.quad(point(i+1,j),point(i,j),point(i,j+1),point(i+1,j+1),shade(key,l));
        }
    }
    if(dark)for(int j=0;j<226;j++){
        V d=radial(j*2.39996);
        V p=d*13.+Z*(.1+13.*noise(111*j+9));
        double w=.005+.012*noise(91*j+3);
        V v=cross(Z,d)*w;
        g.quad(p-v,p+Z*w,p+v,p-Z*w,shade(IceGrid,.23+.49*noise(j*27+8)));
    }
}
} // namespace ain::play::xr
