#pragma once
#include <algorithm>
#include <cmath>
namespace ain::play {
// Per-device controls, deliberately independent of the v6 adventure save.
struct SpatialSettings {
    double blur=3.,blurMix=.82,refraction=1.,thickness=1.,response=1.;
    double sensitivity=1.;
    double reach=.48,duration=2.35;
    bool bones=false,diagnostics=false,guide=true,direct=true,reduceMotion=false,contacts=false;
    static double safe(double x,double lo,double hi,double fallback){
        return std::isfinite(x)?std::clamp(x,lo,hi):fallback;
    }
    void clamp(){
        sensitivity=safe(sensitivity,.5,2.,1.);
        blur=safe(blur,0.,8.,3.);blurMix=safe(blurMix,0.,1.,.82);
        refraction=safe(refraction,0.,1.6,1.);thickness=safe(thickness,.55,1.55,1.);
        response=safe(response,.35,1.5,1.);reach=safe(reach,.36,.58,.48);
        duration=safe(duration,.8,4.5,2.35);
    }
};
// One range per property for the game slider, buttons, and live readout.
struct SettingRange {
    double SpatialSettings::*member;
    double lo,hi,quantum,nudge;
    double amount(const SpatialSettings& p)const{return std::clamp((p.*member-lo)/(hi-lo),0.,1.);}
    double value(double raw)const{
        return std::clamp(lo+std::round((raw-lo)/quantum)*quantum,lo,hi);
    }
    bool set(SpatialSettings& p,double amount)const{
        const double v=value(lo+std::clamp(amount,0.,1.)*(hi-lo));
        if(std::abs(v-p.*member)<.00001)return false;
        p.*member=v;return true;
    }
};
inline SettingRange rangeFor(int tab,int row){
    using S=SpatialSettings;
    constexpr SettingRange ranges[]={
        {&S::blur,0,8,.1,.5},{&S::blurMix,0,1,.01,.1},{&S::refraction,0,1.6,.01,.1},
        {&S::thickness,.55,1.55,.01,.1},{&S::response,.35,1.5,.01,.1},
        {&S::reach,.36,.58,.01,.02},{&S::sensitivity,.5,2.,.01,.10},
        {&S::duration,.8,4.5,.05,.15}};
    return ranges[tab==0?std::clamp(row,0,4):tab==1?5+std::clamp(row,0,1):7];
}
}
