#pragma once
#include "Draw.h"
#include "Weapon.h"
#include "Charge.h"
#include "DuelBlades.h"
#include "StarStaff.h"

namespace ain::play {
// Each row describes the finish of the sloping face leading to the next row.
// The plane (u,v) is right-handed about the turning axis. Dimensions in metres.
struct ForgeRow { double z,r,tone; };
inline void turnedFitting(Model& g,V hub,V u,V v,int n,std::initializer_list<ForgeRow> rows){
    const V axis=unit(cross(u,v));
    for(int i=0;i<n;++i){
        auto radial=[&](int j){double f=2*pi*j/n;return u*std::cos(f)+v*std::sin(f);};
        const V l=radial(i),r=radial(i+1);
        for(auto row=rows.begin();row+1<rows.end();++row){
            const auto& next=row[1];
            const V b=hub+axis*row->z,e=hub+axis*next.z;
            if(row->r==0)g.tri(b,e+r*next.r,e+l*next.r,row->tone);
            else if(next.r==0)g.tri(b+l*row->r,b+r*row->r,e,row->tone);
            else g.quad(b+l*row->r,b+r*row->r,e+r*next.r,e+l*next.r,row->tone);
        }
    }
}
inline void wrappedGrip(Model& g,V c,V u,V v,double halfSpan,int wraps){
    const V axis=unit(cross(u,v));
    g.line(c-axis*halfSpan,c+axis*halfSpan,.015,.015,shade(dye::Leather,.39),10);
    // Continuous raised leather seam, tapered into both ferrules.
    const int steps=wraps*10;
    auto point=[&](int j,double dz,double radius){
        const double f=2*pi*j/10.;
        return c+axis*(halfSpan*(2.*j/steps-1.)+dz)+(u*std::cos(f)+v*std::sin(f))*radius;
    };
    for(int i=0;i<steps;++i){
        for(double s:{-1.,1.}){
            const int j=s<0?i:i+1,k=2*i+1-j;
            g.quad(point(j,s*.0038,.0146),point(k,s*.0038,.0146),point(k,0,.0162),point(j,0,.0162),
                   shade(dye::Leather,s<0?.48:.62));
        }
    }
}
inline void drawShield(Model& g,V grip,Basis B,bool armed){
    using namespace dye;
    const double iron=shade(Iron,.59),rim=shade(Steel,.82),hide=shade(Leather,.53),bronze=shade(Brass,.65);
    const V front=B.y,up=B.z,p=grip+front*ShieldFace::reach;
    // Dished backing, rolled edge and hollow boss share a single closed section.
    turnedFitting(g,p,B.x,up*(-ShieldFace::stretch),26,{
        {.034,0,iron},{.028,.029,iron},{.009,.051,hide},{-.006,.063,hide},
        {-.015,.163,iron},{-.016,.170,rim},{-.012,ShieldFace::radius,iron},{.003,ShieldFace::radius,rim},
        {.006,.169,iron},{.006,.16,hide},{.002,.158,hide},{.006,.125,iron},
        {.009,.124,rim},{.009,.114,iron},{.007,.112,hide},{.011,.074,iron},
        {.014,.073,rim},{.014,.058,iron},{.036,.046,rim},{.051,.027,iron},{.056,0,0}});
    for(int i=0;i<24;++i){
        const double angle=2*pi*i/24.;
        const V dir=B.x*std::cos(angle)+up*(ShieldFace::stretch*std::sin(angle));
        const V bolt=p+dir*(i%2?.119:.066)+front*(i%2?.008:.013);
        turnedFitting(g,bolt,B.x,up*(-1.),6,{{0,.005,bronze},{.003,.004,shade(Brass,.8)},{.004,0,0}});
    }
    wrappedGrip(g,grip,B.x,front,.071,8);
    for(double s:{-1.,1.}){
        const V post=grip+up*(s*.077);
        g.line(post-front*.009,post+front*.07,.013,.011,iron,8);
        g.line(post+front*.052,post+front*.061,.021,.021,armed?shade(Lamp):bronze,8);
        g.line(post-up*.007,post+up*.007,.017,.017,armed?shade(Lamp):bronze,8);
    }
}
// First-person dimensions follow avatar.gd (.83) and small_magic_staff.gd (.78).
inline void drawWeapon(Model& g,const Weapon& w,int tint=dye::Inlay,double charge=0,bool effectsOnly=false){
    if(!w.visible() || w.state==Weapon::State::Lost)return;
    using namespace dye;
    const V p=w.center,a=w.axis,x=w.across,y=cross(a,x);
    const double t=w.clock,q=sat(charge);
    auto at=[&](double z){return p+a*z;};
    if(w.returning() || (w.held()&&w.catchAt>=0 && t-w.catchAt<.24)){
        const double arc=w.returning()?sat(w.recallTime/w.recallSpan):1.;
        const double fade=w.returning()?1.:1.-smooth((t-w.catchAt)/.24);
        for(int i=0;i<31;i++){
            const double age=(i+.5)/31.,phi=i*2.39996+arc*6.28;
            const V dir=x*std::cos(phi)+y*std::sin(phi);
            const V current=w.returning()?w.flight(std::max(.0,arc-age*.36)):p;
            const V bead=current+dir*((.016+age*.083)*fade)+a*(.159*std::sin(phi*3.1)*age);
            const double radius=(.0012+.0059*(1.-age))*fade;
            g.line(bead,bead+unit(dir+a*std::sin(phi))*(radius*5.6),radius,.0001,shade(i%4?Dew:Lamp,.82),4);
        }
        if(w.returning()){
            const double z=.02+.16*std::sin(arc*pi);
            g.band(w.recallOrigin+Z*.021,X,Y,z,.0068,shade(Ice,.79),32);
            for(int i=1;i<=9;++i){
                double alongArc=std::max(0.,arc-i*.033);
                if(alongArc<=0.)break;
                g.line(w.flight(alongArc),w.flight(alongArc+.033),.0059*(1.-i*.083),.0065*(1.-i*.083),shade(Glacier,.84),5);
            }
        }
    }
    if(w.tool==Tool::Sword){
        smith::Blade blade(g,w);
        if(!effectsOnly)blade.forge();
        blade.temper(q);
    }else if(w.tool==Tool::Spell){
        smith::StarStaff wand(g,w);
        if(!effectsOnly)wand.wood();
        wand.light(tint,q);
    }
    if(w.state==Weapon::State::Near || w.state==Weapon::State::Waiting){
        for(double s:{-1.,1.}){
            V o=at(s*.068);
            g.line(o,o+a*.006,.019,.019,shade(w.busy()?Lamp:Gold,.83),8);
        }
    }
}
} // namespace ain::play
