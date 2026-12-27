#pragma once
#include "People/Performance.h"
#include "People/Traveler.h"
#include "People/SwordHarness.h"
#include "People/PowerGrip.h"
#include "People/Face.h"
#include "People/Motion.h"
#include "People/Hair.h"
#include "People/Outfit.h"
#include "Wear/Player.h"
#include "People/HandRig.h"
#include "Play/WeaponDraw.h"

namespace ain::people {
enum Part { Fabric,Complexion,Eye,Locks,Hands,PartCount };
struct Person {
    std::array<Mesh,PartCount> parts;
    BodyPose pose;
    Finger fingers[2];
    Weapon prop;
    wear::PlayerDress wardrobe;
    void clear(){for(auto& mesh:parts)mesh.clear();prop=Weapon{};}
};
struct Cast {
    MotionLibrary clips;
    Face ada;
    Hair adaHair,smithHair;
    // Hands and heads are read from the fitted player, never from the
    // texture of an unrelated character. Store the legacy cast's male head
    // as three compact groups so the alternate camera can still animate it.
    struct Head {
        Mesh parts[3];
        std::vector<Traveler::Shape> deltas;
        bool load(const void* data,size_t n){
            Traveler t;
            if(!t.load(data,n,true) || t.info.role!=0)return false;
            const auto originEyes=Traveler::vec(t.info.rest.eyes);
            std::vector<unsigned> index(t.points.size(),~0u);
            for(auto& part:parts)part.clear();
            deltas.clear();
            for(unsigned i=0;i<t.points.size();i++){
                const auto& point=t.points[i];if(!point.part)continue;
                index[i]=parts[point.part-1].add({Traveler::vec(point.pos)-originEyes,Traveler::vec(point.normal),
                    0.,0.,point.rgb,point.rough/255.f,point.metal/255.f});
            }
            for(size_t i=0;i<t.triangles.size();i+=3){
                auto a=t.triangles[i],b=t.triangles[i+1],c=t.triangles[i+2];
                auto part=t.points[a].part;
                if(part && t.points[b].part==part && t.points[c].part==part)
                    parts[part-1].tri(index[a],index[b],index[c]);
            }
            for(auto delta:t.shapes)if(t.points[delta.index].part==1){
                delta.index=index[delta.index];deltas.push_back(delta);
            }
            return !parts[0].indices.empty() && !parts[1].indices.empty() && !parts[2].indices.empty();
        }
        void apply(Person& out,const BodyPose& p,double t,double smile,double closure,bool smith)const{
            Mesh* target[]={&out.parts[Complexion],&out.parts[Locks],&out.parts[Eye]};
            for(int j=0;j<3;j++){
                if(j==1 && smith)continue;
                *target[j]=parts[j];
                for(auto& v:target[j]->vertices){
                    v.position=p.eyes+p.skull.world(v.position*p.scale);
                    v.normal=p.skull.world(v.normal);
                }
            }
            const double expressions[]={closure>=0?sat(closure):smooth((std::cos(t*1.76)-.983)/.017),
                .05*sat(smile),sat(smile),0.};
            for(auto& d:deltas){
                auto& pos=target[0]->vertices[d.index].position;
                pos=pos+p.skull.world(Traveler::vec(d.delta))*(expressions[d.code]*p.scale);
            }
        }
    } hero;
    handrig::Rig arms[2],alternate[2];
    const handrig::Rig& handRig(int role,int side)const{return role==1?alternate[side]:arms[side];}
    bool valid=false;
    // The source skeleton looks along +Y but has the anatomical left on +X.
    // Reflect exactly once at the boundary, including the pose normals.
    static handrig::V source(V p){return {float(-p.x),float(p.y),float(p.z)};}
    static V game(handrig::V p){return {-p.x,p.y,p.z};}
    template<class Reader>bool load(Reader read){
        valid=read("Motion",clips) && read("Traveler0Left",arms[0]) && read("Traveler0Right",arms[1]) &&
            read("Traveler1Left",alternate[0]) && read("Traveler1Right",alternate[1]) &&
            read("Traveler0",hero) && read("AdaFace",ada) && read("AdaHair",adaHair) && read("SmithHair",smithHair);
        return valid;
    }
    void palmMesh(Mesh& out,int hand,const handrig::Joints& points,V elbow,double twist=0.,int role=0)const{
        const auto& arm=handRig(role,hand);
        std::vector<handrig::Vertex> deform;
        if(!arm.skin(points,source(elbow),deform,float(twist)))return;
        uint32_t base=uint32_t(out.vertices.size());
        V wrist=game(points[0]),axis=unit(elbow-wrist);
        for(const auto& v:deform){
            V pos=game(v.position);
            // A closed cuff overlaps the first five centimetres. Suppress
            // the source forearm inside it without truncating the fingers.
            double along=dot(pos-wrist,axis);
            if(along>.034){
                V centre=wrist+axis*along;
                pos=centre+(pos-centre)*(1.-.46*smooth((along-.034)/.034));
            }
            out.add({pos,game(v.normal),v.u,v.v,role==1?0xe8c7b0u:0xd5b39du,.58f,0});
        }
        for(size_t k=0;k<arm.indices.size();k+=3){
            const auto a=arm.indices[k]+base,b=arm.indices[k+1]+base,c=arm.indices[k+2]+base;
            if(std::min({dot(out.vertices[a].position-wrist,axis),dot(out.vertices[b].position-wrist,axis),
                         dot(out.vertices[c].position-wrist,axis)})>.079)continue;
            out.tri(a,b,c);
        }
    }
    void compose(Person& out,BodyPose p,int variant,double now,bool detailed,
                 Tool gear=Tool::Palm,int side=1,double expression=.10,double closure=-1.,const V* gaze=nullptr)const{
        if(out.wardrobe.enabled)wear::articulate(p,out.wardrobe.kit);
        out.clear();out.pose=p;
        if(!valid)return;
        const int who=variant==1?1:0;
        const double t=now+(who?3.81:0.);
        if(!out.wardrobe.place(out.parts[Fabric],p,variant,now,detailed))
            outfit(out.parts[Fabric],p,variant,detailed);
        if(who){
            ada.draw(out.parts[Complexion],out.parts[Eye],p,t,expression,
                .072*std::sin(1.32*t)+.04*std::sin(2.61*t),.038*std::sin(t*1.07),detailed,closure,.045,gaze);
            adaHair.draw(out.parts[Locks],p,detailed);
            const double lift=Face::browLift(t,expression);
            for(auto& v:out.parts[Locks].vertices)if(v.u>.56&&v.u<.79)v.position=v.position+p.skull.z*(lift*p.scale);
        }else{
            hero.apply(out,p,t,expression,closure,variant==2);
            if(variant==2)smithHair.draw(out.parts[Locks],p,detailed);
        }
        hands(out,p,gear,side,t,now,who);
    }
    bool player(Person& out,const Traveler& actor,unsigned take,double phase,V foot,double yaw,
                double now,bool detailed,Tool gear=Tool::Palm,int side=1,const V* attention=nullptr)const{
        Traveler::SkinFrame frame;
        if(!valid || !out.wardrobe.enabled || !actor.sample(take,phase,foot,yaw,frame))return false;
        if(attention)frame.focus(*attention);
        BodyPose p=frame.pose;
        if(take==1){
            frame.expression[0]=.067+.933*frame.expression[0];
            for(int j:{0,1}){
                V axis=p.chest.y;
                double swing=(j?1.:-1.)*(actor.info.role?.105:.059);
                auto freeArm=[&](V v){return wear::rotate(v,axis,-swing);};
                p.wrist[j]=p.shoulder[j]+freeArm(p.wrist[j]-p.shoulder[j]);
                p.elbow[j]=p.shoulder[j]+freeArm(p.elbow[j]-p.shoulder[j]);
                p.fingers[j]=freeArm(p.fingers[j]);p.palm[j]=freeArm(p.palm[j]);
            }
        }
        wear::articulate(p,out.wardrobe.kit);
        out.clear();out.pose=p;
        const Basis boot[]={frame.bones[17].r,frame.bones[29].r};
        if(!out.wardrobe.place(out.parts[Fabric],p,int(actor.info.role),now,detailed,boot))return false;
        actor.draw(out.parts[Fabric],frame,p,out.wardrobe.floorZ,int(out.wardrobe.kit.layer));
        hands(out,p,gear,side,now,now,int(actor.info.role),playerBlade(int(actor.info.role)),true);
        return true;
    }
    void hands(Person& out,const BodyPose& p,Tool gear,int side,double t,double now,int role=0,BladeForm form=BladeForm::Night,bool fitted=false)const{
        for(int j=0;j<2;++j){
            using Form=handrig::Pose;
            const bool holding=gear!=Tool::Palm && side==j;
            auto shape=holding?(gear==Tool::Spell?Form::Staff:Form::Sword):Form::Sword;
            auto points=handRig(role,j).script(shape,source(p.wrist[j]),source(p.fingers[j]),source(p.palm[j]),
                holding?1.f:float(.24+.105*p.stride+.04*std::sin(t*1.4)));
            auto& skin=out.parts[Hands];const auto start=skin.vertices.size();
            if(holding && fitted){
                auto& grasping=out.fingers[j];grasping={};grasping.valid=grasping.hasJoints=true;
                for(int k=0;k<21;++k)grasping.joints[k]=game(points[k]);
                Weapon::Contact contact;
                if(Weapon::palm(grasping,j,contact)){
                    PowerGrip grip(contact,j,gear,form);grip.solve(grasping);
                    for(int k=0;k<21;++k)points[k]=source(grasping.joints[k]);
                    palmMesh(skin,j,points,p.elbow[j],0.,role);
                    for(size_t k=start;k<skin.vertices.size();++k){
                        grip.seat(skin.vertices[k]);
                    }
                    auto& prop=out.prop;prop.state=Weapon::State::Gripped;prop.tool=gear;prop.form=form;
                    prop.side=side;prop.axis=grip.shaft.r.z;prop.center=grip.shaft.p;
                    prop.across=grip.shaft.r.x;prop.clock=now;prop.apply(grasping);
                    continue;
                }
            }
            palmMesh(skin,j,points,p.elbow[j],0.,role);
            auto& palm=out.fingers[j];
            palm={};palm.valid=palm.hasJoints=true;
            for(int k=0;k<21;k++)palm.joints[k]=game(points[k]);
            palm.grasp.p=(palm.joints[4]+palm.joints[8])*.5;palm.tip=palm.joints[8];
            Weapon::Contact grasp;
            if(holding && Weapon::palm(palm,j,grasp)){
                auto& prop=out.prop;prop.state=Weapon::State::Gripped;prop.tool=gear;
                prop.side=side;prop.axis=grasp.a;prop.center=grasp.p;prop.across=grasp.x;prop.clock=now;
                prop.apply(palm);
            }
        }
    }
    void evaluateRoll(Person& target,double phase,V foot,double travelYaw,double facingYaw,int variant,double now,
                      bool detailed,Tool tool,int side=1,double smile=.1,double closure=-1.,const V* gaze=nullptr)const{
        // Backstep through the same supports in reverse. Keep the chest facing
        // the player heading instead of spinning through two half-turns.
        double delta=std::remainder(travelYaw-facingYaw,2*pi);
        bool reverse=std::abs(delta)>pi*.75;
        double q=sat(reverse?1.-phase:phase),weight=smooth(q/.28)*smooth((1.-q)/.28);
        double yaw=facingYaw+std::remainder(delta+(reverse?pi:0.),2*pi)*weight;
        auto p=clips.roll(q,foot,yaw,variant==1?.94:variant==2?1.034:1.,side==0&&tool!=Tool::Palm);
        // Fold the legs during inversion, keeping the boot locked to the shin.
        double tuck=smooth((q-.18)/.14)*smooth((.58-q)/.17);
        auto bend=[&](V v,double angle){
            V axis=p.pelvis.x;
            return v*std::cos(angle)+cross(axis,v)*std::sin(angle)+axis*(dot(axis,v)*(1-std::cos(angle)));
        };
        for(int j=0;j<2;++j){
            V upper=p.knee[j]-p.thigh[j],lower=p.ankle[j]-p.knee[j],boot=p.toe[j]-p.ankle[j];
            p.knee[j]=p.thigh[j]+bend(upper,.76*tuck);
            p.ankle[j]=p.knee[j]+bend(lower,-.47*tuck);
            p.toe[j]=p.ankle[j]+bend(boot,-.47*tuck);
        }
        if(tool!=Tool::Palm){
            V out=turn({side?.92:-.92,.43,.22},yaw);
            V arm=p.wrist[side]-p.elbow[side];
            V along=unit(arm-unit(out)*dot(arm,unit(out)));
            p.fingers[side]=unit(p.fingers[side]*(1-weight)+along*weight);
            p.palm[side]=unit(p.palm[side]*(1-weight)+cross(along,unit(out))*((side?-1.:1.)*weight));
        }
        compose(target,p,variant,now,detailed,tool,side,smile,closure,gaze);
        if(!valid)return;
        // Use referenced vertices only. The hidden forearm also has vertices.
        double low=foot.z+3.;
        for(auto& mesh:target.parts)for(auto k:mesh.indices)low=std::min(low,mesh.vertices[k].position.z);
        // The hanging coat panel folds against the floor under the pelvis.
        double seat=p.hip.z-.134*p.scale;
        seat=std::min({seat,p.shoulder[0].z-.09,p.shoulder[1].z-.09,p.ribs.z-.11,p.waist.z-.105,p.ankle[0].z-.09,p.ankle[1].z-.09,p.toe[0].z-.04,p.toe[1].z-.04});
        for(int k=Complexion;k<PartCount;k++)for(auto i:target.parts[k].indices)seat=std::min(seat,target.parts[k].vertices[i].position.z);
        double fold=smooth((q-.48)/.065)*smooth((.73-q)/.055);
        low+=(std::max(low,seat)-low)*fold;
        for(auto& v:target.parts[Fabric].vertices)if(v.position.z<low){
            double slack=low-v.position.z;
            v.position=v.position+Z*slack-heading(yaw)*(.78*slack);
        }
        double dz=(foot.z-low)*smooth(q/.08)*smooth((1-q)/.08);
        for(auto& mesh:target.parts)for(auto& v:mesh.vertices)v.position.z+=dz;
        auto& r=target.pose;
        for(auto v:{&r.hip,&r.waist,&r.ribs,&r.neck,&r.head,&r.crown,&r.eyes})v->z+=dz;
        for(int j=0;j<2;j++){
            for(auto v:{r.thigh,r.knee,r.ankle,r.toe,r.shoulder,r.elbow,r.wrist})v[j].z+=dz;
            auto& hand=target.fingers[j];
            for(auto& v:hand.joints)v.z+=dz;
            hand.grasp.p.z+=dz;hand.tip.z+=dz;
        }
        if(target.prop.held()){target.prop.center.z+=dz;target.prop.apply(target.fingers[side]);}
    }
    void evaluate(Person& target,Motion m,double phase,V foot,double yaw,int variant,double now,
                  bool detailed,Tool tool=Tool::Palm,int side=1,double smile=.1,double closure=-1.,const V* gaze=nullptr)const{
        if(m==Motion::Roll)return evaluateRoll(target,phase,foot,yaw,yaw,variant,now,detailed,tool,side,smile,closure,gaze);
        auto p=clips.sample(m,phase,foot,yaw,variant==1?.94:variant==2?1.034:1.,side==0&&tool!=Tool::Palm);
        compose(target,p,variant,now,detailed,tool,side,smile,closure,gaze);
        if(tool==Tool::Sword && m==Motion::Slash && target.prop.held()){
            const auto prior=clips.sample(m,std::max(.0,phase-.012),foot,yaw,p.scale,side==0);
            V before=unit(cross(prior.fingers[side],prior.palm[side]))*(side?1.:-1.);
            V travel=target.prop.tip()-(prior.wrist[side]+prior.fingers[side]*.069+before*1.0126);
            V bevel=travel-target.prop.axis*dot(travel,target.prop.axis);
            if(length(bevel)>.036)target.prop.across=unit(bevel);
        }
    }
};
} // namespace ain::people
