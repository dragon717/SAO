#pragma once
#include "PairSolver.h"
namespace rehearsal {
inline PairGoal collectReference(const BodyAsset& mesh,const Shelf& bank,int id,double u){
    auto& r=mesh.rest;
    bool block=id==9,cast=id==17;
    auto which=id==16?Source::Strike:block?Source::Block:cast?Source::Cast:Source::Spin;
    if(cast){
        // Accelerate through the windup and recoil. Preserve the instant at
        // which the tip contact constrains both hands.
        V timing=curve(u,{{0.,{0,0,0}},{.169,{.223,0,0}},{.334,{.372,0,0}},
            {.461,{.465,0,0}},{.52,{.521,0,0}},{.649,{.739,0,0}},{.762,{.817,0,0}},{1.,{1,0,0}}});
        u=.74*timing.x+.26*u;
    }
    double q=block?hump(.084,.39,.613,.953,u):ramp(.0,1.,u);
    if(!block)q=mix(u,q,.18);
    auto f=bank.read(which,q);
    auto pt=[&](int i){return f.point(i);};
    V centre=.5*(pt(55)+pt(60)),T=.5*(bank.tpose[55].p+bank.tpose[60].p);
    double legScale=r.stand()/T.z;
    Frame p;
    Q pelvis=f.rotated[0],upper=f.rotated[3],head=f.rotated[5];
    V targetHip=(centre-flat(T))*legScale;
    V socket[2],feet[2];
    for(int j:{0,1}){
        int b=j?55:60;auto& l=p.legs[j];const auto& a=r.side[j];
        V toe=pt(b+4)*legScale;
        V ref={a.toe.x,a.toe.y+.033,r.floor};
        Q step=f.rotated[b+2];
        auto foot=Xform::anchor(ref,toe,step);
        double low=20.;
        for(auto k:mesh.feet[j])low=std::min(low,foot(rgbpos(mesh.raw.points[k])).z);
        double clearance=std::max(0.,std::min(toe.z,(pt(b+2).z-.067)*legScale)-.006);
        foot.p.z+=clearance-low;l.foot=foot;l.planted=clearance<.001;
        feet[j]=l.foot(a.ankle);
        socket[j]=pelvis(a.hip-r.hip);
        auto diff=flat(targetHip+socket[j]-feet[j]);auto len=a.length()-.0014;
        targetHip.z=std::min(targetHip.z,feet[j].z-socket[j].z+std::sqrt(std::max(.001,len*len-dot(diff,diff))));
    }
    torso(r,p,targetHip,pelvis,upper,head);
    PairGoal arms;
    V handCenter[2];
    for(int j:{0,1}){
        auto& leg=p.legs[j];auto& arm=p.arms[j];auto& a=r.side[j];
        int b=j?55:60,shoulder=j?8:32;double side=sign(j);
        V x=targetHip+socket[j];
        V pole=pt(b+1)-(pt(b+2)+pt(b))*.5;
        V desired=unit(f.rotated[b].y()*.88+unit(pole)*.35);
        leg.chain=solve(x,feet[j],a.thigh,a.shin,desired,2.*deg,144.*deg);
        orientLeg(leg,a,safe(cross(feet[j]-x,desired),pelvis.x()));
        leg.foot.p=leg.foot.p+leg.chain.b-feet[j];
        V origin=p.chest(a.collar),rest=p.chest(a.arm);
        V clav=unit(pt(shoulder)-pt(shoulder-1));
        double scale=a.reach()/(length(pt(shoulder+1)-pt(shoulder))+length(pt(shoulder+2)-pt(shoulder+1)));
        V clavTarget=origin+clav*length(a.arm-a.collar);
        V s=mix(rest,clavTarget,.887);
        arm.collar=Xform::anchor(a.collar,origin,Q::swing(rest-origin,s-origin)*p.chest.r);
        arm.chain.a=s;
        arms.upper[j]=unit(pt(shoulder+1)-pt(shoulder));
        arms.lower[j]=unit(pt(shoulder+2)-pt(shoulder+1));
        Q hand=f.rotated[shoulder+2];arms.palm[j]=hand;

        handCenter[j]=s+scale*(pt(shoulder+2)-pt(shoulder))+
            hand({side*.0343*a.handScale,0.,-.0125*a.handScale-.0123});

    }
    V shaft=unit(arms.palm[0]({-.185,1,0})+arms.palm[1]({.185,1,0}));
    V center=(handCenter[0]+handCenter[1])*.5;
    V difference=unit(handCenter[1]-handCenter[0]);
    if(dot(shaft,difference)>.05)shaft=unit(mix(shaft,difference,.25));
    double half=.047*(r.female?1.:1.078);
    // Keep the blade above the floor at the impact, and make room for the head.
    if(shaft.z<0&&center.z+shaft.z*1.13<.025){
        double z=clamp((.025-center.z)/1.13,-.99,0.);
        shaft=unit(flat(shaft))*std::sqrt(1.-z*z)+Z*z;
    }
    if(cast){
        double land=hump(.478,.52,.607,.691,u);
        double push=hump(.465,.514,.622,.722,u);
        V normal=safe(flat(shaft),Y);
        center.z=mix(center.z,.263*legScale,push);
        double pitch=std::asin(clamp((.00185-center.z)/(1.039+half),-.91,.91));
        V actual=normal*std::cos(pitch)+Z*std::sin(pitch);
        shaft=safe(mix(shaft,actual,push),shaft);
        arms.contact=land*land*land;
    }else if(block){
        double check=bell(u,.495,.052);
        center=center-Y*(.082*check)-Z*(.039*check);
    }
    arms.middle=center;arms.axis=shaft;arms.separation=half;
    if(block)p.face.focus=.51;
    else p.face.focus=.59*hump(.05,.13,.84,.965,u);
    p.face.close=.89*hump(.75,.786,.799,.835,u);
    Scene s;s.id=id;s.rig=p;s.phase=u;s.time=u*score[id-1].frames/60.;

    s.track=cast?V{.03,.23,0}:block?V{}:Y*(3.162*legScale*q);
    s.hit=cast?hump(.493,.507,.545,.659,u):block?bell(u,.495,.052):0.;
    arms.take=s;return arms;
}
inline vector<Scene> fitSequence(const BodyAsset& mesh,const Shelf& bank,int id){
    int count=score[id-1].frames;
    vector<PairGoal> samples;
    for(int i=0;i<count;i++)samples.push_back(collectReference(mesh,bank,id,i/double(count-1)));
    vector<PairMatch::State> states(count);
    vector<Scene> solved(count);
    for(int pass=0;pass<5;++pass){
        for(int step=0;step<count;++step){
            int n=pass%2?count-1-step:step;
            bool prev=n>0,next=pass>0&&n<count-1;
            if(!pass&&prev)states[n]=states[n-1];
            solved[n]=PairMatch{mesh.rest,samples[n]}.fit(states[n],pass==0?19:8,
               prev?&solved[n-1]:nullptr,next?&solved[n+1]:nullptr,
               prev?&states[n-1]:nullptr,next?&states[n+1]:nullptr,pass==0?.82:1.7);
        }
    }
    return solved;
}
inline Scene humanReference(const BodyAsset& mesh,const Shelf& bank,int id,double u){
    static std::map<int,vector<Scene>> cache;
    auto& series=cache[id*2+mesh.rest.female];
    if(series.empty())series=fitSequence(mesh,bank,id);
    return series.at(size_t(std::lround(clamp(u)*(series.size()-1))));
}
}
