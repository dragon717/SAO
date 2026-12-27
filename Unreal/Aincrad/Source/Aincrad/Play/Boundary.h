#pragma once
#include "DirectContact.h"

namespace ain::play::xr {
// While a boundary blocks the simulation, this small panel is the only
// consumer of input. It owns its position and uses real (unpaused) time.
struct Boundary {
    Interface ui;
    DirectContact fingers[2];
    V origin{},prior{};
    double yaw=0.,opened=0.;
    int contact=-1;
    uint64_t owner=0;
    bool active=false,failed=false,confirmed=false;
    bool triggers[2]{};
    void reset(){*this={};}
    void open(V eye,double facing,double now,const SpatialSettings& preferences){
        if(active)return;
        reset();active=true;origin=eye;yaw=facing;opened=now;
        ui.settings=preferences;
        ui.page=Page::Hold;ui.initialized=true;
        ui.plane={eye+heading(yaw)*preferences.reach-Z*.053,axes(yaw)};
        ui.count=3;
        ui.panels[0]={800,323,220,49,24.5,90};
        ui.panels[1]={800,407,510,95,47.5,86};
        ui.panels[2]={800,521,272,82,41,127};
    }
    void end(uint64_t token){
        if(owner==token){owner=0;contact=-1;}
    }
    void begin(uint64_t token,int id,V point,double now){
        if(!active || !token || owner || !ui.enabledControl(id) || now-opened<.12 ||
           !std::isfinite(dot(point,point)))return;
        owner=token;contact=id;prior=point;
    }
    void drag(uint64_t token,V point){
        if(owner!=token || !token || (contact!=90 && contact!=86))return;
        V delta=point-prior;prior=point;
        if(!(length(delta)<.20)){end(token);return;}
        const auto axes=ui.plane.r;
        V local=axes.local(ui.plane.p+delta-origin);
        ui.plane.p=origin+axes.world({std::clamp(local.x,-.29,.29),ui.settings.reach,
                                     std::clamp(local.z,-.26,.19)});
    }
    void finish(uint64_t token,int id,bool cancel=false){
        if(!token || token!=owner)return;
        if(!cancel && id==127 && contact==127)confirmed=true;
        end(token);
    }
    void tip(int side,V point,double time,bool tracked){
        const uint64_t token=(1ull<<62)+uint64_t(side);
        if(!tracked){end(token);fingers[side].cancel();return;}
        auto h=fingers[side].sample(ui,point,time,true);
        if(h.press>0){
            begin(token,h.press,point,time);
            if(h.press==127)finish(token,127);
        }
        if(h.captured)drag(token,point);
        else end(token);
    }
    void style(){
        for(int i=0;i<ui.count;i++){
            auto& p=ui.panels[i];
            p.hot=owner && contact==p.id?1.:0.;
            p.press=contact==127 && p.id==127?1.:0.;
        }
    }
    // A saved capsule can be legal with only a few millimetres of clearance.
    // In that case rebasing the headset alone immediately trips the same wall.
    // On an explicit reset, walk a copy of the capsule away from that wall.
    static V makeRoom(const Session& game,const World& world,V foot){
        auto clear=[&](V p,double radius){
            for(int k=0;k<16;++k)
                if(!canStand(world,game.player,p+heading(k*pi/8.)*radius))return false;
            return true;
        };
        if(clear(foot,.14))return foot;
        V best=foot;
        double distance=.361;
        for(int k=0;k<16;++k){
            auto probe=game.player;probe.foot=foot;probe.yaw=k*pi/8.;
            const V axis=heading(probe.yaw);
            for(int n=1;n<=12 && n*.03<distance;n++){
                step(world,probe,{1.,0.},.03/3.4);
                const V intended=foot+axis*(n*.03);
                if(length(flat(probe.foot-intended))>.002 || std::abs(probe.foot.z-foot.z)>.08 ||
                   !game.permitted(probe.foot-ain::play::origin))break;
                if(n>=3 && clear(probe.foot,.21)){
                    best=probe.foot;distance=n*.03;break;
                }
            }
        }
        return best;
    }
    bool recover(Session& game,const World& world,V safe,bool haveSafe){
        if(!active || !confirmed)return false;
        confirmed=false;
        V foot=game.player.foot;
        if(!canStand(world,game.player,foot) || !game.permitted(foot-ain::play::origin)){
            if(!haveSafe || length(safe-foot)>2.5 || !canStand(world,game.player,safe) ||
               !game.permitted(safe-ain::play::origin)){failed=true;return false;}
            foot=safe;
        }
        foot=makeRoom(game,world,foot);
        game.player.eyeZ+=foot.z-game.player.foot.z;game.player.foot=foot;
        game.headOffset={};
        reset();return true;
    }
};
}
