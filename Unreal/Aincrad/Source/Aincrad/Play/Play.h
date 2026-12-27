#pragma once
#include "Hands.h"
#include "WorldDestruction.h"
#include "../Wear/Protection.h"
#include <deque>
#include <string_view>
#include <cstdint>

namespace ain::play {
// Local metres share the same east, north, up axes as ain::World.
constexpr V origin{-92.,-4336.,9.40}, X{1,0,0},Y{0,1,0},Z{0,0,1};
constexpr int left=0,right=1;
constexpr V tray{.46,.78,1.011}, firewood{-1.47,1.87,.364}, shrine{0,12.4,0};
constexpr double appleRadius=.048;
inline double sat(double t){return std::clamp(t,0.,1.);}
inline double smooth(double t){t=sat(t);return t*t*(3-2*t);}
inline V flat(V p){return {p.x,p.y,0};}
inline V heading(double yaw){return {std::sin(yaw),std::cos(yaw),0};}
inline V forward(double yaw,double pitch){return heading(yaw)*std::cos(pitch)+Z*std::sin(pitch);}
inline V radial(double angle){return V{std::cos(angle),std::sin(angle),0};}
inline V turn(V p,double yaw){return {p.x*std::cos(yaw)+p.y*std::sin(yaw),p.y*std::cos(yaw)-p.x*std::sin(yaw),p.z};}
inline V clampLength(V v,double cap){double m=length(v);return m>cap?v*(cap/m):v;}
struct Basis {
    V x=X,y=Y,z=Z;
    V world(V local) const {return x*local.x+y*local.y+z*local.z;}
    V local(V v) const {return {dot(x,v),dot(y,v),dot(z,v)};}
    Basis combine(Basis b) const {return {world(b.x),world(b.y),world(b.z)};}
    Basis inverse()const{return {local(X),local(Y),local(Z)};}
};
inline Basis axes(double yaw,double pitch=0,double roll=0){
    V x=heading(yaw+pi/2),y=forward(yaw,pitch),z=cross(x,y);
    return {x*std::cos(roll)+z*std::sin(roll),y,z*std::cos(roll)-x*std::sin(roll)};
}
inline bool valid(Basis b){return std::abs(dot(b.x,b.x)-1)<.01 && std::abs(dot(b.y,b.y)-1)<.01 &&
        std::abs(dot(b.z,b.z)-1)<.01 && dot(cross(b.x,b.y),b.z)>.998;}
struct Pose {
    V p{};
    Basis r{};
    V at(V v) const{return p+r.world(v);}
    V local(V v) const{return r.local(v-p);}
};
enum class Entry:uint8_t { Idle, Starting, Field, Paused };
struct EntryReveal {
    bool enabled=false,ready=false;
    V atFoot{}; // Absolute world metres, captured once per confirmation.
    double phase=0,duration=2.35;
    void confirm(V foot){atFoot=foot;phase=0.;}
    // Start under the player. Let the first metres take time, then reach
    // the distant skyline. Looking up or leaning never moves the origin.
    double radius()const{
        const double u=sat(phase);
        return .32+1.20*std::expm1(4.7*u+3.7*u*u*u*u);
    }
    double width()const{return std::clamp(radius()*.12,.15,72.);}
    double distance(V world)const{
        const V q=world-atFoot;
        return length(V{q.x,q.y,.32*q.z});
    }
    void reset(){phase=0;ready=false;}
    bool advance(double dt){
        // Confirmation releases the grid. The nearby pages and render fence
        // release the rest of the opening.
        if(ready || phase<.38)
            phase=std::min(ready?1.:.38,phase+dt/std::clamp(duration,.8,4.5));
        return ready && phase>=1.;
    }
    double sky()const{return smooth((phase-.74)/.26);}
};
enum class InputType:uint8_t { Desktop, Finger, SpatialTap, Controller, Voice, Replay };
enum class Element:uint8_t { Fire, Frost, Gust, Bloom, Meteor, Vortex, Tornado, Time, Cleave, Water, Physical };
enum class Tool:uint8_t { Spell, Sword, Palm };
enum class Page:uint8_t { Hidden, Start, Actions, Spells, Arts, Satchel, Hold, Appearance };
enum class GlassMode:uint8_t { Clear, Adaptive, Tint };
struct GlassChoice {
    GlassMode mode=GlassMode::Clear;
    double hue=.593,strength=.39;
    // v6 stores the optically usable range. The control spans 0 to 100%.
    double amount()const{return sat((strength-.08)/.75);}
};
enum class Order:uint8_t { None, Enter, Spells, Arts, Satchel, Back, Palm, Challenge, Open, Leave, Resume, Restart, Swap, Chop, Confirm, Appearance, ClearGlass, AdaptiveGlass, TintGlass, TintStep, Hue, Overview, TintValue, GM, Map, CloseGM, CloseMap };
enum class Sound:uint8_t {
    Enter, Reveal, Touch, Dismiss, Grip, Release, Bite, Drop, Handoff,
    Start, Alert, Rush, Block, Hurt, Miss, Edge, Hit, Victory, Unlock, Loot, Denied, Defeat,
    Charge, Swipe, Ignition, Steam, Ice, Flower, Splash, Wind, Arc, Rumble, Stone, Timber, Split,
    Stop, Rewind, Restore, Cancel, Rain, Thunder, Resident, Foot
};
enum class Species:uint8_t { None, Solid, Boar, Wood, Ruin, Water, Grass, Fruit, Box, Splint };
enum class Phase:uint8_t { Graze, Approach, Tell, Rush, Recover, Down, Lost };
enum class Errand:uint8_t { Waiting, Inspect, Carry, Done };
enum class Surface:uint8_t { Sand, Turf, Pond, Char, Wet, Frost, Bloom, Flame };
enum class Material:uint8_t { Base, Stone, Oak, Clay, Bronze };
struct Hit {
    Species kind=Species::None;
    V at{},normal=Z;
    double distance=1.e6;
    int id=-1;
};
struct Event {
    Sound cue=Sound::Touch;
    V pos{},dir{};
    double time=0,level=1;
    int id=-1;
    Element element=Element::Physical;
    uint64_t serial=0;
};
struct Finger {
    Pose grasp{};
    V tip{},bladeEnd{};
    bool valid=false,held=false,controller=false,hasJoints=false;
    hands::Landmarks joints{};
};
struct ShieldFace {
    // The rim, collision disc and raised boss share the rendered grip frame.
    static constexpr double reach=.068,radius=.173,stretch=1.17;
    Pose face{};
    V previous{};
    bool active=false,bash=false;
    double strength=0;
    bool touches(V centre,double size)const{
        if(!active)return false;
        V q=face.local(centre);
        if(q.y<-.045 || q.y>size+.056)return false;
        const double t=std::max(1.,std::hypot(q.x,q.z/stretch)/radius);
        return length(q-V{q.x/t,0,q.z/t})<=size+.015 ||
               length(q-Y*.033)<=size+.036;
    }
    bool swept(V from,V to,double size)const{
        if(!active || !(length(to-from)<.70))return false;
        const int count=std::max(1,int(std::ceil(length(to-from)/.018)));
        for(int i=0;i<=count;i++)if(touches(from+(to-from)*(double(i)/count),size))return true;
        return false;
    }
};
struct Command {
    // A packet is edge-triggered for order/press/release. A physical action
    // contributes at most one packet, even if a controller is also paired.
    InputType source=InputType::Desktop;
    Order order=Order::None;
    int choose=-1;
    double parameter=0.;
    Tool book=Tool::Spell;
    double drive=0,strafe=0,yaw=0,pitch=0;
    bool look=false,guard=false,press=false,release=false,cancel=false;
    int treasurePick=0;
    bool interact=false,bite=false,trade=false,rollApple=false;
    bool hasRay=false,tracked=true;
    // Motion hardware reports real contact edges; non-XR commands keep the
    // existing click/hold pathway. Vectors are local metres.
    bool physical=false,gripped=false,sweep=false,swingStart=false;
    bool itemBlocked[2]{};
    bool oneCut=false,jab=false,worldPin=false;
    V cutAlong{},fistFrom{},fistTo{},pinnedTarget{},rollDirection{};
    double punchSpeed=0;
    ShieldFace shield{};
    Species grabbing=Species::None;
    int grabIndex=-1;
    V pullPoint{};
    double pullStrength=0;
    V previousRoot{},previousPoint{},root{},point{},muzzle{},bodyStep{};
    double sweepSpeed=0;
    int roll=0;
    V rayOrigin{},ray=Y,headOffset{};
    std::array<Finger,2> palms{};
};
struct Skill {
    const char* name;
    const char* rune;
    uint32_t rgb;
    double reach,duration;
    std::array<double,5> beats{};
    int count=0;
    Element element=Element::Physical;
};
const Skill& spell(int i);
const Skill& art(int i);
const char* cueName(Sound cue);
enum class ContactStage:uint8_t { Away, Stowed, Untracked, Reach, Touch, Occupied, Unarmed, Held, Blocked };
enum class FruitSupport:uint8_t { None, Tray, Ground, Stump, Block };
struct ContactReport {
    ContactStage stage=ContactStage::Away;
    int side=-1;
    bool touching=false,gripping=false,obstructed=false;
    V point{};
};
struct Apple {
    Pose pose{tray+Z*appleRadius,{}};
    Pose offset{};
    V v{};
    int hand=-1;
    int bites=0;
    std::array<V,5> cuts{};
    double dwell=0,spin=0,handoffWindow=0;
    int waitingFor=-1;
    bool armed=true;
    bool settled=true;
    bool stowed=false;
    static constexpr double reach=.109,trayX=.276,trayY=.206;
    V onSkin(V direction)const;
    // Both the satchel and the field place the peel on the palm pad.
    // The pinch starts a grab. It is not the centre of a 96 mm object.
    static bool palmAnchor(const Finger& f,V& pad,V& normal){
        if(!f.valid || !f.hasJoints || f.controller)return false;
        const auto& j=f.joints;
        const V knuckles=(j[5]+j[9]+j[13]+j[17])*.25;
        const double span=length(knuckles-j[0]),breadth=length(j[5]-j[17]);
        if(!(span>.025 && span<.18 && breadth>.024 && breadth<.145))return false;
        normal=-f.grasp.r.z;
        const double thickness=std::clamp(breadth*.188,.009,.016);
        pad=j[0]+(knuckles-j[0])*.78+normal*thickness;
        return true;
    }
    Pose inPalm(const Finger& f,Basis orientation)const{
        Pose result{f.grasp.p,orientation};V pad,normal;
        if(palmAnchor(f,pad,normal)){
            const double radius=length(onSkin(orientation.local(-normal)));
            result.p=pad+normal*(radius+.0012);
        }
        return result;
    }
    Pose inPalm(const Finger& f)const{
        V pad,normal;
        if(!palmAnchor(f,pad,normal))return f.grasp;
        // Leave the stalk pointing away from the palm when lifting a stored fruit.
        return inPalm(f,{-f.grasp.r.x,f.grasp.r.y,normal});
    }
    // The same bitten surface that forms the mesh also accepts fingertips.
    bool touches(const hands::Landmarks& joints,V* hit=nullptr)const;
    bool touches(const Finger& f,V* hit=nullptr)const;
    double density(V local)const;
    bool flesh(V local)const;
};
struct Block {
    V base{},half{},position{},velocity{},spin{},angle{};
    Material material=Material::Stone;
    int column=0,tier=0,from=-1,to=-1;
    bool free=false,resting=false,scorched=false;
    double integrity=1,wet=0,ice=0,burn=0,mass=1;
    // Optional half-space on a split block. The two faces use opposite normals.
    V cut{};
    double cutOffset=0;
    Basis basis()const{return axes(angle.z,angle.x,angle.y);}
};
struct Log {
    std::array<V,32> contour{};
    int n=0;
    V p{},v{},spin{};
    double angle=0,omega=0,tilt=0;
    bool falling=false,settled=false;
};
struct Incision {
    double start=-10,along=0,around=0,diagonal=0,extent=0;
};
// Transient pose history, copied with rewind snapshots. Contact points
// are reconstructed on the first tick after loading a saved game.
struct HoofTrack {
    struct Contact {V at{},delta{}; double heading=0,yaw=0;bool down=false;};
    std::array<Contact,4> feet{};
    double yaw=0,turn=0,follow=0;
    int pace=0;
    double pivot=0,settle=1;
    std::array<V,4> braking{};
};
struct Boar {
    HoofTrack track{};
    Phase phase=Phase::Graze;
    V p{.24,8.68,0},facing{0,-1,0},push{};
    double hp=100,timer=0,frozen=0,stun=0,burn=0,wet=0,stride=0,flash=0;
    std::array<Incision,4> marks{};
    int wounds=0;
    double reaction=0,sideImpulse=0,force=0;
    bool struck=false;
    // Transient. A hand pull can move a grazing or stunned animal independently of AI.
    bool towed=false;
    // Nearby impacts scare a grazing animal. This is short-lived, never
    // persisted as a second combat state.
    double flight=0;
    V away{};
    bool active()const {return phase!=Phase::Graze && phase!=Phase::Down && phase!=Phase::Lost;}
};
struct Chest {
    bool available=false,claimed=false;
    int taken=0;
    // Presentation only. An interrupted pickup resumes with the item safely stored.
    double stoneAt=-1,coinsAt=-1;
    V stone()const{return p+V{.195,-.014,.433};}
    V pile(int i)const{return p+V{-.31+.124*(i%3),-.094+.158*(i/3),.366};}
    static int count(int i){constexpr int n[]={4,7,3,5,3,6};return n[i];}
    double angle=0,opened=-1,closing=-1;
    V p{};
};
struct Patch {Surface type=Surface::Turf;float until=0;};
struct Weather {
    bool active=false;
    double t=0;
    V eye{1.,7.,0};
    int bolt=0;
    V cloudDirection=Y;
    double shade()const {return active?smooth((t-3.)/24.)*smooth((55.-t)/5.1):0.;}
    double rain()const {return active?smooth((t-31.54)/1.34)*smooth((53.94-t)/4.36):0.;}
};
struct Bolt {
    Element element=Element::Fire;
    V start{},end{};
    double power=0,age=0,duration=0,delay=0;
    int index=0;
};
struct Sim {
    static constexpr int extent=32;
    static constexpr int width=extent*2+1;
    static constexpr double patch=.64;
    std::vector<Block> blocks;
    std::vector<Log> logs;
    std::vector<Bolt> bolts;
    std::array<Patch,width*width> ground{};
    double now=0,health=100,combatAge=0;
    int spreads=0;
    Boar boar{};
    Weather weather{};
    // 尾部追加可破坏世界与年轮生长树轻量状态：Session::history 快照会直接整份拷贝，
    // 按下 8 键时溯即可原生倒放断树接桩、年轮回退、藤蔓收回、土坑合拢与碎岩归位。
    // Save.cpp 采用显式字段序列化，故此处追加不影响既有 v6 存档格式兼容。
    std::vector<flora::LivingTreeState> trees;
    std::vector<destruct::SoilCrater> craters;
    std::vector<destruct::RockCluster> rocks;
    std::vector<destruct::RockDebris> debris;
    std::vector<destruct::GrowthVine> vines;
    uint32_t nextMagicId = 1;
    int cell(V point)const;
    Surface at(V point)const;
    bool water(V point)const;
};
struct Attack {
    int index=-1,nextBeat=0;
    double age=0,charge=0,untilBrush=0;
    Tool tool=Tool::Sword;
    V origin{},target{},direction{},firstRay{},current{},cursor{};
    bool casting=false,drawing=false,cutReady=false,channel=false;
};
struct Legacy {
    // Rewards, consequences and hand-held matter do not belong to the rewind buffer.
    GlassChoice glass{};
    int coins=0,ore=0,defeats=0;
    bool earned=false,seen=false,ate=false;
    Chest chest{};
    Errand task=Errand::Waiting;
    double noticed=-1,settled=-1,worldTime=0;
    V witness{-3.82,.315,0},salvage{};
    Apple fruit{};
    uint64_t revision=0;
};
struct Snap {
    Sim world;
};
// Static roof triangles near the active cast. Rebuilt from the collision
// index on demand, excluded from save data and rewind snapshots.
struct StormShelter {V eye{};bool ready=false;std::vector<Tri> faces;};
struct Session {
    StormShelter shelter{};
    // Per-session launch fitting, intentionally excluded from save-file v6.
    bool tryWardrobe=false;
    wear::Harness clothing{};
    wear::Impact lastArmourHit{};
    Entry mode=Entry::Idle;
    EntryReveal arrival;
    Page page=Page::Start;
    // Independent utility windows never pause the field or enter a save.
    bool mapOpen=false,gmOpen=false,mapLast=false;
    bool toolsOpen()const{return mapOpen || gmOpen;}
    Tool equipped=Tool::Sword;
    int magic=0,technique=0,dominant=right;
    int characterLevel=1; // Starting role level. Never derived from map floor or kill count.
    double elapsed=0,entered=0,pausedAt=0,cooldown=0,feetDistance=0;
    double impactStop=0,attackFreeze=0,lastWind=-10,lastContact=-10;
    V recoil{},lunge{},strikeAt{};
    double recoilAge=0,recoilSpan=0,lungeAge=0,lungeSpan=0,bodyAge=0,bodySpan=0,bodyLift=0;
    int bodyMove=0;
    double bodyYaw=0;
    V bodyStart{};
    bool useSpatialCombat=false;
    double voluntaryTravel=0; // This frame only, after collision, before rolls and impacts.
    void moveBody(const World& world,V delta,double dt,bool slide=false);
    void stepMotion(const World& world,const Command& cmd,double dt);
    void hitPause(V p,double duration);
    double historyClock=0,rewindClock=0;
    bool stopped=false,wasStopped=false,hasTracking=true,waitingRelease=false;
    Player player{origin,0.,-.065,origin.z+eyeHeight};
    V headOffset{};
    std::array<Finger,2> hand{};
    std::array<bool,2> waitOpen{};
    ContactReport contactReport{}; // One input sample, never serialized.
    Attack attack{};
    Sim sim{};
    Legacy kept{};
    std::deque<Snap> history;
    std::deque<Event> events;
    uint64_t serial=0;
    int grants=0;
    explicit Session();
    V feet()const{return player.foot-origin;}
    V head()const{return V{player.foot.x,player.foot.y,player.eyeZ}-origin+headOffset;}
    V aim()const{return forward(player.yaw,player.pitch);}
    V mouth()const;
    V chestHandle()const;
    FruitSupport fruitSupport()const;
    bool chestReady()const{
        return kept.chest.available && (kept.chest.claimed || kept.worldTime-kept.noticed>=.99);
    }
    V weaponTip()const;
    void advance(const World& world,const Command& cmd,double dt);
    void offline(double seconds);
    void emit(Sound cue,V where,double gain=1,int id=-1,Element e=Element::Physical,V direction={});
    Hit trace(V p,V ray,double limit=31,bool ignoreChest=false)const;
    bool permitted(V candidate)const;
    bool claim(int items=3);
    int treasureTarget(V point)const;
    int treasureRay(V from,V direction)const;
    void resetTrial();
    bool defeated()const{return sim.boar.phase==Phase::Lost||sim.health<=0.;}
    // Only a real interruption suspends body input. A book is a world-space overlay.
    bool canPlay()const{
        return mode==Entry::Field && hasTracking && !defeated() && page!=Page::Hold && page!=Page::Start;
    }
    bool canPlayThrough(Order o)const{
        return canPlay() && o!=Order::Swap && o!=Order::Leave && o!=Order::Restart &&
            o!=Order::Challenge && o!=Order::Resume && o!=Order::Palm;
    }
    void recoverTrial();
    void act(Order o);
    void cancel();
    void stepObjects(const Command&,double dt,bool edges);
    void stepEnemy(const World& world,double dt,const Command& cmd);
    void bashShield(const ShieldFace& shield);
    double lastBash=-1.;
    void stepWorld(double dt);
    void stepTools(const Command&,double dt,bool edges);
    void stepAttack(double dt);
    void strikeBeat(int k);
    void strikeMeteor(const Bolt& bolt);
    void stepBody(double dt);
    void wound(double damage,V p,double radius,bool ice=false,V impulse={});
    void area(Element e,V p,double radius,double power,V dir,int trigger=-1);
    void split(V start,V r0,V r1);
    bool chop(V p,V dir,int index);
    void swordContact(V at,V blade,double weight);
    void physicalHit(V from,V to,double speed);
    void fistContact(V from,V to,double speed);
    void aggroBoar();
    void startleBoar(V impact,double radius);
    void drawCloser(const World& world,const Command& cmd,double dt);
    void paint(Element e,V p,double r);
    void rest();
    bool save(std::vector<uint8_t>& bytes)const;
    bool load(const std::vector<uint8_t>& bytes);
    std::string summary()const;
    // 实机可破坏世界（树/土/山体）与年轮生长/时间魔法推进接口（实现于 Sorcery.cpp）。
    void stepWorldMagic(double dt);
    bool applyTimeGrowAt(V center,double radius,double deltaYears);
    bool applyBloomGrowthAt(V center,double radius,V lightBias,double dt=1.0);
    int cleaveTreesAndRocks(V start,V r0,V r1);
};
void initialState(Sim& s);
V closest(V point,V a,V b);
bool inPond(V p);
} // namespace ain::play
