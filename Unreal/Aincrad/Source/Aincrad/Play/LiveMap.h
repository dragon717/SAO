#pragma once
#include "ResidentMarks.h"

namespace ain::play {
// Static places use absolute world metres. Gameplay objects and residents
// arrive in local metres, so conversion happens once at the map boundary.
struct LiveMap {
    enum Id { PlayerMark, Fruit, Beast, Cache, Scout, Potter, Herbalist, Orchard, Warden, Smith, Bard, Courier,
              Field, Square, Guild, Market, Bridge, Lake, Tower, Stair, MarkCount };
    struct Marker {V world{};bool present=false;};
    std::array<Marker,MarkCount> points{},published{};
    uint64_t blockKey=0;
    static constexpr double halfW=283.,halfH=183.,cx=917.,cy=433.;
    static constexpr double nearSpan=14.,farSpan=13400.,startSpan=28.;
    V centre{},player{},lastPlane{},pressPoint{},panStart{};
    double span=startSpan,headingRad=0.,lastSample=-10.;
    int selected=-1,level=1;
    bool following=true,centred=false,panning=false,dragged=false,threat=false;
    unsigned revision=0;
    double pixels()const{return (2.*halfH-32.)/span;}
    V project(V at)const{const auto p=(at-centre)*pixels();return {p.x,-p.y,0};}
    V worldAt(V uv)const{return centre+V{uv.x,-uv.y,0}/pixels();}
    static V limit(V p){
        p.x=std::clamp(p.x,-5000.,5000.);p.y=std::clamp(p.y,-5000.,5000.);
        return p;
    }
    double zoom()const{return sat(std::log(farSpan/span)/std::log(farSpan/nearSpan));}
    void setZoom(double t){
        if(!std::isfinite(t))return;
        const double next=farSpan*std::pow(nearSpan/farSpan,sat(t));
        if(std::abs(span-next)<1.e-5)return;
        span=next;
        if(following)centre=player;
        ++revision;
    }
    void nearMe(){
        selected=-1;following=true;centred=true;span=startSpan;centre=player;++revision;
    }
    void overview(){
        selected=-1;following=false;centred=true;span=farSpan;centre={};++revision;
    }
    void focus(int id){
        if(id<0 || id>=MarkCount || !points[id].present)return;
        if(id==PlayerMark){nearMe();return;}
        selected=id;following=false;centred=true;
        const V delta=flat(points[id].world-player);
        centre=player+delta*.5;
        span=std::clamp(std::max({startSpan,std::abs(delta.x)*.85,std::abs(delta.y)*1.36}),nearSpan,farSpan);
        ++revision;
    }
    void next(){
        for(int j=0;j<MarkCount;j++){
            int i=((selected<1?0:selected)+j+1)%MarkCount;
            if(i!=PlayerMark && points[i].present){focus(i);return;}
        }
    }
    bool shown(int id)const{
        if(!points[id].present)return false;
        if(id==selected || id==PlayerMark)return true;
        if(span>2200.)return id==Tower || id==Lake || id==Square;
        return !(span>670 && id<Field) && !(id==Field && span<70);
    }
    // A leader keeps the real coordinate visible when symbols would touch.
    // One deterministic layout drives both the artwork and the hit targets.
    using Pins=std::array<V,MarkCount>;
    Pins pins()const{
        Pins result{};
        result[0]=project(player);
        for(int j=1;j<MarkCount;j++)if(shown(j)){
            const auto at=project(points[j].world);
            auto p=at;
            if(std::abs(at.x)<300. && std::abs(at.y)<200.){
                for(int pass=0;pass<3;pass++){
                    bool moved=false;
                    for(int k=0;k<j;k++)if(shown(k)){
                        auto d=p-result[k];
                        const double space=k?27.:32.;
                        if(dot(d,d)>=space*space)continue;
                        if(length(d)<.001)d={1,-1,0};
                        if(!k && j==Square && span>2200.)d={-1.,-.29,0};
                        p=result[k]+unit(d)*(space+.5);moved=true;
                    }
                    if(!moved)break;
                }
            }
            result[j]=p;
        }
        return result;
    }
    V pin(int id)const{return pins()[id];}
    static bool inside(V p){
        return std::abs(p.x)<=260. && p.y>=-158. && p.y<=122. &&
               !(p.x>204. && p.y< -104.);
    }
    void begin(V uv){
        pressPoint=lastPlane=uv;panStart=centre;panning=true;dragged=false;
    }
    bool pan(V uv){
        if(!panning || !std::isfinite(dot(uv,uv)))return false;
        if(length(uv-lastPlane)>350.){panning=false;return false;}
        lastPlane=uv;
        const V d=uv-pressPoint;
        if(!dragged && length(d)<9.)return true;
        dragged=true;following=false;
        const auto next=limit(panStart+V{-d.x,d.y,0}/pixels());
        if(length(next-centre)*pixels()>.15){centre=next;++revision;}
        return true;
    }
    void end(bool cancelled=false){
        if(!panning)return;
        panning=false;
        if(cancelled || dragged)return;
        if(pressPoint.y>=132. || (pressPoint.x>203. && pressPoint.y< -103.))return;
        const auto marks=pins();
        double best=25.;int found=-1;
        for(int j=MarkCount-1;j>=0;--j)if(shown(j)){
            if(!inside(marks[j]))continue;
            double d=length(marks[j]-pressPoint);
            if(d<best){best=d;found=j;}
        }
        if(found==PlayerMark)nearMe();
        else{
            following=false;selected=found;
            if(found<0)centre=limit(worldAt(pressPoint));
            else if(span>1400.){centre=points[found].world;span=found==Field?startSpan:220.;}
            ++revision;
        }
    }
    void sample(const Session& s,bool opening=false){
        // Only the page samples the map. Stop publishing when the projected
        // positions and facing settle, including during a time stop.
        if(!opening && s.elapsed>=lastSample && s.elapsed-lastSample<.083)return;
        lastSample=s.elapsed;
        bool dirty=opening;
        player=s.player.foot;
        const int floor=player.z>levelRise-.5?2:1;
        if(level!=floor){level=floor;centred=false;}
        if(!centred){nearMe();dirty=true;}
        if(following && !panning && length(flat(centre-player))*pixels()>=1.5){centre=player;dirty=true;}
        // Always retain current metres for selection and distance readouts.
        // Quantisation applies only to the published pixels.
        auto record=[&](int id,V p,bool show=true){points[id]={p,show};};
        if(opening || std::abs(std::remainder(s.player.yaw-headingRad,2*pi))>.015){headingRad=s.player.yaw;dirty=true;}
        const bool danger=s.sim.boar.phase==Phase::Rush || s.sim.boar.phase==Phase::Tell;
        const bool changeThreat=danger!=threat;threat=danger;
        const auto& fruit=s.kept.fruit;
        record(PlayerMark,player);
        record(Fruit,origin+fruit.pose.p,!fruit.stowed && fruit.hand<0);
        record(Beast,origin+s.sim.boar.p,level==1 && s.sim.boar.phase!=Phase::Down && !s.defeated());
        record(Cache,origin+s.kept.chest.p,level==1 && s.chestReady() && !s.kept.chest.claimed);
        for(int i=0;i<8;i++)record(Scout+i,origin+people::town::mark(s,i),level==1);
        record(Field,origin,level==1);record(Square,plaza,level==1);record(Guild,palace,level==1);
        record(Market,{66,-4772,0},level==1);record(Bridge,{157,-2820,0},level==1);
        record(Lake,{312,-2792,0},level==1);record(Tower,maze,level==1);record(Stair,{0,stairEnd,levelRise});
        if(selected>=0 && !points[selected].present){selected=-1;dirty=true;}
        for(int j=0;j<MarkCount;j++){
            auto& old=published[j];
            const auto p=project(points[j].world);
            const bool visible=shown(j) && (j==PlayerMark || selected==j ||
                (std::abs(p.x)<=300. && std::abs(p.y)<=200.));
            if(visible!=old.present || (visible && (opening || length(p-old.world)>=.7 ||
               (j==Beast && changeThreat)))){
                old={p,visible};dirty=true;
            }
        }
        uint64_t key=0;
        if(level==1 && span<600. && length(flat(centre-origin))<span*1.5+32.){
            auto add=[&](double v){key=key*1099511628211ull+uint64_t(std::llround(v*2.));};
            for(const auto& block:s.sim.blocks){
                const auto q=project(origin+block.position);
                if(std::abs(q.x)>290 || std::abs(q.y)>200)continue;
                add(q.x);add(q.y);add(block.half.x*pixels());add(block.half.y*pixels());
                add(block.angle.z*std::max(block.half.x,block.half.y)*pixels());add(int(block.material)+1);
            }
        }
        if(key!=blockKey){dirty=true;blockKey=key;}
        if(dirty)++revision;
    }
};
} // namespace ain::play
