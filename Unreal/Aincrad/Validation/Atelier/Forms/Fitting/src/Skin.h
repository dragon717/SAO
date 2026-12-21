#pragma once
#include "BodyRig.h"
namespace rehearsal {
struct Grasp {
    Xform joints[5][3];
    V pad[5][4];
    double depths[5]{};
};
inline Grasp poseFingers(const RestSide& r,const Hand& h,int side){
    const int k=sign(side);
    const auto hand=Xform::anchor(r.wrist,h.wrist,h.attitude);
    const auto& grip=h.fingers;
    const double match=clamp(grip.match);
    const double size=r.handScale;
    Grasp f;
    for(int finger=1;finger<5;++finger){
        const auto* a=r.knuckle[finger];
        V v=hand(a[0]);
        const double tip[] = {0,.0129,.0140,.0131,.011};
        const double pad[]={0,.00575,.0062,.00595,.00525};
        double curl=clamp(grip.amount+(finger-2.5)*.028);
        if(finger==1)curl*=1.-grip.point;
        const double spread=(2.5-finger)*.092*grip.spread*(1.-curl);
        double theta=0.;
        for(int q=0;q<3;++q){
            f.pad[finger][q]=v;
            const V restDir=q==2?X*double(k):unit(a[q+1]-a[q]);
            const double len=q==2?tip[finger]*size:length(a[q+1]-a[q]);
            const double folded[]={1.36,2.913,4.17};
            const double open[]={.008,.041,.105};
            theta=mix(open[q],folded[q],curl);
            if(grip.item==Item::Plant)theta=mix(theta,-.112+.043*q,match);
            double plane=grip.slant*match;
            if(grip.rod()&&match>.001){
                V m=v-h.grasp;
                double x=dot(m,h.edge),y=dot(m,h.down);
                const double rr=grip.radius+pad[finger]*size*(q==2?.93:1.);
                double aiming=std::atan2(y,x)+pi-std::asin(clamp(rr/std::max(rr,std::hypot(x,y)),0.,1.));
                if(aiming<-.3)aiming+=twopi;
                if(aiming>5.1)aiming-=twopi;
                theta=mix(theta,clamp(aiming,.59+q*.79,1.66+q*1.53),match);
            }else if(grip.item==Item::Apple||grip.item==Item::Gem){
                const double fruit[]={.665,1.402,2.268};
                theta=mix(theta,fruit[q]+.045*std::abs(finger-2),match);
            }
            // Anatomical flexion proceeds strictly from the MCP through the PIP to the DIP.
            auto flex=Q::about(h.axis,theta*k);
            V axis=h.frameF*std::cos(plane)-h.thumb*std::sin(plane);
            V along=unit(flex(axis)+h.thumb*spread);
            Q orient=Q::swing(h.attitude(restDir),axis)*h.attitude;
            Q turnQ=Q::swing(flex(axis),along)*flex*orient;
            f.joints[finger][q]=Xform::anchor(a[q],v,turnQ);
            v=v+along*len;
        }
        f.pad[finger][3]=v;
    }
    const auto* thumb=r.knuckle[0];
    V v=hand(thumb[0]);
    const V closed[]={{.30,.31,.91},{.75,-.53,.45},{.85,-.48,-.24}};
    const V relaxed[]={{.76,.61,.18},{.89,.38,.21},{.90,.21,.25}};
    const V fruit[]={{.19,.72,.73},{.61,.24,.78},{.94,-.35,.09}};
    double a=std::max(match,grip.amount);
    const V support[]={{.59,.841,.0},{.813,.579,-.061},{.925,.396,-.021}};
    for(int q=0;q<3;++q){
        f.pad[0][q]=v;
        V origin=q==2?unit(thumb[2]-thumb[1]):unit(thumb[q+1]-thumb[q]);
        V to=(grip.item==Item::Apple||grip.item==Item::Gem)?fruit[q]:closed[q];
        if(grip.item==Item::Plant)to=support[q];
        V dir=unit(h.basis(mix(relaxed[q],to,a)));
        f.joints[0][q]=Xform::anchor(thumb[q],v,Q::swing(h.attitude(origin),dir)*h.attitude);
        v=v+dir*(q==2?.0161*size:length(thumb[q+1]-thumb[q]));
    }
    f.pad[0][3]=v;
    return f;
}
inline Xform channel(const Channel& c,const Rest& r,const Frame& p,const Grasp* grip){
    using B=JointRole;
    const int j=c.side;auto& s=r.side[j];const auto& a=p.arms[j];
    const auto& l=p.legs[j];
    switch(c.role){
        case B::Pelvis:return p.root;
        case B::Abdomen:return p.abdomen;
        case B::Ribs:return p.ribs;
        case B::Chest:return p.chest;
        case B::Neck:return p.neck;
        case B::Skull:return p.head;
        case B::Clavicle:return blendAt(p.chest,a.collar,s.arm,.79);
        case B::Arm:return Xform::anchor(s.arm,a.chain.a,a.upper);
        case B::JointElbow:return Xform::anchor(s.elbow,a.chain.m,a.elbow);
        case B::ForeLow:return Xform::anchor(s.elbow,a.chain.m,a.proximal);
        case B::ForeHigh:return Xform::anchor(s.elbow,a.chain.m,c.name.find("wrist")!=string::npos?a.fore:a.distal);
        case B::Hand:return Xform::anchor(s.wrist,a.chain.b,a.hand.attitude);
        case B::Digit:return grip[j].joints[c.digit][c.link];
        case B::Thigh:return Xform::anchor(s.hip,l.chain.a,l.thigh);
        case B::Knee:return Xform::anchor(s.knee,l.chain.m,l.knee);
        case B::Shin:return Xform::anchor(s.knee,l.chain.m,l.shin);
        case B::Foot:
        case B::Toe:return l.foot;
    }
    return p.root;
}
struct VertexInfo{
    int hand=-1,digit=-1;
    double gripWeight=0,palmWeight=0;
};
struct Skin{
    const BodyAsset& model;
    vector<DQ> bones;
    vector<VertexInfo> info;
    Grasp grasp[2]{};
    Geometry result;
    vector<V> positions;
    explicit Skin(const BodyAsset& m):model(m),bones(m.channels.size()),info(m.skinEnd),result(m.raw),positions(m.skinEnd){
        for(unsigned i=0;i<model.skinEnd;i++){
            const auto& a=model.binding[i];auto& v=info[i];
            double largest=0;
            for(int k=0;k<4&&a.wt[k]>0;++k){
                auto& b=model.channels[a.id[k]];
                if(b.role==JointRole::Digit||b.role==JointRole::Hand){
                    v.gripWeight+=a.wt[k];v.hand=b.side;
                    if(b.role==JointRole::Hand)v.palmWeight+=a.wt[k];
                    if(b.role==JointRole::Digit&&a.wt[k]>largest){largest=a.wt[k];v.digit=b.digit;}
                }
            }
        }
    }
    void capture(const Frame& f){
        for(int j:{0,1})grasp[j]=poseFingers(model.rest.side[j],f.arms[j].hand,j);
        for(size_t i=0;i<bones.size();i++)bones[i]=DQ(channel(model.channels[i],model.rest,f,grasp));
    }
    static V fitContact(V p,const Hand& h,double weight){
        const auto& ctrl=h.fingers;
        double t=ctrl.match*weight;
        if(t<.001)return p;
        auto v=p-h.grasp;
        if(ctrl.item==Item::Plant){
            // Contact flattens the palmar pads against one supporting plane;
            // fingers remain spread and retain their original link lengths.
            double d=dot(p-h.wrist,h.down);
            if(d>.0085)p=p-h.down*((d-.0085)*t);
        }
        if(ctrl.rod()){
            V r=reject(v,h.axis);double d=length(r);
            // Skin contact resolves in the same shaft frame as the prop, never in world axes.
            double gap=d-ctrl.radius;
            if(gap<.0034){
                double shift=std::max(.00028-gap,-.0022*ramp(.0034,.0,gap));
                p=p+safe(r,h.down)*t*shift;
            }
        }
        if(ctrl.item==Item::Apple||ctrl.item==Item::Gem){
            double d=length(v);if(d<ctrl.radius+.00025)p=p+safe(v,-h.down)*(ctrl.radius+.00025-d)*t;
        }
        return p;
    }
    void update(const Frame& f){
        capture(f);
        V load[2];
        for(int j:{0,1}){
            auto& arm=f.arms[j].chain;
            auto upper=f.chest.r.inverse()(unit(arm.m-arm.a));
            auto line=f.chest.r.inverse()(unit(arm.b-arm.a));
            const double across=ramp(-.1,.83,-line.x*sign(j));
            const double high=ramp(-.45,.89,upper.z);
            load[j]={sign(j)*(.004*high-.005*across),.0038*across-.0037*high,.012*high+.003*across};
        }
        result.points.resize(model.raw.points.size());result.indices.resize(model.raw.indices.size());
        for(unsigned i=0;i<model.raw.points.size();i++){
            const auto& src=model.raw.points[i];auto& dst=result.points[i];
            const auto t=i<model.skinEnd?deformAt(model.binding[i],bones):f.head;
            auto p=t(rgbpos(src));
            if(i<model.skinEnd){
                const auto& inf=info[i];
                if(inf.hand>=0)p=fitContact(p,f.arms[inf.hand].hand,inf.gripWeight);
                if(!model.rest.female&&src.z>1.139&&src.z<1.296&&src.y>.004&&std::abs(src.x)<.15){
                    const double fx=std::abs(src.x);
                    double influence=ramp(.004,.048,src.y)*ramp(.002,.052,fx)*ramp(.15,.113,fx)*bell(src.z,1.20+.23*fx,.053);
                    p=p+f.chest.r(load[src.x>0])*influence;
                }
                positions[i]=p;
            }
            position(dst,p);setNormal(dst,t.r(normal(src)));
        }
        const auto apply=[&](const vector<FaceDelta>& items,double w){
            if(w==0)return;
            for(auto& d:items){
                auto& v=result.points[d.id];position(v,rgbpos(v)+f.head.r(d.d)*w);
            }
        };
        apply(model.closure,f.face.close);apply(model.mouth,f.face.talk);
        apply(model.smile,f.face.smile);apply(model.focus,f.face.focus);
    }
};
}
