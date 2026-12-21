#pragma once
#include "BodyAsset.h"
namespace rehearsal {
enum class Item : uint8_t { None,Blade,GreatSword,Staff,Shield,Apple,Crate,Gem,Fist,Plant };
struct Fingers {
    // Free fingers close toward the palm. Loaded fingers have an additional
    // cylindrical or spherical contact constraint before surface skinning.
    double amount=.16,match=0,spread=.2,point=0;
    Item item=Item::None;
    double slant=0.,radius=.012;
    bool rod()const{
        return item==Item::Blade||item==Item::GreatSword||item==Item::Staff||item==Item::Shield||item==Item::Crate;
    }
};
struct ArmAim{
    V goal{},pole{};
    double twist=0,flex=0,ulnar=0,aim=0;
    V shaft{0,0,1};
    Fingers fingers{};
    double world=0;V worldWrist{},worldPole{};
    double raise=0,protract=0;
};
struct FootAim{
    V center;
    double yaw=0,pitch=0,bank=0;
    double open=.115;
    bool held=true;
};
struct Intent{
    V travel{};           // pelvis relative to anatomical standing height
    Q pelvis{},chest{},head{};
    ArmAim arms[2];
    FootAim feet[2];
    PoseWeight face;
    double rootYaw=0;
    double kneel=0;
    Intent(){
        for(int j:{0,1}){
            int k=sign(j);
            feet[j].center={k*.105,k*.019,0.};
            feet[j].yaw=k*.095;
            arms[j].goal={k*.116,.15,-.945};
            arms[j].pole={k*.625,-.874,-.45};
            arms[j].twist=-.08;
        }
    }
};
struct Hand{
    V wrist{},frameF{},thumb{},down{},grasp{},axis{},edge{};
    Q attitude{};
    Fingers fingers{};
    V at(double forward,double radial,double palmar)const{
        return wrist+frameF*forward+thumb*radial+down*palmar;
    }
    V basis(V a)const{return frameF*a.x+thumb*a.y+down*a.z;}
};
struct Arm{
    Two chain;
    Q upper{},fore{},elbow{},proximal{},distal{};
    Xform collar;
    Hand hand;
    double flex=0,ulnar=0,twist=0;
    V flexAxis{};
};
struct Leg{
    Two chain;
    Xform foot;
    Q thigh{},shin{},knee{};
    bool planted=false;
};
struct Frame{
    Xform root,abdomen,ribs,chest,neck,head;
    Arm arms[2];
    Leg legs[2];
    PoseWeight face;
    V pelvis{},sternum{},nape{},skull{},mouth{},sight{};
    V facing()const{return chest.r(Y);}
};
inline Q upLeg(V d,V across){
    V z=-unit(d),x=safe(reject(across,z),orthogonal(z));
    return Q::basis(x,cross(z,x),z);
}
inline Q limbBasis(V axis,V normal,int side){
    V x=unit(axis)*sign(side),z=safe(reject(normal,x),orthogonal(x));
    return Q::basis(x,cross(z,x),z);
}
inline Q armRef(const RestSide& a,int j){return limbBasis(a.elbow-a.arm,Z,j);}
inline Q foreRef(const RestSide& a,int j){return limbBasis(a.wrist-a.elbow,Z,j);}
inline Xform footTransform(const BodyAsset& skin,int j,const FootAim& c){
    const auto& a=skin.rest.side[j];
    Q q=Q::orient(c.yaw,c.pitch,c.bank);
    // The forefoot or heel is the pivot while rising onto toes or landing.
    double pivot=.074*ramp(0.,.72,-c.pitch)-.061*ramp(0.,.5,c.pitch);
    V contact{a.ankle.x,pivot,skin.rest.floor};
    V placed=c.center+Q::orient(c.yaw)(Y*pivot);
    auto f=Xform::anchor(contact,placed,q);
    double minZ=10.;
    for(auto id:skin.feet[j])minZ=std::min(minZ,f(rgbpos(skin.raw.points[id])).z);
    f.p.z+=c.center.z-minZ;
    return f;
}
inline void torso(const Rest& r,Frame& p,V hip,Q rp,Q rc,Q rh){
    p.pelvis=hip;
    p.root=Xform::anchor(r.hip,hip,rp);
    auto m=mix(r.hip,r.waist,.52);
    p.abdomen=Xform::anchor(m,p.root(m),mix(rp,rc,.36));
    p.ribs=Xform::anchor(r.waist,p.abdomen(r.waist),mix(rp,rc,.73));
    p.chest=Xform::anchor(r.chest,p.ribs(r.chest),rc);
    p.nape=p.chest(r.neck);p.sternum=p.chest(r.chest);
    p.neck=Xform::anchor(r.neck,p.nape,mix(rc,rh,.52));
    p.skull=p.neck(r.head);p.head=Xform::anchor(r.head,p.skull,rh);
    p.mouth=p.head({0.,r.female?.066:.070,r.female?1.354:1.397});
    p.sight=p.head({0.,.057,r.female?1.405:1.449});
}
inline void orientLeg(Leg& leg,const RestSide& r,V transverse){
    auto& t=leg.chain;
    leg.thigh=upLeg(t.m-t.a,transverse)*upLeg(r.knee-r.hip,X).inverse();
    leg.shin=upLeg(t.b-t.m,transverse)*upLeg(r.ankle-r.knee,X).inverse();
    leg.knee=mix(leg.thigh,leg.shin,.49);
}
inline Frame basePose(const BodyAsset& mesh,const Intent& ctrl){
    auto& r=mesh.rest;Frame pose;pose.face=ctrl.face;
    V hip=ctrl.travel+Z*r.stand()+flat(r.hip);
    V sockets[2],targets[2];
    double top=hip.z;
    for(int j:{0,1}){
        auto& f=ctrl.feet[j];auto& a=r.side[j];Leg& leg=pose.legs[j];
        leg.planted=f.held;
        leg.foot=footTransform(mesh,j,f);
        targets[j]=leg.foot(a.ankle);
        sockets[j]=ctrl.pelvis(a.hip-r.hip);
        V planar=flat(hip+sockets[j]-targets[j]);
        double reach=a.length()-.0008;
        if(f.held)top=std::min(top,targets[j].z-sockets[j].z+std::sqrt(std::max(0.,reach*reach-dot(planar,planar))));
    }
    hip.z=top;torso(r,pose,hip,ctrl.pelvis,ctrl.chest,ctrl.head);
    for(int j:{0,1}){
        const RestSide& a=r.side[j];Leg& l=pose.legs[j];
        V origin=hip+sockets[j],goal=targets[j];
        auto& foot=ctrl.feet[j];
        const V pole=Q::orient(foot.yaw+sign(j)*foot.open).y();
        l.chain=solve(origin,goal,a.thigh,a.shin,pole,1.8*deg,145*deg);
        V extra=l.chain.b-goal;
        l.foot.p=l.foot.p+extra;
        orientLeg(l,a,safe(cross(goal-origin,pole),ctrl.pelvis.x()));
    }
    return pose;
}
inline double signedAngle(V from,V to,V axis){
    return std::atan2(dot(cross(from,to),axis),dot(from,to));
}
inline void hold(Arm& a,int side,const RestSide& r,const Fingers& fingers,double roll,double flex,double ulnar){
    // The neutral radial axis points from the little finger toward the index.
    // Supination belongs to the forearm. Flexion and deviation belong to the wrist.
    const double k=sign(side);
    V upper=unit(a.chain.m-a.chain.a),fore=unit(a.chain.b-a.chain.m);
    V normal=safe(cross(upper,fore)*k,orthogonal(upper));
    Q hum=limbBasis(upper,normal,side),el=limbBasis(fore,normal,side);
    a.twist=clamp(roll,-83*deg,80*deg);a.ulnar=clamp(ulnar,-16.*deg,23.*deg);
    a.flex=clamp(flex,-23.*deg,24.*deg);
    Q r0=armRef(r,side),r1=foreRef(r,side);
    auto twist=[&](double t){return Q::about(fore,a.twist*k*t)*el;};
    a.flexAxis=normal;
    a.upper=hum*r0.inverse();a.fore=twist(1.)*r1.inverse();
    a.elbow=mix(a.upper,el*r1.inverse(),.51);
    a.proximal=twist(.13)*r1.inverse();a.distal=twist(.57)*r1.inverse();
    auto& h=a.hand;
    h.wrist=a.chain.b;h.fingers=fingers;
    Q h0=twist(1.);
    Q q=Q::about(h0.z(),-a.ulnar*k)*Q::about(h0.y(),a.flex*k)*h0;
    h.attitude=q;h.frameF=q.x()*k;h.thumb=q.y();h.down=-q.z();
    const double slant=fingers.slant;
    h.axis=unit(h.thumb*std::cos(slant)+h.frameF*std::sin(slant));
    h.edge=unit(h.frameF*std::cos(slant)-h.thumb*std::sin(slant));
    double extra=fingers.item==Item::Apple?.015:0;
    h.grasp=h.at(.0343*r.handScale+extra,.0,.0125*r.handScale+fingers.radius+extra*.37);
}
inline void solveArm(Frame& p,int j,const RestSide& r,const ArmAim& c){
    const auto& chest=p.chest;
    auto& out=p.arms[j];double k=sign(j);
    V offset=c.goal*r.reach(),rest=chest(r.arm);
    V desired=mix(chest.r(offset),c.worldWrist-rest,c.world);
    double lift=ramp(.02,.40,desired.z);
    double forward=ramp(.07,.48,dot(desired,chest.r.y()));
    double inward=ramp(-.01,.28,-k*dot(desired,chest.r.x()));
    V collarDelta=chest.r({-.012*k*lift,.015*forward+.017*inward+c.protract,.027*lift+c.raise});
    const V clavicle=chest(r.collar),shoulder=rest+collarDelta;
    out.collar=Xform::anchor(r.collar,clavicle,Q::swing(rest-clavicle,shoulder-clavicle)*chest.r);
    const V target=mix(shoulder+chest.r(offset),c.worldWrist,c.world);
    V pole=mix(chest.r(c.pole),c.worldPole,c.world);
    if(length(reject(pole,safe(target-shoulder,-Z)))<.09)pole=pole+chest.r(X*(k*.22));
    out.chain=solve(shoulder,target,r.upper,r.lower,pole,6.*deg,143.*deg);
    V u=unit(out.chain.m-shoulder),f=unit(out.chain.b-out.chain.m);
    V neut=safe(reject(-u,f),orthogonal(f));
    double roll=c.twist,rad=c.ulnar;
    if(c.aim>.000001){
        V axis=safe(c.shaft,neut);V projected=safe(reject(axis,f),neut);
        const double measured=k*signedAngle(neut,projected,f);
        roll=mix(c.twist,clamp(measured,-83*deg,80*deg),c.aim);
        rad=mix(c.ulnar,std::asin(clamp(dot(axis,f),-1.,1.))-c.fingers.slant,c.aim);
    }
    hold(out,j,r,c.fingers,roll,c.flex,rad);
}
inline Frame solveBody(const BodyAsset& mesh,const Intent& c){
    Frame p=basePose(mesh,c);
    for(int j:{0,1})solveArm(p,j,mesh.rest.side[j],c.arms[j]);
    return p;
}
}
