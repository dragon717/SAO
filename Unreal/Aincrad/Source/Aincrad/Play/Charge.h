#pragma once
#include "Draw.h"
namespace ain::play {
enum class ChargeStage:uint8_t { Idle,Ignite,Draw,Ready };
struct ChargeState {
    double fill=0.;
    ChargeStage stage=ChargeStage::Idle;
    static double span(int index){
        // Meteor is a held charge. Reaching 100% is a cue, never a release.
        if(index==4)return 1.65;
        if(index==7)return .32;
        if(index==9)return .93;
        if(index==1||index==3)return .48;
        if(index==8)return .15;
        return 1.25;
    }
    static ChargeState read(const Session& s){
        if(!s.attack.casting || s.attack.tool!=Tool::Spell)return {};
        double progress=sat(s.attack.charge/span(s.magic));
        auto phase=progress>=1.?ChargeStage::Ready:progress<.20?ChargeStage::Ignite:ChargeStage::Draw;
        return {progress,phase};
    }
};
// World-space reticle. The ring never locks to a 2D display coordinate.
inline void chargeRing(Model& g,V p,V rightAxis,V upAxis,double base,const Session& s){
    auto state=ChargeState::read(s);
    if(state.stage==ChargeStage::Idle)return;
    double q=state.fill;
    const bool full=state.stage==ChargeStage::Ready;
    double radius=base*(2.38-.47*smooth(q));
    g.band(p,rightAxis,upAxis,radius,base*.17,shade(dye::Iron,.47),50);
    if(q>.001)g.band(p,rightAxis,upAxis,radius,base*(full?.235:.185),
        shade(full?dye::Flare:dye::Quartz,.81),std::max(6,int(q*58)),pi*.5-2*pi*q,pi*.5);
    V pointer=rightAxis*std::sin(2*pi*q)+upAxis*std::cos(2*pi*q);
    g.ball(p+pointer*radius,{base*.186,base*.186,base*.186},shade(dye::Flare),8,4);
    for(int j=0;j<4;j++){
        double angle=pi*j*.5;
        V dir=rightAxis*std::cos(angle)+upAxis*std::sin(angle);
        g.line(p+dir*(radius+base*.23),p+dir*(radius+base*.52),base*.054,base*.032,
            shade(full?dye::Lamp:dye::Silver,.78),4);
    }
}
inline void staffChannel(Model& g,V base,V top,V rightAxis,V normal,int tint,double progress,double time){
    using namespace dye;
    const V axis=unit(top-base);
    const double q=sat(progress),live=smooth(q/.18);
    if(q<.001)return;
    const double ready=smooth((q-.88)/.12);
    const double rhythm=std::sin(time*4.35)*(.012+.025*ready);
    const auto point=[&](double phi,double radius,double up){
        return base+(rightAxis*std::cos(phi)+normal*std::sin(phi))*radius+axis*up;
    };
    // Light travels from the grip to the stone; its physical height encodes
    // progress even when part of the HUD is outside the field of view.
    for(int side=0;side<2;side++){
        double phase=time*2.1+side*pi;
        for(int j=0;j<20;j++){
            double u=j/20.,v=(j+1)/20.;
            if(u>q)break;
            auto strand=[&](double f){
                return point(phase+f*5.65,.019+.026*smooth((f-.58)/.24)-.026*smooth((f-.86)/.14),.042+.43*f);
            };
            g.line(strand(u),strand(std::min(q,v)),.0023,.00172,shade(tint,.25+.59*live),4);
        }
    }
    int count=8+int(24*live);
    for(int j=0;j<count;j++){
        double start=noise(j*121+39),u=std::fmod(start+time*(.61+.53*noise(j+23)),1.);
        double a=j*2.399963+u*(2.8+.9*q)+time*.61;
        double r=(.052+.142*(1-u)+rhythm)*(.56+.44*live);
        V dir=rightAxis*std::cos(a)+normal*std::sin(a);
        V at=top+dir*r+axis*((noise(j+89)-.58)*.36*(1.-u));
        double width=.00085+.0015*std::sin(pi*u);
        V tail=unit(dir*.67+cross(axis,dir)*.45+axis*(noise(j+6)-.5));
        g.line(at,at+tail*(.003+.027*u),width,.00018,shade(j%5==0?Flare:tint,.39+.44*u),3);
    }
    if(ready>.02){
        for(int j=0;j<2;j++){
            double a=time*.72*(j?1.:-1.);
            V u=rightAxis*std::cos(a)+normal*std::sin(a),v=unit(axis+.42*cross(u,axis));
            g.band(top,u,v,.086+.019*j+.002*std::cos(a*2.),.0027*ready,shade(j?Lamp:tint,.77),32);
        }
    }
}
} // namespace ain::play
