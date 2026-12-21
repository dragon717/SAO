#pragma once
#include "Interface.h"
#include "GroundPull.h"
#include "CurvedGlass.h"
#include "Draw.h"
#include "GlassStatus.h"
#include "SpellAim.h"

namespace ain::play::xr {
// Local game metres, Z up. A body's yaw only changes after turning away.
// Pitch and roll are never fed into the orbit, so looking up reveals HP.
struct Orbit {
    double yaw=0,offset=-.60,elevation=-.12,range=arc::menuDepth;
    bool initialized=false,custom=false;
    V dragStart{},hitAnchor{};
    enum class Grab:uint8_t{Direct,Device,Ray,Point};
    Grab source=Grab::Direct;
    double grabDistance=0;
    bool captured=false;
    Pose diagnostic{},health{};
    static constexpr double width=.389,height=width*display::GestureGlassHeight/display::GestureGlassWidth;
    static constexpr double gaugeWidth=.42,gaugeHeight=gaugeWidth*display::HealthGlassHeight/display::HealthGlassWidth;
    int drag=-1;
    V anchor{},previous{};
    void update(V head,double facing,double dt,bool leftHanded){
        if(!initialized){initialized=true;yaw=facing;offset=leftHanded?.60:-.60;}
        const double gap=std::remainder(facing-yaw,2*pi);
        if(drag<0 && std::abs(gap)>.78)yaw+=std::copysign(std::min(std::abs(gap)-.78,dt*1.37),gap);
        double a=yaw+offset;
        diagnostic={head+forward(a,elevation)*range,axes(a,elevation)};
        // The meter stays above eye level in player space instead of scrolling
        // upward with the gaze. A self-view is brought forward for legibility.
        health={head+forward(yaw,.612)*.83,axes(yaw,.612)};
    }
    bool intersects(V o,V d,V& result,double margin=.0)const{
        V a=diagnostic.local(o),b=diagnostic.r.local(d);
        V hit{};
        if(!initialized|| !arc::intersect(a,b,range,hit,2.3))return false;
        result=diagnostic.at(hit);
        V at=arc::unwrap(hit,range);
        return std::abs(at.x)<width*.5+margin && std::abs(at.z)<height*.5+margin;
    }
    bool contains(V p,double depth=.037)const{
        V at=arc::unwrap(diagnostic.local(p),range);
        return initialized && std::abs(at.y)<depth && std::abs(at.x)<width*.5 && std::abs(at.z)<height*.5;
    }
    bool onHandle(V p)const{
        const auto q=arc::unwrap(diagnostic.local(p),range);
        return std::abs(q.x)<.108 && std::abs(q.z-height*.433)<.028 && std::abs(q.y)<.041;
    }
    bool begin(int j,V contact,V control){
        if(drag!=-1 || (!contains(contact,.067)&&!onHandle(contact)) ||
           !std::isfinite(dot(control,control)))return false;
        source=Grab::Direct;captured=false;
        custom=true;drag=j;anchor=diagnostic.p;previous=control;dragStart=control;hitAnchor=contact;
        return true;
    }
    bool beginSpatial(V contact,V hand,bool hasHand,V point,V rayOrigin,V ray,bool hasRay){
        if(!onHandle(contact))return false;
        grabDistance=length(contact-rayOrigin);
        const bool byRay=hasRay && grabDistance>.12 && grabDistance<2.5;
        const V control=hasHand?hand:byRay?rayOrigin+unit(ray)*grabDistance:point;
        if(!begin(2,contact,control))return false;
        source=hasHand?Grab::Device:byRay?Grab::Ray:Grab::Point;
        return true;
    }
    void spatialMove(V hand,bool hasHand,V point,V rayOrigin,V ray,bool hasRay,V head){
        if(drag!=2)return;
        if(source==Grab::Device && !hasHand)return;
        if(source==Grab::Ray && !hasRay)return;
        move(2,source==Grab::Device?hand:source==Grab::Ray?rayOrigin+unit(ray)*grabDistance:point,head);
    }
    bool followFinger(int j,V tip,V head){
        if(drag!=j)return false;
        auto d=tip-previous;
        auto away=dot(tip-dragStart,diagnostic.r.y);
        if(away<-.082 || away>.116 || length(d)>.18){drag=-1;return false;}
        move(j,tip,head);
        return drag==j;
    }
    void move(int j,V control,V head){
        if(drag!=j)return;
        V delta=control-previous;
        previous=control;
        if(!std::isfinite(dot(delta,delta)) || length(delta)>.31){drag=-1;return;}
        if(!captured && length(control-dragStart)<.003)return;
        captured=true;
        if(source==Grab::Device)delta=delta*1.34;
        anchor=anchor+delta;
        const V v=anchor-head;
        if(length(v)<.28)return;
        offset=std::clamp(std::remainder(std::atan2(v.x,v.y)-yaw,2*pi),-1.30,1.30);
        elevation=std::clamp(std::atan2(v.z,length(flat(v))),-.73,.385);
        range=std::clamp(length(v),arc::menuDepth,.86);
        // Clamp the stored position too so reversing the hand at a limit
        // produces motion immediately, without dragging through an overshoot.
        anchor=head+forward(yaw+offset,elevation)*range;
        diagnostic={anchor,axes(yaw+offset,elevation)};
    }
};
inline bool validJoints(const hands::Landmarks& p,V head){
    for(const auto& q:p)if(!std::isfinite(dot(q,q))||length(q-head)>1.7)return false;
    const double span=length(p[5]-p[17]),palm=length(p[9]-p[0]);
    return span>.026 && span<.145 && palm>.032 && palm<.172 &&
        length(cross(unit(p[9]-p[0]),unit(p[5]-p[17])))>.4;
}
inline bool surfaceRay(const World& w,V start,V d,V& answer,double limit=6.75){
    const V from=start+origin;
    double best=limit;bool walkable=false;
    for(const auto& ref:w.faces){
        const auto& f=w.parts[ref.part].tris[ref.index];
        V u=f.b-f.a,v=f.c-f.a;
        V h=cross(d,v);
        double det=dot(u,h);
        if(std::abs(det)<1.e-12)continue;
        V a=from-f.a;
        double b=dot(a,h)/det;
        if(b< -1.e-7 || b>1.0000001)continue;
        V q=cross(a,u);
        double c=dot(d,q)/det;
        if(c< -1.e-7 || b+c>1.0000001)continue;
        double t=dot(v,q)/det;
        if(t>.013 && t<best){
            best=t;
            walkable=std::abs(unit(cross(u,v)).z)>.78;
        }
    }
    if(best>=limit || !walkable)return false;
    answer=start+d*best;
    return true;
}
inline bool groundHit(const World& world,const Session& s,V start,V d,V& hit){
    if(!surfaceRay(world,start,d,hit))return false;
    // The local trial uses its own water and destructible contact geometry.
    auto block=s.trace(start,d,length(hit-start)-.008);
    if(block.kind!=Species::None && block.kind!=Species::Grass)return false;
    return s.permitted(hit) && canStand(world,s.player,hit+origin);
}
enum class Source { Head, Finger, Controller, Selection };
struct Guide {
    Source source=Source::Head;
    V begin{},ray{},point{};
    double reach=0,radius=0;
    bool contact=false,valid=false;
};
inline Guide aim(const Session& s,const Command& cmd,Source source){
    Guide g;
    if(s.mode!=Entry::Field || s.page!=Page::Hidden || s.equipped==Tool::Palm || s.kept.fruit.hand>=0)return g;
    bool casting=s.equipped==Tool::Spell;
    const auto& skill=casting?spell(s.magic):art(s.technique);
    g.source=source;
    g.begin=cmd.hasRay && length(cmd.rayOrigin-s.head())<1.74?cmd.rayOrigin:s.head();
    g.ray=cmd.hasRay && length(cmd.ray)>.8?unit(cmd.ray):s.aim();
    g.reach=casting?42.:(s.technique==0?2.8+.39*sat(s.attack.charge):skill.reach);
    if(g.reach<=0)return g;
    g.valid=true;
    auto hit=s.trace(g.begin,g.ray,g.reach);
    g.contact=hit.kind!=Species::None;
    g.point=g.contact?hit.at:g.begin+g.ray*std::min(g.reach,7.);
    if(cmd.worldPin && casting){g.point=cmd.pinnedTarget;g.contact=true;}
    if(!casting){
        g.radius=g.reach;
        if(s.technique==0)g.radius=2.80+.39*sat(s.attack.charge);
    }else{
        if(s.attack.casting && (s.magic==4||s.magic==5)){g.point=s.attack.target;g.contact=true;}
        if(s.magic==4)g.radius=s.attack.charge>=1.65?3.38:brushRadius(Element::Meteor,sat(s.attack.charge/1.25));
        if(s.magic==1||s.magic==3||s.magic==0||s.magic==2||s.magic==9)g.radius=brushRadius(skill.element,sat(s.attack.charge/1.25));
        if(s.magic==5)g.radius=10.;
    }
    return g;
}
struct SpatialState {
    Orbit orbit;
    hands::GroundPull pull;
    ain::display::GlassStatus glass;
    hands::Action action[2]{};
    double until[2]{};
    std::array<std::array<V,26>,2> joints{};
    bool visible[2]{},showBones=true,showStatus=true,consumed=false;
    uint64_t spatialDrag=0,systemTap=0;
    double selectUntil=-1;
    V selectOrigin{},selectDirection{};
    Source source=Source::Head;
    void cancel(){
        pull.reset();orbit.drag=-1;spatialDrag=systemTap=0;selectUntil=-1;
        for(int j=0;j<2;j++){visible[j]=false;action[j]=hands::Action::None;until[j]=0;}
        glass={};consumed=false;
    }
};
} // namespace ain::play::xr
