#pragma once
#include "Tour.h"
#include <sstream>
namespace tour {
struct Shot {
    V eye,aim;
    double field=82, fog=.00135, exposure=.925;
    V focus{0,-4755,27},light{.58,-1.,.326};
    double radius=165,exclude=1e6,hazeStart=23,sky=0;
    Player state{};
    double registerTime=-1, seconds=0;
    double macro=0,orthoWidth=0,sliceDepth=0;
    bool local=false;
    V stormEye{},stormHit{},wind{},cloudAnchor{};
    double cloud=0,rain=0,age=0,flash=0,pulse=0;
};
inline double blend(double t){t=std::clamp(t,0.,1.);return t*t*(3-2*t);}
inline Shot walking(const Player& p){
    Shot s;
    s.eye={p.foot.x,p.foot.y,p.eyeZ};
    s.aim=s.eye+V{std::sin(p.yaw)*std::cos(p.pitch),std::cos(p.yaw)*std::cos(p.pitch),std::sin(p.pitch)};
    s.field=90;
    s.state=p;
    s.sky=skyMix(p);
    if(s.eye.y>4400) {
        s.focus={0,4836,60};s.radius=195;s.light={-.47,.91,.62};
        s.fog=.00158;
    } else if(s.eye.y>-4560){
        // The first-floor road has 100 m of headroom. Keep nearby
        // shadow casters in a snapped 1.5 km field centred on the walk.
        s.focus={std::round(s.eye.x/96.)*96.,std::round(s.eye.y/96.)*96.,50.};
        s.radius=768;s.light={.58,-1,.32};s.fog=.00058;
    }
    return s;
}
inline Shot view(const std::string& name){
    Shot s;
    auto outer=[&](V position,double field,double cut=1e6){
        s.eye=position;
        s.aim={0,0,2100};s.light={.91,-.5,.68};
        s.radius=14500;
        s.focus={0,0,2300};
        s.fog=.000009;
        s.field=field;s.exclude=cut;
        s.exposure=.86;
        s.macro=1;
        s.hazeStart=length(s.aim-s.eye)-5900.;
    };
    if(name=="whole")outer({-3200,-52300,1550},45.9);
    else if(name=="face")outer({0,-48340,1900},49.2);
    else if(name=="west")outer({-41100,-10400,6200},57.1);
    else if(name=="rear")outer({9100,41200,4290},55.7);
    else if(name=="angle")outer({-31650,-31650,2730},52.3);
    else if(name=="under"){outer({12940,-24000,-13120},68.8);s.aim={0,0,1494};}
    else if(name=="summit"){outer({3500,-6700,13550},41);s.aim={0,0,11400};s.radius=4100;s.focus={0,0,10900};}
    else if(name=="cut"){
        outer({28000,0,2110},36,0);
        s.aim={0,0,2110};s.orthoWidth=17100;s.sliceDepth=238;s.hazeStart=28000;s.fog=.000065;
    }else if(name=="cross"){
        s.eye={380,4836,60};s.aim={0,4836,60};s.orthoWidth=376;s.sliceDepth=21;
        s.exclude=0;s.focus={0,4836,60}; s.radius=258; s.fog=.0011; s.hazeStart=378;
    }else if(name=="well"){
        s.eye={99,4925,102};s.aim={0,4925,102};s.orthoWidth=65;s.sliceDepth=15;
        s.exclude=0;s.focus={0,4920,101};s.radius=57;s.fog=.0011;s.hazeStart=99;
    }else if(name=="north"){
        s.eye={160,5250,58};s.aim={0,4836,49};s.field=66;s.radius=312;
        s.focus={0,4836,60};s.hazeStart=329;s.fog=.00088;s.light={-.57,.84,.34};
    }else if(name=="maze"){
        s.eye={17,4615,1.65};s.aim={-4,4686,25};s.field=97;
        s.focus={0,4770,52};s.radius=218;s.light={-.55,-.85,.29};
    }else if(name=="stair"){
        s.eye={.45,4702.5,1.65};s.aim={0,4747,23};s.field=86;
        s.focus={0,4836,60};s.radius=195;s.light={-.55,-.85,.29};
    }else if(name=="high"){
        s.eye={.4,4936,110.25};s.aim={0,4955,114.3};s.field=89;s.sky=1;
        s.focus={0,4936,128};s.radius=148;s.light={-.55,.85,.53};
    }else if(name=="outer"){
        s.eye={-8,-5110,87};s.aim={0,-4785,14};s.field=56;s.hazeStart=158;
        s.focus={0,-4800,43};s.radius=484;s.fog=.00072;
    }else if(name=="inside"){
        s.eye={-22,-4935,78};s.aim={0,-4772,11};s.field=66;s.hazeStart=130;
        s.focus={0,-4800,43};s.radius=422;s.fog=.00087;
    }else if(name=="city"){
        s.eye={-116,-5060,92};s.aim={0,-4790,9};s.field=67;s.hazeStart=196;
        s.radius=403;s.fog=.00065;
    }else if(name=="birds"){
        s.eye={-63,-4870,73};s.aim={0,-4789,5};s.field=76;s.hazeStart=77;
    }else if(name=="axial"){
        s.eye={-2,-4861,27};s.aim={0,-4755,9};s.field=79;
    }else if(name=="back"){
        s.eye={.6,-4748.7,1.65};s.aim={0,-4800,7};s.field=92;
    }else if(name=="domeRear"){
        s.eye={1,-4589,1.65};s.aim={0,-4667,23};s.field=92;
    }else if(name=="market"){
        s.eye={65,-4803,1.65};s.aim={66,-4712,6};s.field=88;
    }else if(name=="iron"){
        s.eye={3,-4731,1.65};s.aim={0,-4667,19.7};s.field=86;
    }else if(name=="stone"){
        s.eye={1,-4688,1.65};s.aim={0,-4665,5};s.field=85;
    }else if(name=="rearwalk"){
        s.eye={1,-4676,1.65};s.aim={0,-4800,7.7};s.field=85;
    }else if(name=="exit"){
        s.eye={0,4655,1.65};s.aim={-2,4470,19};s.field=82;s.focus={0,4621,41};s.radius=238;s.light={-.47,.91,.62};
    }else if(name=="landing"){
        s.eye={0,4903,95.98};s.aim={0,4934,111};s.field=90;s.focus={0,4916,101};s.radius=100;s.light={-.47,.91,.62};
    }else if(name=="ridge"){
        s.eye={-53,4500,7.4};s.aim={0,4685,38};s.field=90;s.focus={0,4590,40};s.radius=379;s.light={-.47,.91,.62};
    }else if(name=="road"){
        s.eye={197,-2510,5.35};s.aim={786,-2452,7.1};s.field=88;s.focus={0,-2510,40};s.radius=664;
    }else if(name=="bank"){
        s.eye={326.4,-2510,5.576};s.aim={655,-2478,7.5};s.field=78;s.focus={425,-2500,36};s.radius=465;
        s.light={-.16,-.75,.454};s.fog=.00090;
    }else if(name=="wharf"){
        s.eye={364.2,-2509.8,5.576};s.aim={649,-2467,17.};s.field=79;s.focus={489,-2500,34};s.radius=494;
        s.light={-.16,-.75,.454};s.fog=.00090;
    }else if(name=="shore"){
        s.eye={293,-2541,24.8};s.aim={554,-2483,7};s.field=87;s.focus={480,-2500,48};s.radius=548;
        s.light={-.51,-.71,.451};s.fog=.00082;
    }else if(name=="lake"){
        s.eye={777,-2874,7.35};s.aim={1040,-2460,22.};s.field=91;
        s.focus={1040,-2488,36};s.radius=1450;s.fog=.00067;
    }else if(name=="start")return walking(spawn());
    else throw std::runtime_error("unknown view "+name);
    return s;
}
inline Shot orbit(double t) {
    auto s=view("whole");
    double angle=.62*blend(t)-.215;
    double dist=52900-10900*blend(t);
    s.eye={dist*std::sin(angle),-dist*std::cos(angle),1750+3700*blend(t)};
    s.field=45.9+9.2*blend(t);s.hazeStart=dist-6400;
    return s;
}
inline Shot approach(double t){
    Player p=spawn(); Shot s=walking(p);
    double a=blend(t*1.55);
    double u=std::clamp((t-.059)/.887,0.,1.);
    constexpr double ramp=.167;
    double k=u<ramp?.5*u*u/ramp:u>1-ramp?(1-ramp)-.5*(1-u)*(1-u)/ramp:u-ramp*.5;
    k/=1-ramp;
    double distance=(52300.+p.foot.y);
    double d=std::exp(std::log(distance+66.)*(1.-k)+std::log(66.)*k)-66.;
    double close=blend(d/158.);
    double mid=blend((std::log(d+1.)-std::log(351.))/std::log(10.));
    double far=blend((std::log(d+1.)-std::log(1814.))/std::log(26.));
    double side=-.069*(1.-a)-.015*std::sin(2*ain::pi*k);
    s.eye=s.eye+V{d*side,-d,d*(.029+.197*(1.-mid))};
    double pitch=p.pitch*(1.-close)-.162*close*(1.-mid)+.016*far;
    double yaw=p.yaw*(1.-close)-std::atan(side)*close;
    s.aim=s.eye+V{std::sin(yaw)*std::cos(pitch),std::cos(yaw)*std::cos(pitch),std::sin(pitch)};
    s.field=90-18*close-26*far;
    s.focus={0,-4755+4650*mid,27+2013*far};
    s.radius=165+std::max(0.,d-115.)*.43;
    s.fog=.00135/(1+d*.0032);s.hazeStart=23+.837*d;
    s.macro=mid;
    s.light=s.light*(1-mid)+V{.91,-.50,.68}*mid;
    s.exposure=.925-.065*mid;
    return s;
}
inline std::vector<Player> readFrames(const std::string& path){
    std::ifstream in(path);
    std::string line;std::getline(in,line);
    std::vector<Player> data;
    while(std::getline(in,line)){
        std::replace(line.begin(),line.end(),',',' ');
        std::istringstream row(line); int n;double time;Player p;
        if(!(row>>n>>time>>p.foot.x>>p.foot.y>>p.foot.z>>p.yaw>>p.pitch>>p.eyeZ) ||
           n!=int(data.size())||std::abs(p.eyeZ-p.foot.z-eyeHeight)>.186) throw std::runtime_error("bad pose");
        data.push_back(p);
    }
    if(data.empty()) throw std::runtime_error("missing trace: "+path);
    return data;
}
} // namespace tour
