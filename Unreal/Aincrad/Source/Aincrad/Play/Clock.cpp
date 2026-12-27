#include "Storm.h"
#include "Gait.h"
#include "SpellAim.h"

namespace ain::play {
void Session::stepWorld(double dt){
    sim.now+=dt;
    storm::advance(*this,dt);
    for(auto& bolt:sim.bolts){
        double old=bolt.age;
        bolt.age+=dt;
        if(bolt.age<=bolt.delay)continue;
        const bool arrived=bolt.age+1.e-8>=bolt.delay+bolt.duration;
        const V a=boltAt(bolt,old),b=boltAt(bolt,bolt.age),d=unit(b-a);
        const bool sweep=bolt.element==Element::Water || bolt.element==Element::Meteor;
        if(!sweep&&!arrived)continue;
        Hit h=sweep?trace(a,d,length(b-a)+.0001):
            trace(bolt.start,bolt.end-bolt.start,length(bolt.end-bolt.start)+.001);
        if(h.kind==Species::None&&!arrived)continue;
        V where=h.kind==Species::None?bolt.end:h.at;
        if(bolt.element==Element::Meteor){
            if(h.kind==Species::None)where=flat(bolt.end);
            area(bolt.element,where,2.5+.88*bolt.power,bolt.power,d,bolt.index);
        }else{
            area(bolt.element,where,brushRadius(bolt.element,bolt.power),bolt.power,d,bolt.index);
        }
        bolt.age=bolt.duration+bolt.delay;
    }
    sim.bolts.erase(std::remove_if(sim.bolts.begin(),sim.bolts.end(),
        [](const Bolt& b){return b.age>=b.delay+b.duration;}),sim.bolts.end());
    if(int(4.*sim.now)>sim.spreads){
        sim.spreads=int(4.*sim.now);
        std::vector<int> sparks;
        for(int i=0;i<Sim::width*Sim::width;i++){
            auto& patch=sim.ground[i];
            if(patch.type==Surface::Pond)continue;
            if(patch.until>0 && patch.until<=sim.now){
                if(patch.type==Surface::Flame)patch.type=Surface::Char;
                else if(patch.type==Surface::Frost)patch.type=Surface::Wet;
                else if(patch.type==Surface::Wet){
                    V p=storm::centre(i);
                    patch.type=std::abs(p.x-.42*std::sin(p.y))<1.37?Surface::Sand:Surface::Turf;
                }
                patch.until=patch.type==Surface::Wet?float(sim.now+6.):0.f;
            }
            if(patch.type!=Surface::Flame)continue;
            if(sim.spreads%3 || patch.until-sim.now<2.7)continue;
            int along=1+(i+sim.spreads)%2;
            int j=i+(along==1 ? Sim::width : ((i%Sim::width>Sim::extent)?1:-1));
            if(j<0 || j>=Sim::width*Sim::width || std::abs((j%Sim::width)-(i%Sim::width))>1)continue;
            int sid=i*103+sim.spreads*3;
            if(sim.ground[j].type==Surface::Turf && (sid%11)<3)sparks.push_back(j);
        }
        for(int k:sparks)sim.ground[k]={Surface::Flame,float(sim.now+3.48)};
        if(sim.at(sim.boar.p)==Surface::Flame)sim.boar.burn=1.14;
        if(sim.at(sim.boar.p)==Surface::Wet){sim.boar.wet=6.;sim.boar.burn=0;}
    }
    stepBody(dt);
}
void Session::advance(const World& world,const Command& cmd,double dt){
    voluntaryTravel=0;
    if(!std::isfinite(dt)||dt<=0)return;
    dt=std::min(dt,.25);
    const double frameTime=dt;
    const bool connected=cmd.tracked && std::isfinite(dot(cmd.headOffset,cmd.headOffset));
    if(!connected){
        if(hasTracking)rest();
        hasTracking=false;return;
    }
    if(!hasTracking){hasTracking=true;rest();return;}
    headOffset=cmd.headOffset;
    if(cmd.look && std::isfinite(cmd.yaw) && std::isfinite(cmd.pitch)){
        player.yaw=cmd.yaw;
        player.pitch=std::clamp(cmd.pitch,-1.546,1.546);
    }
    if(waitingRelease && !cmd.press && !cmd.release && !cmd.palms[0].held && !cmd.palms[1].held)waitingRelease=false;
    useSpatialCombat=cmd.physical;
    const Entry before=mode;
    if(cmd.order!=Order::None)act(cmd.order);
    // Narration, hotkeys and old saves can reach the field without visiting
    // the new defeat button. All returns use the same recovery transition.
    if(mode==Entry::Field && defeated() && (page==Page::Hidden || cmd.choose>=0))recoverTrial();
    if(page==Page::Appearance && std::isfinite(cmd.parameter)){
        if(cmd.order==Order::Hue){
            kept.glass.mode=GlassMode::Tint;kept.glass.hue=sat(cmd.parameter);kept.revision++;
        }else if(cmd.order==Order::TintStep || cmd.order==Order::TintValue){
            const double target=cmd.order==Order::TintStep?kept.glass.strength+cmd.parameter:.08+.75*sat(cmd.parameter);
            const double strength=std::clamp(target,.08,.83);
            if(std::abs(kept.glass.strength-strength)>.0001 || kept.glass.mode!=GlassMode::Tint){
                kept.glass.mode=GlassMode::Tint;kept.glass.strength=strength;kept.revision++;
            }
        }
    }
    if(mode==Entry::Idle){elapsed+=dt;return;}
    if(mode==Entry::Starting){
        elapsed+=dt;
        if(arrival.enabled?arrival.advance(dt):elapsed-entered>=2.38){
            mode=Entry::Field;page=Page::Hidden;
            emit(Sound::Reveal,head()+aim()*.73,.70);
        }
        return;
    }
    if(mode==Entry::Paused){
        elapsed+=dt;offline(dt);return;
    }
    if(before==Entry::Paused){elapsed+=dt;return;}
    const Finger previous=hand[dominant];
    int count=std::max(1,int(std::ceil(dt*90.-1e-8)));
    dt/=count;
    for(int i=0;i<count;i++){
        bool first=i==0;
        elapsed+=dt;offline(dt);
        cooldown=std::max(0.,cooldown-dt);
        V prior=feet();
        impactStop=std::max(0.,impactStop-dt);
        attackFreeze=std::max(0.,attackFreeze-dt);
        if(cmd.physical){
            if(bodyMove==0 && recoilSpan<=0 && canPlayThrough(cmd.order)){
                moveBody(world,cmd.bodyStep/double(count),dt,true);
                voluntaryTravel+=length(flat(feet()-prior));
            }
            Command packet=cmd;
            if(!first)packet.roll=0;
            stepMotion(world,packet,dt);
        }
        if(canPlayThrough(cmd.order) && !attack.drawing && !bodyMove && recoilSpan<=0 &&
           std::isfinite(cmd.drive) && std::isfinite(cmd.strafe) &&
           (std::abs(cmd.drive)>.001 || std::abs(cmd.strafe)>.001)){
            auto beforeMove=player;
            ain::step(world,player,{std::clamp(cmd.drive,-1.,1.),std::clamp(cmd.strafe,-1.,1.),false},dt);
            if(!permitted(feet()))player=beforeMove;
        }
        feetDistance+=length(flat(feet()-prior));
        if(feetDistance>.852){feetDistance-=.852;emit(Sound::Foot,feet(),.36);}
        stepObjects(cmd,dt,first);
        if(first && cmd.physical && cmd.jab && !cmd.gripped && !cmd.cancel && !cmd.treasurePick && canPlayThrough(cmd.order))
            fistContact(cmd.fistFrom,cmd.fistTo,cmd.punchSpeed);
        if(first && cmd.physical && cmd.gripped && cmd.sweep && equipped==Tool::Sword && technique!=8 &&
           canPlayThrough(cmd.order) && !stopped && !attack.casting && cmd.sweepSpeed>1.55){
            if(cmd.swingStart && elapsed-lastWind>.108){
                emit(Sound::Swipe,cmd.point,std::clamp(cmd.sweepSpeed/6.,.26,.95),-7,
                    Element::Physical,unit(cmd.point-cmd.previousPoint));
                lastWind=elapsed;
            }
            // Test along the entire blade between frames, including the inner edge.
            // Damage can be awarded once per motion, irrespective of sample rate.
            if(technique==0 && impactStop<=0 && cooldown<=0){
                for(int slice=0;slice<=8 && cooldown<=0;slice++){
                    double u=1.-slice/9.;
                    V a=cmd.previousRoot*(1-u)+cmd.previousPoint*u;
                    V b=cmd.root*(1-u)+cmd.point*u;
                    if(length(b-a)>.0005)physicalHit(a,b,cmd.sweepSpeed);
                }
            }
        }
        if(!cmd.physical && first && previous.valid && hand[dominant].valid && !waitOpen[dominant] &&
           !cmd.press && !cmd.release && length(hand[dominant].bladeEnd-head())<2.5 &&
           length(previous.bladeEnd-previous.grasp.p)>.22 && length(hand[dominant].bladeEnd-hand[dominant].grasp.p)>.22){
            V a=previous.bladeEnd,b=hand[dominant].bladeEnd;
            physicalHit(a,b,length(b-a)/frameTime);
        }
        stepTools(cmd,dt,first);
        bool reversing=attack.casting && attack.tool==Tool::Spell && attack.index==7 && attack.charge>=.32;
        if(stopped || reversing)continue;
        historyClock+=dt;
        if(historyClock>=.08){
            historyClock-=.08;
            if(history.size()>=112)history.pop_front();
            history.push_back({sim});
        }
        if(first && cmd.physical && cmd.shield.bash && canPlayThrough(cmd.order) && !bodyMove)
            bashShield(cmd.shield);
        if(attackFreeze<=0)stepAttack(dt);
        if(sim.weather.active)storm::prepare(*this,world);
        stepWorld(dt);
        auto lastPose=motionSample(sim.boar);
        sim.boar.towed=false;
        if(cmd.physical && cmd.grabbing!=Species::None)drawCloser(world,cmd,dt);
        if(impactStop<=0)stepEnemy(world,dt,cmd);
        updateMotion(sim.boar,lastPose,feet(),dt);
    }
}
} // namespace ain::play
