#include "../Source/Aincrad/Play/Play.h"
#include <iostream>
#include <stdexcept>
#include <set>
using namespace ain;
using namespace ain::play;
namespace {
int passed=0;
void check(bool x,const std::string& text){
    if(!x)throw std::runtime_error(text);
    ++passed;
}
int count(const Session& s,Sound cue){
    return int(std::count_if(s.events.begin(),s.events.end(),[&](auto& e){return e.cue==cue;}));
}
struct Fixture {
    World& w;
    Session s;
    double dt;
    Fixture(World& world,int rate=60):w(world),dt(1./rate){
        check(canStand(w,s.player,s.player.foot),"spawn invalid");
        send(Order::Enter);send(Order::Enter);wait(2.52);
        check(s.mode==Entry::Field && count(s,Sound::Reveal)==1 && count(s,Sound::Enter)==1,"duplicate entry");
    }
    void once(Command c={}){s.advance(w,c,dt);}
    void send(Order act){Command c;c.order=act;once(c);}
    void wait(double t,Command c={}){
        while(t>1.e-7){double h=std::min(t,dt);s.advance(w,c,h);t-=h;}
    }
    Command ray(V dest){
        Command c;c.rayOrigin=s.head();c.ray=unit(dest-c.rayOrigin);c.hasRay=true;
        c.look=true;c.yaw=std::atan2(c.ray.x,c.ray.y);c.pitch=std::asin(c.ray.z);return c;
    }
    void cast(int skill,double duration,V at,V end={},bool sword=false){
        Command a=ray(at);
        a.choose=skill;a.book=sword?Tool::Sword:Tool::Spell;a.press=true;
        once(a);
        auto b=ray(length(end)<1.e-6?at:end);wait(duration,b);
        b.release=true;once(b);
    }
};
void start(World& w){
    Fixture f(w);
    auto& s=f.s;
    check(length(s.feet())<.01,"in-world origin");
    f.send(Order::Spells);check(s.page==Page::Spells,"spells");
    f.send(Order::Back);check(s.page==Page::Hidden,"back");
    f.send(Order::Swap);check(s.dominant==0,"left control");
    Command c;c.drive=1;f.wait(.46,c);
    check(s.feet().y>.10&&s.feet().y<.6,"table collision "+s.summary());
    c.tracked=false;V foot=s.feet();f.wait(.4,c);
    check(length(foot-s.feet())<1e-6,"lost tracking walk");
    c.tracked=true;f.once(c);
    check(length(foot-s.feet())<1e-6,"recovery displacement");
    std::cout<<"Entry, duplicate confirmation, occupied hand, tracking loss, table contact OK\n";
}
void fruit(World& w){
    Fixture f(w,90);
    auto& a=f.s.kept.fruit;
    V initial=a.pose.p;
    Command c;auto& r=c.palms[1];auto& l=c.palms[0];
    r.valid=true;r.grasp.p=initial;
    f.once(c);r.held=true;f.once(c);
    check(a.hand==1,"fruit not in right hand");
    auto move=[&](Finger& hand,V dest){
        V start=hand.grasp.p;
        for(int j=1;j<=36;j++){hand.grasp.p=start+(dest-start)*smooth(j/36.);f.once(c);}
    };
    move(r,f.s.mouth());f.wait(.41,c);
    check(!a.bites && a.dwell>.3,"smell should be neutral");
    c.bite=true;f.once(c);c.bite=false;f.wait(.35,c);
    check(a.bites==1 && a.flesh(a.cuts[0]-unit(a.cuts[0])*.0262) && a.density(a.cuts[0])>0,"cut not on surface");
    auto cut=a.cuts[0];
    c.bite=true;f.once(c);c.bite=false;
    check(a.bites==1,"held confirmation repeated bite");
    move(r,{.071,.416,1.212});r.grasp.r=axes(.767,.3,.62);f.wait(.24,c);
    Pose before=a.pose;
    l.valid=true;l.grasp={a.pose.p,axes(-.55,.1,-.31)};f.once(c);
    l.held=true;r.held=false;f.once(c);
    check(a.hand==0&&length(a.pose.p-before.p)<.001&&length(a.pose.at(cut)-before.at(cut))<.001,"handoff jump");
    l.grasp.r=axes(2.17,-.118,.29);
    move(l,f.s.mouth());f.wait(.32,c);
    c.bite=true;f.once(c);c.bite=false;
    check(a.bites==2 && length(a.cuts[1]-cut)>.026 && length(a.cuts[0]-cut)<1e-8,"local bite drift");
    move(l,initial+Z*.17);f.wait(.33,c);l.held=false;f.once(c);f.wait(1.2,c);
    check(a.settled && a.hand<0 && length(a.pose.p-initial)<.012,"drop on table");
    l.grasp.p=a.pose.p;l.held=true;f.once(c);
    check(a.bites==2&&a.hand==0,"pick up cut fruit");
    l.valid=false;f.once(c);l.valid=true;f.wait(.56,c);
    check(a.hand<0 && a.bites==2,"lost hand regrip");
    std::vector<uint8_t> bytes;
    check(f.s.save(bytes),"save fruit");
    Session resumed;check(resumed.load(bytes)&&resumed.kept.fruit.bites==2&&length(resumed.kept.fruit.cuts[0]-cut)<1.e-7,"restore bites");
    std::cout<<"Apple smell / confirmation / two local bites / same-frame handoff / rest / regrip / lost hand / save OK\n";
}
void hunt(World& w){
    for(bool pad:{false,true}){
        Fixture trial(w);
        auto& q=trial.s;
        q.kept.earned=q.kept.chest.available=true;q.kept.noticed=0;q.kept.worldTime=3;
        q.kept.chest.p={0,3,0};q.player.foot=origin+V{0,2.1,0};q.player.eyeZ=origin.z+1.55;
        q.kept.fruit.stowed=true;
        Command c;auto& finger=c.palms[q.dominant];
        finger.valid=true;finger.controller=pad;finger.grasp.p=q.chestHandle();
        trial.once(c);finger.held=true;trial.wait(.9,c);
        check(q.kept.chest.angle>1.8 && !q.kept.chest.taken,"held open auto-looted");
        trial.send(Order::Satchel);
        finger.grasp.p=q.kept.chest.stone();finger.held=false;trial.once(c);finger.held=true;trial.once(c);
        check(!q.kept.chest.taken,"menu stole loot");
        trial.send(Order::Back);
        finger.held=false;trial.once(c);finger.held=true;trial.once(c);
        check(q.kept.chest.taken==1,"near grip");
        finger.held=false;finger.grasp.p=q.chestHandle();trial.once(c);
        finger.held=true;trial.once(c);trial.wait(.65,c);
        check(q.kept.chest.opened<0 && !q.kept.chest.angle && q.kept.chest.taken==1,"close after pickup");
        std::vector<uint8_t> closed;
        check(q.save(closed) && q.load(closed),"closed partial save");
        trial.send(Order::Resume);trial.send(Order::Open);trial.wait(.8);
        check(q.kept.chest.angle>1.8 && !q.claim(1),"reopening restored stone");
        trial.send(Order::Leave);
        check(!q.claim() && q.kept.coins==0,"left with coins");
        trial.send(Order::Resume);
        q.player.foot=q.player.foot-Y*3;check(!q.claim(),"distant pickup");q.player.foot=q.player.foot+Y*3;
        trial.wait(.44);trial.cast(7,.91,{});trial.wait(.08);
        check(q.kept.ore==1 && !q.claim(1) && q.claim(2) && !q.claim(),"rewind duplicated goods");
    }
    for(int branch=0;branch<3;branch++){
        Fixture f(w);f.send(Order::Challenge);auto& s=f.s;
        for(int k=0;k<300 && s.sim.boar.phase!=Phase::Tell;k++)f.once();
        check(s.sim.boar.phase==Phase::Tell,"missing tell");
        Command c;c.guard=branch==1;c.strafe=branch==2?-1:0;f.wait(1.27,c);
        check(s.sim.health==(branch==0?77.:branch==1?97.:100.),"charge resolution "+s.summary());
    }
    Fixture f(w);auto& s=f.s;
    f.send(Order::Challenge);f.cast(0,.075,{0,4.,.8},{},true);f.wait(.52);
    check(count(s,Sound::Miss)==1 && count(s,Sound::Hit)==0 && s.sim.boar.hp==100.,"miss fed combat");
    check(!s.claim(),"unearned chest");
    while(s.sim.boar.p.y>2.72 && s.sim.combatAge<3.7)f.once();
    f.cast(0,.033,s.sim.boar.p+Z*.675,{},true);f.wait(.46);
    check(count(s,Sound::Hit)==1 && s.sim.boar.hp==73.,"short strike did not contact "+s.summary());
    s.wound(80.,s.sim.boar.p,.2);
    check(s.kept.earned && s.kept.chest.available && !s.kept.chest.claimed,"reward pending");
    s.wound(400.,s.sim.boar.p,.2);check(s.kept.defeats==1,"duplicate defeat");
    // Payment is a separate spatial operation.
    auto chest=s.kept.chest.p;
    s.player.foot=origin+chest-Y*1.21; s.player.eyeZ=origin.z+1.65;
    check(!s.chestReady() && !s.claim(),"chest solid before impact clears");
    check(length(flat(chest-tray))>=1.21 && length(flat(chest-firewood))>=1.12,"chest overlaps furniture");
    f.wait(1.03);
    check(s.chestReady(),"chest never materialized");
    check(s.claim()&&!s.claim()&&s.kept.coins==0&&s.kept.ore==0,"opening paid out");
    f.wait(.8);
    check(s.treasureRay(s.head(),s.kept.chest.stone()-s.head())==1,"stone ray");
    check(!s.treasureRay(chest-Y, Y),"side wall");
    s.kept.fruit.hand=0;check(!s.claim(),"occupied");s.kept.fruit.hand=-1;
    check(s.claim(1)&&!s.claim(1)&&s.kept.ore==1&&!s.kept.coins,"stone repeat");
    std::vector<uint8_t> mid;Session resumed;
    check(s.save(mid)&&resumed.load(mid),"partial save");
    resumed.act(Order::Resume);resumed.offline(45.);
    check(!resumed.claim(1)&&resumed.claim()&&resumed.kept.coins==28&&resumed.kept.ore==1,"partial reload");
    check(s.claim()&&!s.claim()&&s.kept.coins==28&&s.kept.ore==1,"double award");
    f.wait(1.);
    check(s.kept.chest.angle>1.6,"closed lid");
    std::vector<uint8_t> file;
    check(s.save(file),"save victory");
    Session reloaded;
    check(reloaded.load(file),"load victory");
    reloaded.act(Order::Resume);reloaded.offline(49.);
    check(!reloaded.claim()&&reloaded.kept.coins==28&&reloaded.kept.task==Errand::Done,"offline catchup");
    auto corrupt=file;corrupt[169]^=37;
    check(!reloaded.load(corrupt)&&reloaded.kept.coins==28,"corrupted save replaced active state");
    file.resize(file.size()/2);check(!reloaded.load(file),"truncated save");
    f.send(Order::Restart);s.wound(100,s.sim.boar.p,.1);
    check(!s.claim() && s.kept.coins==28 && s.kept.defeats==1,"replay duplicated loot");
    std::cout<<"Boar 23 hit / 3 guard / 0 dodge; miss, hit, one claim, retry, offline, damaged save OK\n";
}
void matter(World& w){
    Fixture f(w);auto& s=f.s;
    auto area=[](const Log& a){
        double sum=0;for(int i=0;i<a.n;i++)sum+=cross(a.contour[i],a.contour[(i+1)%a.n]).z*.5;return sum;};
    double before=area(s.sim.logs[0]);
    check(!s.chop(firewood+X*.43,Y,0) && s.sim.logs.size()==1,"chop miss");
    check(s.chop(s.sim.logs[0].p+X*.041,Y,0),"off-axis chop");
    check(s.chop(s.sim.logs[0].p,X,0),"second chop");
    double after=0;for(const Log& l:s.sim.logs)after+=area(l);
    check(std::abs(before-after)<1.e-6 && s.sim.logs.size()==3,"wood volume");
    f.wait(1.67);bool fell=false;
    for(const auto& l:s.sim.logs)fell|=l.settled && l.p.z<.31;
    check(fell,"detached wood did not fall");
    auto p=s.sim.blocks[0].position;
    s.area(Element::Meteor,p,1.65,1.,-Z);f.wait(3.);
    check(s.sim.blocks[0].free && s.sim.blocks[6].free && !s.sim.blocks[21].free,"local loss of support");
    int detached=0;for(auto& b:s.sim.blocks)if(b.free){detached++;check(b.position.z>-.10,"rubble crossed floor");}
    check(detached>=8 && detached<=22,"non-local support collapse");
    std::cout<<"Wood volume error "<<std::abs(before-after)<<"; damaged "<<detached<<" pieces, distant pillar intact\n";
}
void spells(World& w){
    V p{-5.53,3.1,0}, dry{1.,3.3,0};
    Fixture f(w);auto& s=f.s;
    s.paint(Element::Fire,dry,1.4);check(s.sim.at(dry)==Surface::Flame,"ignite");
    s.paint(Element::Water,dry,1.4);check(s.sim.at(dry)==Surface::Wet,"extinguish");
    s.paint(Element::Frost,dry,1.4);check(s.sim.at(dry)==Surface::Frost,"frost");
    check(!s.permitted(p),"water walkable");
    s.paint(Element::Frost,p,1.4);check(s.permitted(p),"ice impassable");
    s.paint(Element::Fire,p,1.4);check(!s.permitted(p)&&s.sim.at(p)==Surface::Pond,"ice failed to melt");
    s.paint(Element::Bloom,dry,1.4);check(s.sim.at(dry)==Surface::Bloom,"bloom");
    for(int rate:{24,30,60,90,120}){
        for(int i=1;i<=7;i++){
            Fixture g(w,rate);g.cast(i,.07,{0,8,0},{},true);g.wait(3.29);
            auto& a=g.s;
            int impacts=0;
            for(auto& event:a.events)if(event.id==100+i && event.cue!=Sound::Charge &&
                (event.cue==Sound::Ice||event.cue==Sound::Rumble||event.cue==Sound::Ignition||event.cue==Sound::Wind||
                 event.cue==Sound::Splash||event.cue==Sound::Edge))impacts++;
            check(impacts==art(i).count,"lost or repeated beat "+std::to_string(i)+" @"+std::to_string(rate)+" found "+std::to_string(impacts));
        }
    }
    Fixture g(w);auto& a=g.s;
    g.cast(4,1.77,{2.11,12.4,.61},{-6,4.,0});g.wait(2.63);
    std::set<int> hits;
    for(auto& e:a.events)if(e.cue==Sound::Rumble)hits.insert(e.id);
    check(hits==std::set<int>{0,1,2},"three independent meteors");
    auto t=a.sim.now;g.cast(7,.127,{});g.wait(.40);
    check(a.stopped && a.sim.now<t+.26,"time freeze");
    g.cast(7,.91,{});g.wait(.05);
    check(!a.stopped && a.sim.now<t-.26,"rewind did not rewind");
    Fixture storm(w,30);storm.cast(9,1.01,{0,3,5});check(storm.s.sim.weather.active,"cloud trigger");
    storm.wait(33);check(storm.s.sim.weather.rain()>.95,"no rain");
    storm.wait(28);check(!storm.s.sim.weather.active && count(storm.s,Sound::Thunder)>0,"weather never cleared");
    std::cout<<"Element chain | 7 sword arts at five rates | 3 meteors | freeze / rewind | storm cycle OK\n";
}
}
int main(){
    try{
        World w;build(w);
        start(w);fruit(w);hunt(w);matter(w);spells(w);
        std::cout<<"PASS "<<passed<<" checks\n";
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<" after "<<passed<<" checks\n";return 1;}
}
