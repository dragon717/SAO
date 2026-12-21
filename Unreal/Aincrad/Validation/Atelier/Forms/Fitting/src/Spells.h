#pragma once
#include "BladeWork.h"
namespace rehearsal {
inline Scene jumpCut(const BodyAsset& m,const Shelf& shelf,double u){
    const double a=curve1(u,{{0.,0.},{1.,1.}})*.24+.76*u;
    PairGoal src=collectReference(m,shelf,16,a);
    auto& p=src.take.rig;
    ArmAim hand,off;
    equip(hand,Item::Blade);
    V angular=curve(a,{{0,{.49,-.56,.702}},{.16,{.88,-.21,.748}},{.297,{1.14,.714,.827}},
        {.453,{.57,.935,.778}},{.528,{.32,.884,.798}},{.632,{-.43,-1.067,.921}},
        {.732,{-.485,-.955,.874}},{.864,{.486,-.74,.717}},{1.,{.49,-.56,.702}}});
    V twist=curve(a,{{0,{.54,.45,.235}},{.224,{.79,1.11,.28}},{.441,{.545,.311,.07}},{.527,{.584,.485,.23}},
        {.66,{.49,-.89,.34}},{.832,{.59,-.565,.21}},{1.,{.54,.45,.235}}});
    drawStroke(hand,1,angular,twist);
    double wide=hump(.115,.38,.463,.731,a);
    arc(off,0,.13+.99*wide,-.627+.89*wide,.65+.226*wide,.775,-.422);
    off.fingers.spread=.81;off.fingers.amount=.152;
    solveArm(p,1,m.rest.side[1],hand);solveArm(p,0,m.rest.side[0],off);
    double fold=hump(.271,.349,.418,.491,a);
    if(fold>.0){
        auto& l=p.legs[1];auto& leg=l.chain;
        V upper=unit(leg.m-leg.a),lower=unit(leg.b-leg.m);
        V lateral=safe(cross(upper,lower),-l.thigh.x());
        double flex=std::max(0.,1.443-leg.flexion())*fold;
        Q bend=Q::about(lateral,flex);
        V foot=leg.m+bend(leg.b-leg.m);
        if(foot.z>.185){
            l.foot=Xform::anchor(m.rest.side[1].ankle,foot,bend*l.foot.r);
            l.shin=bend*l.shin;l.knee=mix(l.thigh,l.shin,.49);
            leg.b=foot;l.planted=false;
        }
    }
    Scene s=src.take;s.phase=u;s.time=u*score[15].frames/60.;
    s.use(Thing::Sword,0,1);
    s.track=V{-.094,.923*a,0.};s.hit=bell(a,.648,.042);
    return s;
}
inline Scene sorcery(const BodyAsset& m,int id,double u){
    const auto& r=m.rest;int n=id-22;
    double time=u*score[id-1].frames/60.;
    double preparatory=hump(.026,.281,.392,.648,u);
    double pulse=hump(.35,.584,.668,.976,u);
    double sustain=hump(.171,.482,.737,.986,u);
    double follow=bell(u,.616,.089);
    double height=.046,forward=0,side=0,twist=.21,lean=.071,eye=-.05,bank=.016;
    double focus=.512;
    double lengthen=hump(.09,.53,.722,.995,u);
    V rightStart{.576,-.714,.758};
    V ra=rightStart,rw{.841,.657,.21};
    V la{.272,-.979,.753},lw{.668,-.26,.136};
    double active=0.,cast=0.;
    Intent c;stance(c,1.,0,.141);
    auto& rod=c.arms[1];auto& empty=c.arms[0];
    equip(rod,Item::Staff);
    switch(n){
      case 0:{
        twist=.28-.564*preparatory+.291*pulse;
        height+=.065*preparatory+.036*pulse;forward=.145*pulse-.052*preparatory;
        stepAlong(c.feet[0],hump(.24,.505,.71,.981,u),.201,.059);
        lean+=.245*pulse;bank=.087*pulse;
        ra=curve(u,{{0,rightStart},{.27,{1.177,-.245,.721}},{.403,{1.161,-.16,.695}},{.63,{.42,-.551,.93}},{1.,rightStart}});
        rw={.82,.61+.29*preparatory,.113+.146*pulse};
        la=curve(u,{{0,la},{.304,{-.27,.04,.45}},{.417,{-.2,-.05,.435}},{.539,{.186,.26,.989}},{.672,{.193,.177,.951}},{1.,la}});
        lw={.784,-.311+.867*preparatory-.21*pulse,.056};
        active=hump(.18,.393,.492,.63,u);cast=ramp(.487,.774,u);break;
      }
      case 1:{
        height+=.077*preparatory+.258*pulse;lean+=.38*pulse;
        twist=.107-.402*pulse;eye=-.357*pulse;side=.086*pulse;forward=.018*pulse;
        ra=curve(u,{{0,rightStart},{.238,{.49,.37,.584}},{.404,{.518,.506,.603}},{.565,{.54,-.785,.837}},{.725,{.523,-.759,.871}},{1.,rightStart}});
        rw={.622,.474,.102+.073*pulse};
        la=curve(u,{{0,la},{.32,{.48,.12,.80}},{.596,{.642,-.334,.96}},{.768,{.69,-.459,.896}},{1.,la}});
        lw={.427,-.79,.196};
        stepAlong(c.feet[1],hump(.092,.453,.72,.999,u),.31,.076);
        cast=ramp(.526,.814,u);active=hump(.442,.563,.736,.946,u);break;
      }
      case 2:{
        twist=-.155+.745*preparatory-.713*pulse;side=.137*preparatory-.132*pulse;
        forward=.054*pulse;lean=.162+.114*pulse;
        height+=.124*preparatory+.092*pulse;
        ra=curve(u,{{0,rightStart},{.262,{1.155,.026,.879}},{.349,{1.24,.075,.878}},{.594,{-.224,-.399,.956}},{.751,{-.261,-.506,.821}},{1.,rightStart}});
        rw={.72,.738+.44*preparatory-.85*pulse,.235};
        la=curve(u,{{0,la},{.31,{-.15,-.151,.514}},{.538,{.848,.074,.95}},{.781,{1.344,-.335,.835}},{1.,la}});
        lw={.796,-.155-.683*pulse,.17};cast=ramp(.395,.765,u);active=hump(.296,.467,.627,.884,u);break;
      }
      case 3:{
        height+=.252*preparatory+.102*sustain;forward=-.083*preparatory;
        lean=.079+.517*preparatory;eye=-.304*preparatory+.079*pulse;
        side=-.073*preparatory;bank=-.12*preparatory;
        ra=mix(rightStart,V{1.021,-.44,.716},sustain);
        rw={.753,.677,.155};
        la=curve(u,{{0,la},{.301,{.05,-.882,.94}},{.412,{.096,-.762,.94}},{.72,{.289,.365,.777}},{.828,{.357,.405,.793}},{1.,la}});
        lw={.774,.27+1.039*sustain,.071};cast=ramp(.332,.814,u);active=hump(.308,.582,.769,.989,u);break;
      }
      case 4:{
        height+=.125*preparatory+.135*follow;forward=.121*follow;
        lean=.088-.273*preparatory+.369*follow;
        eye=.477*preparatory-.17*follow;bank=-.082*preparatory;
        ra=curve(u,{{0,rightStart},{.311,{.723,.871,.829}},{.455,{.69,1.115,.945}},{.634,{.26,-.61,.958}},{.714,{.312,-.675,.90}},{1.,rightStart}});
        rw={.568,.415+.15*preparatory,.096+.228*follow};
        la=mix(la,V{.836,.61,.923},sustain);lw={.731,.59,.087};
        active=hump(.08,.34,.508,.754,u);cast=ramp(.504,.687,u);
        stepAlong(c.feet[0],hump(.251,.598,.755,.963,u),.278,.077);break;
      }
      case 5:{
        height+=.167*sustain;lean=.148+.209*preparatory-.226*pulse;
        forward=.113*preparatory-.085*pulse;side=-.056*preparatory;
        twist=.418+.33*preparatory-.413*pulse;
        ra=curve(u,{{0,rightStart},{.31,{.406,-.316,.835}},{.566,{1.095,-.406,.76}},{.77,{.97,-.397,.72}},{1.,rightStart}});
        la=curve(u,{{0,la},{.237,{.064,.148,.917}},{.393,{-.06,.047,.988}},{.633,{-.239,.00,.423}},{.836,{-.268,.061,.477}},{1.,la}});
        lw={.655,.071+.755*pulse,.114};active=hump(.167,.296,.769,.97,u);cast=ramp(.32,.69,u);break;
      }
      case 6:{
        double a=twopi*ramp(.144,.753,u);
        height+=.144*preparatory;forward=.072*pulse;
        twist=.17+.714*std::sin(a)*sustain;
        eye=-.223*preparatory+.194*pulse;lean=.134+.209*preparatory-.185*pulse;
        ra=mix(rightStart,V{.527+.602*std::sin(a),-.119-.509*std::cos(a),.882},sustain);
        rw={.665,.46+.635*std::sin(a+.12)*sustain,.211};
        la=mix(la,V{1.067-.466*std::sin(a),.241+.308*std::cos(a),.922},sustain);
        lw={.752,-.67,.151};active=hump(.144,.368,.745,.952,u);cast=ramp(.226,.741,u);break;
      }
      case 7:{
        height+=.056*sustain;twist=.195-.37*std::sin(3*pi*u)*sustain;
        bank=-.076*sustain;
        ra=mix(rightStart,V{.817,-.165,.765},sustain);
        la=curve(u,{{0,la},{.298,{.118,.025,.89}},{.49,{.714,.414,.879}},{.67,{-.122,.171,.805}},{.78,{.105,-.259,.55}},{1.,la}});
        lw={.548,.54+.774*std::cos(twopi*u),.089};
        active=hump(.23,.355,.738,.927,u);cast=ramp(.223,.818,u);break;
      }
      case 8:{
        double s=hump(.36,.558,.693,.951,u);
        twist=.21+.519*preparatory-.778*s;lean=.148+.196*s;height+=.136*preparatory+.082*s;
        forward=.118*s;side=.069*preparatory-.043*s;
        ra=curve(u,{{0,rightStart},{.33,{1.10,.353,.84}},{.544,{-.35,-.52,.961}},{.72,{-.419,-.563,.734}},{1.,rightStart}});
        rw={.613,.603+.512*preparatory-1.111*s,.221};
        la=mix(la,V{1.316,-.314,.82},s);active=hump(.33,.44,.548,.714,u);cast=ramp(.411,.629,u);break;
      }
      case 9:{
        height+=.1*sustain;twist=.27-.452*preparatory+.436*pulse;
        side=.085*preparatory-.084*pulse;bank=.14*(preparatory-pulse);
        ra=curve(u,{{0,rightStart},{.31,{.971,-.511,.901}},{.478,{.447,.012,.862}},{.674,{.27,-.32,.817}},{1.,rightStart}});
        rw={.637,.738-.28*sustain,.135};
        la=curve(u,{{0,la},{.301,{.676,-.691,.838}},{.552,{.021,.022,.677}},{.776,{.534,.152,.918}},{1.,la}});
        lw={.664,1.197*sustain,.17};cast=ramp(.285,.806,u);active=hump(.213,.456,.718,.945,u);break;
      }
      default:{
        double sky=hump(.091,.402,.573,.873,u);
        height+=.135*follow;twist=.296-.348*sky;
        lean=.061-.259*sky+.278*follow;eye=.592*sky-.213*follow;
        ra=curve(u,{{0,rightStart},{.367,{.65,1.17,.91}},{.55,{.774,1.15,.915}},{.721,{.86,-.166,.795}},{1.,rightStart}});
        rw={.589,.528,.14};
        la=curve(u,{{0,la},{.325,{.74,.831,.875}},{.55,{.477,1.042,.962}},{.714,{.077,-.517,.965}},{1.,la}});
        lw={.584,.103+.845*sky-.95*follow,.096};
        cast=ramp(.38,.721,u);active=hump(.177,.421,.838,.97,u);break;
      }
    }
    // Ground reactions lead the casting arm. Each pattern has a distinct
    // support change before the release and a separate settling phase.
    if(n==1){
        twist+=.293*pulse;forward+=.079*pulse;side+=.033*pulse;
        ra.x+=.113*pulse;la.x+=.219*pulse;c.feet[0].pitch-=.26*pulse;
    }else if(n==2){
        stepAlong(c.feet[0],hump(.185,.458,.689,.985,u),.197,.067);
        side-=.066*pulse;forward+=.109*pulse;
        c.feet[1].pitch-=.385*pulse;
        bank+=.19*preparatory-.25*pulse;twist-=.108*pulse;
    }else if(n==3){
        la.x+=.413*preparatory;la.z+=.036*preparatory;
        side-=.091*preparatory;forward+=.128*sustain;
        stepAlong(c.feet[0],hump(.094,.406,.788,.966,u),.17,.067);
        twist-=.18*preparatory;lean-=.191*pulse;eye+=.19*pulse;
    }else if(n==5){
        double gather=hump(.283,.567,.738,.952,u);
        twist-=.427*gather;side-=.118*gather;forward-=.113*gather;
        lean+=.332*gather-.302*bell(u,.837,.084);
        la.z-=.079*bell(u,.651,.113);
        bank-=.149*bell(u,.694,.095);
        height+=.111*gather-.106*bell(u,.842,.105);
        stepAlong(c.feet[1],hump(.292,.558,.787,.987,u),-.257,.075);
        ra.x+=.407*gather;la.y+=.392*bell(u,.794,.118);
    }else if(n==6){
        double a=hump(.061,.304,.454,.797,u),b=hump(.305,.686,.817,.998,u);
        c.feet[0].center.x-=.264*b;c.feet[0].yaw-=.941*b;
        stepAlong(c.feet[0],b,.092,.066);
        c.feet[1].yaw+=.472*a;c.feet[1].pitch-=.405*a;
        side+=.142*(a-b);bank+=.216*(a-b);forward+=.067*b;
        lean+=.198*a-.168*b;twist+=.371*a-.668*b;
        forward+=.049*bell(u,.832,.116);la.x+=.351*bell(u,.826,.136);
    }else if(n==7){
        double reverse=hump(.099,.389,.45,.845,u),catchBeat=hump(.511,.688,.735,.942,u);
        stepAlong(c.feet[0],reverse,.215,.054);
        c.feet[1].pitch-=.277*reverse;
        height+=.127*reverse+.075*catchBeat;forward+=.209*reverse-.099*catchBeat;
        twist+=.562*reverse-.573*catchBeat;bank+=.103*reverse-.152*catchBeat;
        lean+=.23*reverse-.187*catchBeat;
        ra.x+=.346*reverse;ra.y+=.459*catchBeat;
        la.y+=.234*reverse;la.x-=.517*catchBeat;
        la.z+=.073*reverse-.137*catchBeat;
        lw.y-=.863*catchBeat;
        la.x+=.298*bell(u,.798,.068);
    }else if(n==8){
        double lunge=hump(.293,.537,.626,.881,u);
        stepAlong(c.feet[0],lunge,.296,.077);
        ra.x-=.258*lunge;ra.y-=.186*lunge;
        if(u>.564){double w=ramp(.626,.999,u),blendOut=ramp(.564,.68,u);
          ra=mix(ra,mix(V{-.464,-.638,.811},rightStart,w),blendOut);
          rw=mix(rw,mix(V{.613,-.495,.221},V{.841,.657,.21},w),blendOut);
        }
        forward+=.062*lunge;side-=.085*lunge;bank-=.264*lunge;
        c.feet[1].pitch-=.269*lunge;
    }else if(n==9){
        stepAlong(c.feet[0],pulse,.203,.072);
        height+=.053*preparatory-.059*pulse;
        forward+=.116*pulse;eye+=.17*pulse;lean+=.115*pulse;
    }else if(n>9){
        double send=hump(.481,.682,.769,.933,u);
        stepAlong(c.feet[0],send,.224,.067);
        forward+=.175*send;side-=.062*send;lean+=.206*send;c.feet[1].pitch-=.351*send;
        double draw=bell(u,.443,.081);height+=.079*draw;bank-=.164*draw;
        twist+=.318*draw;la.z-=.147*draw;ra.z-=.105*draw;
        la.y-=.061*draw;ra.x+=.145*draw;
    }
    c.travel={side,forward,-height};
    c.pelvis=Q::orient(twist*(n==2||n==6||n==7?.66:.43),-lean*.3);c.chest=Q::orient(twist,-lean,bank);c.head=Q::orient(twist*.27,eye,-bank*.53);
    drawStroke(rod,1,ra,rw);drawStroke(empty,0,la,lw);
    if(n!=8){rod.aim=(n==1?.97:n==4?.827:.54)*(1.-ramp(.18,.78,ra.y));rod.shaft=unit({.075,.305,1.});}
    empty.fingers.amount=.184-.146*lengthen;empty.fingers.spread=.365+.658*lengthen;
    if(n==5)empty.fingers.amount+=.725*pulse;
    if(n==7)empty.fingers.point=pulse;
    if(n==9){
        double cup=hump(.173,.453,.633,.795,u);
        empty.fingers.amount+=.421*cup;empty.fingers.spread*=1.-.826*cup;
        empty.twist+=.092*cup;
    }
    empty.flex=.075+.139*lengthen;
    face(c,time,id);c.face.focus=focus*sustain;
    Scene s;s.id=id;s.rig=solveBody(m,c);s.phase=u;s.time=time;s.wave=active;s.hit=cast;
    if(n==1){
        const double plant=hump(.431,.572,.686,.893,u);
        auto& h=s.rig.arms[1].hand;
        double error=h.grasp.z-.577*h.axis.z-.007;
        c.travel.z-=clamp(error,-.078,.184)*plant;
        s.rig=solveBody(m,c);
        // Ground contact is solved on the ferrule, before the prop is emitted.
        using Plant=Fit<6>;
        Frame relaxed=s.rig;
        auto& grip0=relaxed.arms[1].hand;
        V uncoupled=grip0.grasp-grip0.axis*.577;
        const double lock=hump(.488,.569,.688,.833,u);
        V target=mix(uncoupled,r.female?V{.292,.131,.0062}:V{.336,.183,.0062},lock);
        target.z=std::max(target.z,.0062);
        if(lock>.0||uncoupled.z<.0062){
            auto evaluate=[&](const Plant::Values& values,Plant::Residual& result){
                ArmAim press=rod;Frame out=relaxed;
                press.world=1.;press.worldWrist=grip0.wrist+V{values[0],values[1],values[2]}*.087;
                press.worldPole=relaxed.chest.r(rod.pole+V{values[3],values[4],0.}*.227);
                press.shaft=safe(rod.shaft+Y*(.206*values[5]),Z);
                solveArm(out,1,r.side[1],press);
                auto& hand=out.arms[1].hand;
                V bottom=hand.grasp-hand.axis*.577;
                result.add(bottom-target,429.);
                result.add(std::min(0.,bottom.z-.0056)*580.);
                result.add(press.worldWrist-hand.wrist,112.);
                for(auto x:values)result.add(x*.272);
                result.rotation(hand.attitude,grip0.attitude,.751);
                return out;
            };
            Plant::Values v{};
            Plant::solve(v,evaluate,14);
            Plant::Residual sample;s.rig=evaluate(v,sample);
        }
    }
    s.use(Thing::Staff,0,1,r.scale,active);
    return s;
}
}
