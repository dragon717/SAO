#include "Play/Regions.h"
#include "Vision/Battle.h"
#include "People/RenHands.h"
#include <cassert>
#include <fstream>
#include <iostream>
namespace {
using namespace ain;
using namespace ain::play;
using Form=renhands::Pose;
renhands::Rig rigs[2];
renhands::V author(V p){return {float(-p.x),float(p.y),float(p.z)};}
Finger hand(int j,V target,Form form,double amount=1.,bool push=false,double tilt=0){
    // The MetaHuman source faces +Y with +X toward the character's left.
    // The game uses the opposite lateral axis. Reflect positions once.
    const V axis=push?Z:Y,normal=push?Y:(j?-X:X)*std::cos(tilt)+Z*std::sin(tilt);
    auto js=rigs[j].script(form,author(target),author(axis),author(normal),float(amount));
    Finger f;f.valid=f.hasJoints=true;
    for(int i=0;i<21;i++)f.joints[i]=V{-js[i].x,js[i].y,js[i].z};
    Weapon::Contact pose;assert(Weapon::palm(f,j,pose));
    for(auto& joint:f.joints)joint=joint+(target-pose.p);
    f.grasp.p=(f.joints[4]+f.joints[8])*.5;f.tip=f.joints[8];
    return f;
}
void walk(const World& w,int hz,int j,int kind){
    Session s;s.mode=Entry::Field;s.page=Page::Hidden;s.kept.fruit.stowed=true;s.dominant=1-j;
    xr::Loadout kit;DragInput in;in.hand=j;in.tracked=true;
    const bool push=kind==3;
    double requested=0;
    for(int i=0;i<=hz;++i){
        double at=(push?.23:.49)+(push?.22:-.21)*i/hz;
        auto f=hand(j,{j?.21:-.21,at,-.27},(i==0||push)?Form::Open:Form::Sword,1,push);
        in.tracked=!(kind==1 && i==hz/2);in.time=double(i)/hz;
        in.points=f.joints;
        if(kind==2 && i>1)in.points[20]=in.points[19];
        kit.motion=kit.drag.sample(in);
        Command c;c.physical=true;kit.finishDrag(s,c,1./hz);
        requested+=c.bodyStep.y;s.advance(w,c,1./hz);
        assert(s.permitted(s.feet()) && std::abs(s.player.yaw)<.001);
    }
    if(hz==60 && j==left)std::cout<<"Map gesture "<<kind<<": "<<requested<<" m requested, "<<s.feet().y<<" m north, "<<s.feet().x<<" m east\n";
    assert(push?s.feet().y<-.82:s.feet().y>.78);
}
void hold(const World& w,int hz,int main){
    Session s;s.mode=Entry::Field;s.page=Page::Hidden;s.kept.fruit.stowed=true;s.dominant=main;
    s.equipped=Tool::Spell;s.magic=4;
    const int other=1-main;
    xr::Loadout kit;const V eye=s.head();
    kit.choose(Tool::Spell,main,eye,Y);
    V base=kit.staff.center,belt=eye+Y*.31+X*(other?.329:-.329)-Z*.50;
    auto step=[&](Finger a,Finger b){
        Command c;c.palms[main]=a;c.palms[other]=b;
        kit.update(s,c,w,1./hz,eye,Y,false);
        s.advance(w,c,1./hz);return c;
    };
    step(hand(main,base,Form::Open),hand(other,belt,Form::Open));
    step(hand(main,base,Form::Staff),hand(other,belt,Form::Sword));
    assert(kit.staff.held() && kit.shield);
    assert(dot(kit.shieldFront,Y)>.94 && kit.shieldUp.z>.9 && length(kit.shieldCentre-belt)<.009);
    assert(valid(kit.shieldAxes()));
    for(int k=0;k<hz/6;k++)step(hand(main,base,Form::Staff),hand(other,belt,Form::Sword));
    assert(kit.staff.upright());
    int ignition=0,fire=0;
    for(int i=1;i<=hz*3;i++){
        double t=i/double(hz),f=std::min(t/.06,1.);
        auto a=hand(main,base+Y*(.091*f),Form::Staff,.93,false,.33*std::sin(t));
        auto b=hand(other,belt+Z*(.12*std::sin(12*t)),Form::Sword,.47,false,.55*std::sin(3*t));
        auto c=step(a,b);ignition+=c.press;fire+=c.release;
        assert(kit.staff.owned() && kit.shield && valid(kit.shieldAxes()));
    }
    assert(ignition==1&&fire==0&&s.attack.casting&&ChargeState::read(s).fill>.999);
    for(int i=0;i<hz/5;i++){
        auto c=step(hand(main,base,Form::Staff),hand(other,belt,Form::Sword));fire+=c.release;
    }
    assert(fire==1 && !s.attack.casting);
    for(int i=0;i<hz/2;i++)step({},{}); // long occlusion
    for(int i=0;i<hz/3;i++)step(hand(main,base,Form::Open),hand(other,belt,Form::Open));
    assert(kit.staff.owned() && kit.shield);
    for(int i=0;i<hz/2;i++)step(hand(main,base,Form::Staff),hand(other,belt,Form::Sword));
    for(int i=0;i<hz/2;i++)step(hand(main,base,Form::Open),hand(other,belt,Form::Open));
    assert(kit.staff.owned() && kit.shield); // relaxing in place never drops
    for(int i=1;i<=hz/4;i++){
        auto drop=Z*(.72*i/hz);
        step(hand(main,base-drop,Form::Open),hand(other,belt-drop,Form::Open));
    }
    assert(!kit.staff.owned() && !kit.shield);
    for(int i=0;i<hz;i++)step({},{});
    assert(kit.shieldDropped && kit.staff.grounded());
    V grip=kit.shieldCentre;
    step({},hand(other,grip,Form::Open));step({},hand(other,grip,Form::Sword));
    assert(kit.shield && !kit.shieldDropped);
}
}
int main(int argc,char** argv){
    for(int j=0;j<2;j++){
        std::ifstream f(j?"Art/People/RenRight.bin":"Art/People/RenLeft.bin",std::ios::binary);
        std::vector<char> bytes((std::istreambuf_iterator<char>(f)),{});
        assert(rigs[j].load(bytes.data(),bytes.size()));
    }
    std::ifstream input(argc>1?argv[1]:"LocalProof/Stream/Field.regions",std::ios::binary|std::ios::ate);
    if(!input){std::cerr<<"Build the spatial map first with Apple/VisionPro/regions.zsh\n";return 2;}
    Regions map;
    assert(map.open(input.tellg(),[&](uint64_t offset,void* dst,size_t len){return bool(input.seekg(offset).read((char*)dst,len));}));
    World w;assert(map.collision(w,origin));std::cout<<std::unitbuf;
    for(int hz:{30,60,90,120})for(int j:{0,1}){
        for(int kind=0;kind<4;kind++)walk(w,hz,j,kind);
        hold(w,hz,j);
    }
    std::cout<<"PASS MetaHuman hands and packaged collision: 32 moves and 8 staff / shield sequences\n";
}
