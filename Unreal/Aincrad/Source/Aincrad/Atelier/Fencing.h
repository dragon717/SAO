#pragma once
#include "People/Resident.h"
namespace ain::atelier {
inline double fenceDuration(int move){
    constexpr double seconds[]={3.1,4.35,3.35,4.05,3.95,3.4,4.18,3.86,3.12};
    return seconds[std::clamp(move,0,8)];
}
// One cycle returns to the common guard. Angles are radians in the actor frame.
inline people::BodyPose fence(people::Cast&,int sex,int move,double u,V base,double yaw){
    using namespace ain::play;
    people::BodyPose p;
    const double s=sex?.95:1.;u=sat(u);p.scale=s;p.phase=u;
    auto ramp=[&](double a,double b){return smooth((u-a)/(b-a));};
    double load=ramp(.04,.30),release=ramp(.32,.56),rest=ramp(.70,.98);
    if(move==8)release=ramp(.405,.50);
    if(move==3)release=ramp(.45,.62);
    if(move==7)release=ramp(.39,.65);
    double active=load-rest,hit=release-rest,coil=load-release;
    double az=.12,el=-.52,bend=.71,roll=1.28,twist=0,lean=.055,drop=.035;
    double jump=0,travel=.22,spin=0;
    auto pose=[&](double a,double b,double d,double e,double g,double h,double k,double l){
        az+=(a-az)*coil+(b-az)*hit;el+=(d-el)*coil+(e-el)*hit;
        bend+=(g-bend)*coil+(h-bend)*hit;roll+=(k-roll)*coil+(l-roll)*hit;
    };
    twist=.43*coil-.53*hit;lean+=.23*hit;drop+=.045*coil+.10*hit;
    switch(move){
    case 1:{
        double t=ramp(.35,.65);spin=2*pi*t;
        pose(.61,.74,-.12,-.23,.68,.46,1.1,.56);
        el+=.24*std::sin(6*pi*t);twist=.35*coil-.26*hit;
        jump=.31*4*t*(1-t);travel=.08;break;}
    case 2:
        pose(.18,-.082,-.71,.055,1.02,.48,1.31,.07);
        twist=.51*coil-.68*hit;lean+=.16*hit;travel=.39;drop+=.044*hit;break;
    case 3:{
        double t=std::clamp((u-.31)/.31,0.,1.);
        jump=.52*4*t*(1-t);pose(.03,-.14,1.05,-.96,.65,.48,1.55,.46);
        drop+=.09*active-.17*std::sin(pi*t);twist*=.44;lean+=.14*hit;break;}
    case 4:
        pose(.11,-.12,1.19,-1.025,.85,.56,1.47,.39);
        drop+=.10*hit;lean+=.24*hit;twist*=.36;travel=.15;break;
    case 5:
        pose(.67,-.73,.39,-.96,.71,.54,1.26,.50);
        twist*=1.26;drop+=.063*hit;break;
    case 6:{
        double back=ramp(.53,.715)-rest;
        pose(.49,-.63,-.51,.30,.67,.52,.82,1.17);
        az+=1.19*back;el-=.77*back;twist+=.93*back;roll-=.64*back;break;}
    case 7:
        pose(.35,-.29,-1.02,.63,.89,.48,.68,1.25);
        drop+=.10*coil-.09*hit;lean-=.31*hit;twist*=.67;break;
    case 8:
        pose(-.72,.84,-.56,.05,.98,.45,.86,.58);
        twist=-.56*coil+.49*hit;travel=.33;drop+=.042*coil;break;
    default:pose(.40,-.63,.42,-.42,.69,.47,1.23,.78);break;
    }
    double step=ramp(.24,.48)-ramp(.72,.94);
    double bodyYaw=yaw+spin;
    const double lift=.052*std::sin(pi*step);
    p.pelvis=axes(bodyYaw+twist*.34);p.chest=axes(bodyYaw+twist,-lean);
    p.skull=axes(bodyYaw+twist*.18,-.04-.11*hit);
    V originAt=base+Z*(s*jump);
    V center=originAt+heading(yaw)*((travel*.52*hit-.055*coil)*s);
    double height=.938-drop;
    for(int j=0;j<2;j++){
        double side=j?1.:-1.;
        p.ankle[j]=originAt+turn({side*.175,side*.128+(j?travel*step:0.),.087+(j?lift:0.)},bodyYaw)*s;

        p.thigh[j]=center+p.pelvis.x*(side*.091*s);
        V delta=flat(p.thigh[j]-p.ankle[j])/s;
        height=std::min(height,.087+std::sqrt(std::max(0.,.848*.848-dot(delta,delta))));
    }
    p.hip=center+Z*(s*height);p.waist=p.hip+p.chest.z*(.152*s);
    p.ribs=p.hip+p.chest.z*(.337*s);p.neck=p.hip+p.chest.z*(.524*s);
    p.head=p.neck+p.skull.z*(.096*s);p.eyes=p.head+p.skull.world({0,.069,.081})*s;
    p.crown=p.eyes+p.skull.world({0,-.08,.106})*s;
    for(int j=0;j<2;j++){
        double side=j?1.:-1.;
        p.thigh[j]=p.thigh[j]+Z*(height*s);
        // Match the last in Outfit. Lateral shin inclination tilts the sole,
        // so compensate the lowest point, then solve the two rigid leg bones again.
        const V boot=heading(bodyYaw+side*.20),anchor=p.ankle[j];
        for(int pass=0;pass<4;pass++){
            V leg=p.ankle[j]-p.thigh[j],line=unit(leg);
            double len=length(leg)/s,k=(len*len+.435*.435-.425*.425)/(2*len);
            p.knee[j]=p.thigh[j]+(line*k+unit(boot-line*dot(boot,line))*std::sqrt(std::max(0.,.435*.435-k*k)))*s;
            V shin=unit(p.knee[j]-p.ankle[j]);
            p.toe[j]=p.ankle[j]+(boot*.188-shin*.076)*s;
            if(pass==3)break;
            V across=unit(cross(boot,shin)),vertical=cross(across,boot);
            p.ankle[j]=anchor+Z*((.087*(vertical.z-1)+.061*std::abs(across.z))*s);
        }
        p.shoulder[j]=p.neck+p.chest.world({side*.189,0,-.048})*s;
        double a=j?az:-.44-.71*active,b=j?el:-.65+.32*coil-.10*hit;
        double flex=j?bend:.76-.24*active,r=j?roll:1.25-.54*active;
        if(!j&&move==1){a=-.86;b=-.35-.22*std::sin(6*pi*ramp(.35,.65));a=-.44+(a+.44)*active;b=-.65+(b+.65)*active;}
        if(!j&&move==6){
            double answer=ramp(.46,.68)-rest;
            a+=1.25*answer;b+=.95*answer;r+=.41*answer;
        }
        if(!j&&move==4){a+=.71*active;b+=1.25*coil-.21*hit;r+=.42*coil-.30*hit;}
        if(!j&&move==7){a+=.46*active;b+=.87*hit;}
        Basis arm=axes(bodyYaw+twist*.49+a,b);
        V out=arm.x*side,up=arm.z;
        V poleArm=out*std::cos(.44)-up*std::sin(.44);
        V upper=arm.y*std::cos(flex)+poleArm*std::sin(flex);
        V fore=arm.y*std::cos(flex)-poleArm*std::sin(flex);
        V radialDir=(arm.y*std::sin(flex)+poleArm*std::cos(flex))*std::cos(r)
                   +(out*std::sin(.44)+up*std::cos(.44))*std::sin(r);
        p.elbow[j]=p.shoulder[j]+upper*(.305*s);p.wrist[j]=p.elbow[j]+fore*(.261*s);
        double deviation=.37;
        p.fingers[j]=fore*std::cos(deviation)-radialDir*std::sin(deviation);
        p.palm[j]=cross(fore,radialDir)*(-side);
    }
    return p;
}
}
