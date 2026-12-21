#pragma once
#include "Atelier/UnpaintedHead.h"
#include "Atelier/Manes.h"
#include "Atelier/Practice.h"
#include "Atelier/Wardrobe.h"
#include "Atelier/Fencing.h"

namespace ain::atelier {
using namespace people;
struct Gesture {
    double flex=.155,twist=0;
    bool pinch=false;
    Tool tool=Tool::Palm;
};
struct Acting {
    BodyPose pose;
    Gesture hands[2];
    double t=0,blink=0,smile=0,lookRight=0,lookUp=0,mouth=0,wind=0,sway=0;
    int sex=0;
    bool hair=true,armored=false,fine=true;
};
inline V rotateAround(V value,V axis,double angle){
    return value*std::cos(angle)+cross(axis,value)*std::sin(angle)+axis*dot(axis,value)*(1.-std::cos(angle));
}
inline void move(BodyPose& p,V offset){
    for(auto& point:{&p.hip,&p.waist,&p.ribs,&p.neck,&p.head,&p.eyes,&p.crown})*point=*point+offset;
    for(auto array:{p.shoulder,p.elbow,p.wrist,p.thigh,p.knee,p.ankle,p.toe})for(int i:{0,1})array[i]=array[i]+offset;
}
inline void aimHead(BodyPose& p,Basis skull){
    p.skull=skull;p.eyes=p.head+p.skull.world({0,.078,.078})*p.scale;
    p.crown=p.eyes+p.skull.world({0,-.08,.117})*p.scale;
}
inline double personScale(int sex){return sex?.95:1.;}
inline BodyPose bindPose(int sex,double extend=.25,double yaw=0.){
    BodyPose p;
    double s=personScale(sex);p.scale=s;
    auto at=[&](V q){return turn(q*s,yaw);};
    const bool f=sex==1;
    p.hip=at({0.,-.008,.938});p.waist=at({0,0,1.087});
    p.ribs=at({0,.003,1.295});p.neck=at({0,-.004,1.493});
    p.head=at({0,.004,1.574});p.chest=p.pelvis=axes(yaw);
    aimHead(p,p.chest);
    for(int j:{0,1}){
        double sign=j?1.:-1.;
        const double spread=(f?.091:.107);
        p.thigh[j]=at({sign*(f?.094:.09),-.008,.935});
        p.knee[j]=at({sign*spread,.023,.488});
        p.ankle[j]=at({sign*(spread+.024),-.018,.089});
        p.toe[j]=p.ankle[j]+at({sign*.017,.143,-.069});
        p.shoulder[j]=at({sign*(f?.17:.19),-.013,1.411});
        V h=unit(V{sign*std::sin(extend),-.13,-std::cos(extend)});
        V l=unit(V{sign*std::sin(extend-.11),.23,-std::cos(extend-.11)});
        p.elbow[j]=p.shoulder[j]+at(h*(f?.289:.302));
        p.wrist[j]=p.elbow[j]+at(l*(f?.248:.26));
        p.fingers[j]=unit(at(l+Y*.057));
        V c=at({-sign,.35,-.077});
        p.palm[j]=unit(c-p.fingers[j]*dot(p.fingers[j],c));
    }
    return p;
}
struct Figure {
    Person model;Weapon props[2]{};
    void compose(Cast& rig,const Acting& a){
        auto& p=a.pose;model.clear();model.pose=p;
        if(a.armored)wardrobe(model.parts[Fabric],p,a.sex,a.t,a.sway,a.wind,a.fine);
        else practice(model.parts[Fabric],p,a.sex,a.fine);
        auto q=p;
        q.scale*=a.sex?1.122:1.091;
        sculptHead(rig,model,q,a.sex,a.t,a.smile,a.blink,a.lookRight,a.lookUp,a.mouth,a.fine);
        if(a.hair)mane(model.parts[Locks],q,a.sex,a.t,a.sway,a.wind,a.fine);
        for(int j=0;j<2;++j){
            using Shape=renhands::Pose;
            const auto& hand=a.hands[j];
            auto shape=hand.pinch?Shape::Pinch:hand.tool==Tool::Spell?Shape::Staff:Shape::Sword;
            auto joints=rig.arms[j].script(shape,Cast::source(p.wrist[j]),Cast::source(p.fingers[j]),
                   Cast::source(p.palm[j]),float(sat(hand.flex)));
            double scale=a.sex?.915:.98;
            for(auto& x:joints)x=joints[0]+(x-joints[0])*float(scale);
            auto& m=model.parts[Hands];size_t begin=m.vertices.size();
            rig.palmMesh(m,j,joints,p.elbow[j],hand.twist);
            for(size_t k=begin;k<m.vertices.size();k++)m.vertices[k].color=0xd8d8d8;
            Finger& finger=model.fingers[j];finger={};finger.valid=finger.hasJoints=true;
            for(int k=0;k<=20;k++)finger.joints[k]=Cast::game(joints[k]);
            finger.tip=finger.joints[8];finger.grasp.p=(finger.joints[4]+finger.joints[8])*.5;
            Weapon::Contact grip;
            auto& w=props[j];w=Weapon{};
            if(hand.tool!=Tool::Palm && Weapon::palm(finger,j,grip)){
                w.tool=hand.tool;w.state=Weapon::State::Gripped;w.center=grip.p;w.axis=grip.a;w.across=grip.x;w.side=j;w.clock=a.t;
                w.apply(finger);
            }
        }
    }
};
} // namespace ain::atelier
