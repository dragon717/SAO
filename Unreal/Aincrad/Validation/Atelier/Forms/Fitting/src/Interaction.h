#pragma once
#include "Footwork.h"
namespace rehearsal {
// Drive the palm point closest to the object. Offset depends on palm rotation,
// so solving only the wrist once creates a visible miss at bent elbows.
inline double touch(const BodyAsset& m,Frame& p,int j,ArmAim aim,V target,double influence,V elbow){
    const auto& r=m.rest.side[j];auto& arm=p.arms[j];
    if(influence<.000001)return length(target-arm.hand.grasp);
    target=mix(arm.hand.grasp,target,influence);
    aim.world=1;
    aim.worldPole=mix(p.chest.r(aim.pole),elbow,influence);
    for(int i=0;i<16;i++){
        aim.worldWrist=target-(arm.hand.grasp-arm.hand.wrist);
        solveArm(p,j,r,aim);
        if(length(target-arm.hand.grasp)<.000025)break;
    }
    return length(target-arm.hand.grasp);
}
inline Scene emptyHands(const BodyAsset& m,int id,double u){
    const bool pull=id==38;int j=pull?0:1;double k=sign(j);
    Intent c;stance(c,.718,j,.106);
    const double forward=hump(.063,.316,.408,.713,u);
    const double back=hump(.397,.709,.764,1.,u);
    double seize=hump(.304,.434,.73,.893,u);
    auto& a=c.arms[j];
    V q=curve(u,{{0.,{.219,-.94,.849}},{.189,{.329,-.145,.731}},{.322,{.133,.177,.968}},{.429,{.138,.165,.944}},
                     {.679,{.055,-.224,pull?.485:.652}},{.807,{.212,-.213,.57}},{1.,{.206,-.937,.842}}});
    arc(a,j,q.x,q.y,q.z,.679,-.735*forward+.519*back,.06,.122*seize);
    a.fingers.amount=.154+.791*seize-.136*forward*(1.-seize);
    a.fingers.spread=.471+.976*forward;
    a.protract=.031*forward;
    c.arms[1-j].goal={-.269*k,.226+.429*back,-.834+.415*back};
    c.arms[1-j].pole={-.31*k,-.913,-.334};c.arms[1-j].fingers.amount=.236+.247*back;
    c.travel={k*(.034*forward-.052*back),.102*forward-.107*back,-.035-.056*forward-.124*back};
    double yaw=k*(-.142-.233*forward+.594*back);
    c.pelvis=Q::orient(.486*yaw,-.033);c.chest=Q::orient(yaw,-.046-.222*forward+.163*back);
    if(pull){
        double stop=bell(u,.728,.058);c.travel.y-=.074*stop;c.travel.z-=.047*stop;
        a.goal.y+=.187*bell(u,.784,.057)-.107*stop;
        c.chest=Q::orient(yaw-.16*stop,-.046-.222*forward+.163*back+.124*stop);
    }
    c.head=Q::orient(.158*k,-.081-.144*back);c.face.focus=.457*forward;
    if(pull)stepAlong(c.feet[1],ramp(.454,.683,u),-.229,.073);
    Scene s=actScene(m,c,id,u);
    if(pull){
        double focus=ramp(.361,.659,u);
        V pt=mix(V{-.149,1.083,1.008},V{-.152,.49,.837},focus);
        pt.z+=.117*std::sin(pi*focus)+.021*std::sin(4*pi*u);
        const auto& wrist=s.rig.arms[0].hand;
        V capture=wrist.grasp+wrist.frameF*.083+Z*.076+Y*(.112*bell(u,.79,.057));
        pt=mix(pt,capture,hump(.426,.655,.837,.985,u));
        s.props[0]={Thing::Target,-1,shaftFrame(pt,Z,Q::orient(twopi*focus).x()),.088,focus,0.};
        s.wave=seize;s.track=Y*.302;
    }
    return s;
}
inline Scene collect(const BodyAsset& m,int id,double u){
    const bool pick=id==12,bag=id==48,food=!pick&&!bag;
    int j=1;auto& r=m.rest;
    Intent c;idle(c,u,id);
    double lower=hump(.062,.389,.507,.851,u);
    double pull=ramp(.532,.915,u),squeeze=ramp(.396,.492,u);
    double rSize=food?.036:.032;
    c.travel={.013+.042*lower,pick?-.102*lower:.092*lower,-.016-(pick?.522:bag?.082:.096)*lower};
    c.pelvis=Q::orient(-.12*lower,-(pick?1.061:.069)*lower);
    c.chest=Q::orient(-.216*lower+.086*pull,-.033-(pick?1.415:bag?.305:.312)*lower,-.046*lower);
    c.head=Q::orient(.244*lower+.09*pull,-.136-(pick?1.354:.437)*lower-.117*pull,.073*lower);
    c.feet[1].center={pick?.181:.123,.118,0};c.feet[0].center={pick?-.16:-.12,-.092,0};
    if(pick){c.feet[0].yaw=-.264;c.feet[1].yaw=.477;c.feet[1].open=.192;c.feet[0].open=.038;}
    auto& free=c.arms[0];auto& hand=c.arms[j];
    free.goal=mix(free.goal,pick?V{-.654,.177,-.595}:V{-.323,.329,-.767},lower);
    free.pole={-.529,-.716,-.526};free.twist=-.063-.453*lower;
    hand.goal=curve(u,{{0,{.17,.157,-.93}},{.219,{.272,.68,-.321}},{.442,{.16,.761,-.353}},
        {.536,{.13,.817,-.245}},{.742,{.139,.707,.095}},{.934,{-.159,.656,.086}},{1.,{-.121,.655,.069}}});
    if(bag){
        V approach=curve(u,{{0.,{.358,-.126,-.828}},{.098,{.603,-.041,-.379}},
            {.184,{.659,.374,-.131}},{.297,{.21,.687,-.272}},{.421,{.113,.699,-.469}}});
        hand.goal=mix(approach,hand.goal,ramp(.361,.422,u));
    }
    hand.pole={.707,-.827,-.518};
    hand.twist=.192-(pick?.67:bag?.352:.657)*lower+.899*pull;hand.ulnar=.116;
    hand.flex=.071+.087*squeeze;hand.fingers.spread=.367+.587*lower;
    equip(hand,food?Item::Apple:Item::Gem,.177-.131*lower+.751*squeeze,squeeze);
    hand.fingers.radius=rSize;
    V plinth{.128,.525,r.female?.894:.958};
    V at=pick?V{.181,.405,rSize*1.43}:plinth+Z*rSize;
    face(c,u*3.08,id);c.face.smile=.158*pull;
    Scene s=actScene(m,c,id,u);auto& f=s.rig;
    if(bag){
        auto base=f.root({.189,.166,r.hip.z+.012});
        auto pouch=shaftFrame(base,f.root.r.z(),f.root.r.x());
        double lid=hump(.209,.365,.727,.868,u);
        s.props[1]={Thing::Pouch,-1,pouch,1,lid,0.};
        at=pouch.at(-.006,-.009,.018+.037*s.props[1].param);
        auto& a=c.arms[0];a.goal=mix(a.goal,{.219,.732,-.338},lower);
        double left=hump(.039,.199,.884,.994,u);
        a.pole=mix(a.pole,{-.83,-.231,-1.},left);a.twist=mix(a.twist,-1.112,left);
        auto pivot=pouch.at(-.117,-.087,.091);
        auto cap=Q::about(pouch.x,1.597*lid);
        auto grasp=pivot+cap(pouch.v(0,.143,.056));
        double reach=hump(.118,.196,.875,.955,u);
        V approach=pouch.v(-.155,.075,.118)*(1.-reach);
        equip(a,Item::Gem,.137+.471*reach,reach);a.fingers.radius=.012;
        touch(m,f,0,a,grasp+approach,left,{-.856,.087,-.744});
    }
    V goal=at;
    double handle=hump(.097,.344,.558,.79,u);
    if(bag){
        goal.z+=.207*(1.-hump(.371,.46,.527,.678,u));
        goal.y+=.025*ramp(.527,.666,u);handle=hump(.165,.293,.676,.906,u);
    }
    if(pick)goal.z+=.055*(1.-hump(.314,.478,.526,.639,u));
    if(!bag&&food){
        goal.z+=.048*(1.-hump(.271,.391,.518,.694,u));goal.y-=.037*(1.-hump(.226,.38,.555,.798,u));
    }
    V pole=pick?V{.791,-.593,.397}:bag?V{.815,-.164,.217}:V{.852,-.626,-1.};
    touch(m,f,j,hand,goal,handle,pole);
    if(food)s.props[1]={Thing::Plinth,-1,world(plinth),1.,0.,0.};
    // World space remains authoritative until the fingers close.
    V center=mix(at,f.arms[j].hand.grasp,ramp(.46,.502,u));
    s.props[0]={food?Thing::Apple:Thing::Crystal,u>=.492?j:-1,world(center),rSize,0.,0.};
    s.track=Y*(bag?.052:pick?.137:.164);s.hit=squeeze;s.wave=pull;
    return s;
}
inline Scene apple(const BodyAsset& m,int id,double u){
    const bool pass=id==46;auto& r=m.rest;
    double move=hump(.08,.431,.558,.912,u),recoil=bell(u,.638,.097);
    double onset=ramp(.14,.462,u),depart=ramp(.574,.918,u);
    Intent c;idle(c,u,id);
    c.travel={.022*(1.-2.*(onset+depart)*.5),.022*move,-.015-.025*move};
    double glance=.23*(1.-onset)-(pass?.246:-.063)*depart;
    c.pelvis=Q::orient(.094*glance,-.018);
    c.chest=Q::orient(-.56*glance,-.046-.094*move);
    c.head=Q::orient(glance,-.199-.21*move+.113*recoil,.031*move);
    double bite=hump(.384,.441,.502,.558,u);
    if(!pass)c.head=Q::orient(-.205*move+.124*recoil,-.176-.299*move+.181*recoil,-.094*move);
    c.face.talk=pass?0.:.922*bell(u,.403,.069)+.149*hump(.594,.682,.798,.969,u)*square(std::sin(21*pi*u));
    c.face.close=pass?.91*bell(u,.795,.042):.954*hump(.434,.492,.537,.609,u);c.face.smile=.183*depart;
    for(int j:{0,1}){
        if(!pass&&!j)continue;
        double k=sign(j);auto& a=c.arms[j];
        double carrying=j?1.-ramp(.522,.616,u):ramp(.343,.452,u);
        if(!pass)carrying=1.;
        double active=j?1.-depart:onset;
        if(!pass)active=1.;
        V hold={k*.083,.658,-.021};
        a.goal=mix(a.goal,hold,active);
        a.pole={k*.825,-.384,-1.};a.twist=.711-.246*move;
        a.ulnar=.065+.093*move;a.flex=.112;
        a.fingers.spread=.569;equip(a,Item::Apple,.114+.643*carrying,carrying);a.fingers.radius=.036;
    }
    Scene s=actScene(m,c,id,u);auto& f=s.rig;
    V socket=pass?f.chest({0,.298,r.chest.z-.037}):f.mouth+f.head.r({.012,.039-.009*bite,-.011});
    for(int j:{0,1})if(pass||j){
        V elbow={.784*sign(j),-.296,-1.};auto& a=c.arms[j];
        if(pass){
            V goal=socket+X*(sign(j)*.062*(j?ramp(.565,.69,u):1.-ramp(.249,.39,u)));
            touch(m,f,j,a,goal,hump(.102,.397,.576,.89,u),elbow);
        }else{
            double up=hump(.101,.411,.502,.753,u);
            touch(m,f,j,a,socket,up,{.733,.05,-1.});
        }
    }
    V pos=pass?mix(f.arms[1].hand.grasp,f.arms[0].hand.grasp,ramp(.47,.536,u)):f.arms[1].hand.grasp;
    s.props[0]={Thing::Apple,(pass&&u>.514)?0:1,world(pos),.036,pass?0.:ramp(.474,.526,u),0.};
    s.hit=pass?onset:bite;return s;
}
inline Scene guardShield(const BodyAsset& m,double u){
    double lift=hump(.092,.353,.73,.952,u),hit=bell(u,.515,.047);
    Intent c;stance(c,1.,0,.17);auto& l=c.arms[0];auto& r=c.arms[1];
    double cover=lift-.24*hit;
    arc(l,0,.285-.409*lift,-.91+1.039*cover,.78-.072*cover,.56,.218,.078);
    equip(l,Item::Shield);
    l.aim=.93;l.shaft=Z;l.protract=.017*cover;r.fingers.amount=.675;
    r.goal={.076,.546+.099*lift,-.464+.424*lift};
    c.travel={-.034+.087*hit,.087*lift-.146*hit,-.069-.102*lift-.069*hit};
    c.chest=Q::orient(.456-.235*hit,-.127-.194*lift+.217*hit,-.052*hit);
    c.head=Q::orient(.146,-.067-.124*lift);c.face.close=.842*hit;c.face.focus=.657*lift;
    Scene s=actScene(m,c,43,u);
    auto& h=s.rig.arms[0].hand;
    V grip=h.axis;V front=safe(reject(mix(h.frameF,Y,.64),grip),h.edge);
    V x=unit(cross(grip,front));
    V prop=h.grasp+grip*.076-front*.031-x*.069;
    touch(m,s.rig,1,r,prop,hump(.091,.296,.729,.96,u),{.908,-.156,-1.});
    s.props[0]={Thing::Shield,0,{h.grasp,x,-front,grip},.234,hit,0.};
    s.track=Y*.076;s.hit=hit;
    return s;
}
}
