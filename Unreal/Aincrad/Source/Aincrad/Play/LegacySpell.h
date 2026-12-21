#pragma once
#include "Draw.h"
#include "SpellAim.h"

// Render only. All paths use local metres and a caller-owned clock. No RNG
// state, cache or simulation writes, so revisiting a time restores the mesh.
namespace ain::play::legacySpell {
using namespace dye;
constexpr double circle=2*pi, field=6.3/13.;
constexpr double heights[]={3.5,7.5,11.5,16,21,27}, radii[]={9,4.8,7.2,3.8,11.5,3};
constexpr int figures[]={3,4,6,5,8,3};
inline double wrap(double f){return f-std::floor(f);}
inline V normal(V n){return unit(cross(n,std::abs(n.z)>.93?Y:Z));}
inline int color(Element e){
    constexpr int tones[]={Heat,Glacier,Foam,Poison,Ember,Indigo,Runes,Flare,Flare,Glacier,Silver};
    return tones[int(e)];
}
inline void dash(Model& g,V a,V b,V side,double w,double tone){
    V off=side*w;
    g.quad(a-off,b-off,b+off,a+off,tone);
}
inline void grain(Model& g,V p,V span,double w,int ink,double value=.8){
    if(w<=.00001||length(span)<.00001)return;
    V side=normal(unit(span))*w,other=unit(cross(span,side))*w;
    g.quad(p-span,p+side,p+span,p-side,shade(ink,value));
    g.quad(p-span,p+other,p+span,p-other,shade(ink,value));
}
struct Face {
    Model& g; V c,u,v; double r;
    V dir(double a)const{return u*std::cos(a)+v*std::sin(a);}
    V at(double a,double d)const{return c+dir(a)*(r*d);}
    void stroke(V a,V b,double w,int ink)const{
        dash(g,a,b,unit(cross(cross(u,v),b-a)),w*r,shade(ink,.82));
    }
    void arc(double d,double w,int ink,double a=0,double f=1,int n=64)const{
        if(f>.0001)g.band(c,u,v,(d-w)*r,2*w*r,shade(ink,.8),std::max(2,int(n*f)),a,a+circle*f);
    }
    // Geometric glyph fallback for renderers without the source atlas.
    void rune(double a,double d,double h,int id,int ink)const{
        V p=at(a,d),up=dir(a)*(r*h),side=dir(a+pi/2)*(r*h*.68);
        V l=p-side,b=p-up,t=p+up,q=p+side;
        stroke(b,t,h*.105,ink);
        stroke(id&1?l:q,t,h*.09,ink);
        stroke(id&2?q:l,id&4?b:p+up*.45,h*.09,ink);
        if(id&8)stroke(l,b,h*.085,ink);
        if(id&16)stroke(q,b,h*.085,ink);
    }
    void seal(Element e,double turn,double write,int sides=0,bool rim=false,bool white=false)const{
        if(r<.001||write<=0)return;
        constexpr int corners[]={3,6,4,5,8,7,9,12,2,10};
        if(!sides)sides=corners[int(e)];
        int ink=white?Flare:color(e);
        auto start=[](int z){return -circle*(.5+.27*z);};
        auto amount=[&](int z){return sat(write*4.6-z);};
        auto show=[&](int z,double a){return wrap((a-start(z))/circle)<amount(z);};
        auto ring=[&](int z,double d,double w){
            arc(d,w,ink,start(z),amount(z));
            if(amount(z)>0&&amount(z)<1)arc(d,.017,Flare,start(z)+circle*amount(z)-.052,.009);
        };
        ring(0,.972,.02);ring(0,.9,.006);
        for(int i=0;i<96;i++){
            double a=(i+.5)*circle/96-turn*.3;
            if(show(0,a))stroke(at(a,.908),at(a,i%8?.927:.949),.004,ink);
        }
        ring(1,.742,.006);
        for(int i=0;i<22;i++){
            double a=(i+.5)*circle/22-turn;
            if(show(1,a))rune(a,.822,.06,i*5+3,ink);
        }
        for(int i=0;i<30;i++){
            double a=(i+.36)*circle/30+turn*.6;
            if(show(1,a))arc(.705,.005,ink,a,.64/30);
        }
        if(rim||amount(2)<=0)return;
        double step=circle/sides;
        for(int i=0;i<sides;i++){
            double a=i*step+turn*.7;
            if(!show(2,a))continue;
            V p=at(a,.66);
            Face{g,p,u,v,r}.arc(.088,.006,ink,0,1,16);
            rune(a,.66,.055,i*7+11,ink);
            for(int j=1;j<=2;j++){
                double offset=(sides==3&&j==2)?step*.5:0;
                V x=at(a+offset,.66),y=at(a+offset+step*j,.66),cut=unit(y-x)*(.091*r);
                if(length(y-x)>.182*r)stroke(x+cut,y-cut,j==1?.006:.005,ink);
            }
            Face rose{g,at(a,.33),u,v,r};
            for(int k:{-1,1})rose.arc(.33,.004,ink,a+(k<0?-1.94:.28),1.66/circle,36);
        }
        ring(2,.36,.007);ring(3,.335,.004);ring(3,.225,.005);ring(3,.085,.004);
        for(int i=0;i<12;i++){
            double a=(i+.5)*circle/12+turn*1.3;
            if(show(3,a))rune(a,.282,.04,i*3+17,ink);
        }
        for(int i=0;i<sides;i++){
            double a=i*step-turn*1.1;
            if(show(3,a))stroke(at(a,.2),at(a+step,.2),.005,ink);
        }
        if(amount(3)>.5)arc(.023,.022,Flare,0,1,12);
    }
};
inline void beam(Model& g,V from,V to,Element e,double t,bool descending=false){
    V d=to-from;
    double span=length(d);
    if(span<.025)return;
    V u=normal(unit(d)),v=unit(cross(u,d));
    bool bloom=e==Element::Bloom,meteor=e==Element::Meteor;
    double lift=bloom?7*span*span/(15*15*8.):0;
    double w0=descending?.26:meteor?.05:bloom||e==Element::Frost?.02:.012;
    double w1=descending?.13:meteor?.1:bloom?.36:e==Element::Frost?.5:e==Element::Vortex?.28:.35;
    for(int j=0;j<7;j++){
        auto point=[&](double q){
            double a=j*2.4+t*5+q*8;
            double w=(w0+(w1-w0)*q)*sat(t*10);
            return from+d*q+Z*(4*lift*q*(1-q))+(u*std::cos(a)+v*std::sin(a))*(j?w*(.38+.08*j):0.);
        };
        for(int i=0;i<32;i++){
            double q=i/32.,w=(w0+(w1-w0)*q)*(j?.047:.21)*sat(t*10);
            V a=point(q),b=point(q+1./32);
            double ink=shade(j?color(e):meteor||bloom?Flare:Foam,.68+.2*std::sin(q*29-t*13+j));
            dash(g,a,b,j%2?u:v,w,ink);
            if(!j)dash(g,a,b,u,w,ink);
        }
    }
}
#include "FireStage.h"
// Local metres. Use the same centre in each eye and project it separately.
// A zero radius means the shot is not yet present.
struct Lens { V center{}; double radius=0; };
#include "ElementForms.h"
inline Lens waterHeld(const Attack& a){
    return {a.origin,.041+.096*smooth(a.charge/1.12)};
}
inline Lens waterShot(const Bolt& b){
    if(b.element!=Element::Water||b.age<b.delay||b.duration<=0)return {};
    return {boltAt(b,b.age),.069+.14*sat(b.power)};
}
inline Lens horizon(const Attack& a){
    double t=a.charge;
    return {a.target+Z*6.3,field*2.7*(.3+.7*(1-std::exp(-t*.5)))*(1-std::pow(1-sat(t/.6),3))};
}
inline void orb(Model& g,V p,double r,double t,bool flying,V eye){
#if defined(AINCRAD_WATER_REFRACTION) && AINCRAD_WATER_REFRACTION
    (void)eye;
#else
    // Water lens geometry. Use reflected sky, horizon and sun as a fallback
    // when scene colour isn't exposed to the dynamic mesh renderer.
    V front=unit(eye-p),right=normal(front),up=unit(cross(right,front));
    double stretch=flying?-.15:0;
    constexpr int cols=40,rows=20;
    V pts[rows+1][cols];
    for(int j=0;j<=rows;j++)for(int i=0;i<cols;i++){
        double y=pi*(j/double(rows)-.5);
        V n=radial(i*circle/cols)*std::cos(y)+Z*std::sin(y);
        double h=(3*n.z*n.z-1)*.5;
        double wave=.039*std::sin(t*7.7)*h+.019*std::cos(t*12+n.x*3)*n.y;
        if(!flying)wave+=.104*std::sin(t*8.4-n.y*2)*h+.067*std::cos(n.x*4+t*5)*std::sin(3*n.z-t*4)+.037*std::sin(n.y*5+t*4.1)*n.x;
        pts[j][i]=p+(flat(n)*(1-.23*stretch)+Z*(n.z*(1+.41*stretch)))*(r*(1+wave));
    }
    for(int j=0;j<rows;j++)for(int i=0;i<cols;i++){
        int k=(i+1)%cols;
        V a=pts[j][i],b=pts[j][k],c=pts[j+1][k],d=pts[j+1][i];
        V n=unit((a+b+c+d)*.25-p);
        V face=unit(cross(b-a,d-a));
        if(dot(face,n)<0)face=-face;
        n=unit(n*.22+face*.78);
        double rim=std::pow(1-sat(dot(n,front)),2.1);
        double shine=std::pow(sat(dot(n,unit(front*.68-right*.5+up*.63))),63.);
        double light=std::pow(sat(dot(n,unit(front*.55+right*.18-up*.81))),9.);
        V reflected=n*(2*dot(n,front))-front;
        double skyline=reflected.z+.09*std::sin(11*reflected.x+t);
        double glint=std::exp(-std::abs(skyline)*16);
        int ink=shine>.45||rim>.72||glint>.81?Foam:light>.66||rim>.39?Glacier:skyline>0?Ice:Dew;
        double value=.22+.28*skyline+.52*rim+.72*shine+.64*light+.42*glint;
        g.quad(a,b,c,d,shade(ink==Foam?Foam:Spray,value));
    }
#endif
    if(!flying)for(int i=0;i<8;i++){
        double f=wrap(t*.83+noise(3*i)),a=i*2.399,s=r*(.035+.087*noise(i+9))*std::sin(pi*f);
        V d=unit(radial(a)+Z*(1.2*std::sin(7*i+.5)));
        V q=p+d*(r*(.91+1.62*(1-f)*(1-f)))+Z*(r*.48*std::sin(f*pi));
        drift(g,q,d*(s*1.69),s,i%3?Glacier:Foam);
    }
}
// Unequal axes and chipped faces shared by the clinker, ejecta and soot.
inline void clinker(Model& g,V c,V x,V y,V z,int ink,double seed){
    V rim[6];
    for(int i=0;i<6;i++){
        double a=i*circle/6;
        rim[i]=c+(x*std::cos(a)+y*std::sin(a))*(.68+.49*noise(i+seed))+z*(.32*std::sin(i+seed));
    }
    for(int i=0;i<6;i++){
        V a=rim[i],b=rim[(i+1)%6];
        double h=noise(23*i+seed);
        g.tri(c+z+x*.21,a,b,shade(ink,.36+.38*h));
        g.tri(c-z*.81-y*.24,b,a,shade(ink,.19+.27*h));
    }
}
inline void star(Model& g,V source,V p,double t,double size=1){
    if(size<.01)return;
    V back=length(source-p)>.001?unit(source-p):Z;
    V x=normal(back),y=cross(back,x);
    auto ray=[&](double a){return x*std::cos(a)+y*std::sin(a);};
    double r=.93*size;
    clinker(g,p,x*r,y*r,back*r,Ember,49);
    for(int i=0;i<31;i++){
        double a=i*2.4+t*1.63,h=2*(i+.5)/31-1,b=noise(17*i+6);
        V side=ray(a+pi/2),n=ray(a)*std::sqrt(1-h*h)+back*h;
        double w=r*(.24+.21*b);
        clinker(g,p+n*(r*.78),side*w,cross(n,side)*(w*1.24),n*(w*.79),i%6?Carbon:Heat,37*i);
    }
    fireWake(g,p,back,r,t);
}
inline void ejecta(Model& g,V p,double t,double scale,unsigned seed){
    if(t>2.4)return;
    for(int i=0;i<73;i++){
        double k=noise(seed+i*71),b=noise(seed+i*43+9),a=i*2.4+seed;
        V d=radial(a),l=cross(Z,d);
        double h=(4+8*b)*t-5.6*t*t;
        if(h<0)continue;
        V c=p+(d*((4+13*k)*(1-std::exp(-1.5*t)))+Z*h)*scale;
        double r=(.09+.68*k*k*k)*scale*sat(h*3);
        double spin=t*(4+7*b)+i;
        V u=d*std::cos(spin)+Z*std::sin(spin);
        clinker(g,c,u*r,l*(r*.76),cross(u,l)*(r*1.6),i%9?Carbon:Embers,seed+i);
        if(t<.27)grain(g,c,(d+Z*b)*(r*2),r*.09,Flare);
    }
}
inline void flight(Model& g,const Bolt& b,double now,V eye={}){
    if(b.age<b.delay||b.duration<=0)return;
    double age=b.age-b.delay,power=sat(b.power);
    V path=b.end-b.start,d=unit(path),p=boltAt(b,b.age);
    if(b.element==Element::Water){
        Lens lens=waterShot(b);
        orb(g,lens.center,lens.radius,age,true,eye);
        for(int i=0;i<16;i++){
            double lag=.11*noise(i+3),w=lens.radius*(.19-.13*lag/.11);
            if(lag<age)drift(g,boltAt(b,b.age-lag)+radial(2.4*i)*(.16+lag),d*(w*2.5),w,i%3?Glacier:Foam);
        }
        return;
    }
    if(b.element==Element::Gust){
        double f=sat(age/b.duration);
        gustFront(g,p,d,(.14+1.42*f)*(.64+.36*power),age);
        return;
    }
    if(b.element==Element::Meteor){star(g,b.start,p,now,b.index==0?1.:.84);return;}
    bool fire=b.element==Element::Fire;
    if(!fire)p=flat(p);
    V side=normal(d);
    for(int i=0;i<(fire?14:26);i++){
        double b0=noise(33*i+5),life=fire?.3+.3*b0:.22+.15*b0;
        if(age>=life)continue;
        V scatter=radial(i*2.4)+Z*(noise(11*i+7)*2-1.);
        V speed=d*(fire?6.:26.)+scatter*(fire?3.:7.);
        V at=b.start+speed*(fire?(1-std::exp(-2*age))*.5:age);
        if(!fire)at=at+scatter*.3;
        grain(g,at,unit(speed)*(fire?.055:.42),.012*(1-age/life),fire?Ember:Foam);
    }
    if(fire){
        double r=(.12+.14*power)*std::min(1.,.2+age*3);
        fireWake(g,p,-d,r,now);
        return;
    }
    for(int i=0;i<156;i++){
        double a=noise(17*i+9),k=noise(97*i+12),life=.35+.3*k;
        double lag=wrap(age/life+noise(i+23))*life;
        if(lag>age)continue;
        double f=1-lag/life;
        double spread=(4.5+4.5*power)*std::min(1.,age/.12);
        V q=p+side*((2*a-1)*spread)-d*(9*k)+Z*(.25+3.2*f*f);
        grain(g,q,d*(.55+1.2*k),.018*f,Foam);
        if(i%3==0)grain(g,q+Z*.4,radial(i+now*7)*.092,.048,i%9?Leaf:Pink);
    }
}
inline void charge(Model& g,const Session& session){
    const Attack& a=session.attack;
    double t=a.charge,f=sat(t/1.65),r=(4+8*f)*field;
    V p=a.target,top=p+Z*(27*field);
    Face{g,p+Z*.09,X,Y,r}.seal(Element::Meteor,t*.5,f);
    fireGather(g,p,top,r,t,f);
    if(t>=1.03){
        Bolt b=makeMeteor(a,0);
        double u=.54*smooth((t-1.4)/.25); // Hover in the rising circle until the player releases.
        V path=b.end-b.start;
        Hit hit=session.trace(b.start,path,length(path));
        V target=hit.kind==Species::None?flat(b.end):hit.at;
        star(g,b.start,b.start+(target-b.start)*(u*u),session.sim.now,smooth((t-1.03)/.48));
    }
}
}
#include "Aether.h"
namespace ain::play::legacySpell {
inline void hole(Model& g,Lens lens,V eye,double t,bool closing=false){
    V p=lens.center;
    double r=lens.radius;
    if(r<.001)return;
    V view=unit(p-eye),u=normal(view),up=unit(cross(u,view));
    V horizontal=unit(flat(view));
    double lean=std::clamp(.13-std::atan2(view.z,length(flat(view))),-.6,0.);
    V v=horizontal*std::cos(lean)-Z*std::sin(lean);
    g.ball(p,{r,r,r},shade(Carbon,.064),32,18);
    Face horizon{g,p,u,up,r};
    horizon.arc(1.07,.038,Flare);horizon.arc(1.15,.024,Indigo);
    Face disc{g,p,u,v,r};
    // The disc's edge sits at 4.4 gravitational radii.
    Face{g,p,u,v,r*4.4/.69}.seal(Element::Vortex,t*.22,sat(t/1.3),7,true);
    for(int j=0;j<38;j++){
        double d=1.13+3.16*noise(37*j+92),a=j*2.4+t*5/std::pow(d,1.5);
        disc.arc(d,.016+.055*noise(j+84),j%7?Indigo:j%2?Flare:Foam,a,.22+noise(j+77)*.4);
    }
    if(closing)return;
    for(int j=0;j<280;j++){
        double q=wrap(noise(j+73)+t/(2.4+noise(j+888))),angle=j*2.4+q*q*7;
        V d=radial(angle),c=p+(d*(8+22*noise(j+12))+Z*(-12.7+16*std::pow(noise(j+52),2)))*(field*(1-q));
        grain(g,c,unit(cross(d,Z)-d*.41)*.118,.023,j%4?Indigo:j%8?Pink:Flare);
    }
}
inline void funnel(Model& g,V p,double t,bool fire,double fade=1){
    double down=smooth((t-1.15)/.3),passed=sat((t-1.45)/.8),grow=sat(t/1.15);
    V lean=V{2*std::sin(t*.73),1.4*std::cos(t*.55),0}*(field*down);
    V top=p+lean+Z*(34.5*field);
    // Wind cloud. A warped, continuous cover over the shaft with ragged
    // margins replaces disconnected opaque strips in the geometry path.
    constexpr int sectors=64,layers=13;
    V sky[layers+1][sectors];
    for(int j=0;j<=layers;j++)for(int i=0;i<sectors;i++){
        double q=j/double(layers),a=i*circle/sectors+t*.17+q*1.8;
        double r=95*field*grow*fade*q*(.88+.073*std::cos(5*a)+.047*std::sin(13*a));
        double h=q*(.86*std::sin(5*a+q*18-t)+.51*std::cos(a*12+q*9+t)+.74*std::sin(a*3+q*19));
        sky[j][i]=top+radial(a)*r+Z*(h+1.7*q);
    }
    for(int j=0;j<layers;j++)for(int i=0;i<sectors;i++){
        int k=(i+1)%sectors;
        double f=noise(i+71*j);
        if(j>9&&f<(j-9)*.2)continue;
        double flash=std::max(0.,1-std::abs(t-1.45)*7);
        int ink=fire&&j<4?Embers:flash>.53&&j<5?Glacier:Cloud;
        g.quad(sky[j][i],sky[j+1][i],sky[j+1][k],sky[j][k],shade(ink,.36+.24*f+flash*.24));
    }
    for(int i=0;i<3&&passed<1&&fade>=1;i++){
        double h=i==0?.2:i==1?.45:.72;
        double radius=((2.1+10.9*std::pow(h,1.8))*1.5+2.5)*field*(1+.7*passed);
        Face{g,p+Z*(h*34*field),X,Y,radius}.seal(Element::Tornado,t*(.9+i*.3)*(i%2?-1:1),sat(t/1.15*1.5-i*.22),9,false,t>=1.45);
    }
    if(down<=0)return;
    for(int j=0;j<63;j++){
        auto pos=[&](double q){
            double h=1-down+down*(j%10+q)/10;
            double r=(2.1+10.9*std::pow(h,1.8))*field*(.71+.51*noise(j+47))*fade;
            V wave=V{std::sin(h*5+t*.9),std::cos(h*4.2+t*.7),0}*(1.4*h*(1-.3*h)*field);
            return p+Z*(34*h*field)+lean*std::pow(h,1.6)+wave+radial(j*2.4+q*4.3+t*(4.6-2*h))*r;
        };
        for(int i=0;i<26;i++){
            double q=i/26.,w=std::sin(pi*(q+.019))*(.086+.33*noise(j+81))*fade;
            dash(g,pos(q),pos(q+1./26),Z,w,shade(fire&&j%3==0?Ember:j%11?Cloud:Runes,.43+.29*noise(j+4)));
        }
    }
    for(int i=0;i<195;i++){
        double q=wrap(noise(i+373)+t/(2+noise(i+87)));
        V d=radial(i*2.4+t*4+q*3);
        V c=p+d*((.6+11.4*noise(i+6))*field*(1-q)*fade)+Z*(.15+q*8)*down;
        grain(g,c,(cross(d,Z)+Z*.61)*.106,.047*fade,fire&&i%2?Heat:i%5?Leaf:Foam);
    }
    double a=t-1.45;
    if(a>=0&&a<.27&&fade>=1){
        V last=p;
        for(int i=1;i<=32;i++){
            V next=p+(top-p)*(i/32.)+radial(noise(i+(a<.1?71:37))*circle)*(.16+noise(i)*.46);
            g.line(last,next,a>.07&&a<.1?.012:.057,.022,shade(Glacier),4);last=next;
        }
    }
}
inline void clockFace(Model& g,const Session& s,bool rewind){
    double age=rewind?s.attack.charge-.32:s.elapsed;
    for(auto it=s.events.rbegin();!rewind&&it!=s.events.rend();++it)if(it->cue==Sound::Stop){age=s.elapsed-it->time;break;}
    double hand=.9-(rewind?age*4.6:0),spin=(.9-hand)*.087,write=sat(age*1.8);
    Face f{g,s.feet()+Z*48,X,Y,.69*144};
    f.arc(.985,.008,Flare,0,write,192);f.arc(.952,.004,Flare,0,write,192);
    for(int i=0;i<60*write;i++){
        double a=(i+.5)*circle/60;
        f.stroke(f.at(a,.93),f.at(a,.952),.0028,Flare);
        f.arc(.675,.007,Ember,a+2*spin,1./120,240);
    }
    for(int i=0;i<72*write;i++)f.rune((i+.5)*circle/72+spin*.6,.89,.021,i*7+1,Flare);
    for(int i=0;i<12*write;i++){
        double a=(i+.5)*circle/12-spin;
        Face h{g,f.at(a,.772),X,Y,f.r};
        h.arc(.078,.0045,Flare,0,1,24);h.arc(.092,.002,Ember,0,1,24);
        f.rune(a,.772,.059,i*5+3,Flare);
    }
    Face{g,f.c,X,Y,f.r*.635}.seal(Element::Time,spin*2,write);
    if(write>.75)for(int i=0;i<2;i++){
        double a=i?hand/12+2.2:hand,d=i?.38:.6;
        V q=f.at(a,d*.74),side=f.dir(a+pi/2)*(f.r*.032);
        f.stroke(f.c,f.at(a,d),.005,Flare);
        g.quad(f.at(a,d*.65),q+side,f.at(a,d*.83),q-side,shade(Flare));
        Face{g,f.at(a,-d*.1),X,Y,f.r}.arc(.027,.005,Flare);
        if(rewind)f.arc(1-wrap(age*1.6+i*.5),.005,Ember);
    }
    for(int i=0;i<900;i++){
        V p=s.feet()+radial(i*2.4)*(1.2+22*std::pow(noise(i+44),.7))+Z*(.2+5.5*std::pow(noise(i+55),1.6));
        double r=.021*sat(age*9)*(.7+.3*std::cos(i+age*3));
        grain(g,p,Z*r*2,r*.32,Flare);
    }
}
inline void seam(Model& g,V p,V q,double t,double surge=-1){
    V d=q-p,u=normal(unit(d)),v=unit(cross(d,u));
    double r=std::min(.14,.024*length(d));
    if(r<.0001)return;
    for(int i=0;i<52;i++){
        double f=i/52.,w=r*(.08+.92*smooth(f/.32))*(1-.3*smooth((f-.94)/.06));
        V a=p+d*f,b=p+d*((i+1)/52.);
        if(surge>=0)w*=.51+1.85*std::exp(-std::pow((f-surge)/.06,2));
        for(V side:{u,v}){
            for(int j:{-1,1}){
                V o=side*(j*w);
                g.quad(a+o*.42,b+o*.42,b+o*.67,a+o*.67,shade(Carbon));
                g.quad(a+o*.15,b+o*.15,b+o*.42,a+o*.42,shade(Ember));
            }
            dash(g,a,b,side,w*.15,shade(Flare,.91));
        }
        if(std::sin(f*30-t*34)>.8)grain(g,a,d*.014,w*.38,Flare);
    }
}
inline void cast(Model& g,const Session& s){
    const Attack& a=s.attack;
    bool live=a.tool==Tool::Spell&&a.index>=0&&a.index<10&&a.casting;
    bool reverse=live&&a.index==7&&a.charge>=.32;
    if((s.stopped&&!a.cutReady)||reverse)aether::dial(g,s,reverse);
    if(a.drawing&&a.tool==Tool::Spell)seam(g,a.origin+a.firstRay*2.71,a.origin+a.current*2.71,s.elapsed);
    if(!live)return;
    Element e=spell(a.index).element;
    if(e==Element::Time||e==Element::Cleave)return;
    double t=a.charge,f=sat((t-.25)/1.1);
    V p=a.origin,q=a.current;
    if(e==Element::Water){
        Lens lens=waterHeld(a);
        orb(g,lens.center,lens.radius,t,false,s.head());return;
    }
    if(e==Element::Vortex)q=a.target+Z*6.3;
    if(e==Element::Tornado)q=flat(a.current)+Z*2.4;
    if(e==Element::Meteor)q=a.target;
    V n=unit(q-p),u=normal(n),v=unit(cross(u,n));
    if(e==Element::Gust){gatherWind(g,p,n,t,f);return;}
    if(e==Element::Bloom||e==Element::Frost){
        bool ice=e==Element::Frost;
        double travel=std::max(.04,length(q-p)/(ice?20:15));
        for(int i=0;i<52;i++){
            double b=wrap(t/travel+noise(i+76)),phi=i*2.4;
            if(b*travel>t)continue;
            double size=(.006+.038*b)*std::sin(pi*b);
            V at=p+(q-p)*b+(u*std::cos(phi)+v*std::sin(phi))*((.013+.29*b)*noise(i+29))+Z*((ice?.17:.68)*std::sin(pi*b));
            if(ice)drift(g,at,n*(size*4),size,i%4?Glacier:Foam);
            else drift(g,at,(n+radial(i+5*t))*(size*1.7),size,i%4?Pink:Sunflower);
        }
        return;
    }
    if(e!=Element::Fire)Face{g,p,u,v,.045+.09*sat(t/.8)}.seal(e,t,sat(4*t));
    if(e==Element::Fire){
        double r=1.5+3.4*f;
        Face{g,q+Z*.08,X,Y,r}.seal(e,t*.5,sat(t*3));
    }
    if(e==Element::Meteor){charge(g,s);return;}
    if(e==Element::Vortex){aether::disc(g,horizon(a),s.head(),t);return;}
    if(e==Element::Tornado){
        bool hot=false;
        for(int i=0;i<24;i++)if(s.sim.at(q+radial(i*2.4)*(i*.17))==Surface::Flame)hot=true;
        aether::cyclone(g,flat(q),t,hot);
        return;
    }
    if(e==Element::Fire){palmFire(g,p,t,f);if(!a.channel)return;}
    if(e!=Element::Fire)beam(g,p,q,e,t);
    bool bloom=e==Element::Bloom;
    double far=length(q-p),spread=bloom?1.4+4.4*(1-std::exp(-t*.5)):1.2+4.3*(1-std::exp(-t*.55));
    for(int i=0;i<180;i++){
        double life=std::max(.01,far/(bloom?13+4*noise(i+44):16+6*noise(i+44)));
        double b=wrap(t/life+noise(i+801));
        if(b*life>t)continue;
        V c=p+(q-p)*b+(u*std::cos(i*2.4)+v*std::sin(i*2.4))*(b*life*.81*noise(i+75));
        if(bloom)c=c+Z*(3.5*life*life*b*(1-b));
        int ink=i%3?color(e):bloom?Flare:Foam;
        grain(g,c,n*(i%4?.073:.13),.019,ink);
        if(i%4==0)grain(g,c,u*.059,.014,ink);
    }
    for(int i=0;i<128;i++){
        double b=wrap(t*(bloom?.61:1.38)+noise(i+99));
        if(b>t*1.5)continue;
        V d=radial(i*2.4),c=q+d*(spread*(bloom?std::sqrt(noise(i+64)):b))+Z*(.12+(bloom?2.6*b:.27*noise(i)));
        if(bloom)grain(g,c,radial(i+t*6)*.094,.052*(1-b),i%4?Poison:i%8?Pink:Flare);
        else grain(g,c,d*.19,.013,i%3?Glacier:Foam);
    }
}
inline void cloud(Model& g,V p,double t,double scale,unsigned seed){
    double r=1.3+8*(1-std::exp(-t*3.5))+.27*t,h=r*.45+3.6*std::pow(std::max(0.,t-.35),1.15);
    double opacity=sat((5-t)/3);
    for(int i=0;i<84;i++){
        const bool cap=i<46,stem=i>=46&&i<60;
        double a=noise(i+seed)*circle,y=noise(i*233+seed),b=noise(i*31+seed);
        double delay=noise(i*67+seed+77)*(cap?.34:stem?.3:.24);
        double rise=smooth((t-delay)/.4);
        double decay=cap?4.2:stem?3.2:1.3,end=cap?9.4:stem?7.4:3.6;
        double erode=smooth((t-decay+1.6*(b-.5))/(end-decay));
        if(erode>=1)continue;
        V d=radial(a),c;
        double size;
        if(!cap&&!stem&&p.z>1.05)continue;
        if(cap){
            double z=-.3+1.3*y;
            c=d*(r*std::sqrt(1-z*z)*.66*rise)+Z*(h+r*z*.396*rise);
            size=r*(.16+.16*b);
        }else if(stem){
            c=d*(r*.13)+Z*(h*(.06+.78*(i-46)/14.)*rise);
            size=r*(.15+.09*b);
        }else{
            c=d*(r*(.5+.62*y)*rise+t*1.6)+Z*(.7+r*.06+y+t*.5);
            size=r*(.14+.13*b);
        }
        size*=opacity*scale*(.14+.65*rise)*(1-erode*.69);
        if(size<.001)continue;
        double heat=std::exp(-std::max(0.,t-delay)*(1.05+.93*wrap(b*3.3))*(cap?1.:stem?1.25:1.7));
        double roll=t*(.75+.5*wrap(b*5.1));
        V center=p+c*scale;
        // Let ridges move around each lobe while the parent plume rises.
        constexpr int columns=8,rows=5;
        V pts[rows+1][columns];double fold[rows+1][columns];
        for(int k=0;k<=rows;k++)for(int j=0;j<columns;j++){
            double lat=pi*(k/double(rows)-.5);
            V n=radial(j*circle/columns)*std::cos(lat)+Z*std::sin(lat);
            double m=dot(n,d)*std::cos(roll)+n.z*std::sin(roll);
            double l=.58*std::sin(m*5.41+a)*std::cos(n.y*3.7+a)+.42*std::cos(7.2*n.x+4.7*n.z+a+roll);
            pts[k][j]=center+n*(size*(1+.23*l));
            fold[k][j]=l;
        }
        for(int k=0;k<rows;k++)for(int j=0;j<columns;j++){
            int next=(j+1)%columns;
            double l=(fold[k][j]+fold[k+1][next])*.5;
            if(erode>.56+.38*l)continue;
            double temp=heat*(.61-.51*l+.14*std::sin(j+seed))*std::exp(-1.55*t);
            int ink=temp>.96?Flare:temp>.78?Ember:temp>.55?Heat:temp>.38?Embers:cap&&l<-.15?Ash:Dirt;
            double value=temp>.55?.15+.36*sat((temp-.55)/.49):.34+.29*(l+.5);
            g.quad(pts[k][j],pts[k][next],pts[k+1][next],pts[k+1][j],shade(ink,value));
        }
    }
    // Ground-hugging fronts break around pockets of slower dust.
    if(p.z<1.05&&t<1.24)for(int i=0;i<56;i++){
        double b=noise(seed+19*i),q=t/(.64+.6*b);
        if(q>=1)continue;
        V d=radial(i*2.4+seed);
        double w=scale*(.47+1.24*b)*std::sin(pi*q);
        V c=p+d*(scale*(8+9*b)*(1-std::exp(-4*t)))+Z*(w*.56);
        clinker(g,c,d*w,cross(d,Z)*(w*1.72),Z*(w*.74),i%5?Dirt:Sand,i*13);
    }
}
// Reconstruct the original 12-cell brush from the event history. Repeated
// hits extend the hold time without restarting an already open rosette.
struct Brush {
    struct Bud {V p{};Element e=Element::Physical;double born=0,last=0;};
    Bud buds[12]{};
    int count=0;
    void touch(const Event& ev,double age){
        if(ev.id>=100)return;
        bool ice=ev.element==Element::Frost&&ev.cue==Sound::Ice;
        bool bloom=ev.element==Element::Bloom&&ev.cue==Sound::Flower;
        if(!ice&&!bloom)return;
        V p=flat(ev.pos);
        for(int i=0;i<count;i++){
            Bud& b=buds[i];
            if(b.e==ev.element&&std::round(p.x*1.5)==std::round(b.p.x*1.5)&&std::round(p.y*1.5)==std::round(b.p.y*1.5)){
                if(age-b.born<3)b.born=age;
                return;
            }
        }
        if(count<12&&age<3)buds[count++]={p,ev.element,age,age};
    }
    void draw(Model& g,const Sim& sim)const{
        for(int k=0;k<count;k++){
            const Bud& b=buds[k];
            if(sim.at(b.p)==Surface::Wet||sim.at(b.p)==Surface::Flame||sim.at(b.p)==Surface::Char)continue;
            double t=std::min(1.38,b.born)+std::max(0.,b.last-2)*1.75;
            if(b.e==Element::Frost){
                double fade=1-smooth((b.last-2.12)/.87);
                for(int i=0;i<13;i++){
                    double a=i*2.399+b.p.x,w=noise(i+81),f=i/13.;
                    double h=smooth((t-.18*f-.07*w)/.31)*fade;
                    if(h<.001)continue;
                    V out=radial(a);
                    double high=(1.78-1.32*f)*(.69+.46*w)*h;
                    facet(g,b.p+out*(.87*f),Z*high+out*((.14+.81*f)*high),(.061+.124*noise(7*i+1))*std::sqrt(h),a);
                }
            }else{
                for(int i=0;i<8;i++){
                    unsigned seed=unsigned(sim.cell(b.p))*131u+unsigned(i)*17u+13u;
                    double a=i*2.4+b.p.y+noise(seed)*1.16,r=i?.26+1.11*noise(seed+1):.11;
                    V root=b.p+radial(a)*r;
                    auto surface=sim.at(root);
                    if(surface==Surface::Wet||surface==Surface::Flame||surface==Surface::Char)continue;
                    double age=t-.19*r-.135*noise(seed+2);
                    double h=(.34+.40*noise(seed+3))*smooth(age/(.32+.18*noise(seed+4)))*smooth((3-b.last)/.86);
                    floret(g,root-Z*.014,h,age,a+.95*noise(seed+5),false,seed);
                }
            }
        }
    }
};
inline bool novaEvent(const Event& event){
    return event.element==Element::Meteor&&event.cue==Sound::Rumble&&event.id>=0&&event.id<=3;
}
inline double heldSeconds(const Session* session,const Event& event){
    if(session)for(auto it=session->events.rbegin();it!=session->events.rend();++it){
        if(it->time>event.time)continue;
        if(it->cue==Sound::Charge&&it->element==event.element&&it->id==event.id)return event.time-it->time;
    }
    return 2.26;
}
inline bool impact(Model& g,const Event& event,double age,const Session* session=nullptr){
    V p=event.pos;
    Element e=event.element;
    Sound cue=event.cue;
    // Sword area events reuse elements. Their trigger ids and direct cues
    // must remain on the original renderer, including sword Cleave id 0.
    if(event.id>=101)return false;
    bool nova=novaEvent(event);
    bool fire=e==Element::Fire&&cue==Sound::Ignition;
    bool water=e==Element::Water&&cue==Sound::Splash;
    bool holeBurst=e==Element::Vortex&&cue==Sound::Wind&&event.level>.5;
    bool gust=e==Element::Gust&&cue==Sound::Wind;
    if(holeBurst){
        if(age<.55){
            Attack last;last.target=p-Z*6.3;last.charge=heldSeconds(session,event);
            Lens lens=horizon(last);
            lens.radius*=std::max(.03,std::pow(1-age/.55,2.2));
            aether::disc(g,lens,session?session->head():V{},last.charge+age);
            return true;
        }
        age-=.55;
        if(age<1.1){
            double radius=(3+62*age)*field,width=.21*std::pow(1-age/1.1,2);
            g.band(p,X,Y,radius,width,shade(Indigo),96);
            g.band(p,X,Y,radius+width,width*.29,shade(Foam),96);
        }
        if(age<1.4)for(int i=0;i<34;i++){
            double a=i*2.4,life=.8+.6*noise(73*i+39);
            if(age>=life)continue;
            V d=radial(a),c=p+(d*(10+26*noise(i+42))+Z*(3*std::sin(a)))*(field*(1-std::exp(-age)));
            Face{g,c,cross(d,Z),Z,field}.rune(pi/2,0,.5*(1-age/life),i,Indigo);
        }
    }
    if(e==Element::Cleave&&cue==Sound::Arc&&event.id==8){
        aether::cut(g,p,event.dir,session?session->head():V{},age);
        return true;
    }
    if(e==Element::Tornado&&cue==Sound::Wind&&event.level>.5){
        if(age<1.5)aether::cyclone(g,flat(p),heldSeconds(session,event)+age,false,1-age/1.5);
        return true;
    }
    if(e==Element::Frost&&cue==Sound::Ice){
        if(age<.73)for(int i=0;i<14;i++){
            V d=radial(i*2.4+event.serial);
            V c=p+d*(age*(1.2+2.4*noise(i+37)))+Z*(.14+age*(2.7+noise(i+8)*3-5*age));
            double w=.043*(1-age/.73);
            drift(g,c,(d+Z*(1.6-age*4))*(w*2.8),w,i%3?Glacier:Foam);
        }
        return true;
    }
    if(e==Element::Bloom&&cue==Sound::Flower){
        if(age<1.43)for(int i=0;i<10;i++){
            V d=radial(i*2.4+event.serial);
            V c=p+d*(age*1.74)+Z*(.12+age*(2.7+noise(i+17)-2*age));
            drift(g,c,(radial(i+age*4)+Z*std::sin(age*6+i))*.079,.047*(1-age/1.43),i%3?Pink:Sunflower);
        }
        return true;
    }
    if(water||gust){
        if(age>.96)return true;
        V axis=unit(flat(event.dir));
        if(length(axis)<.01)axis=Y;
        if(water)splashCrown(g,p,age,.94);
        else{
            groundGust(g,p,axis,age);
            return true;
        }
        for(int i=0;i<68;i++){
            double k=noise(i+19),life=.48+.48*noise(i+27),f=age/life;
            if(f>=1)continue;
            V d=radial(2.4*i),vel=water?d*(1.7+2*k):axis*(4+8*k)+d*5;
            V c=p+vel*((1-std::exp(-age*1.6))*.625)+Z*(.07+(water?5.7:3.9)*age*(life-age));
            double width=(water?.058:.068)*(1-f);
            drift(g,c,water?unit(vel+Z*(5.7*(life-2*age)))*width*2:unit(d+Z*std::sin(i+age*9))*width*2,width,water?i%3?Glacier:Foam:i%5?Leaf:Petal);
        }
        return true;
    }
    if(!nova&&!fire&&!holeBurst)return false;
    if(fire&&p.z<.4&&inPond(p)){
        for(int i=0;i<32;i++){
            double life=.55+1.02*noise(i+33);
            if(age>=life)continue;
            V d=radial(i*2.4),v=d*(.6+1.8*noise(i+71))+Z*(1.13+2.67*noise(i+52));
            V c=p+d*.13+v*(1-std::exp(-age));
            grain(g,c,Z*(.24*age+.08),.12*(1-age/life),i%3?Cloud:Foam);
            if(age<.51)grain(g,p+v*(age*1.71)-Z*(4*age*age),unit(v)*.061,.012,Glacier);
        }
        return true;
    }
    double power=sat(event.level),scale=nova?field*(event.id==3?.7+.4*power:power*((event.id==1||event.id==2)?.45:1.)):1.;
    if(nova)ejecta(g,p,age,scale,unsigned(event.serial)*127);
    if(nova&&age<5&&!g.volumetric)cloud(g,p,age,scale,unsigned(event.serial)*127);
    if(age>4.3)return true;
    int count=nova?320:holeBurst?420:int(40+90*power);
    for(int i=0;i<count;i++){
        double a=i*2.39996,b=noise(i*137+event.serial),k=noise(i*31+49);
        double life=nova?1.5+2.8*b:holeBurst?.8+1.6*b:.8+1.2*b;
        if(age>=life)continue;
        V d=radial(a),vel;
        double grav=0,drag=0;
        if(holeBurst){vel=(d*(14+50*b)+Z*(10*k-5))*field;grav=-3*field;drag=.6;}
        else if(nova){vel=(d*(12+46*b)+Z*(8+38*k))*scale;grav=-14*scale;drag=.35;}
        else{vel=d*(4+12*b)+Z*(3+9*k);grav=-9;drag=.6;}
        V c=p+vel*(drag>0?(1-std::exp(-drag*age))/drag:age)+Z*(grav*age*age*.5);
        double fade=1-age/life;
        grain(g,c,unit(vel+Z*(grav*age))*(.14)*fade,.021*fade,holeBurst?i%4?Indigo:Flare:Ember);
    }
    if((nova||fire)&&age<1.2){
        for(int i=0;i<(nova?48:31+56*power);i++){
            double b=noise(i+27),y=noise(i+78),life=nova?.5+.7*b:.35+.55*b;
            if(age>=life)continue;
            double w=(nova?.8+b:.27+.44*power)*(1-age/life)*scale;
            V d=radial(i*2.4),vel=nova?(d*(16+30*b)+Z*(.5+3*y))*scale:d*((2+7*b)*(1+power)*(1-.6*y))+Z*(1+8*y);
            double drag=nova?1.8:2.4;
            fireLobe(g,p+vel*((1-std::exp(-drag*age))/drag),(Z+d*.29)*w*2.23,w*.55,age,i,5);
        }
    }
    return true;
}
} // namespace ain::play::legacySpell
