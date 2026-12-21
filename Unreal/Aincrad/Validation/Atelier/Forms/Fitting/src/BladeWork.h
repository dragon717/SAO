#pragma once
#include "Retarget.h"
namespace rehearsal {
// Drive the humerus on a spherical path. Its transverse axis and the flexion
// plane share a frame through the cut, including the overhead passages.
inline void arc(ArmAim& a,int j,double az,double el,double reach,double outward,double twist,double deviation=.18,double flex=0){
    double k=sign(j);
    double s=std::sin(az),c=std::cos(az),ce=std::cos(el),se=std::sin(el);
    V forward{k*s*ce,c*ce,se},lateral{k*c,-s,0},vertical{-k*s*se,-c*se,ce};
    a.goal=forward*reach;a.pole=lateral*std::sin(outward)-vertical*std::cos(outward);
    a.twist=twist;a.ulnar=deviation;a.flex=flex;a.aim=0.;
}
inline void drawStroke(ArmAim& a,int j,V polar,V spin){
    arc(a,j,polar.x,polar.y,polar.z,spin.x,spin.y,spin.z);
}
inline void stepAlong(FootAim& f,double phase,double distance,double height){
    f.center.y+=phase*distance;f.center.z+=height*std::sin(pi*phase);
    f.held=phase<.000001||phase>.999999;
    f.pitch+=.21*std::sin(2*pi*phase)*std::sin(pi*phase);
}
inline Scene bladeWork(const BodyAsset& m,int id,double u){
    int j=(id==57||id==58)?0:1;int k=sign(j);
    const auto& r=m.rest;
    int move=id==58?15:id;
    double time=u*score[id-1].frames/60.;
    double a=move==42?.52*(1.-u):u;
    if(move==13)a+=.087*hump(.39,.673,.714,.996,u);
    if(move==18)a+=.108*hump(.404,.73,.778,.998,u);
    double breath=std::sin(twopi*a);
    double load=hump(.037,.293,.325,.49,a);
    double strike=hump(.282,.489,.62,.956,a);
    double beat=bell(a,.453,.061);
    Intent c;stance(c,1.,j);
    auto& h=c.arms[j];auto& other=c.arms[1-j];
    equip(h,Item::Blade);
    V guard{.14,-.47,.788},neutral{.47,.286,.213};
    V angular=guard,wrist=neutral;
    double yaw=-.29+.48*load-.47*strike,lean=.083+.169*strike,roll=.024*breath;
    double shift=0.,travel=0.,sink=.067+.046*strike;
    double offSwing=hump(.162,.482,.659,.988,a);
    if(move==3){
        double gather=hump(.017,.32,.37,.729,a);
        double ready=ramp(.273,.85,a);
        angular=curve(a,{{0,{.542,-1.038,.866}},{.30,{.681,-.82,.68}},{.624,{.052,-.26,.78}},{.863,{.109,-.45,.786}},{1,guard}});
        wrist=curve(a,{{0,{.824,.34,.14}},{.46,{.682,.157,.298}},{.69,{.433,.273,.165}},{1,neutral}});
        c.feet[j].center.y=.049;stepAlong(c.feet[j],ramp(.19,.597,a),.163,.064);
        c.feet[1-j].center.y=-.114;
        yaw=-.073-.429*ready+.24*gather;lean=.021+.157*ready;sink=.014+.102*ready+.062*gather;
        shift=-.079*gather+.047*ready;travel=.093*ready-.044*gather;
        offSwing=.31*ready;
    }else if(move==8){
        double swing=ramp(.237,.561,a);
        angular=curve(a,{{0,guard},{.23,{1.035,-.41,.797}},{.394,{.053,-.273,.948}},{.576,{-.824,-.47,.86}},{.743,{-.57,-.582,.698}},{1,guard}});
        wrist=curve(a,{{0,neutral},{.237,{.8,1.02,.19}},{.41,{.76,.068,.26}},{.60,{.55,-1.12,.259}},{.79,{.517,-.54,.152}},{1,neutral}});
        yaw=-.157+.576*hump(0.,.235,.28,.456,a)-.65*hump(.29,.55,.697,.965,a);
        shift=.108*load-.135*strike;travel=.241*strike-.082*load;
        sink+=.068*load+.037*strike;
        stepAlong(c.feet[j],hump(.157,.374,.628,.892,a),.21,.064);
        c.feet[1-j].pitch-=.346*strike;
        lean=.084+.217*beat+.081*strike;roll=.144*load-.211*strike;offSwing=std::sin(pi*swing)*.42+.37*strike;
    }else if(move==13){
        angular=curve(a,{{0,guard},{.231,{.7,.57,.73}},{.32,{.578,.764,.775}},{.48,{-.047,-.193,.956}},{.609,{-.634,-.929,.92}},{.751,{-.426,-.783,.723}},{1,guard}});
        wrist=curve(a,{{0,neutral},{.257,{.568,.548,.056}},{.368,{.47,.54,.141}},{.535,{.388,-.402,.286}},{.613,{.46,-.926,.31}},{.775,{.53,-.727,.17}},{1,neutral}});
        double lunge=hump(.232,.47,.701,.961,a);stepAlong(c.feet[j],lunge,.263,.093);
        shift=.067*load-.103*strike;travel=.248*strike-.082*load;lean+=.104*strike;roll+=.134*strike-.086*load;
        c.feet[1-j].pitch-=.359*strike;
        sink+=.051*load+.048*strike;
    }else if(move==15||move==41||move==42||move==20){
        const bool low=move==41||move==42,fast=move==20;
        double thrust=hump(.248,.456,.567,.846,a),prep=hump(.026,.202,.251,.436,a);
        double side=0.,bias=0.,timing=0.;
        if(fast){
            double f0=bell(a,.205,.052),f1=bell(a,.332,.04),f2=bell(a,.581,.072),f3=bell(a,.791,.053);
            thrust=.955*f0+.969*f1+.94*f2+f3;side=.027+.273*(f0-f1)+.176*(f3-f2);
            bias=.095*f0-.144*f1+.058*f2-.091*f3;
            timing=std::sin(twopi*5.29*(a-.162))*hump(.131,.268,.77,.917,a);
            prep=hump(.006,.129,.157,.238,a);
            strike=hump(.084,.23,.831,.965,a);
            beat=thrust;
        }
        if(move==42){
            prep=0.;
        }
        double advance=fast?hump(.098,.24,.853,.99,a):
                       hump(.184,.438,.645,.928,a);
        double length=(low?.438:.427)*(r.female?.918:1.);
        stepAlong(c.feet[j],advance,length,.075);
        if(fast){
            double close=hump(.262,.438,.712,.934,a);
            stepAlong(c.feet[1-j],close,.182,.054);c.feet[1-j].yaw-=k*close*.202;
            c.feet[1-j].pitch-=.16*close;
        }else{
            c.feet[1-j].pitch-=.403*advance;c.feet[1-j].open+=.066*advance;
        }
        yaw=-.143+.423*prep-.398*thrust+.113*timing;
        lean=.086+.166*thrust+.098*low*advance-.053*prep;
        shift=.017+.061*thrust-.061*prep+.049*timing;
        travel=(fast?.19:.22)*advance+(fast?.137:.16)*thrust-.082*prep;
        sink=.064+.055*prep+(.066+.114*low)*advance+.068*thrust+.021*timing;
        V line={.49+.035*thrust+side-.051*timing,(low?-.16:-.076)+bias,.987};
        angular=mix(V{.566,-.368-.323*prep,.665-.148*prep},line,thrust);
        angular=mix(guard,angular,move==42?ramp(.064,.283,a):hump(.0,.135,.822,.989,a));
        wrist={.521-.268*thrust,.163+.144*thrust+.118*timing,.213+.176*thrust};
        h.fingers.slant=.257+.519*thrust;
        h.protract=.041*thrust;
        roll=-.094*thrust+.045*timing;
        offSwing=.243*advance+.721*thrust+.164*prep;
        if(fast){
            double group=hump(.159,.301,.39,.616,a),end=bell(a,.789,.105);
            angular.x+=.314*bell(a,.487,.076)-.236*bell(a,.68,.059);
            angular.y+=.109*bell(a,.479,.072)-.121*bell(a,.722,.056);
            h.fingers.slant+=.061*thrust;
            angular.z=std::min(.989,angular.z+.098*group+.014*end);
            lean+=.108*end-.126*bell(a,.466,.075);
            sink+=.091*end;travel+=.053*end;
            yaw+=.328*bell(a,.476,.093)-.197*end;
            offSwing+=.251*bell(a,.512,.091);
        }
        if(move==42){
            double parry=bell(u,.526,.153);
            stepAlong(c.feet[1-j],ramp(.31,.604,u),-.114,.052);
            angular.x+=.614*parry;angular.y+=.373*parry;wrist.y+=.671*parry;
            yaw+=.536*parry;shift-=.098*parry;
        }
    }else if(move==18||move==21){
        const bool quick=move==21;
        const double t0=quick?.371:.30,t1=quick?.548:.576;
        double wind=hump(.023,t0,t0+.015,t1,a);
        double flash=hump(t0,t1,.722,.984,a);
        angular=curve(a,{{0,guard},{t0,{-.65,-.77,.68}},{mix(t0,t1,.53),{.091,-.30,.96}},{t1,{1.16,.162,.891}},{.727,{.891,-.125,.787}},{1.,guard}});
        wrist=curve(a,{{0,neutral},{t0,{.279,-.872,.243}},{t1,{.623,1.197,.283}},{.761,{.75,.879,.256}},{1.,neutral}});
        yaw=-.31-.415*wind+.813*flash;lean=.145+.158*wind;
        stepAlong(c.feet[j],hump(t0-.14,t1,.713,.982,a),.234,.083);
        shift=-.071*wind+.089*flash;travel=-.046*wind+.137*flash;
        sink=.073+.122*wind+.036*flash;offSwing=flash;beat=bell(a,mix(t0,t1,.66),quick?.037:.059);
        if(quick){
            double rush=ramp(.293,.52,a);
            double start=hump(.011,.248,.319,.494,a);
            double edge=bell(a,.44,.056);
            angular=curve(a,{{0,guard},{.234,{.52,-.547,.64}},{.328,{1.076,.204,.852}},{.39,{.749,.26,.941}},
              {.505,{-.363,-.25,.956}},{.635,{-.775,-.641,.713}},{.832,{.051,-.524,.638}},{1.,guard}});
            wrist=curve(a,{{0,neutral},{.272,{.682,.861,.202}},{.389,{.683,.774,.246}},
               {.551,{.491,-.809,.247}},{.712,{.521,-.632,.177}},{1.,neutral}});
            yaw=.58*start-.889*hump(.265,.543,.679,.961,a);
            lean=.099+.365*edge+.097*flash;roll=-.212*start+.247*flash;
            c.feet[j].center={k*.14,.077,0.};
            stepAlong(c.feet[j],rush,.551,.055);
            c.feet[1-j].center={-k*.121,-.202,0.};
            stepAlong(c.feet[1-j],ramp(.423,.747,a),.532,.051);
            shift=.069*start-.151*edge;travel=.527*rush-.045*wind;
            sink=.068+.11*start+.16*edge+.065*flash;offSwing=.062+.94*edge;
            beat=edge;
        }else{
            yaw+=.085*flash;travel+=.164*flash;
            lean+=.099*flash;angular.x-=.317*flash;angular.z+=.087*flash;
            c.feet[1-j].pitch-=.339*flash;
            angular.y+=.34*bell(a,.653,.127);
            angular.x-=.36*ramp(.598,.796,a)*(1.-ramp(.801,.974,a));
        }
    }else if(move==19){
        angular=curve(a,{{0,guard},{.153,{.81,.48,.721}},{.335,{-.56,-.83,.93}},{.486,{-.807,-.61,.677}},{.664,{.727,.344,.943}},{.78,{.883,.107,.88}},{1.,guard}});
        wrist=curve(a,{{0,neutral},{.153,{.773,.933,.13}},{.34,{.407,-.91,.331}},{.487,{.58,-.86,.226}},{.677,{.8,1.14,.31}},{1.,neutral}});
        double first=hump(.156,.345,.43,.637,a),second=hump(.454,.72,.796,.978,a);
        yaw=-.131+.39*load-.548*first+.421*second;lean=.138+.138*first;
        shift=-.118*first+.113*second;sink=.061+.103*first+.117*second;
        travel=.119*first+.289*second;lean+=.191*second;roll=.21*first-.297*second;
        stepAlong(c.feet[1-j],hump(.343,.568,.791,.969,a),.362,.114);
        stepAlong(c.feet[j],hump(.073,.32,.674,.99,a),.226,.073);
        offSwing=first+second;beat=bell(a,.281,.048)+bell(a,.597,.052);
    }else if(move==57){
        double up=hump(.127,.378,.674,.94,a),impact=bell(a,.486,.047);
        angular=mix(guard,V{-.387,.152-.119*impact,.793-.109*impact},up);
        wrist=mix(neutral,V{.918,-.657,.114},up);
        yaw=-.267-.356*up;lean=.103-.121*impact;sink=.071+.042*up+.051*impact;
        travel=.06*up-.089*impact;offSwing=up;beat=impact;
    }
    c.travel={shift*k,travel,-sink+.004*breath};
    c.chest=Q::orient(yaw*k,-lean,k*roll);c.pelvis=Q::orient(yaw*k*.54,-lean*.38);
    c.head=Q::orient(yaw*k*.22,-.046-.095*strike);
    drawStroke(h,j,angular,wrist);
    arc(other,1-j,.567+1.24*offSwing,-.946+.61*offSwing,.731+.148*offSwing,.78,-.38,.176);
    other.fingers.amount=.279-.131*offSwing;other.fingers.spread=.251+.563*offSwing;
    if(move==3){
        const double settle=ramp(.314,.737,a);
        other.goal=mix(other.goal,{-.033,.541,-.191},settle);
        other.fingers.amount+=.277*settle;
    }
    if(move==8||move==18){
        double withdraw=hump(.123,.314,.637,.942,a);
        other.goal=mix(other.goal,V{-.509,-.093,-.644},withdraw);
        other.fingers.amount=.398+.343*withdraw;
        other.pole=mix(other.pole,V{-.624,-.813,-.317},withdraw);
    }
    face(c,time,id);c.face.focus=.337+.263*strike;
    Scene s;s.time=time;s.phase=u;s.id=id;s.rig=solveBody(m,c);s.hit=beat;
    s.use(Thing::Sword,0,j,1.,(move==15||move==41||move==42||move==20)?1.:0.);
    return s;
}
}
