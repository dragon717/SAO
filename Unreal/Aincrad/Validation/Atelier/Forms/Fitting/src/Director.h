#pragma once
#include "Colour.h"
#include "Solved.h"
#include "ActionMarks.h"
namespace rehearsal {
inline string digits(int n){return (n<10?string("0"):string())+std::to_string(n);}
using StillRow=std::array<double,9>;
inline StillRow phases(int n){
    if(n==4||n==5)return {0.,.045,.081,.128,.17,.215,.25,.29,.334};
    if(n==6||n==7)return {0,.036,.063,.098,.125,.162,.19,.215,.249};
    if(n==10||n==53)return {.066,.232,.352,.398,.433,.472,.519,.631,.941};
    if(n==54)return {0,.239,.342,.364,.4,.462,.547,.696,.951};
    if(n==55)return {.02,.285,.438,.475,.512,.548,.584,.653,.918};
    if(n==20)return {.034,.205,.321,.44,.578,.658,.792,.888,1.};
    if(n==21)return {0,.26,.349,.421,.493,.553,.624,.798,1.};
    if(n==42)return {0,.13,.235,.317,.416,.539,.648,.806,1.};
    if(n==3)return {0,.207,.304,.387,.496,.582,.69,.805,1.};
    if(n==12)return {0,.176,.313,.408,.477,.507,.589,.747,1.};
    if(n==35)return {0,.237,.335,.443,.543,.638,.722,.805,1.};
    if(n==48)return {.0,.191,.24,.356,.453,.512,.616,.732,.953};
    if(n==43)return {.0,.18,.316,.44,.512,.554,.62,.756,1.};
    if(n==47)return {.0,.211,.342,.406,.471,.543,.623,.744,1.};
    if(n==3||n==8||n==13||n==15||n==18||n==20||n==21||n==41||n==42||n==57||n==58)return {0,.204,.347,.42,.48,.56,.694,.814,1.};
    if(n==16)return {0.,.194,.361,.503,.566,.605,.637,.742,1.};
    if(n==17)return {0.,.231,.359,.441,.482,.499,.529,.638,1.};
    if(n==14)return {0.,.151,.251,.359,.474,.611,.738,.817,1.};
    if(n==44)return {0.,.238,.307,.382,.474,.555,.639,.774,1.};
    if(n==49||n==50)return {0.,.196,.309,.357,.429,.5,.593,.747,1.};
    if(n==52)return {0.,.108,.201,.334,.481,.555,.632,.773,1.};
    if(n==39||n==56)return {0.,.23,.317,.369,.426,.467,.517,.693,1.};
    if(n==40||n==59)return {0.,.285,.423,.489,.548,.591,.667,.732,1.};
    if(n==11)return {0.,.138,.187,.252,.332,.443,.604,.755,1.};
    return {0.,.171,.29,.411,.522,.601,.691,.817,1.};
}
inline bool dialogue(int n){return n==1||n==2||n==36||n==37||n==46||n==47||n==60;}
inline double cameraAngle(int n){
    if(n==49||n==50)return 41.;
    if(n==25||n==27||n==28||n==29||n==31)return -34.;
    if(n==30||n==23)return 59.;
    if(n==14)return -23.;
    if(n==17)return 79.;
    if(n==5)return 43.;
    if(n==45||n==46||n==47)return -21.;
    if(n==48)return 31.;
    if(n==39||n==40)return 68.;
    if(n==56||n==59)return -68.;
    if(n==51)return 45.;
    return score[n-1].angle;
}
inline double angle2(int n){
    if(n==6||n==7||n==4)return -23.;
    if(n==12||n==34||n==35||n==52)return 87.;
    if(n==39||n==40)return 138.;
    if(n==56||n==59)return -138.;
    if(n==47)return -54.;
    if(n==45||n==46)return 68.;
    if(n==51||n==33)return -68.;
    if(n==48)return 22.;
    if(n==14)return 64.;
    if(n==17)return 78.;
    if(n==23)return 84.;
    if(n==41||n==42)return 84.;
    if(n==10||n==55)return -78.;
    if(n==53)return 37.;
    if(n==43)return 108.;
    return cameraAngle(n)+(cameraAngle(n)>0?-84.:89.);
}
inline V aimCenter(const Scene& s,bool detail){
    int n=s.id;
    V mid=(s.rig.nape+s.rig.pelvis)*.5;
    if(detail){
        if(n==10||n==53||n==55)return mix(s.rig.nape,(s.rig.arms[0].hand.wrist+s.rig.arms[1].hand.wrist)*.5,.472);
        if(n==1||n==2||n==36||n==60)return mix(s.rig.sight,mid,.322);
        if(n==5)return s.props[0].t.p;
        if(n==12||n==45||n==46||n==47||n==48){
            if(n==47)return mix(s.props[0].t.p,s.rig.sight,.455);
            return n==46?s.props[0].t.p:mix(s.props[0].t.p,s.rig.arms[1].hand.grasp,.34);
        }
        if(n==37)return s.rig.arms[1].hand.grasp;
        if(n==43||n==3||n==9||n==17||n==14||n==13||n==57)return s.props[0].t.p;
        if(n==39||n==40||n==56||n==59)return mix(s.rig.nape,s.props[1].t.p,.68);
        if(n==33)return mix(mid,s.rig.nape,.471);
    }
    return s.track;
}
inline double detailScale(int n){
    if(n==10||n==53||n==55)return 1.127;
    if(n==1||n==2||n==36||n==60)return .618;
    if(n==5||n==43||n==33||n==45||n==48)return .626;
    if(n==37||n==46||n==47||n==12)return .353;
    if(n==3||n==9||n==17||n==14||n==13||n==57)return .433;
    if(n==39||n==40||n==56||n==59)return .692;
    return 0.;
}
struct Lens {
    int id=0;
    V view,right,up,offset{};
    bool closeup=false;
    double span=2.,loX=1.e7,loY=1.e7,hiX=-1.e7,hiY=-1.e7;
    explicit Lens(int key,bool second=false):id(key){
        double yaw=second?angle2(key):cameraAngle(key);
        closeup=second&&detailScale(key)>0.;
        view=unit(heading(yaw*deg)+Z*(closeup&&key==48?.736:closeup?.143:.091));
        right=unit(cross(-view,Z));up=cross(right,-view);
    }
    void include(V p,double padding=0.){
        double dx=dot(p,right),dy=dot(p,up);
        loX=std::min(loX,dx-padding);hiX=std::max(hiX,dx+padding);
        loY=std::min(loY,dy-padding);hiY=std::max(hiY,dy+padding);
    }
    void watch(const Scene& scene){
        if(closeup)return;
        V at=scene.track;
        auto& f=scene.rig;
        include(f.skull+f.head.r.z()*.093-at,.141);
        include(f.pelvis-at,.168);
        for(int j:{0,1}){
            auto& l=f.legs[j];auto& a=f.arms[j];
            include(a.chain.m-at,.084);include(a.chain.a-at,.105);
            include(a.hand.wrist+a.hand.frameF*.069-at,.101);
            include(l.chain.m-at,.096);include(l.chain.b-at,.087);
            include(l.chain.b+l.foot.r.y()*.105-at,.079);
        }
        for(auto& o:scene.props){
            V q=o.t.p-at;
            switch(o.kind){
                case Thing::Sword:include(q+o.t.z*(o.param>.5?.865:.809),.059);include(q-o.t.z*.129,.055);break;
                case Thing::Staff:include(q+o.t.z*.738,.137);include(q-o.t.z*.58,.098);break;
                case Thing::LongBlade:{
                    V end=q+o.t.z*1.039;
                    include(end,.085);include(q-o.t.z*.236,.046);
                    if(id==17&&scene.hit>.08){
                        V point=flat(end)+Z*.012;
                        for(int i=0;i<16;++i)include(point+radial(twopi*i/16.)*(scene.hit*.295),.018);
                    }
                    break;
                }
                case Thing::Shield:include(q-o.t.y*.12,.259);break;
                case Thing::Target:include(q,.16);break;
                case Thing::Plinth:include(q,.124);include(flat(q),.149);break;
                case Thing::Box:include(q,.191);break;
                default:break;
            }
        }
        if(id==61){include({-.69,.42,1.98},.038);include({.69,-.42,1.98},.038);}
        if(id==25||id==22||id==29||id==31||id==27)include(f.arms[0].hand.wrist+Y*.244-at,.225);
        if(id==28||id==23||id==30)include({-.32,.49,.33},.331);
        if(id==52||id==6||id==7)include(f.pelvis-at-Y*.623,.152);
        if(id==34||id==35||id==12||rollTake(id))include(f.pelvis-at-f.chest.r.y()*.263,.295);
    }
    void finish(double ratio){
        if(closeup){span=detailScale(id);offset={};return;}
        offset=right*((hiX+loX)*.5)+up*((hiY+loY)*.5);
        span=std::max(hiY-loY,(hiX-loX)/ratio)*1.064;
    }
    Camera frame(const Scene& s)const{
        Camera c;c.center=aimCenter(s,closeup)+offset;c.eye=c.center+view*4.;
        c.span=span;c.light=-.695;c.floor=1;c.base=s.track;c.stageSize=2.;
        c.shadowSpan=std::max(2.836,c.span*1.26);c.radius=closeup?.038:.066;
        return c;
    }
};
struct Duo {
    Clad k{false,Layer::Cloth},a{true,Layer::Cloth};
    Playback swordsman{k.actor.asset.rest},rapier{a.actor.asset.rest};
    Clad& performer(int i){return i?a:k;}
    const Playback& bank(int i)const{return i?rapier:swordsman;}
    void reset(){a.reset();k.reset();}
    Lens camera(int id,double ratio,bool second=false)const{
        Lens l(id,second);
        int n=score[id-1].frames;
        for(int f=0;f<n;++f)for(int j:{0,1})l.watch(bank(j).read(id,double(f)/(n-1)));
        l.finish(ratio);return l;
    }
    Geometry& pose(int j,int id,int frame,int skip=0){
        Clad& actor=performer(j);int n=score[id-1].frames;
        auto s=bank(j).read(id,double(frame)/(n-1));
        if(skip==1){actor.suit.step(s,1./60.);return actor.actor.skin.result;}
        actor.simulate(s);
        if(skip==2)return actor.actor.skin.result;
        auto& g=actor.show(s);
        Marks(g).apply(s);return g;
    }
};
}
