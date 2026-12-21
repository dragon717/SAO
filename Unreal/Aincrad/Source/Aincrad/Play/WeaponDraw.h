#pragma once
#include "Draw.h"
#include "Weapon.h"
#include "Charge.h"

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
    const V front=B.y,up=B.z,p=grip+front*.068;
    // Dished backing, rolled edge and hollow boss share a single closed section.
    turnedFitting(g,p,B.x,up*(-1.17),26,{
        {.034,0,iron},{.028,.029,iron},{.009,.051,hide},{-.006,.063,hide},
        {-.015,.163,iron},{-.016,.170,rim},{-.012,.173,iron},{.003,.173,rim},
        {.006,.169,iron},{.006,.16,hide},{.002,.158,hide},{.006,.125,iron},
        {.009,.124,rim},{.009,.114,iron},{.007,.112,hide},{.011,.074,iron},
        {.014,.073,rim},{.014,.058,iron},{.036,.046,rim},{.051,.027,iron},{.056,0,0}});
    for(int i=0;i<24;++i){
        const double angle=2*pi*i/24.;
        const V dir=B.x*std::cos(angle)+up*(1.17*std::sin(angle));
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
    auto jewel=[&](V o,V u,V v,V h,int material){
        V corners[]={o+u,o+v,o-u,o-v};
        for(int i=0;i<4;++i){
            const V l=corners[i],r=corners[(i+1)%4];
            g.tri(o+h,l,r,shade(material,.9-.08*i));
            g.tri(o-h,r,l,shade(material,.76-.07*i));
        }
    };
    if(!effectsOnly && w.tool==Tool::Sword){
        const double gunmetal=shade(Iron,.57),bright=shade(Silver,.86),brass=shade(DarkGold,.78);
        wrappedGrip(g,at(-.017),x,y,.099,12);
        for(double z:{-.117,.079})
            turnedFitting(g,at(z),x,y,12,{{-.008,.014,brass},{-.006,.018,gunmetal},{.004,.018,brass},{.006,.019,brass},{.008,.015,0}});
        // Wheel pommel with a peened central pin.
        turnedFitting(g,at(-.151),x,a*(-1.),16,{
            {-.018,0,brass},{-.018,.007,gunmetal},{-.014,.025,brass},{-.015,.029,bright},
            {-.009,.035,gunmetal},{.009,.035,bright},{.015,.029,brass},{.014,.025,gunmetal},
            {.018,.007,brass},{.018,0,0}});
        for(double s:{-1.,1.}){
            turnedFitting(g,at(.104),y,a*s,8,{
                {0,.023,gunmetal},{.032,.021,bright},{.037,.017,brass},{.041,.017,gunmetal},
                {.094,.009,bright},{.107,.009,brass},{.111,.011,gunmetal},{.123,.015,bright},
                {.13,.011,brass},{.132,0,0}});
            turnedFitting(g,at(.104)+y*(s*.02),x,a*(-s),10,{
                {0,.016,brass},{.004,.013,gunmetal},{.005,.009,brass},{.008,0,0}});
        }
        if(w.onBack()){
            // Flat scabbards cross on separate depth planes. An edge-on
            // profile leaves space between the blades and the back plate.
            auto leather=[&](double lo,double hi,double r,double s,double color){
                auto corner=[&](double z,double w,int k){
                    const double angle=2.*pi*k/12.;
                    return at(z)+x*(w*std::cos(angle))+y*(.49*w*std::sin(angle));
                };
                for(int k=0;k<12;++k)
                    g.quad(corner(lo,r,k),corner(lo,r,k+1),corner(hi,s,k+1),corner(hi,s,k),color);
            };
            leather(.105,.97,.032,.016,shade(Leather,.78));
            leather(.97,1.028,.016,.001,gunmetal);
            for(double z:{.125,.238,.46,.961}){
                const double r=.035-.018*(z-.105)/.865;
                leather(z-.009,z+.009,r,r,brass);
            }
            return;
        }
        // Lenticular shoulders, narrow central ridge and honed bevels along ±across.
        struct Station {double z,width,depth;};
        constexpr Station blade[]={{.111,.029,.005},{.158,.029,.0049},{.20,.026,.0045},
            {.61,.021,.0034},{.867,.016,.0027},{.96,.010,.0018},{.995,.0045,.001}};
        constexpr double run[]={1,.86,.23,.10,0,-.10,-.23,-.86,-1,-.86,-.23,-.10,0,.10,.23,.86};
        constexpr double rise[]={0,.33,.87,.84,1,.84,.87,.33,0,-.33,-.87,-.84,-1,-.84,-.87,-.33};
        const double finish[]={bright,shade(Steel,.79),shade(Iron,.71),shade(Silver,.76),
                               bright,shade(Iron,.65),shade(Steel,.66),bright};
        for(int j=0;j<16;++j){
            auto vertex=[&](int k,int h){return at(blade[k].z)+x*(run[h]*blade[k].width)+y*(rise[h]*blade[k].depth);};
            const int next=(j+1)%16;
            for(int k=0;k<6;++k)
                g.quad(vertex(k,j),vertex(k,next),vertex(k+1,next),vertex(k+1,j),finish[j%8]);
            g.tri(vertex(6,j),vertex(6,next),w.tip(),finish[j%8]);
        }
    }else if(!effectsOnly){
        V focus=w.tip()+a*(.00388*std::sin(t*1.4));
        staffChannel(g,p,focus,x,y,tint,q,t);
        // Long, slightly twisting fibres follow the taper and a small knot at the neck.
        for(int i=0;i<16;++i){
            auto fibre=[&](int j,int k){
                double h=k/10.,phi=2*pi*j/16.+.16*std::sin(h*8.)+.07*std::sin(h*21.);
                double rad=.012+.006*h+.00055*std::sin(3*phi+9*h);
                return at(-.516+.883*h)+(x*std::cos(phi)+y*std::sin(phi))*rad;
            };
            for(int k=0;k<10;++k)
                g.quad(fibre(i,k),fibre(i+1,k),fibre(i+1,k+1),fibre(i,k+1),
                       shade(BarkFace,.49+.24*noise(13*i)+.035*std::sin(k+i)));
        }
        const double collar=shade(DarkGold,.81),black=shade(Iron,.55);
        turnedFitting(g,p,x,y,10,{{-.52,0,black},{-.518,.011,collar},{-.512,.014,black},
            {-.483,.014,collar},{-.48,.015,collar},{-.477,.012,0}});
        for(double z:{-.085,.087,.299,.321})
            turnedFitting(g,at(z),x,y,10,{{-.005,.014,collar},{-.003,.019,black},{.003,.019,collar},{.005,.015,0}});
        turnedFitting(g,p,x,y,10,{{.337,.017,collar},{.352,.023,black},{.367,.023,collar},{.376,0,0}});
        wrappedGrip(g,p,x,y,.083,9);
        // Gilt ribs surrounding a recessed enamel strip. Split the lower
        // scrolls so the sky remains visible between the two castings.
        const double gilt=shade(Gold,.86),enamel=shade(Deep,.75);
        for(double s:{-1.,1.}){
            auto rib=[&](bool inner){
                const int n=inner?8:15;
                auto sample=[&](int j,int k){
                    double h=double(j)/n,b=2*pi*k/8.;
                    double z=inner?.361+.079*h:.353+.159*h;
                    double r=inner?.012+.054*h-.013*std::sin(pi*h):
                        .010+.046*h+.031*std::sin(pi*h);
                    double width=inner?.004:.012-.009*h;
                    return at(z)+x*(s*r+width*std::cos(b))+y*(width*.87*std::sin(b));
                };
                for(int j=0;j<n;j++)for(int k=0;k<8;k++){
                    double finish=inner?collar:(k%4==1||k%4==2)?enamel:k%4==0?gilt:collar;
                    g.quad(sample(j,k),sample(j,k+1),sample(j+1,k+1),sample(j+1,k),finish);
                }
                for(int k=1;k<7;k++)
                    g.tri(sample(n,0),sample(n,k),sample(n,k+1),gilt);
            };
            rib(false);rib(true);
            V boss=at(.440)+x*(s*.066);
            for(double side:{-1.,1.})
                turnedFitting(g,boss,x,a*side,8,{{0,.010,collar},{.007,.009,gilt},
                    {.009,.006,q>.2?shade(tint,.35+.47*q):enamel},{.012,0,0}});
            g.line(at(.508)+x*(s*.057),at(.518)+x*(s*.051),.004,.0005,gilt,8);
        }
        const V pin=at(.44)-x*.066;
        g.line(pin,pin-Z*.094,.0016,.0016,shade(Gold,.8),4);
        jewel(pin-Z*.105,X*.009,Y*.009,Z*.016,tint);
        // Fluted inlay beneath the travelling charge.
        for(int i=0;i<6;i++){
            double h=i*pi/3.;
            V d=x*std::cos(h)+y*std::sin(h);
            V start=at(.091)+d*.0164,end=at(.294)+d*.0179;
            g.line(start,end,.0012,.0016,collar,5);
            double fill=sat((q-.08)/.6);
            if(fill>0)g.line(start,start+(end-start)*fill,.0018,.002,shade(tint,.55+.32*q),5);
        }
        // Open galleries between staggered facets expose the luminous core.
        const double spin=.19*t,ready=smooth((q-.88)/.12);
        V u=x*std::cos(spin)+y*std::sin(spin),v=cross(a,u);
        const double radius=.031+.006*q,height=.047+.010*q;
        const double core=shade(q>=1?Flare:tint,.29+.45*q+ready*.11*std::sin(t*5.));
        turnedFitting(g,focus,u,v,12,{{-height*.89,0,core},{-.009,radius*.69,core},
            {.010,radius*.69,core},{height*.89,0,0}});
        auto facet=[&](double i,double r,double z){
            double phi=i*pi/6.;
            return focus+(u*std::cos(phi)+v*std::sin(phi))*(radius*r)+a*(height*z);
        };
        for(int i=0;i<12;i++){
            for(double s:{-1.,1.}){
                V l=facet(i,1,s*.045),r=facet(i+1,1,s*.045);
                V shoulder=facet(i+.5,.78,s*.44),tip=focus+a*(s*height);
                V next=facet(i+1.5,.78,s*.44);
                auto face=[&](V b,V c,V d,double tone){g.tri(b,s>0?c:d,s>0?d:c,tone);};
                face(l,r,shoulder,shade(tint,.29+.13*(i%4)+.16*q));
                face(shoulder,r,next,shade(i%4==0?Silver:tint,.55+.23*(i%2)));
                if(i%3!=1)face(shoulder,next,tip,shade(tint,.16+.21*(i%3)+.17*q));
                else{
                    V mid=facet(i+1,.37,s*.73);
                    face(shoulder,next,mid,shade(tint,.69));
                    face(shoulder,mid,tip,shade(tint,.27));
                }
            }
        }
        if(w.release && !w.cancel)
            g.band(focus,x,y,.079,.005,shade(Flare,.87),32);
    }
    if(w.state==Weapon::State::Near || w.state==Weapon::State::Waiting){
        for(double s:{-1.,1.}){
            V o=at(s*.068);
            g.line(o,o+a*.006,.019,.019,shade(w.busy()?Lamp:Gold,.83),8);
        }
    }
}
} // namespace ain::play
