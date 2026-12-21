#include "Play.h"
#include <cstring>
#include <type_traits>
namespace ain::play {
namespace {
uint32_t check(const std::vector<uint8_t>& data,size_t n){
    uint32_t value=2166136261U;
    for(size_t i=0;i<n;i++){value^=data[i];value*=16777619U;}
    return value;
}
struct File {
    std::vector<uint8_t>& data;
    bool loading=false,ok=true;
    size_t cursor=0;
    template<typename T>void value(T& v){
        if(!ok)return;
        if constexpr (std::is_same_v<T,V>){value(v.x);value(v.y);value(v.z);}
        else if constexpr (std::is_same_v<T,Basis>){value(v.x);value(v.y);value(v.z);if(!valid(v))ok=false;}
        else if constexpr (std::is_same_v<T,bool>){uint8_t t=v?1:0;value(t);if(t>1)ok=false;v=t==1;}
        else{
            static_assert(std::is_arithmetic_v<T>||std::is_enum_v<T>);
            uint8_t raw[sizeof(T)]{};
            if(loading){
                if(cursor+sizeof(T)>data.size()){ok=false;return;}
                std::memcpy(raw,data.data()+cursor,sizeof(T));cursor+=sizeof(T);
                std::memcpy(&v,raw,sizeof(T));
            }else{
                std::memcpy(raw,&v,sizeof(T));
                data.insert(data.end(),raw,raw+sizeof(T));
            }
            if constexpr (std::is_floating_point_v<T>)if(!std::isfinite(v) || std::abs(v)>1.e10)ok=false;
        }
    }
    template<typename... T>void tuple(T&... v){(value(v),...);}
    template<class T>void size(std::vector<T>& items,size_t max){
        uint32_t n=uint32_t(items.size());
        value(n);if(n>max){ok=false;return;}
        if(loading)items.resize(n);
    }
    void encode(Session& game){
        uint32_t id=0x41315332,version=6;
        tuple(id,version);
        if(id!=0x41315332 || (version<4 || version>6)){ok=false;return;}
        auto& k=game.kept;
        auto& c=k.chest;
        auto& a=k.fruit;
        auto& s=game.sim;
        auto& p=game.player;
        tuple(game.elapsed,p.foot,p.eyeZ,p.yaw,p.pitch,game.equipped,game.magic,game.technique,game.dominant);
        tuple(k.glass.mode,k.glass.hue,k.glass.strength);
        if(k.glass.mode>GlassMode::Tint || k.glass.hue<0. || k.glass.hue>1. || k.glass.strength<.08 || k.glass.strength>.83)ok=false;
        tuple(k.coins,k.ore,k.defeats,k.earned,k.seen,k.ate,k.task,k.noticed,k.settled,k.worldTime,
              k.witness,k.salvage,k.revision,c.available,c.claimed,c.p,c.angle,c.opened);
        if(version>=6)tuple(c.taken,c.closing);
        else c.taken=c.claimed?3:0;
        if(c.taken<0 || c.taken>3 || c.claimed!=(c.taken==3) ||
           (c.taken && !c.available) || (c.closing>=0 && (c.opened<0 || c.closing>k.worldTime)) || (c.opened>=0 && (!c.available || c.opened>k.worldTime)))ok=false;
        tuple(a.pose.p,a.pose.r,a.bites,a.v,a.settled);for(auto& center:a.cuts)value(center);
        if(version>=5)value(a.stowed);
        tuple(s.now,s.health,s.combatAge,s.spreads);
        auto& animal=s.boar;
        tuple(animal.phase,animal.p,animal.facing,animal.push,animal.hp,animal.timer,animal.frozen,
              animal.stun,animal.burn,animal.wet,animal.stride,animal.flash,animal.struck);
        tuple(animal.wounds,animal.reaction,animal.sideImpulse,animal.force);
        if(animal.wounds<0||animal.wounds>100000){ok=false;return;}
        for(auto& mark:animal.marks)tuple(mark.start,mark.along,mark.around,mark.diagonal,mark.extent);
        tuple(s.weather.active,s.weather.t,s.weather.eye,s.weather.bolt);
        if(version>=6){
            value(s.weather.cloudDirection);
            if(std::abs(length(s.weather.cloudDirection)-1.)>.01 || std::abs(s.weather.cloudDirection.z)>.001)ok=false;
        }else if(s.weather.active){
            // v4/v5 have no storm azimuth. Recover it once from the saved origin.
            V from=flat(s.weather.eye-game.feet());
            s.weather.cloudDirection=length(from)>.2?unit(from):heading(p.yaw);
        }
        size(s.blocks,160);
        int idIndex=0;
        for(auto& b:s.blocks){
            tuple(b.base,b.half,b.position,b.velocity,b.spin,b.angle,b.material,b.column,b.tier,b.from,b.to,
                  b.free,b.resting,b.scorched,b.integrity,b.wet,b.ice,b.burn,b.mass,b.cut,b.cutOffset);
            if(b.from>=idIndex || b.to>=idIndex || b.from< -1 || b.to< -1 || b.mass<=0 ||
                b.material>Material::Bronze||b.half.x<=0||b.half.y<=0||b.half.z<=0)ok=false;
            ++idIndex;
        }
        size(s.logs,26);
        for(auto& l:s.logs){
            tuple(l.n,l.p,l.v,l.spin,l.angle,l.omega,l.tilt,l.falling,l.settled);
            if(l.n<3||l.n>32){ok=false;return;}
            for(int j=0;j<l.n;j++)value(l.contour[j]);
        }
        size(s.bolts,128);
        for(auto& b:s.bolts){
            tuple(b.element,b.start,b.end,b.power,b.age,b.duration,b.delay,b.index);
            if(b.element>Element::Physical || b.duration<=0)ok=false;
        }
        for(auto& cell:s.ground){
            tuple(cell.type,cell.until);
            if(cell.type>Surface::Flame)ok=false;
        }
        if(s.blocks.size()<61 || a.bites<0 || a.bites>5 || game.dominant<0 || game.dominant>1 ||
           game.equipped>Tool::Palm || game.magic<0 || game.magic>9 || game.technique<0 || game.technique>8 ||
           animal.phase>Phase::Lost || k.task>Errand::Done || k.ore<0 || k.coins<0 || (c.claimed&&!k.earned) ||
           c.available!=k.earned || s.weather.bolt<0 || s.weather.bolt>7 || length(p.foot)>5300.)ok=false;
    }
};
}
bool Session::save(std::vector<uint8_t>& bytes)const{
    bytes.clear();bytes.reserve(50000);
    // Serialize only explicit state fields. Gameplay history and transient input
    // are deliberately excluded. Apple position and local cuts survive re-entry.
    Session snapshot;
    snapshot.kept=kept;snapshot.sim=sim;snapshot.player=player;
    snapshot.elapsed=elapsed;snapshot.magic=magic;snapshot.technique=technique;
    snapshot.equipped=equipped;snapshot.dominant=dominant;
    if(snapshot.kept.fruit.hand>=0){
        snapshot.kept.fruit.settled=false;snapshot.kept.fruit.v={};
    }
    File f{bytes};f.encode(snapshot);
    if(!f.ok){bytes.clear();return false;}
    auto hash=check(bytes,bytes.size());
    f.value(hash);return true;
}
bool Session::load(const std::vector<uint8_t>& bytes){
    if(bytes.size()<12 || bytes.size()>262144)return false;
    uint32_t expected=0;
    std::memcpy(&expected,bytes.data()+bytes.size()-4,4);
    if(expected!=check(bytes,bytes.size()-4))return false;
    auto copy=bytes;
    File f{copy,true};
    Session next;f.encode(next);
    if(!f.ok || f.cursor!=bytes.size()-4)return false;
    next.mode=Entry::Paused;next.page=Page::Hold;
    next.grants=next.kept.chest.claimed?1:0;
    next.rest();
    *this=std::move(next);
    return true;
}
} // namespace ain::play
