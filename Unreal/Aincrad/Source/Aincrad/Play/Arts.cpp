#include "Storm.h"
#include "Play.h"
#include "SpellAim.h"
namespace ain::play {
namespace {
V aimDirection(const Session& s,const Command& c){
    if(c.hasRay && std::abs(length(c.ray)-1)<.1)return unit(c.ray);
    return s.aim();
}
V aimStart(const Session& s,const Command& c){
    if(c.hasRay && length(c.rayOrigin-s.head())<1.74)return c.rayOrigin;
    return s.head();
}
V castSource(const Session& s,const Command& intent){
    const auto& hand=s.hand[s.dominant];
    if(intent.physical && intent.gripped)return intent.muzzle;
    if(s.magic==9){
        if(hand.valid)return hand.grasp.p+Z*.115;
        return s.head()+axes(s.player.yaw,s.player.pitch).world({.172,.51,-.112});
    }
    if(hand.valid)return hand.grasp.p;
    return s.head()+axes(s.player.yaw,s.player.pitch).world({.27,.46,-.20});
}
V target(const Session& s,V start,V dir,double reach){
    if(s.useSpatialCombat)return spellAim(s,start,dir);
    Hit hit=s.trace(start,dir,reach);
    if(hit.kind!=Species::None)return hit.at;
    return flat(start+unit(flat(dir))*std::min(11.4,reach));
}
}
void Session::aggroBoar(){
    if(sim.boar.phase!=Phase::Graze)return;
    auto& b=sim.boar;b.phase=Phase::Approach;b.timer=.69;b.struck=false;
    if(length(flat(feet()-b.p))>.05)b.facing=unit(flat(feet()-b.p));
    emit(Sound::Alert,b.p,.56);
}
void Session::fistContact(V from,V to,double speed){
    auto& b=sim.boar;
    if(cooldown>0 || speed<.82 || speed>13. || !std::isfinite(speed) || !hasTracking ||
       page!=Page::Hidden || mode!=Entry::Field || stopped || kept.fruit.hand==dominant ||
       attack.index>=0 || b.phase==Phase::Down || b.phase==Phase::Lost)return;
    const V travel=to-from;
    if(!(length(travel)>.0001 && length(travel)<.39 && length(to-head())<1.41))return;
    // Test the moving knuckles against the shoulder, cheek and snout. A
    // punch cannot reach across a wall or create a sword wound.
    const V front=unit(flat(b.facing));
    V impact{};double best=1.e6;
    for(int i=0;i<5;i++){
        const double offset[]={-.41,-.14,.17,.48,.70};
        const double height[]={.63,.71,.73,.67,.56};
        const double radius[]={.396,.453,.483,.378,.237};
        V centre=b.p+front*offset[i]+Z*height[i];
        V nearest=closest(centre,from,to);
        const double d=length(nearest-centre);
        if(d>radius[i]+.068 || d>best || dot(unit(travel),unit(centre-from))<-.04)continue;
        auto cover=trace(head(),nearest-head(),std::max(.02,length(nearest-head())-.04));
        if(cover.kind==Species::Ruin||cover.kind==Species::Wood||cover.kind==Species::Box)continue;
        impact=nearest;best=d;
    }
    if(best>1.)return;
    aggroBoar();
    const double strength=sat((speed-.82)/3.7);
    const V push=length(flat(travel))>.001?unit(flat(travel)):unit(flat(b.p-feet()));
    wound(8.+12.*strength,b.p,.3,false,push*(.52+1.37*strength));
    b.stun=std::max(b.stun,.071+strength*.17);
    b.reaction=.47;b.force=.61+.32*strength;
    V side=cross(b.facing,Z);
    const double tangent=dot(push,side);
    b.sideImpulse=std::clamp(tangent*1.22+(dot(impact-b.p,side)>0?.51:-.51),-.98,.98);
    hitPause(impact,.024+.025*strength);cooldown=.285;
    for(auto it=events.rbegin();it!=events.rend() && elapsed-it->time<.001;++it){
        if(it->cue==Sound::Hit){it->pos=impact;it->dir=-unit(travel);it->id=-11;break;}
    }
}
void Session::physicalHit(V from,V to,double speed){
    if(cooldown>0 || speed<=1.55 || speed>18. || !hasTracking || page!=Page::Hidden ||
        mode!=Entry::Field || stopped || equipped!=Tool::Sword || kept.fruit.hand==dominant || attack.index>=0)return;
    const auto& grip=hand[dominant];
    V animal=sim.boar.p+Z*.714;
    // Hit the swept blade, including both ends of the shaft.
    const bool living=sim.boar.active() || sim.boar.phase==Phase::Graze;
    bool hit=living && length(closest(animal,from,to)-animal)<.76;
    Hit surface=trace(from,unit(to-from),length(to-from)+.041);
    if(grip.valid){
        V guard=grip.grasp.p;
        if(living && length(closest(animal,guard,to)-animal)<.51)hit=true;
        Hit shaft=trace(guard,unit(to-guard),length(to-guard)+.035);
        if(shaft.kind!=Species::None)surface=shaft;
    }
    if(surface.kind==Species::Ruin || surface.kind==Species::Wood){
        area(Element::Physical,surface.at,.68,sat(speed/7.),unit(to-from),surface.id);
        hitPause(surface.at,.054);cooldown=.37;
    }else if(surface.kind==Species::Splint){
        if(chop(surface.at,to-from,surface.id))hitPause(surface.at,.044);
        cooldown=.37;
    }else if(hit){
        aggroBoar();
        V contact=closest(animal,from,to);
        wound(27.,animal,.16,false,unit(flat(to-from))*.69);
        swordContact(contact,to-from,sat(speed/6.));
        cooldown=.37;
    }else if(surface.kind==Species::Water){emit(Sound::Splash,surface.at,.58);cooldown=.24;}
}
void Session::strikeMeteor(const Bolt& bolt){
    double span=length(bolt.end-bolt.start);
    Hit h=trace(bolt.start,bolt.end-bolt.start,span+.08);
    V p=h.kind==Species::None?bolt.end:h.at;
    area(Element::Meteor,p,2.5+.88*bolt.power,bolt.power,unit(bolt.end-bolt.start),bolt.index);
}
void Session::strikeBeat(int k){
    int index=attack.index;
    V dir=attack.direction;
    V at=attack.target;
    const double force=attack.charge;
    if(index==0){
        bool contact=false;
        auto& b=sim.boar;
        V sight=flat(b.p-feet());
        const double reach=2.80+sat(force)*.39;
        const double strength=std::max(.22,sat(force));
        V nearHead=head()-Z*.28;
        Hit h=trace(nearHead,unit(attack.cursor),reach);
        if(h.kind==Species::Splint)contact=chop(h.at,dir,h.id);
        if(h.kind==Species::Wood || h.kind==Species::Ruin){
            area(Element::Physical,h.at,.76,strength,dir,h.id);
            contact=true;
        }
        if(b.active() && dot(unit(sight),dir)>=.30 && length(sight)<=reach && std::abs(b.p.z-feet().z)<1.68){
            Hit path=trace(nearHead,unit(b.p+Z*.7-nearHead),reach+.62);
            if(path.kind==Species::Boar){
                wound(force>.58?46.+force*22.:27.,b.p,.22,false,dir*(.89+force));
                swordContact(path.at,attack.firstRay,force);
                contact=true;
            }
        }
        if(h.kind==Species::Water){emit(Sound::Splash,h.at,.37);contact=true;}
        if(!contact)emit(Sound::Miss,nearHead+dir*.62,.48);
        else emit(Sound::Swipe,nearHead+dir*.86,.69,index,Element::Physical,dir);
        return;
    }
    auto cue=[&](Sound type,double level){emit(type,at,level,index,art(index).element,dir);};
    const double priorHealth=sim.boar.hp;
    switch(index){
        case 1:
            area(Element::Gust,at+Z*.51,3.14,.2074,dir,101);
            wound(14.64,at,3.14);cue(Sound::Swipe,.73);break;
        case 2:
            area(Element::Gust,at+Z*.51,1.71,.34,dir,102);
            wound(24,at,1.71);cue(Sound::Arc,.81);break;
        case 3:
            area(Element::Gust,at,4.983,1.24,Z,103);
            wound(43.,at,4.46,false,dir*2.2);cue(Sound::Rumble,.85);break;
        case 4:
            if(k==0){area(Element::Physical,at,1.7,.23,Z,104);wound(11.,at,2.01);cue(Sound::Rumble,.35);}
            else {area(Element::Meteor,at,5.36,.82,Z,104);wound(36.,at,4.64,false,dir*3.8);}
            break;
        case 5:
            area(Element::Fire,at,2.34,.521,dir,105);wound(23.378,at,4.70);break;
        case 6:
            area(Element::Water,at,1.18+1.84*(.53+k*.27),.53+k*.27,dir,106);wound(16.,at,2.76);break;
        case 7:
            at=attack.origin+dir*(1.59+.73*k);
            area(Element::Frost,at,1.28,.72,dir,107);
            wound(5.3,at,1.18,true);break;
        default:break;
    }
    if(sim.boar.hp<priorHealth)swordContact(at+Z*.72,cross(dir,Z)*(k%2?-1.:1.),.74);
}
void Session::stepAttack(double dt){
    if(attack.index<0 || attack.tool!=Tool::Sword || attack.casting)return;
    const auto& spec=art(attack.index);
    attack.age+=dt;
    while(attack.nextBeat<spec.count && attack.age+1e-8>=spec.beats[attack.nextBeat]){
        strikeBeat(attack.nextBeat);
        ++attack.nextBeat;
    }
    if(attack.age>=spec.duration)attack={};
}
void Session::stepTools(const Command& cmd,double dt,bool edges){
    const bool reversingNow=attack.casting && attack.tool==Tool::Spell && attack.index==7 && attack.charge>=.32;
    if(mode==Entry::Field && !stopped && !reversingNow)stepWorldMagic(dt);
    V direction=aimDirection(*this,cmd),p=aimStart(*this,cmd);
    if(edges && cmd.cancel){cancel();return;}
    if(edges && cmd.choose>=0){
        cancel();
        if(cmd.book==Tool::Sword)technique=std::clamp(cmd.choose,0,8);
        if(cmd.book==Tool::Spell)magic=std::clamp(cmd.choose,0,9);
        equipped=cmd.book;page=Page::Hidden;
        emit(Sound::Touch,head()+direction*.6,.29,cmd.choose);
    }
    if(page!=Page::Hidden || equipped==Tool::Palm || kept.fruit.hand==dominant || waitingRelease)return;
    bool rayCut=(equipped==Tool::Sword && technique==8) || (equipped==Tool::Spell && magic==8);
    if(rayCut && cmd.physical){
        // One actual sweep defines a cutting plane through the selected ray.
        // No first press, second press, draw state or artificial time stop.
        if(edges && cmd.oneCut && cmd.gripped && cooldown<=0 && !stopped){
            V edge=cmd.cutAlong-direction*dot(cmd.cutAlong,direction);
            if(length(edge)>.015 && std::isfinite(dot(edge,edge))){
                const double width=std::clamp(.48+length(edge)*.75,.50,.91);
                edge=unit(edge);
                split(p,unit(direction-edge*width),unit(direction+edge*width));
                cleaveTreesAndRocks(p,unit(direction-edge*width),unit(direction+edge*width));
                emit(Sound::Swipe,cmd.muzzle,.65,-8,Element::Cleave,edge);
                cooldown=.38;
            }
        }
        return;
    }
    if(rayCut){
        if(edges && cmd.press){
            if(!attack.cutReady){
                attack={};attack.index=8;attack.tool=equipped;
                wasStopped=stopped;stopped=true;attack.cutReady=true;
                emit(Sound::Stop,head(),.57,8);return;
            }
            attack.drawing=true;attack.firstRay=direction;attack.origin=p;
            attack.current=direction;emit(Sound::Charge,p,.51,8);
        }
        if(attack.drawing)attack.current=direction;
        if(edges && cmd.release && attack.drawing){
            split(attack.origin,attack.firstRay,attack.current);
            cleaveTreesAndRocks(attack.origin,attack.firstRay,attack.current);
            stopped=wasStopped;attack={};
        }
        return;
    }
    if(edges && cmd.press && cooldown<=0 && attack.index<0 &&
       (!stopped || (equipped==Tool::Spell&&magic==7))){
        attack={};attack.index=equipped==Tool::Spell?magic:technique;attack.tool=equipped;
        attack.direction=unit(flat(direction));
        if(length(attack.direction)<.01)attack.direction=heading(player.yaw);
        attack.cursor=direction;
        attack.origin=feet();
        if(equipped==Tool::Sword){
            auto& spec=art(technique);
            V goal=attack.origin+attack.direction*spec.reach;
            Hit h=trace(feet()+Z*1.1,attack.direction,spec.reach);
            attack.target=h.kind==Species::None?goal:flat(h.at);
            attack.casting=technique==0;
            if(technique>0){
                cooldown=spec.duration;
                if(useSpatialCombat){
                    // Approach ends at the beat. The point of impact remains
                    // fixed in the world even if the player meets an obstacle.
                    constexpr double advance[]={0,.51,3.23,1.84,.57,2.19,1.18,1.35};
                    lunge=attack.direction*std::min(advance[technique],std::max(0.,length(flat(attack.target-feet()))-.51));
                    lungeSpan=std::max(.17,spec.beats[0]*.67);lungeAge=-spec.beats[0]*.31;
                    if(std::abs(dot(lunge,heading(player.yaw+pi*.5)))>1.10 || dot(lunge,heading(player.yaw))<-.93){
                        bodyMove=technique;bodyAge=0;bodySpan=spec.duration;
                        bodyStart=feet();bodyYaw=std::atan2(attack.direction.x,attack.direction.y);
                    }
                }
            }
            emit(Sound::Charge,head()+direction*.61,.47,technique,spec.element);
        }else{
            attack.casting=true;
            attack.channel=cmd.guard;
            attack.origin=castSource(*this,cmd);
            attack.target=cmd.worldPin?cmd.pinnedTarget:target(*this,p,direction,spell(magic).reach);
            attack.current=attack.target;
            emit(Sound::Charge,attack.target,.53,magic,spell(magic).element);
        }
    }
    if(attack.index<0 || !attack.casting)return;
    if(attack.tool==Tool::Spell)attack.origin=castSource(*this,cmd);
    attack.charge+=dt;
    if(attack.tool==Tool::Sword){
        if(edges && cmd.release){
            attack.casting=false;
            attack.charge=sat(attack.charge/1.14);
            attack.direction=unit(flat(direction));attack.cursor=direction;
            // Keep the same travel vector through contact, recoil and recovery.
            attack.firstRay=cross(attack.direction,Z)*(sim.boar.wounds%2==0?-1.:1.)-Z*.56;
            // 普通近战挥剑可砍击面前活树（蓄力>=0.55一刀断干，否则两刀砍倒），露出偏心年轮断面。
            for(auto& tr:sim.trees){
                if(tr.severed)continue;
                const V toTree=flat(tr.rootPos-feet());
                const double dist=length(toTree);
                if(dist>3.4 || (dist>.1 && dot(unit(toTree),attack.direction)<.32))continue;
                ++tr.hitCount;
                tr.stumpShake=1.0;
                emit(Sound::Timber,tr.rootPos+Z*1.1,.78,int(tr.treeId),Element::Physical,attack.direction);
                if(attack.charge>=.55 || tr.hitCount>=2){
                    flora::chopTree(tr,1.05,V{-attack.direction.x*.12,-attack.direction.y*.12,1.},attack.direction);
                }
                break;
            }
            cooldown=.42;emit(Sound::Edge,head()+direction*.79,.55,0,Element::Physical,direction);
        }
        return;
    }
    const Skill& skill=spell(magic);
    Element e=skill.element;
    double power=sat(attack.charge/1.25);
    attack.cursor=direction;
    V latest=cmd.worldPin?cmd.pinnedTarget:target(*this,p,direction,skill.reach);
    if(cmd.worldPin && (e==Element::Meteor || e==Element::Vortex)){
        attack.target=attack.current=latest;
        if(length(flat(direction))>.04)attack.direction=unit(flat(direction));
    }
    // Speech previews can light the staff, but an interim transcript must
    // never alter the world. Continuous gestures retain their own controls.
    if(cmd.source==InputType::Voice && !cmd.release)return;
    if(e==Element::Time && cmd.source==InputType::Voice){
        if(edges && cmd.release){
            stopped=!stopped;attack={};rewindClock=0;
            emit(stopped?Sound::Stop:Sound::Restore,head(),.57);
        }
        return;
    }
    if(e==Element::Time){
        if(attack.charge>=.32){
            if(!attack.nextBeat){emit(Sound::Rewind,head(),.47);++attack.nextBeat;}
            rewindClock-=dt;
            if(rewindClock<=0 && !history.empty()){
                sim=std::move(history.back().world);history.pop_back();
                rewindClock=.055;
            }
        }
        if(edges && cmd.release){
            stopped=attack.charge<.32?!stopped:false;attack={};rewindClock=0;
            emit(stopped?Sound::Stop:Sound::Restore,head(),.57);
        }
        return;
    }
    if(e==Element::Tornado)attack.current=attack.current+(latest-attack.current)*(1-std::exp(-dt*4.));
    else if(e!=Element::Meteor && e!=Element::Vortex)attack.current=latest;
    if(e==Element::Vortex || e==Element::Tornado){
        V focus=e==Element::Vortex?attack.target+Z*6.3:flat(attack.current);
        double radius=e==Element::Vortex?10.6:4.9+5.7*smooth(attack.charge/.85);
        if(attack.charge>.35 && attack.charge<1.08 && sim.boar.phase==Phase::Graze)
            startleBoar(flat(focus),e==Element::Vortex?9.3:7.8);
        for(auto& b:sim.blocks){
            V toward=focus-b.position;
            if(e==Element::Tornado)toward.z=0;
            double dist=length(toward);
            if(dist>radius)continue;
            double pull=(1-dist/radius)*(e==Element::Vortex?24.1:19.9)/std::max(b.mass,.38);
            if(!b.free){
                b.integrity-=dt*pull*.145;
                if(b.integrity<0)b.free=true;
            }
            if(b.free){
                b.resting=false;
                V desired=unit(toward)*pull;
                if(e==Element::Tornado)desired=desired+unit(cross(toward,Z))*pull*1.9+Z*pull;
                b.velocity=clampLength(b.velocity+(desired+Z*8.)*dt,14.);
                b.spin=unit(cross(b.velocity,X))*(.66+.14*pull);
            }
        }
        attack.untilBrush-=dt;
        if(attack.untilBrush<=0){
            attack.untilBrush+=.10;
            wound(1.7,flat(focus),6.);
            if((attack.nextBeat++)%5==0)emit(Sound::Wind,focus,.45,magic,e);
        }
    }
    if(e==Element::Frost || e==Element::Bloom || (e==Element::Fire && attack.channel)){
        attack.untilBrush-=dt;
        if(attack.untilBrush<=0){attack.untilBrush+=.16;
            area(e,latest,e==Element::Fire?1.44:2.4,e==Element::Fire?.36:1.,direction,e==Element::Fire?100:magic);
            if(e==Element::Bloom){
                // 持续施放繁花/生长魔法时，同步催熟附近树木并推进攀爬爬山虎藤蔓（按住 G 通道键则叠加时间催熟）。
                applyBloomGrowthAt(latest,4.4,unit(direction),.28);
                if(attack.channel)applyTimeGrowAt(latest,6.0,10.0);
            }
            if(e==Element::Fire)wound(3.8,latest,1.5);
        }
    }
    // Filling the indicator is never an implicit firing command. A second
    // gesture, trigger release or confirmed voice command releases the spell.
    if(!(edges&&cmd.release))return;
    V start=castSource(*this,cmd);
    if((e==Element::Fire && !attack.channel) || e==Element::Gust || e==Element::Water){
        if(e==Element::Water && attack.charge>=.93 && direction.z>.28){
            storm::start(*this,start,direction);
        }else{
            double delay=e==Element::Water?std::clamp(length(start-latest)/18.,.085,1.24):
                std::clamp(length(start-latest)/34.,.065,.78);
            sim.bolts.push_back({e,start,latest,power,0,delay,0,magic});
        }
    }
    if(e==Element::Frost || e==Element::Bloom)area(e,latest,2.4,1.,direction,magic);
    if(e==Element::Bloom){
        // 繁花/生长魔法释放：萌发幼树或催生沿石/树干攀爬的大片爬山虎藤蔓。
        applyBloomGrowthAt(latest,4.8,unit(direction),0.85);
    }
    if(e==Element::Meteor){
        if(attack.charge+1.e-6<1.65){
            area(e,attack.target,4.8+5.2*power,power,-Z,3);
            destruct::carveCraterAndRock(sim.craters,sim.rocks,sim.debris,sim.trees,
                attack.target,2.8+1.6*power,.7+.55*power,sim.now,true);
        }else{
            // The held core is an actual point on the path to the first
            // surface. Release it from exactly the last rendered position.
            Bolt first=makeMeteor(attack,0);
            const V path=first.end-first.start;
            const Hit roof=trace(first.start,path,length(path));
            const V near=roof.kind==Species::None?flat(first.end):roof.at;
            first.start=first.start+(near-first.start)*(.54*.54);
            first.duration=.285;
            sim.bolts.push_back(first);
            for(int i:{1,2})sim.bolts.push_back(makeMeteor(attack,i));
            emit(Sound::Swipe,attack.target,.83,4,e);
        }
    }
    if(e==Element::Vortex)area(e,attack.target+Z*6.3,10.,power,Z,5);
    if(e==Element::Tornado)emit(Sound::Wind,attack.current,.7,6,e);
    attack={};cooldown=.171;
}
} // namespace ain::play
