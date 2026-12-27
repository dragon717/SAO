#pragma once
#include "People/Resident.h"
#include "Play/HandFrame.h"
#include "Play/AppleGrip.h"

namespace ain::people {
// The headset owns the camera. Fit the existing player to the wearer in
// actor-local metres. The only observer-specific omission is the head group.
struct FirstPerson {
    Traveler body;
    Person player;
    Pose root{};
    double size=1.,nextBody=-1.,walk=0.,lastTime=-1.;
    int role=-1;
    bool hands[2]{};
    std::array<Finger,2> previous{};
    bool bodyChanged=false,handsChanged=false,contactLast=false;
    void prepare(const Traveler& source){
        role=int(source.info.role);
        body.info=source.info;
        // The character exporter interleaves the head and body. Remap once
        // instead of skinning tens of thousands of hidden points every tick.
        std::vector<int> remap(source.points.size(),-1);
        body.points.clear();body.triangles.clear();
        for(size_t i=0;i<source.points.size();i++)if(source.points[i].part==0){
            remap[i]=int(body.points.size());body.points.push_back(source.points[i]);
        }
        for(size_t i=0;i+2<source.triangles.size();i+=3){
            int a=remap[source.triangles[i]],b=remap[source.triangles[i+1]],c=remap[source.triangles[i+2]];
            if(a>=0 && b>=0 && c>=0){
                body.triangles.push_back(a);body.triangles.push_back(b);body.triangles.push_back(c);
            }
        }
        reset();
    }
    void reset(){
        lastTime=nextBody=player.wardrobe.last=-1.;
        previous={};hands[0]=hands[1]=contactLast=false;
        player.clear();walk=0.;
    }
    V local(V p)const{return root.local(p)/size;}
    V world(V p)const{return root.at(p*size);}
    static bool usable(const Finger& f,V eye){
        return f.valid && f.hasJoints && !f.controller && xr::HandFrame::usable(f.joints,eye);
    }
    // Two-link inverse kinematics. The tracked wrist and fingertips are
    // observations; never move them to satisfy a sleeve or an armour limit.
    static V elbow(const BodyPose& p,int side,V wrist){
        const V shoulder=p.shoulder[side],span=wrist-shoulder;
        const double d=std::max(.001,length(span));
        const auto dir=span/d;
        const double a=length(p.elbow[side]-shoulder),b=length(p.wrist[side]-p.elbow[side]);
        const double x=std::clamp((a*a-b*b+d*d)/(2.*d),d*.32,d*.68);
        V pole=p.chest.x*(side?.62:-.62)-p.chest.z-p.chest.y*.22;
        pole=unit(pole-dir*dot(pole,dir));
        return shoulder+dir*x+pole*std::sqrt(std::max(0.,a*a-x*x));
    }
    bool pose(const Cast& cast,const Traveler& actor,const Session& s,double yaw,
              const std::array<Finger,2>& tracked,bool force=false,
              const xr::AppleGrip* visibleFruit=nullptr){
        if(!cast.valid || actor.points.empty() || !s.canPlay())return false;
        if(role!=int(actor.info.role))prepare(actor);
        if(lastTime<0 || s.elapsed<lastTime || s.elapsed-lastTime>.25){reset();force=true;}
        lastTime=s.elapsed;
        const bool stride=s.voluntaryTravel>.0001;
        if(stride)walk=std::fmod(walk+s.voluntaryTravel/1.24,1.);
        Traveler::SkinFrame frame;
        const double phase=stride?walk:std::fmod(std::max(0.,s.sim.now)*.25,1.);
        if(!actor.sample(stride?4:1,phase,{},0.,frame))return false;
        auto p=frame.pose;
        const auto eye=s.head();
        const double height=std::max(.8,eye.z-s.feet().z);
        size=std::clamp(height/std::max(1.,p.eyes.z),.90,1.31);
        root.r=axes(yaw);
        // A small amount of forward neck offset keeps the collar in view
        // when looking straight down. No pitch is fed into the torso.
        const V reference{p.eyes.x,p.eyes.y-.018,p.eyes.z};
        root.p=eye-root.r.world(reference*size);
        const bool dressing=player.wardrobe.kit.layer!=s.clothing.layer;
        bool visible[2]{};
        const xr::AppleGrip worldFruit(s.kept.fruit);
        const auto& fruit=visibleFruit?*visibleFruit:worldFruit;
        const bool contact=fruit.nearby(tracked[0]) || fruit.nearby(tracked[1]);
        bool changed=force || contact || contactLast,transition=force;
        contactLast=contact;
        std::array<Finger,2> input{};
        for(int side:{left,right}){
            auto& hand=input[side];
            visible[side]=usable(tracked[side],eye);
            if(hands[side]!=visible[side])transition=changed=true;
            hands[side]=visible[side];
            if(!visible[side])continue;
            hand=tracked[side];
            fruit.solve(hand,side);
            for(int k=0;k<21;k++){
                const V at=local(hand.joints[k]);
                hand.joints[k]=at;
                if(length(at-previous[side].joints[k])>.0003)changed=true;
            }
            const auto& j=hand.joints;
            hand.grasp.p=(j[4]+j[8])*.5;hand.tip=j[8];
            p.elbow[side]=elbow(p,side,j[0]);p.wrist[side]=j[0];
            p.fingers[side]=unit(j[9]-j[0]);p.palm[side]=unit(cross(j[5]-j[17],p.fingers[side]))*(side?1.:-1.);
        }
        handsChanged=changed;
        if(changed){
            auto& mesh=player.parts[Hands];mesh.clear();
            for(int side:{left,right})if(visible[side]){
                const auto& hand=input[side];
                handrig::Joints joints;
                for(int i=0;i<21;i++)joints[i]=Cast::source(hand.joints[i]);
                const size_t first=mesh.vertices.size(),start=mesh.indices.size();
                cast.palmMesh(mesh,side,joints,p.elbow[side],0.,role);
                if(fruit.nearby(tracked[side])){
                    const V centre=local(fruit.centreOfSkin());
                    fruit.clearSkin(mesh,first,start,centre,size,unit(hand.joints[0]-centre));
                }
            }
            previous=input;
        }
        for(int side:{left,right})player.fingers[side]=input[side];
        bodyChanged=transition || dressing || s.elapsed>=nextBody;
        if(bodyChanged){
            auto& suit=player.wardrobe;
            suit.enabled=true;suit.kit=s.clothing;suit.floorZ=0.;
            suit.wind=root.r.local(s.sim.weather.cloudDirection)*(s.sim.weather.shade()*4.1);
            suit.rain=s.sim.weather.rain();
            auto& fabric=player.parts[Fabric];fabric.clear();
            const Basis boots[]={frame.bones[17].r,frame.bones[29].r};
            if(!suit.place(fabric,p,role,s.elapsed,false,boots))return false;
            body.draw(fabric,frame,p,0.,int(suit.kit.layer));
            nextBody=s.elapsed+(stride || visible[0] || visible[1]?.033:.082);
        }
        player.pose=p;
        return true;
    }
};
} // namespace ain::people
