#pragma once
#include "Armour.h"
namespace ain::wear {
// The tracked palms and camera are device observations. This constraint acts
// on articulated third-person clip poses before hand/weapon composition only.
inline V rotate(V x,V normal,double radians){
    if(std::abs(radians)<1.e-9||length(normal)<1.e-8)return x;
    normal=unit(normal);
    return x*std::cos(radians)+cross(normal,x)*std::sin(radians)+normal*(dot(normal,x)*(1.-std::cos(radians)));
}
inline double opened(V a,V b){
    return std::atan2(length(cross(a,b)),dot(a,b));
}
inline void articulate(BodyPose& p,Harness set){
    if(set.layer==Layer::Cloth)return;
    double raise=0,ceiling=1.;
    for(int j:{0,1}){
        auto a=p.knee[j]-p.thigh[j],b=p.ankle[j]-p.knee[j];
        double theta=limit(set,Joint::Knee,opened(a,b));
        double d=length(a),e=length(b);
        V span=p.thigh[j]-p.ankle[j];
        if(span.z<=.1)continue;
        auto height=[&](double sq){return std::sqrt(std::max(0.,sq-dot(span,span)+span.z*span.z))-span.z;};
        raise=std::max(raise,height(d*d+e*e+2.*d*e*std::cos(theta)));
        ceiling=std::min(ceiling,height((d+e)*(d+e)));
    }
    double dz=std::clamp(raise,0.,std::max(0.,ceiling));
    for(auto v:{&p.hip,&p.waist,&p.ribs,&p.neck,&p.head,&p.crown,&p.eyes})v->z+=dz;
    for(int j:{0,1}){
        auto upper=p.elbow[j]-p.shoulder[j],lower=p.wrist[j]-p.elbow[j];
        double s=opened(-p.chest.z,upper),e=opened(upper,lower);
        V axle=cross(-p.chest.z,upper),swivel=cross(upper,lower);
        auto shift=[&](V v){return rotate(v,axle,limit(set,Joint::Shoulder,s)-s);};
        auto fore=[&](V v){return shift(rotate(v,swivel,limit(set,Joint::Elbow,e)-e));};
        p.shoulder[j].z+=dz;
        p.elbow[j]=p.shoulder[j]+shift(upper);
        p.wrist[j]=p.elbow[j]+fore(lower);
        p.fingers[j]=fore(p.fingers[j]);p.palm[j]=fore(p.palm[j]);
        V a=p.knee[j]-p.thigh[j],b=p.ankle[j]-p.knee[j];
        p.thigh[j].z+=dz;
        if(dz>1.e-7){
            V u=p.ankle[j]-p.thigh[j];
            double d=std::max(.0001,length(u)),x=(dot(a,a)-dot(b,b)+d*d)*.5/d;
            V dir=unit(u),pole=unit(a-dir*dot(dir,a));
            if(length(pole)<.9)pole=unit(cross(dir,p.pelvis.x));
            p.knee[j]=p.thigh[j]+dir*x+pole*std::sqrt(std::max(0.,dot(a,a)-x*x));
        }
        a=p.knee[j]-p.thigh[j];b=p.ankle[j]-p.knee[j];
        double knee=opened(a,b),remainder=limit(set,Joint::Knee,knee)-knee;
        if(remainder<-.00001&&p.ankle[j].z>p.thigh[j].z-.1){
            V foot=p.toe[j]-p.ankle[j],hinge=cross(a,b);
            p.ankle[j]=p.knee[j]+rotate(b,hinge,remainder);
            p.toe[j]=p.ankle[j]+rotate(foot,hinge,remainder);
        }
    }
}
struct PlayerDress {
    bool enabled=false;
    Harness kit{};
    Cloth solver;
    V wind{};
    double rain=0.,floorZ=0.,last=-1.;
    int wearer=-1;
    bool place(Mesh& dest,const BodyPose& src,int variant,double now,bool detailed,const Basis* soles=nullptr){
        if(!enabled)return false;
        bool lady=variant==1;
        if(variant!=wearer||last<0||now<last||now-last>.16){
            auto draft=Tailoring::fitted(lady);
            if(!soles){
                draft.waistX=std::max(draft.waistX,length(src.thigh[0]-src.thigh[1])*.53+.063);
                draft.waistY+=.019;
                draft.back+=.027;draft.front+=.022;
            }
            if(!solver.cut(draft))return false;
            last=now-Cloth::dt;wearer=variant;
        }
        auto cage=Support::forPose(src,lady,kit,floorZ);
        solver.advance(cage,std::max(0.,now-last),wind,rain);
        if(!solver.ready)solver.step(cage,wind,rain);
        last=now;
        if(soles){
            // The fitted travelers already include the cloth underlayer and
            // ankle pivots. Cut and dress their own body rather than padding it.
            Tailor cut(dest,src,solver,kit,detailed);cut.floorZ=floorZ;
            cut.poseSoles=true;
            for(int j:{0,1})cut.footFrames[j]=soles[j];
            cut.clothes();
            Armour plates(dest,src,solver,kit,detailed);plates.make();
            return true;
        }
        BodyPose visual=src;
        for(int j:{0,1}){
            // Existing residents store the ankle joint high inside the boot.
            // Move its visual sole to the source toe without moving the pose.
            auto fwd=unit(src.toe[j]-src.ankle[j]);
            auto up=unit(src.knee[j]-src.ankle[j]);
            auto axis=unit(fwd-up*dot(fwd,up));
            if(length(axis)<.81)axis=src.pelvis.y;
            visual.ankle[j]=src.ankle[j]-up*(.071*src.scale);
            visual.toe[j]=visual.ankle[j]+axis*(.11*src.scale);
        }
        Tailor t(dest,visual,solver,kit,detailed);t.floorZ=floorZ;
        t.tool.pad(visual.hip,visual.pelvis,solver.pattern.cut.waistX,.115,.126,t.dye.pants,.88,16);
        t.strap(visual.neck-visual.chest.z*.066,visual.head,visual.chest.x,.05,.002,t.dye.lining);
        for(int j:{0,1}){
            auto a=visual.thigh[j],k=visual.knee[j],p=visual.ankle[j];
            auto frame0=frame(k-a,visual.pelvis.x);
            t.patch(15,7,t.dye.pants,[&](double u,double v){
                double r=average(.085,.055,v)+.004*std::sin(2*pi*v);
                return between(a,k,v)+frame0.world(play::radial(u*tau))*(r*visual.scale);
            },true);
            t.tool.pad(k,frame0,.057,.058,.061,t.dye.pants,.97,12);
            t.strap(k,between(k,p,.804),visual.pelvis.x,.047,.006,t.dye.pants);
            t.strap(visual.shoulder[j],between(visual.neck,visual.shoulder[j],.32),
                    visual.chest.y,.061,.011,t.dye.shell);
        }
        t.clothes();
        Armour plates(dest,visual,solver,kit,detailed);plates.make();
        return true;
    }
};
}
