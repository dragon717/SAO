#pragma once
#include "BladeWork.h"
namespace rehearsal {
inline Scene actScene(const BodyAsset& mesh,const Intent& c,int id,double u){
    Scene s;s.id=id;s.phase=u;s.time=u*(score[id-1].frames-1)/60.;s.rig=solveBody(mesh,c);
    return s;
}
inline Scene footwork(const BodyAsset& mesh,int id,double u){
    Intent c;const double t=u*(score[id-1].frames-1)/60.;
    if(id==11){
        double shock=bell(u,.218,.059),flinch=hump(.144,.264,.281,.512,u),brace=hump(.202,.414,.55,.875,u);
        double retreat=ramp(.18,.59,u);
        stance(c,1.,1,.118);
        stepAlong(c.feet[0],ramp(.196,.402,u),-.395,.098);
        stepAlong(c.feet[1],ramp(.44,.641,u),-.308,.091);
        c.travel={.033-.083*brace,-.364*retreat-.071*flinch,-.063-.131*brace+.028*flinch};
        c.chest=Q::orient(-.222+.428*flinch-.164*brace,-.107+.55*flinch-.216*brace,.124*flinch);
        c.pelvis=Q::orient(-.077+.146*flinch,-.056-.11*brace);
        c.head=Q::orient(.12-.31*shock,-.059+.363*bell(u,.273,.081)-.259*brace,-.091*flinch);
        for(int j:{0,1}){
            auto& a=c.arms[j];double signum=sign(j);
            V p=curve(u,{{0,{.075,-.42,.69}},{.13,{.026,-.33,.644}},{.311,{1.155,.143,.854}},
                 {.441,{1.063,-.266,.895}},{.691,{.061,-.117,.63}},{1,{.095,-.327,.686}}});
            arc(a,j,p.x+signum*.135,p.y+.148*signum*shock,p.z,.648,-.27*flinch,.11);
            a.fingers.amount=.57-.43*flinch;a.fingers.spread=.79*flinch;
        }
        c.face.close=hump(.147,.188,.262,.369,u);c.face.talk=.28*shock;c.face.focus=brace*.74;
        Scene s=actScene(mesh,c,id,u);s.hit=shock;s.track=-Y*(.26*ramp(.182,.719,u));return s;
    }
    if(id==51){
        constexpr double total=2.862;
        const double pivot[4]={ramp(.104,.341,u),ramp(.348,.581,u),ramp(.574,.866,u),0.};
        const double angles[]={1.349,2.618,total,total};
        const double hip=.419*ramp(.122,.324,u)+1.039*ramp(.256,.519,u)+1.404*ramp(.453,.846,u);
        const double trunk=1.296*ramp(.078,.465,u)+1.566*ramp(.359,.782,u);
        const double glance=1.351*ramp(.028,.349,u)+1.586*ramp(.291,.715,u)-.075*ramp(.721,.956,u);
        V d{},support[2]{};
        double pressure[2]{};
        for(int j:{0,1}){
            double k=sign(j);
            double yaw=0;
            auto& ft=c.feet[j];
            V start{k*.146,k*.011,0};
            for(int i=1-j;i<=3;i+=2){
                double f=pivot[i],load=std::sin(f*pi);
                yaw=mix(yaw,angles[i],f);pressure[j]+=load;
                start=Q::orient(yaw)(V{k*(.146+.072*load),k*.011,.077*load});
                ft.pitch-=.26*std::sin(pi*f*2.)*load;
            }
            ft.yaw=yaw+k*.072;ft.open=.426*(hip-yaw)+k*.09;ft.center=start;ft.held=pressure[j]<1.e-6;support[j]=flat(start);
            auto& a=c.arms[j];double lag=k*std::sin(twopi*(u-.07))*hump(.072,.297,.683,.944,u);
            a.goal={k*(.171+.091*std::abs(lag)),.203-.269*lag,-.873+.111*lag};
            a.pole={k*.37,-1,-.42};a.twist=.095;a.fingers.amount=.276;
        }
        d=mix(support[0],support[1],.5+.28*(pressure[0]-pressure[1]));
        c.travel=d+Z*(-.024-.057*hump(.083,.266,.732,.972,u));
        c.pelvis=Q::orient(hip,-.02);c.chest=Q::orient(trunk,-.043-.089*hump(.088,.32,.624,.948,u));
        c.head=Q::orient(glance,-.054);face(c,t,id);
        return actScene(mesh,c,id,u);
    }
    if(id==52){
        // Intentionally let the final left strike take the momentum. The right
        // leg gets one short recovery step before the arms have settled.
        constexpr double end=.484375;
        double a=u/end,run=2.*std::min(a,1.);
        gait(c,run/4.,6);
        double goal=2.*1.435;
        double b=ramp(.358,.48,u);
        c.chest=mix(c.chest,Q::orient(-.138,-.232),b*.45);
        if(u>end){
            double s=u-end,D=.178;
            double t0=clamp(s/D);
            double distance=goal+(goal/end)*D*(t0-t0*t0+t0*t0*t0/3.);
            double decel=hump(end,.56,.585,.756,u),stop=ramp(end,.68,u),balance=ramp(.7,.965,u);
            auto& l=c.feet[0];auto& r=c.feet[1];
            l.pitch=mix(l.pitch,0.,ramp(end,.533,u));l.held=true;
            double step=ramp(end,.62,u);
            r.center=mix(r.center,V{.155,goal+.555,0},step)+Z*(.039*std::sin(step*pi));
            r.pitch=mix(r.pitch,0.,step)+.302*bell(u,.588,.018);r.held=step>=.999999;
            double settle=ramp(.667,.814,u);
            l.center=mix(l.center,V{-.158,goal+.149,0},settle)+Z*(.066*std::sin(pi*settle));
            l.held=settle<=1.e-6||settle>=1.-1.e-6;
            c.travel={mix(c.travel.x,.042,stop)-.036*balance,distance+.026*decel-.035*balance,
                      mix(c.travel.z,-.083,stop)-.145*decel+.057*balance};
            c.pelvis=mix(c.pelvis,Q::orient(-.162,-.087*decel),ramp(end,.623,u));
            c.chest=mix(c.chest,Q::orient(-.31,-.049-.38*decel,.055*decel),ramp(end,.594,u));
            c.head=mix(c.head,Q::orient(-.019,-.023-.184*decel),ramp(end,.563,u));
            for(int j:{0,1}){
                auto& a0=c.arms[j];double k=sign(j);
                double spread=hump(end,.598,.65,.91,u);
                V dest=j?V{.55,-.164,-.758}:V{-.559,.594,-.398};
                a0.goal=mix(a0.goal,dest,ramp(end,.604,u));
                a0.goal=mix(a0.goal,{k*.169,.171,-.91},ramp(.634,.958,u));
                a0.pole=mix(a0.pole,{k*.499,-1.,-.33},ramp(end,.627,u));
                a0.fingers.amount=mix(.675,.237,stop);a0.fingers.spread=.72*spread;
            }
        }
        face(c,t,id);Scene s=actScene(mesh,c,id,u);s.track=Y*c.travel.y;return s;
    }
    if(id==44){
        const double left=bell(u,.307,.057),right=bell(u,.553,.069),reset=bell(u,.414,.068);
        double advance=hump(.14,.338,.688,.93,u);
        stance(c,1.,0,.178);stepAlong(c.feet[0],advance,.186,.046);
        c.travel={-.043*left+.045*right,.11*advance+.049*right,-.102-.056*reset+.027*left};
        double yaw=.188+.44*left-.852*right+.136*reset;
        c.pelvis=Q::orient(.163+.31*bell(u,.269,.065)-.628*bell(u,.51,.081),-.078);
        c.chest=Q::orient(yaw,-.126-.105*left-.154*right,.07*(right-left));
        c.head=Q::orient(.057+.116*left-.172*right,-.092);
        for(int j:{0,1}){
            auto& a=c.arms[j];double k=sign(j),impact=j?right:left;
            double guard=.569-.085*(j?left:right);
            double az=-.239+k*-.147;
            arc(a,j,mix(az,-k*yaw-.133,impact),mix(.328,.268,impact),mix(guard,.995,impact),
                .284+.605*impact,.035-.788*impact,.024);
            a.protract=.028*impact;a.raise=.013*impact;equip(a,Item::Fist);a.fingers.amount=.866+.134*impact;
        }
        c.face.focus=.61;c.face.talk=.22*(left+right);
        Scene s=actScene(mesh,c,id,u);s.hit=std::max(left,right);return s;
    }
    throw std::runtime_error("unknown footwork");
}
inline void addBox(Scene& s){
    const auto& l=s.rig.arms[0].hand;const auto& r=s.rig.arms[1].hand;
    V x=unit(r.grasp-l.grasp);
    V y=unit(cross(Z,x)),z=cross(x,y);
    s.props[0]={Thing::Box,2,{.5*(r.grasp+l.grasp),x,y,z},.5*length(l.grasp-r.grasp),0.,0.};
}
inline void cargo(Shapes& g,const Scene& s,const Prop& o){
    const auto& t=o.t;
    double w=o.size-.041,depth=.115,half=.105;
    g.box(t,{w*2.,depth*2.,half*2.},.431);
    for(double k:{-1.,1.}){
        for(int n=-1;n<=1;n++)g.box(t.offset(0,k*(depth+.002),.066*n),{2*w-.002,.006,.064},.507);
        for(int j:{0,1}){
            auto grip=tool(s.rig.arms[j].hand);
            V p=grip.at(0,0,k*.057);
            g.line(t.at(sign(j)*w,dot(t.y,p-t.p),dot(t.z,p-t.p)),p,.008,.84);
            if(k>0.)g.handle(grip,-.057,.057,.0104);
            for(double e:{-1.,1.})g.box(t.offset(sign(j)*(w-.011),0,e*(half-.009)),{.019,2*depth+.013,.024},.631);
        }
        g.box(t.offset(0,0,k*(half-.007)),{w*2+.01,depth*2+.014,.015},.694);
        g.box(t.offset(k*w*.674,0,0),{.015,depth*2+.015,half*2+.008},.27);
    }
    g.box(t.offset(0,depth+.009,.027),{.041,.011,.056},.84);
    g.line(t.at(0,depth+.014,.022),t.at(0,depth+.019,.022),.008,.32);
}
}
