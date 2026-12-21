#include "Play.h"
#include <sstream>
#include <iomanip>

namespace ain::play {
const Skill& spell(int i){
    static const Skill list[]={
        {"流火","IGNIS",0xff722d,27,1.25,{},0,Element::Fire},
        {"霜凝","FROST",0x9cecff,22,.16,{},0,Element::Frost},
        {"风压","GALE",0xb0f5ed,26,1.25,{},0,Element::Gust},
        {"繁花","BLOOM",0x94da64,24,.16,{},0,Element::Bloom},
        {"炎爆","NOVA",0xff5624,31,1.65,{},0,Element::Meteor},
        {"奇点","UMBRA",0x9769fb,25,.10,{},0,Element::Vortex},
        {"龙卷","TEMPEST",0x68d4cc,25,.85,{},0,Element::Tornado},
        {"时溯","CHRONOS",0xf1c263,0,.32,{},0,Element::Time},
        {"雷闪","CLEAVE",0xffebbc,36,.15,{},0,Element::Cleave},
        {"凝水","AQUA",0x3fbdf4,25,.93,{},0,Element::Water}};
    return list[std::clamp(i,0,9)];
}
const Skill& art(int i){
    static const Skill list[]={
        {"挥剑","EDGE",0xd1f5f6,2.8,.42,{.157},1,Element::Physical},
        {"流金回旋","ORBIT",0xffb640,1.34,2.25,{.56,.874,1.188},3,Element::Gust},
        {"穿星","LANCE",0xffcc52,6.91,2.13,{.89},1,Element::Gust},
        {"天幕坠光","DAWN",0xffb846,3.31,2.82,{1.32},1,Element::Gust},
        {"赤月震地","RIFT",0xff5526,1.95,3.04,{1.09,1.80},2,Element::Meteor},
        {"绯弧","SCARLET",0xf33324,7.41,2.27,{.926},1,Element::Fire},
        {"月潮","TIDE",0x3fd2ff,2.09,2.22,{.53,.961},2,Element::Water},
        {"霜华","RIME",0x86e1ff,2.61,2.83,{1.416,1.493,1.57,1.647,1.724},5,Element::Frost},
        {"雷闪","CLEAVE",0xffeabb,36,.15,{},0,Element::Cleave}};
    return list[std::clamp(i,0,8)];
}
const char* cueName(Sound cue){
    static const char* keys[]={
        "enter","reveal","touch","dismiss","grip","release","bite","drop","handoff",
        "start","alert","rush","block","hurt","miss","edge","hit","victory","unlock","loot","denied","defeat",
        "charge","swipe","ignition","steam","ice","flower","splash","wind","arc","rumble","stone","timber","split",
        "stop","rewind","restore","cancel","rain","thunder","resident","foot"};
    static_assert(sizeof(keys)/sizeof(keys[0])==size_t(Sound::Foot)+1);
    return keys[static_cast<int>(cue)];
}
V closest(V p,V a,V b){
    V d=b-a;
    return a+d*sat(dot(p-a,d)/std::max(1.e-12,dot(d,d)));
}
int Sim::cell(V p)const{
    if(!std::isfinite(dot(p,p)) || std::abs(p.x)>extent*patch || std::abs(p.y-4)>extent*patch)return -1;
    return (int(std::round((p.y-4)/patch))+extent)*width+int(std::round(p.x/patch))+extent;
}
bool inPond(V p){
    V q=p-V{-5.54,3.9,0};
    return std::hypot(q.x/2.61,q.y/5.28)<1.;
}
bool Sim::water(V p)const{return inPond(p) && at(p)!=Surface::Frost;}
Surface Sim::at(V p)const{
    int k=cell(p);
    if(k<0)return Surface::Turf;
    Surface v=ground[k].type;
    if(inPond(p)&&v!=Surface::Frost)return Surface::Pond;
    return v==Surface::Pond?Surface::Turf:v;
}
void initialState(Sim& s){
    s=Sim{};
    // Each voussoir has its own support relationship. A collapsing
    // keystone can strike the next intact column without a scripted cue.
    auto add=[&](V p,V half,Material material,int column,int tier,int from=-1,int to=-1){
        Block a;
        a.base=a.position=p;a.half=half;a.material=material;
        a.column=column;a.tier=tier;a.from=from;a.to=to;
        a.mass=material==Material::Oak?.43:(material==Material::Clay?.19:1.);
        if(material==Material::Base)a.mass=1.71;
        s.blocks.push_back(a);
        return int(s.blocks.size()-1);
    };
    int tops[4]={-1,-1,-1,-1};
    for(int i=0;i<4;i++){
        V p=shrine+X*((i-1.5)*4.26);
        int last=add(p+Z*.232,{.65,.63,.232},Material::Base,i,0);
        for(int j=0;j<5;j++)last=add(p+Z*(.804+j*.68),{.39,.39,.34},Material::Stone,i,j+1,last);
        tops[i]=add(p+Z*4.064,{.578,.58,.20},Material::Stone,i,6,last);
    }
    for(int i=0;i<3;i++){
        V p=shrine+X*((i-1)*4.26);
        int l=tops[i],r=tops[i+1];
        for(int k=0;k<4;k++)for(int sign:{-1,1}){
            auto& old=sign<0?l:r;
            double a=(k+.5)*pi/9.;
            V v=p+X*(sign*2.13*std::cos(a))+Z*(4.272+2.13*std::sin(a));
            int id=add(v,{.375,.51,.328},Material::Stone,4+i,7+k,old);
            s.blocks[id].angle.y=sign*(a-pi/2.);
            old=id;
        }
        add(p+Z*6.408,{.38,.54,.438},Material::Stone,4+i,11,l,r);
    }
    for(int i=0;i<5;i++){
        double x=3.82+1.07*(i%3);
        int k=add({x,4.75,.50},{.501,.481,.5},Material::Oak,7+i,0);
        if(i<2)add({x,4.75,1.45},{.449,.436,.451},Material::Oak,7+i,1,k);
        else if(i==2)add({x,4.75,1.361},{.281,.281,.363},Material::Clay,7+i,1,k);
        if(i==2)break;
    }
    Log l;
    l.n=24;l.p=firewood+Z*.259;
    for(int j=0;j<l.n;j++)l.contour[j]=radial(2*pi*j/l.n)*.207;
    s.logs.push_back(l);
    for(int y=-Sim::extent;y<=Sim::extent;y++)for(int x=-Sim::extent;x<=Sim::extent;x++){
        V p{x*Sim::patch,4.+y*Sim::patch,0};
        s.ground[(y+Sim::extent)*Sim::width+x+Sim::extent].type=
            inPond(p)?Surface::Pond:(std::abs(p.x-.42*std::sin(p.y))<1.37?Surface::Sand:Surface::Turf);
    }
}
Session::Session(){initialState(sim);}
void Session::emit(Sound cue,V where,double gain,int id,Element e,V direction){
    if(events.size()>=256)events.pop_front();
    events.push_back({cue,where,direction,elapsed,gain,id,e,++serial});
}
V Session::mouth()const{
    // Interaction proxy kept in front of the visor. A button / explicit
    // confirmation is required while held here. Proximity never consumes.
    return head()+heading(player.yaw)*.263-Z*.125;
}
V Session::chestHandle()const{return kept.chest.p+V{0,-.367,.463};}
V Session::weaponTip()const{
    const auto& h=hand[dominant];
    if(h.valid && length(h.bladeEnd-h.grasp.p)>.26)return h.bladeEnd;
    return head()+axes(player.yaw,player.pitch).world({.4,.8,.32});
}
namespace {
double boxHit(V c,V h,V o,V d,double cap){
    double lo=.0001,hi=cap;
    auto slab=[&](double a,double b,double e){
        if(std::abs(b)<1e-9)return std::abs(a)<=e+1e-8; // include a previously traced face after the world-to-local round trip
        double t=(-e-a)/b,u=(e-a)/b;
        lo=std::max(lo,std::min(t,u));hi=std::min(hi,std::max(t,u));
        return lo<=hi;
    };
    V q=o-c;
    return slab(q.x,d.x,h.x)&&slab(q.y,d.y,h.y)&&slab(q.z,d.z,h.z)?lo:1.e8;
}
bool insideLog(const Log& log,V p){
    p=turn(p-log.p,-log.angle);
    for(int j=0;j<log.n;j++)if(cross(log.contour[(j+1)%log.n]-log.contour[j],p-log.contour[j]).z<0)return false;
    return true;
}
}
Hit Session::trace(V o,V dir,double limit,bool ignoreChest)const{
    V d=unit(dir);
    Hit best;
    best.at=o+d*limit;best.distance=limit;
    auto check=[&](double t,Species k,int id=-1){
        if(t>.00001 && t<best.distance){best.at=o+d*t;best.distance=t;best.id=id;best.kind=k;}
    };
    if(d.z<-.00001){
        double t=-o.z/d.z;
        check(t,inPond(o+d*t)?Species::Water:Species::Grass);
    }
    for(size_t i=0;i<sim.blocks.size();i++){
        const auto& b=sim.blocks[i];
        Basis frame=b.basis();
        V u=frame.local(o-b.position),v=frame.local(d);
        double t=boxHit({},b.half,u,v,best.distance);
        if(t<best.distance && dot(b.cut,u+v*t)>b.cutOffset+.0001){
            if(dot(v,b.cut)>=-.0001)continue;
            t=(b.cutOffset-dot(b.cut,u))/dot(v,b.cut);
            V a=u+v*t;
            if(std::abs(a.x)>b.half.x || std::abs(a.y)>b.half.y || std::abs(a.z)>b.half.z)continue;
        }
        check(t,b.material==Material::Oak?Species::Wood:Species::Ruin,int(i));
    }
    if(sim.boar.active() || sim.boar.phase==Phase::Graze)
        check(boxHit(sim.boar.p+Z*.63,{.59,.77,.578},o,d,best.distance),Species::Boar);
    if(!ignoreChest && chestReady())check(boxHit(kept.chest.p+Z*.381,{.521,.349,.38},o,d,best.distance),Species::Box);
    if(!kept.fruit.stowed && kept.fruit.hand<0)check(boxHit(kept.fruit.pose.p,{.05,.05,.05},o,d,best.distance),Species::Fruit);
    for(size_t i=0;i<sim.logs.size();i++){
        const auto& l=sim.logs[i];
        double t=boxHit(l.p,{.24,.24,.254},o,d,best.distance);
        if(t>=best.distance)continue;
        for(;t<best.distance && t<limit && std::abs((o+d*t-l.p).z)<.255;t+=.008){
            if(insideLog(l,o+d*t)){check(t,Species::Splint,int(i));break;}
            if(length(flat(o+d*t-l.p))>.367)break;
        }
    }
    return best;
}
bool Session::permitted(V p)const{
    if(length(flat(p))>42)return true;
    if(sim.water(p) && sim.at(feet())!=Surface::Pond)return false;
    auto near=[p](V a,double r){return length(flat(a-p))<r;};
    if(near(tray,.623)||near(firewood,.609)||
       (chestReady() && near(kept.chest.p,.791)))return false;
    for(const auto& b:sim.blocks){
        if(b.position.z+b.half.z<p.z+.21 || b.position.z-b.half.z>p.z+bodyHeight)continue;
        V q=b.basis().local(p+Z*std::clamp(b.position.z-p.z,.21,1.7)-b.position);
        if(std::abs(q.x)<b.half.x+.3 && std::abs(q.y)<b.half.y+.3 &&
           std::abs(q.z)<b.half.z+.30 && dot(q,b.cut)<b.cutOffset+.3)return false;
    }
    return true;
}
std::string Session::summary()const{
    std::ostringstream o;
    int gone=0;
    for(const auto& b:sim.blocks)gone+=b.free;
    o<<std::fixed<<std::setprecision(2)<<"time="<<elapsed<<" local="<<feet().x<<","<<feet().y
     <<" hp="<<sim.health<<" boar="<<sim.boar.hp<<" phase="<<int(sim.boar.phase)
     <<" ruins="<<gone<<" apple="<<kept.fruit.bites<<" owner="<<kept.fruit.hand
     <<" chest="<<kept.chest.available<<"/"<<kept.chest.claimed
     <<" ore="<<kept.ore<<" gold="<<kept.coins<<" action="<<serial;
    return o.str();
}
} // namespace ain::play
