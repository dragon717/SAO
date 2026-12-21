#pragma once
#include "Trial.h"
#include "Wear/Cloth.h"
namespace rehearsal {
namespace suit=ain::wear;
using suit::Harness;
using suit::Layer;
using suit::Zone;
using suit::Joint;
inline Basis axesOf(Q q){return {q.x(),q.y(),q.z()};}
inline ain::people::BodyPose garmentPose(const Frame& f,const Rest& r){
    ain::people::BodyPose b;
    b.pelvis=axesOf(f.root.r);b.chest=axesOf(f.chest.r);b.skull=axesOf(f.head.r);
    b.neck=f.nape;b.hip=f.pelvis;b.ribs=f.sternum;b.waist=f.abdomen(r.waist);
    b.head=f.skull;b.crown=f.skull+f.head.r.z()*.142;b.eyes=f.sight;
    for(int j:{0,1}){
        auto& a=f.arms[j].chain;auto& l=f.legs[j].chain;
        b.shoulder[j]=a.a;b.elbow[j]=a.m;b.wrist[j]=a.b;b.thigh[j]=l.a;b.knee[j]=l.m;b.ankle[j]=l.b;
        b.toe[j]=l.b+f.legs[j].foot.r.y()*.096;
        b.fingers[j]=f.arms[j].hand.frameF;b.palm[j]=f.arms[j].hand.down;
    }
    b.scale=r.scale;
    return b;
}
inline void raisePose(Frame& f,V move){
    for(auto t:{&f.root,&f.abdomen,&f.ribs,&f.chest,&f.neck,&f.head})t->p=t->p+move;
    for(auto w:{&f.pelvis,&f.nape,&f.sternum,&f.skull,&f.sight,&f.mouth})*w=*w+move;
    for(auto& a:f.arms){
        a.collar.p=a.collar.p+move;
        for(auto v:{&a.chain.a,&a.chain.m,&a.chain.b,&a.hand.wrist,&a.hand.grasp})*v=*v+move;
    }
}
struct StopReport{double shoulder=0,elbow=0,knee=0,lift=0;};
inline double elevation(const Frame& f,int j){return angle(f.arms[j].chain.m-f.arms[j].chain.a,-f.chest.r.z());}
inline StopReport loadLimits(Scene& s,const Rest& r,Harness armor){
    StopReport report;
    if(armor.layer==Layer::Cloth)return report;
    auto& f=s.rig;
    // Place the root on the intersection of the two reachable planted-leg
    // intervals. Raising the pelvis, not dragging the feet, relieves the plates.
    double up=0.,ceiling=.48;
    for(int j:{0,1}){
        auto& leg=f.legs[j];auto& a=leg.chain;if(!leg.planted)continue;
        double q=a.flexion(),l=wear::limit(armor,Joint::Knee,q);
        auto& bone=r.side[j];auto delta=a.a-a.b;
        double d=dot(flat(delta),flat(delta));
        double dist2=square(bone.thigh)+square(bone.shin)+2.*bone.thigh*bone.shin*std::cos(l);
        double z=std::sqrt(std::max(0.,dist2-d));
        up=std::max(up,z-delta.z);
        ceiling=std::min(ceiling,std::sqrt(std::max(0.,square(bone.length()-.0004)-d))-delta.z);
    }
    up=clamp(up,0.,std::max(0.,ceiling));
    if(up>.000001){
        report.lift=up;raisePose(f,Z*up);
        for(int j:{0,1}){
            auto& l=f.legs[j];auto& b=r.side[j];auto& a=l.chain;
            auto old=a;auto dir=unit(old.b-old.a);
            V h=old.a+Z*up,w=old.b+(l.planted?V{}:Z*up);
            a=solve(h,w,b.thigh,b.shin,reject(old.m-old.a,dir),1.3*deg,145*deg);
            l.foot.p=l.foot.p+(a.b-old.b);
            orientLeg(l,b,l.thigh(upLeg(b.knee-b.hip,X).x()));
            report.knee=std::max(report.knee,old.flexion()-a.flexion());
        }
    }
    for(int j:{0,1}){
        auto& a=f.arms[j];auto& h=a.hand;
        auto& b=r.side[j];auto& chain=a.chain;
        double elev=elevation(f,j),elbow=chain.flexion();
        double d=wear::limit(armor,Joint::Shoulder,elev)-elev,e=wear::limit(armor,Joint::Elbow,elbow)-elbow;
        V u=unit(chain.m-chain.a),l=unit(chain.b-chain.m);
        if(std::abs(d)+std::abs(e)<1.e-8)continue;
        report.shoulder=std::max(report.shoulder,-d);report.elbow=std::max(report.elbow,-e);
        auto rot=Q::about(safe(cross(-f.chest.r.z(),u),f.chest.r.x()),d);
        auto bend=Q::about(safe(cross(u,l),f.chest.r.x()),e);
        V q=rot(u),m=chain.a+q*b.upper;
        chain={chain.a,m,m+rot(bend(l))*b.lower};
        hold(a,j,b,h.fingers,a.twist,a.flex,a.ulnar);
    }
    for(auto& prop:s.props)if(prop.held>=0&&prop.held<2){
        auto& h=f.arms[prop.held].hand;
        if(prop.kind==Thing::Sword||prop.kind==Thing::Staff)prop.t=tool(h);
        if(prop.kind==Thing::Shield){
            V dir=safe(reject(mix(h.frameF,Y,.64),h.axis),h.edge);
            prop.t={h.grasp,unit(cross(h.axis,dir)),-dir,h.axis};
        }
    }
    return report;
}
}
