#include "Play.h"
namespace ain::play {
void Session::moveBody(const World& world,V stepDelta,double dt,bool slide){
    const V delta=flat(stepDelta);
    const double distance=length(delta);
    if(!(distance>1.e-7&&distance<1.5))return;
    // Forced motion uses exactly the same stair and wall constraints as walking.
    const int n=std::max(1,int(std::ceil(distance/.034)));
    const double travel=std::max(dt,distance/3.4);
    V v=delta/(3.4*travel);
    Input axesIn{dot(v,heading(player.yaw)),dot(v,heading(player.yaw+pi/2)),false};
    for(int i=0;i<n;i++){
        Player before=player;
        step(world,player,axesIn,travel/n);
        if(!permitted(feet())){
            const V attempted=feet();
            player=before;
            if(!slide)return;
            // A hand stroke meeting the side of the apple stand must still
            // advance along its edge. Keep impact and roll distances unchanged.
            V normal{};
            auto boundary=[&](V centre,double radius){
                if(length(flat(attempted-centre))<radius)normal=unit(flat(feet()-centre));
            };
            boundary(tray,.623);boundary(firewood,.609);
            if(chestReady())boundary(kept.chest.p,.791);
            if(length(normal)<.8)return;
            V tangent=v-normal*std::min(0.,dot(v,normal));
            if(length(tangent)<.0001)return;
            const Input along{dot(tangent,heading(player.yaw)),dot(tangent,heading(player.yaw+pi/2)),false};
            step(world,player,along,travel/n);
            if(!permitted(feet())){player=before;return;}
        }
    }
}
void Session::stepMotion(const World& w,const Command& c,double dt){
    if(mode!=Entry::Field || !hasTracking)return;
    if(((c.roll>=8&&c.roll<=10)||c.roll==12) && bodyMove==0 && !stopped && !attack.casting && attack.index<0 &&
       canPlayThrough(c.order) && recoilSpan==0 && cooldown<=0){
        bodyMove=c.roll==12?10:c.roll;bodyAge=0;bodySpan=1.18;bodyStart=feet();bodyYaw=player.yaw+(c.roll==12?pi:0.);
        const double offset=bodyMove==10?0.:(bodyMove==8?-1.:1.)*pi*.5;
        const V requested=flat(c.rollDirection);
        if(std::abs(length(requested)-1.)<.01)bodyYaw=std::atan2(requested.x,requested.y)-offset;
        lunge=heading(bodyYaw+offset)*1.92;
        lungeSpan=.67;lungeAge=-.215;cooldown=1.22;
        emit(Sound::Swipe,head()-Z*.58,.44,-9);
    }
    if(bodyMove!=0){
        bodyAge+=dt;
        if(bodyAge>=bodySpan){bodyMove=0;bodyAge=bodySpan=0;}
    }
    auto displace=[&](V goal,double& age,double& span,bool slide=false){
        if(span<=0)return;
        const double old=smooth(age/span);age+=dt;
        V request=goal*(smooth(age/span)-old);
        moveBody(w,request,dt,slide);
        if(age>=span){age=span=0;}
    };
    if(impactStop<=0&&!stopped)displace(lunge,lungeAge,lungeSpan);
    displace(recoil,recoilAge,recoilSpan,true);
}
void Session::hitPause(V p,double span){
    if(!useSpatialCombat)return;
    strikeAt=p;lastContact=elapsed;
    impactStop=std::max(impactStop,span);
    attackFreeze=std::max(attackFreeze,span);
}
} // namespace ain::play
