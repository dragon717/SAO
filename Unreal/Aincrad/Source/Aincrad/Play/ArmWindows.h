#pragma once
#include "CurvedGlass.h"

namespace ain::play {
// The axis goes through the player's standing reference, never the eyes.
// Azimuth and height are independent for each sheet. Pixel X measures arc
// length, so a fingertip and a printed point share exactly the same inverse.
struct ArmWindows {
    enum Layer { Book, Map, GM };
    static constexpr double bookDensity=1428.,density=1660.;
    static constexpr double pixels(Layer l){return l==Book?bookDensity:density;}
    static constexpr int mapBar=36,gmBar=53,mapClose=54,gmClose=56;
    static constexpr bool shell(int id){return id==57 || id==58 || id==59 || id==91;}
    static constexpr bool toolbar(int id){
        return id==59 || id==91 || (id>=33 && id<=35) || id==49 || (id>=79 && id<=81) || (id>=103 && id<=105);
    }
    static constexpr Layer layer(int id){
        if((id>=32 && id<=39) || id==mapClose || id==57 || id==59 || id==92)return Map;
        if((id>=79 && id<=84) || id==99 || (id>=49 && id<=53) || id==gmClose || id==58 || id==91 || id==93 || id==85 || (id>=101 && id<=126))return GM;
        return Book;
    }
    static constexpr bool inner(int id){return layer(id)!=Book && !shell(id);}
    static constexpr bool houses(int host,int id){
        return shell(host) && inner(id) && layer(host)==layer(id) && toolbar(host)==toolbar(id);
    }
    static bool handle(int id){return id==mapBar || id==gmBar;}
    struct Window {
        bool open=false,placed=false;
        double yaw=0,height=-.064;
        Pose pose{};
    };
    Window map,gm;
    bool stacked=false;
    Layer front=Book;
    static Layer requested(const Session& s){
        if(!s.canPlay())return Book;
        if(s.mapOpen && (!s.gmOpen || s.mapLast))return Map;
        return s.gmOpen?GM:Book;
    }
    double radius=arc::menuDepth,baseYaw=0;
    V base{};
    Layer moving=Book;
    V last{};
    Window& get(Layer l){return l==Map?map:gm;}
    const Window& get(Layer l)const{return l==Map?map:gm;}
    bool any()const{return map.open || gm.open;}
    static double mid(Layer l){return l==Map?917.:898.;}
    static double halfWidth(Layer l){return l==Map?284.:264.;}
    static double angle(double a){return std::remainder(a,2.*pi);}
    void place(Layer id,double yaw){
        auto& w=get(id);
        w.yaw=angle(yaw);w.placed=true;
    }
    void position(Layer id){
        auto& w=get(id);
        const double a=w.yaw-(mid(id)-800.)/(density*radius);
        w.pose={base+heading(a)*radius+Z*w.height,axes(a)};
    }
    void sync(const Session& s,double reach){
        if(!any())baseYaw=s.player.yaw;
        base=s.head()-s.headOffset;
        radius=std::clamp(reach,.36,.58);
        stacked=s.mapOpen && s.gmOpen;
        front=requested(s);
        map.open=front==Map;
        gm.open=front==GM;
        if(!any()){moving=Book;return;}
        const auto id=map.open?Map:GM;
        auto& w=get(id);
        if(!w.placed){
            const auto& back=get(id==Map?GM:Map);
            w.height=stacked && back.placed?back.height:std::min(-.068,.25*radius-301./density);
            place(id,stacked && back.placed?back.yaw:s.player.yaw);
        }
        position(id);
        if(moving!=Book && !get(moving).open)moving=Book;
    }
    // Omit only sheets under a foreground book. Stowed sheets keep their
    // world heading, height and content. Never push them aside in combat.
    void reserveBook(const Pose& book){
        const auto d=book.p-base;
        const double a=std::atan2(d.x,d.y);
        for(auto id:{Map,GM}){
            auto& w=get(id);
            if(!w.open)continue;
            const double offset=angle(w.yaw-a);
            const double extent=(offset>0.?410.:290.)/(bookDensity*std::max(.30,length(flat(d))));
            if(std::abs(offset)<extent+(halfWidth(id)+18.)/(density*radius))w.open=false;
        }
    }
    void turnBy(double yaw){
        baseYaw=angle(baseYaw+yaw);
        for(auto id:{Map,GM})if(get(id).placed)get(id).yaw=angle(get(id).yaw+yaw);
    }
    bool begin(int id,V point){
        if(!handle(id) || !get(layer(id)).open || moving!=Book || !std::isfinite(dot(point,point)))return false;
        last=point;moving=layer(id);return true;
    }
    bool drag(V p){
        if(moving==Book)return false;
        auto& w=get(moving);
        const auto d=p-last;
        if(!(length(d)<.24)){moving=Book;return false;}
        // A near finger follows the arc exactly. For a remote pinch the
        // physical hand supplies a tangent delta, independent of head motion.
        const double r=length(flat(p)),old=length(flat(last));
        const double da=r>.72*radius && old>.72*radius?
            angle(std::atan2(p.x,p.y)-std::atan2(last.x,last.y)):
            dot(d,heading(w.yaw+pi*.5))/radius;
        last=p;
        place(moving,w.yaw+da);
        w.height=std::clamp(w.height+d.z,-.145,.077);
        position(moving);
        return true;
    }
    // Both tools occupy the same slot. Only the front window is submitted.
    // The back layer owns no pixels or touch regions while it is covered.
    double width()const{return any()?1950.:1600.;}
    double shift(Layer id)const{
        if(!any())return 0.;
        return id==Book?600.:300.-mid(id);
    }
};
} // namespace ain::play
