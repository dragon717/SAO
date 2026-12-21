#pragma once
#include "Draw.h"

namespace ain::play {
namespace blade_ink {
// Input offsets and rotations retain Godot's local right/up/back convention.
inline Basis yxz(V r){
    double a=std::cos(r.x),b=std::sin(r.x),c=std::cos(r.y),d=std::sin(r.y),e=std::cos(r.z),f=std::sin(r.z);
    return Basis{{c,0,-d},Y,{d,0,c}}.combine({X,{0,a,b},{0,-b,a}}).combine({{e,f,0},{-f,e,0},Z});
}
struct Brush {
    Model& g;
    double t;
    Basis frame;
    int tint,hot;
    // Evaluate the four brush vertex paths. Narrow emissive strips stand in
    // for the premultiplied core, broken fibre and feathered outer edge.
    void stroke(V p,Basis b,double start,double duration,int kind,double yaw,double sweep,double radius,
                double width,double lift,double slope,double wave,double phase,double power=1){
        double h=(t-start)/duration;
        if(h<=0 || h>=1)return;
        double end=1-std::pow(1-std::min(1.,h*1.94),2),tail=smooth((h-.117)/.883);
        double fade=smooth(h/.079)*(1-smooth((h-.49)/.51))*power;
        if(fade<.003)return;
        int n=kind==2?15:72;
        V prev[6]{};
        for(int i=0;i<=n;i++){
            double a=double(i)/n,u=tail+(end-tail)*a,theta=yaw+sweep*u,rise=std::sin(pi*u);
            double taper=std::pow(std::max(0.,std::sin(pi*a)),.44);
            V center,side;
            if(kind==0){
                side={std::sin(theta),slope,-std::cos(theta)};
                center=flatAxis(side)*(radius*(.63+.37*u))+Y*(lift*(u-.5)+wave*rise);
            }else if(kind==1){
                center={wave*rise+(.049+.043*slope)*std::sin(9.44*u+lift)*rise,lift*rise,-u*radius};
                side=Y*.63;
            }else if(kind==2){
                center={std::cos(yaw)*sweep*std::pow(a,1.22),radius*a*(.06+.94*smooth(h/.44)),std::sin(yaw)*sweep*a};
                side={1,0,lift};
            }else{
                double arc=yaw+(sweep-yaw)*a;
                center={std::sin(arc)*radius,lift*rise,-std::cos(arc)*radius-h*h*slope};
                side=Y;
            }
            V q=p+b.world(center),w=b.world(side)*(width*taper*std::sqrt(fade));
            double thread=.5+.05*std::sin(31*a-7*h+phase*17);
            double k[]={-.29,-.076,.076,.27,thread,thread+.045};
            V next[6];
            for(int j=0;j<6;j++)next[j]=q+w*k[j];
            double value=fade*smooth((taper-.01)/.55);
            for(int j:{0,1,2,4}){
                if(i && (j!=4 || (kind!=2 && std::sin(29*a+phase*53-h*14)>-.36)))
                    g.quad(prev[j],prev[j+1],next[j+1],next[j],shade(j==1?hot:tint,value*(j==1?.91:j==4?.67:.46)));
            }
            std::copy(next,next+6,prev);
        }
    }
    static V flatAxis(V v){return {v.x,0,v.z};}
    void arc(V p,double at,double span,double r,double w,V rot,double yaw,double swing,double lift){
        stroke(p,frame.combine(yxz(rot)),at,span,0,yaw,swing,r,w,lift,.41,.27,0);
        stroke(p,frame.combine(yxz(rot+V{.065,.027,.016})),at+.039,span*.904,0,yaw,swing,r*1.112,w*.27,lift,.19,.19,.37,.86);
        stroke(p,frame.combine(yxz(rot+V{.017,-.02,-.06})),at+.061,span,0,yaw,swing,r*1.112*.839,w*.27*.41,lift-.13,.164,.17,.69,.82);
    }
    void bolt(V p,V to,double at,double span,double w,double curl){
        V d=unit(to-p),x=unit(cross(d,std::abs(d.z)<.92?Z:frame.x));
        Basis aim{x,cross(x,d),-d};
        for(int i=0;i<4;i++)
            stroke(p,aim.combine(yxz({0,0,(pi*.5+.164)*i})),at+i*.014,span,1,0,0,length(to-p),w*(i<2?1:.42),.15*curl*i,.57,curl*i/4,i*.251);
    }
    void burst(V p,double at,double r,double span,int n,double vertical){
        for(int i=0;i<n;i++){
            double a=i*2.39996,e=.37+.63*(.5+.5*std::sin(a*3.871));
            stroke(p,frame.combine(yxz({i%2?.27*std::sin(a):0,-.43*std::cos(a),0})),at+.051*std::sin(a),
                   span*(.78+.19*std::sin(a*2.3)),2,a,r*e,r*vertical*(.46+.52*std::cos(a*7.14)),(.067+.29*e)*r,std::sin(a),0,0,i*.129,.874);
        }
        for(int i=0;i<3;i++)stroke(p,frame.combine(yxz({0,1.0472*i,0})),at,span*1.12,2,0,0,r*vertical*1.24,.236*r,.17,0,0,.17*i);
    }
    void glyph(V p,double at,double span,double r,int n){
        double h=(t-at)/span;
        if(h<=0 || h>=.983)return;
        double written=4.6*smooth(h/.32),turn=h*.785,fade=.73*(1-smooth((h-.63)/.353));
        r*=.69+.31*smooth(h/.51);
        auto spoke=[&](double a){return frame.x*std::cos(a)-frame.z*std::sin(a);};
        auto pen=[&](V a,V b,double w,int zone){
            V m=a+b;
            double f=std::atan2(-dot(m,frame.z),dot(m,frame.x))/(2*pi)+.27*zone+.5;
            if(f-std::floor(f)>written-zone)return;
            V side=unit(cross(Z,b-a))*(w*r*fade/.73);
            a=p+a*r;b=p+b*r;
            g.quad(a-side,b-side,b+side,a+side,shade(tint,fade));
        };
        auto ring=[&](V c,double radius,double w,int zone,int count){
            V a=c+spoke(0)*radius;
            for(int i=1;i<=count;i++){V b=c+spoke(2*pi*i/count)*radius;pen(a,b,w,zone);a=b;}
        };
        ring({},.972,.02,0,96);ring({},.9,.006,0,96);ring({},.742,.006,1,72);
        for(int i=0;i<96;i++){
            V a=spoke((i+.5)*2*pi/96-turn*.3);
            pen(a*.908,a*(i%8?.927:.949),.004,0);
        }
        if(written<=1)return;
        for(int i=0;i<30;i++)pen(spoke((i+.36)*2*pi/30+turn*.6)*.705,spoke((i+1)*2*pi/30+turn*.6)*.705,.005,1);
        for(int j=0;j<2;j++){
            int count=j?12:22;
            for(int i=0;i<count;i++){
                V a=spoke(i*2*pi/count+(j?1.3:-1)*turn),b=cross(Z,a),c=a*(j?.282:.822);
                double k=j?.036:.057;
                pen(c-a*k,c+a*k,.007,1+2*j);
                pen(c+a*k,c+b*k,.006,1+2*j);
                pen(c,c-b*k+a*(i%2?k:-k),.006,1+2*j);
            }
        }
        if(written<=2)return;
        double step=2*pi/n;
        for(int i=0;i<n;i++){
            double a=i*step+.7*turn;
            V c=spoke(a)*.66;
            ring(c,.088,.006,2,18);
            for(int j=1;j<=2;j++){
                V l=c,b=spoke(a+step*j)*.66;
                if(n==3 && j==2){l=spoke(a+step*.5)*.66;b=spoke(a+step*1.5)*.66;}
                V u=unit(b-l)*.09;
                pen(l+u,b-u,j==1?.006:.005,2);
            }
            for(int j=-6;j<6;j++){
                auto petal=[&](int k){return c*.5+spoke(a+k*.307)*.33;};
                pen(petal(j),petal(j+1),.003,2);
            }
            double q=i*step-turn*1.1-step*.5;
            pen(spoke(q)*.2,spoke(q+step)*.2,.005,3);
        }
        ring({},.36,.007,2,48);ring({},.335,.004,3,48);ring({},.225,.005,3,36);
        ring({},.085,.004,3,24);ring({},.022,.022,3,16);
    }
    void rift(V p){
        double h=(t-1.04)/1.97;
        if(h<=0 || h>=1)return;
        unsigned seed=7283;
        double front=sat(3.33*h),fade=1-smooth((h-.72)/.28),glow=1-smooth((h-.14)/.65);
        for(int j=0;j<11;j++){
            double a=2.4*j,len=5.8*(.36+.64*noise(seed++));
            V last=p+Z*.045,edge{};
            for(int i=0;i<=10;i++){
                double u=std::min(front,i*.1);
                V d=frame.x*std::cos(a)+frame.z*std::sin(a);
                V q=last+d*(len*.099*sat(front*10-i+1)*(i?1:0));
                V w=cross(d,Z)*((.016+.139*(1-u))*fade);
                if(i && (i-1)*.1<front){
                    g.quad(last-edge,q-w,q+w,last+edge,shade(dye::Crack,.62));
                    V z=Z*.002;
                    g.quad(last-edge*.19+z,q-w*.19+z,q+w*.19+z,last+edge*.19+z,shade(glow>.05?tint:dye::Crack,glow*.91));
                }
                a+=.98*noise(seed++)-.49;last=q;edge=w;
            }
        }
    }
    void accent(V p,double at,int count,double speed,int seed,bool ice=false){
        double h=t-at;
        if(h<0 || h>=1.46)return;
        for(int i=0;i<count;i++){
            unsigned k=seed+i*7;
            double a=noise(k)*2*pi,r=.16+.9*noise(k+1),life=.45+1.01*noise(k+2);
            if(h>=life)continue;
            V out=radial(a)+Z*(.17+1.36*noise(k+3)),v=out*(speed*r);
            V q=p+out*.12+v*h-Z*(2.05*h*h);
            V d=unit(v-Z*(4.1*h)),side=unit(cross(d,Z));
            double fade=1-smooth(h/life);
            V x=d*((ice?.082:.058)*fade),y=side*((ice?.033:.023)*fade);
            double tone=shade(noise(k+4)>.47?hot:tint,fade*.9);
            g.quad(q-x,q-y,q+x,q+y,tone);
            if(i%6==0)g.quad(q-y*2,q-x*.26,q+y*2,q+x*.26,tone);
        }
    }
    void coat(const Finger& f,double impact,double duration,bool ice){
        double fill=1.12*smooth(t/(impact*.83))*(1-smooth((t-impact-.24)/(duration-impact-.24)));
        if(!f.valid || fill<=0 || length(f.bladeEnd-f.grasp.p)<.26)return;
        V d=unit(f.bladeEnd-f.grasp.p),x=unit(cross(d,std::abs(d.z)<.9?Z:Y)),y=cross(d,x);
        // Match the first-person weapon scale (.83). The shell is open
        // at the moving front, leaving the uncharged metal visible.
        V prev[7]{};
        for(int j=0;j<=14;j++){
            double h=std::min(1.,fill)*j/14,l=h*2-1;
            V c=f.grasp.p+d*((.652+.619*l)*.83);
            double w=.83*(1-std::abs(l))*(ice?1+.163*std::sin(15*t+l*21):1);
            V next[7];
            for(int i=0;i<7;i++){
                double a=2*pi*i/7;
                next[i]=c+(x*(.096*std::cos(a))+y*(.052*std::sin(a)))*w;
            }
            if(j)for(int i=0;i<7;i++){
                int m=(i+1)%7;
                double ridge=std::abs(std::sin(2.3*std::cos(2*pi*i/7)+15*l-10*t));
                g.quad(prev[i],prev[m],next[m],next[i],shade(fill-h<.11?hot:tint,.45+.41*ridge));
            }
            std::copy(next,next+7,prev);
        }
    }
};
} // namespace blade_ink

inline void drawBladeBrush(Model& g,const Session& s){
    const auto& a=s.attack;
    if(a.tool!=Tool::Sword || a.index<1 || a.index>7)return;
    constexpr double impact[]={.56,.89,1.32,1.09,.926,.53,1.416};
    constexpr double duration[]={2.25,2.13,2.82,3.04,2.27,2.22,2.83};
    constexpr int colors[]={dye::Ember,dye::Lamp,dye::Ember,dye::Heat,dye::Heat,dye::Quartz,dye::Glacier};
    int k=a.index-1;
    if(a.age<0 || a.age>=duration[k])return;
    V d=unit(flat(a.direction)),o=a.origin,p=a.target,c=o+Z*1.03,m=p+Z*.51;
    if(length(d)<.9)return;
    blade_ink::Brush b{g,a.age,{cross(d,Z),Z,-d},colors[k],k>=5?dye::Foam:k>=3?dye::Ember:dye::Flare};
    b.coat(s.hand[s.dominant],impact[k],duration[k],k>=5);
    int seed=2791+k;
    switch(a.index){
    case 1:
        b.glyph(o+Z*.11,0,1.976,2.21,7);
        for(int j=0;j<3;j++){
            b.arc(c,.22+.317*j,.93,2.54+j*.56,.484+j*.11,{.06+.11*j,.27*j,-.19+.21*j},1.4,-5.91,1.23-.74*j);
            b.accent(m,.56+.314*j,56,.61*9.1,seed+j*400);
        }
        break;
    case 2:
        b.arc(c,.23,.694,2.13,.32,{-.52,0,.37},1.6,-2.2,-.37);
        b.bolt(o+b.frame.world({.11,1.38,-.55}),p+Z*1.11,.62,.743,.66,.81);
        b.burst(p+Z*.817,.884,1.941,.614,13,1.41);
        b.accent(m,.89,56,9.1,seed);
        break;
    case 3:
        b.glyph(p+Z*.13,0,2.7,4.536,8);
        b.glyph(p+Z*.18,.41,2.23,2.281,5);
        b.arc(c,.244,.937,2.1,.417,{1.2,.24,-.44},-2.1,5.83,1.68);
        b.bolt(p+Z*14,p,1.118,1.079,1.349,.18);
        b.burst(p,1.29,5.3,.953,21,1.37);
        b.accent(m,1.32,174,9.4,seed);
        break;
    case 4:
        b.glyph(o+Z*.09,.18,1.21,1.35,3);
        b.arc(c,.621,.771,1.67,.412,{.06,.1,1.57},1.49,-2.34,-.33);
        b.rift(p);b.burst(p,1.78,3.6,.72,16,.85);
        b.accent(p,1.09,32,4.31,seed);b.accent(m,1.8,95,8.4,seed+400);
        break;
    case 5:
        b.arc(c,.3,.693,1.46,.19,{-.47,.19,-.69},.97,2.12,.761);
        b.bolt(c+b.frame.x*.36,p+Z*.24,.681,.612,.462,.28);
        b.stroke(c,b.frame.combine(blade_ink::yxz({0,0,-.316})),.62,.625,3,-1.38,1.38,2.33,.39,-.14,4.128,0,.61);
        b.burst(p,.913,2.76,.53,11,.92);b.accent(m,.926,57,8.39,seed);
        break;
    case 6:
        b.arc(c,.196,.874,2.48,.53,{-.05,0,.611},1.63,-3.69,.2);
        b.arc(c,.657,.895,3.08,.61,{.06,.08,-.726},-1.49,3.306,-.433);
        b.glyph(p+Z*.071,.97,1.18,2.46,6);
        for(int j=0;j<2;j++)b.accent(m,.53+.431*j,43,4.26,seed+j*400,true);
        break;
    case 7:
        b.glyph(o+Z*.076,0,1.672,1.48,6);
        b.arc(c,1.03,1.117,2.87,.552,{.517,.41,.32},1.84,-3.781,-.654);
        for(int i=0;i<5;i++){
            V q=o+d*(1.59+.73*i);
            b.bolt(q,q+b.frame.world({.31,1.42,-.23}),1.41+i*.077,.512,.19,.26);
            b.accent(q,1.416+i*.077,24,4.21,seed+i*400,true);
        }
        break;
    }
}
} // namespace ain::play
