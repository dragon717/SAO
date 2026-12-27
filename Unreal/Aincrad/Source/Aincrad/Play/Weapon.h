#pragma once
#include "Play.h"

namespace ain::play {
// A tracked open hand is necessary but not sufficient for a throw.
// The player can relax or regrip while stationary. Walking, landing or
// losing the camera cannot contribute any downward motion.
struct LetGo {
    bool seen=false;
    double peak=0,down=0,opened=0;
    void reset(){*this={};}
    bool sample(double dt,V palm,V eye,bool tracked,bool open,bool gripped,bool controller){
        if(!tracked || !gripped || !(dt>0 && dt<=.12)){reset();return false;}
        if(controller)return open;
        const double z=palm.z-eye.z;
        if(!seen){seen=true;peak=z;}
        peak=std::max(z,peak-.145*dt);
        down=std::max(0.,down-dt);
        if(peak-z>=.035){peak=z;down=.21;}
        opened=open?opened+dt:0;
        return opened>=.052 && down>0;
    }
};
// World metres. The hand supplies contact constraints, never the spell ray.
enum class BladeForm:uint8_t { Night, Glacial, Rose };
inline BladeForm playerBlade(int role,bool support=false){
    return support?BladeForm::Glacial:role==1?BladeForm::Rose:BladeForm::Night;
}
struct Weapon {
    BladeForm form=BladeForm::Night;
    enum class State : uint8_t { Stowed, Waiting, Near, Gripped, Lost, Falling, Grounded, Sheathed, Returning };
    State state=State::Stowed;
    Tool tool=Tool::Palm;
    int side=1;
    V center{},axis=Z,across=X,velocity{};
    bool press=false,hold=false,release=false,cancel=false,returned=false;
    LetGo letGo;
    V previousTip{},previousRoot{};
    bool sweepValid=false,swinging=false,swingStart=false;
    double clock=0,edgeSpeed=0;
    static constexpr double retrieveWindow=10.;
    V recallOrigin{},recallAxis{},recallSide{},recallGoal{};
    double recallTime=0,recallSpan=.4,grace=0,catchAt=-1;
    bool grounded()const{return state==State::Grounded;}
    bool pickupArmed()const{return grounded() && pendingPickup;}
    bool returning()const{return state==State::Returning;}
    bool call(V destination){
        if(!grounded()||!(length(destination-center)<14.))return false;
        recallOrigin=center;recallAxis=axis;recallSide=across;recallGoal=destination;
        recallSpan=std::clamp(.25+length(destination-center)*.078,.31,.76);
        recallTime=grace=0;state=State::Returning;pendingPickup=false;return true;
    }
    V flight(double q)const{
        double u=smooth(q);
        return recallOrigin*(1.-u)+recallGoal*u+Z*((.28+std::min(.48,length(recallGoal-recallOrigin)*.115))*4.*u*(1.-u));
    }
    double remaining()const{return grounded()?std::max(0.,retrieveWindow-elapsed):0.;}
    bool recall(V eye,V forward){
        if(!grounded() && state!=State::Stowed && state!=State::Falling)return false;
        if(tool==Tool::Palm)return false;
        select(tool,side,eye,forward);return true;
    }
    bool upright()const{return held()&&aligned;}
    bool owned()const{return state==State::Gripped||state==State::Lost;}
    bool onBack()const{return state==State::Sheathed;}
    bool stowCue()const{return shoulderPrimed;}
    bool activeGrip()const{return state==State::Gripped && releaseArmed;}
    // Tracked hands can only enter the visible shoulder gate. It is not a
    // render attachment. The scabbards ride on the thorax, behind both eyes.
    V socket(V eye,V forward)const{
        V f=horizontal(forward);
        return eye+f*.104+unit(cross(f,Z))*(side?.216:-.216)-Z*.147;
    }
    void carryOnBack(V shoulders,Basis chest){
        const double sign=side?1.:-1.;
        center=shoulders+chest.x*(.134*sign)-chest.y*(side?.144:.191)+chest.z*.032;
        axis=unit(-chest.z-chest.x*(sign*.244)+chest.y*.012);
        across=unit(chest.x-axis*dot(chest.x,axis));
    }
    void carryOnBack(V eye,V forward){
        const V f=horizontal(forward);
        carryOnBack(eye-f*.082-Z*.207,Basis{unit(cross(f,Z)),f,Z});
    }
    static int hooks(const Finger& raw){
        if(!raw.valid)return 0;
        if(raw.controller)return raw.held?4:0;
        int result=0;
        for(int m:{5,9,13,17}){
            const auto& p=raw.joints;
            V a=p[m+1]-p[m],b=p[m+2]-p[m+1],d=p[m+3]-p[m+2];
            double l=length(a)+length(b)+length(d);
            if(l>.027 && length(a+b+d)<.91*l && dot(unit(a),unit(d))<.49)++result;
        }
        return result;
    }
    bool held()const{return state==State::Gripped;}
    bool visible()const{return state!=State::Stowed;}
    bool busy()const{return returning() || held() || state==State::Near || state==State::Lost;}
    double restDepth()const{
        if(tool==Tool::Spell)return .086;
        return form==BladeForm::Rose?.057:form==BladeForm::Glacial?.034:.028;
    }
    V root()const{return tool==Tool::Sword?center+axis*.104:center;}
    V tip()const{return center+axis*(tool==Tool::Sword?1.0126:.4907412);}
    void apply(Finger& finger)const{
        if(held()){finger.grasp.p=center;finger.bladeEnd=tip();}
    }
    const char* label()const{
        switch(state){
        case State::Stowed:return "已回包";
        case State::Returning:return "召回中";
        case State::Sheathed:return "已收剑";
        case State::Waiting:return "等候";
        case State::Near:return "靠近";
        case State::Lost:return "失追";
        case State::Falling:return "下落";
        case State::Grounded:return "地面可拾取";
        case State::Gripped:return hold?"推送":aligned?"握正":"握持";
        }
        return "";
    }
    void holster(){
        stop();state=State::Sheathed;priorContact=false;shoulderPrimed=false;
        pendingPickup=releaseArmed=false;drawReady=false;drawNear=false;shoulderTime=0;velocity=spin={};sweepValid=swinging=swingStart=false;
        gripOpen=0;letGo.reset();elapsed=0;
    }
    void select(Tool kind,int hand,V eye,V forward){
        const bool interrupted=hold;
        const BladeForm keepForm=form;
        *this=Weapon{};form=keepForm;
        cancel=interrupted;pendingCancel=interrupted;
        tool=kind;side=hand==0?0:1;
        if(kind==Tool::Palm)return;
        state=State::Waiting;
        V f=horizontal(forward);
        across=unit(cross(f,Z));
        center=eye+f*.405+across*(side?.255:-.255)-Z*.315;
    }

    template<class Ground>
    void update(double dt,const Finger& raw,V eye,V forward,bool allowed,Ground ground,V visibility={}){
        press=release=returned=false;cancel=pendingCancel;pendingCancel=false;
        previousTip=tip();previousRoot=root();
        const V bodyDelta=eye-previousEye;
        previousEye=eye;
        const bool wasSwinging=swinging;
        const bool wasContact=priorContact;
        priorContact=false;
        sweepValid=swinging=swingStart=false;edgeSpeed=0;
        if(!visible() || !(dt>0) || !std::isfinite(dt))return;
        clock+=dt;
        if(returning()){
            Contact hand;
            const bool tracked=allowed && read(raw,hand);
            if(tracked){recallGoal=hand.p;grace=0;}else grace+=dt;
            if(grace>.32 || length(recallGoal-eye)>1.65){
                center=recallOrigin;axis=recallAxis;across=recallSide;state=State::Grounded;return;
            }
            recallTime=std::min(recallSpan,recallTime+dt);
            const double q=recallTime/recallSpan,u=smooth(q);
            center=flight(q);
            const V radial=unit(cross(Z,recallAxis));
            const double theta=u*(2.*pi+pi*.5);
            const V spinning=recallAxis*std::cos(theta)+Z*std::sin(theta);
            const double settle=smooth((q-.83)/.17);
            axis=unit(spinning*(1.-settle)+(tracked?hand.a:Z)*settle);
            if(length(axis)<.90)axis=Z;
            const V x=radial*(1.-settle)+(tracked?hand.x:recallSide)*settle;
            across=unit(x-axis*dot(x,axis));
            if(length(across)<.9)across=unit(cross(axis,std::abs(axis.x)<.9?X:Y));
            if(tracked && q>=1. && hand.open){
                // A released or missed catch falls from its real location.
                velocity=spin={};letGo.reset();drop(false);return;
            }
            if(tracked && q>=1.){
                state=State::Gripped;controller=raw.controller;releaseArmed=hand.closed;
                catchAt=retrievedAt=clock;center=hand.p;axis=hand.a;across=hand.x;
                previousRoot=root();previousTip=tip();priorContact=false;
                gripOpen=elapsed=0;velocity=spin={};letGo.reset();
            }
            return;
        }
        if(state==State::Sheathed){
            carryOnBack(eye,forward);
            // The decision is completed in the visible shoulder corridor.
            // No finger pose, blind grab or exact hit on a hidden hilt required.
            Contact shown;
            if(!allowed || !read(raw,shown)){drawNear=false;return;}
            const V forwardAxis=horizontal(forward),rel=shown.p-socket(eye,forward);
            const double d=length(rel),front=dot(rel,forwardAxis);
            if(d>.233){drawReady=true;drawNear=false;return;}
            if(drawReady && !drawNear && d<=.203 && front>.042){
                drawNear=true;drawAnchor=shown.p;elapsed=0;
            }
            if(drawNear){
                elapsed+=dt;
                if(elapsed>.83 || d>.224){drawNear=false;return;}
                if(dot(drawAnchor-shown.p,forwardAxis)>.052 && d<.158){
                    state=State::Gripped;center=shown.p;axis=shown.a;across=shown.x;
                    controller=raw.controller;releaseArmed=shown.closed;priorContact=false;
                    drawNear=false;drawReady=false;gripOpen=0;elapsed=0;
                    shoulderPrimed=sentBack=false;shoulderTime=0;retrievedAt=clock;
                    previousRoot=root();previousTip=tip();
                }
            }
            return;
        }
        if(state==State::Grounded){
            elapsed+=dt;
            if(elapsed+1.e-9>=retrieveWindow){
                state=State::Stowed;returned=true;pendingPickup=false;return;
            }
            // Re-grip requires an open hand at the guard first. A hand already
            // closed while approaching the ground may not pick up a sword.
            Contact contact;
            if(!allowed || !read(raw,contact)||length(contact.p-center)>.157){
                pendingPickup=false;return;
            }
            if(contact.open){pendingPickup=true;controller=raw.controller;}
            if(pendingPickup && contact.closed && controller==raw.controller && length(contact.p-center)<.098){
                state=State::Gripped;center=contact.p;axis=contact.a;across=contact.x;
                pendingPickup=false;elapsed=0;priorContact=false;velocity=spin={};releaseArmed=true;gripOpen=0;
            }
            return;
        }
        if(state==State::Falling){fall(std::min(dt,.25),ground);return;}
        Contact c;
        const bool good=dt<=.12 && read(raw,c);
        if(!good || (held() && (raw.controller!=controller || length(c.p-center-bodyDelta)>.12+dt*8.))){
            // A missing sample by itself can never release a physical item.
            // The only exception is the intentional shoulder pass already
            // confirmed in view. A fast slash has no dwell and cannot arm it.
            if(held() && tool==Tool::Sword && shoulderPrimed && clock-primeAt<.32 && sentBack){
                holster();carryOnBack(eye,forward);return;
            }
            if(held()){stop();state=State::Lost;velocity=spin={};releaseArmed=false;gripOpen=0;letGo.reset();}
            if(state==State::Near)state=State::Waiting;
            if(state==State::Lost)shoulderPrimed=false;
            return;
        }
        if(state==State::Lost){
            if(controller!=raw.controller)return;
            state=State::Gripped;priorContact=allowed&&c.closed;center=c.p;axis=c.a;across=c.x;velocity=spin=V{};
            releaseArmed=c.closed;gripOpen=0;shoulderPrimed=false;letGo.reset();
            previousRoot=root();previousTip=tip();return;
        }
        if(!held()){
            if(!allowed){state=State::Waiting;return;}
            V gap=c.p-center;
            const double axial=dot(gap,axis);
            const double radial=length(gap-axis*axial);
            if(state==State::Waiting){
                if(c.open && radial<.086 && std::abs(axial)<.102){
                    state=State::Near;controller=raw.controller;
                }
                return;
            }
            if(controller!=raw.controller || radial>.113 || std::abs(axial)>.126){
                state=State::Waiting;return;
            }
            if(!c.closed || radial>.055 || std::abs(axial)>.082)return;
            state=State::Gripped;priorContact=allowed;center=c.p;axis=c.a;across=c.x;
            releaseArmed=true;gripOpen=0;velocity=spin=V{};return;
        }
        if(c.closed)releaseArmed=true;
        if(releaseArmed && hooks(raw)>=1)c.closed=true;
        V fwd=horizontal(forward);
        const V visibleAxis=length(visibility)>.9?unit(visibility):unit(forward);
        const bool inside=dot(unit(c.p-eye),visibleAxis)>.33 && length(c.p-eye)<1.24;
        if(!raw.controller && c.open && (!inside || !allowed))releaseArmed=false;
        if(tool==Tool::Sword && allowed && c.closed && clock-retrievedAt>.50){
            const V gate=socket(eye,forward);
            V diff=c.p-gate;
            const double back=-dot(diff,fwd);
            bool here=length(diff)<.187 && dot(c.a,fwd)<-.12 && c.a.z>-.39;
            if(here && !shoulderPrimed){
                if(!shoulderTime)shoulderStart=back;
                shoulderTime+=dt;
                if(shoulderTime>=.105){shoulderPrimed=true;primeAt=clock;sentBack=false;}
            }else if(!shoulderPrimed)shoulderTime=0;
            if(shoulderPrimed){
                if(clock-primeAt>.75 || length(diff)>.30 || back<-.15){
                    shoulderPrimed=false;shoulderTime=0;
                }else{
                    sentBack=back-shoulderStart>.038;
                    if(sentBack && back>.074){holster();carryOnBack(eye,forward);return;}
                }
            }
        }else{shoulderTime=0;shoulderPrimed=false;}
        const bool deliberate=c.open && releaseArmed && allowed && (raw.controller||inside);
        if(deliberate && gripOpen==0)throwVelocity=velocity;
        gripOpen=deliberate?gripOpen+dt:0.;
        if(letGo.sample(dt,c.p,eye,allowed&&(raw.controller||inside),deliberate,releaseArmed,raw.controller)){
            letGo.reset();
            velocity=throwVelocity;stop();drop(true);releaseArmed=false;gripOpen=0;return;
        }
        // Keep the visible grip on the latest hand pose. Throw velocity still
        // uses its longer filter, independently of the pose response.
#if AINCRAD_VISIONOS
        constexpr double tau=.004;
#else
        const double tau=tool==Tool::Sword?.012:.009;
#endif
        const double weight=std::exp(-dt/tau);
        V next=c.p+clampLength((center-c.p)*weight,.004);
        V line=unit(c.a+clampLength((axis-c.a)*weight,.055));
        double blend=1-std::exp(-dt/.034);
        velocity=velocity+(clampLength((next-center)*(1./dt),7.)-velocity)*blend;
        spin=spin+(clampLength(cross(axis,line)*(1./dt),14.)-spin)*blend;
        const V oldEdge=across;
        axis=line;center=next;across=unit(c.x-axis*dot(c.x,axis));
        if(tool==Tool::Sword && allowed && c.closed && !shoulderPrimed && shoulderTime<=0){
            sweepValid=wasContact && length(bodyDelta)<.20;
            if(sweepValid){
                const V tipMotion=(tip()-previousTip-bodyDelta)/dt;
                edgeSpeed=length(tipMotion);
                swinging=edgeSpeed>(wasSwinging?.77:1.55);
                swingStart=swinging && !wasSwinging;
                // The long axis stays constrained by the grip. The sharpened
                // edges are +/- X in the mesh. Rotate the bevel, not the aim.
                V cut=tipMotion-axis*dot(tipMotion,axis);
                if(swinging && length(cut)>.37){
                    cut=unit(cut);
                    across=dot(cut,oldEdge)<0?-cut:cut;
                }else if(wasSwinging && length(cross(oldEdge,axis))>.05){
                    across=unit(oldEdge-axis*dot(oldEdge,axis));
                }
            }
        }
        priorContact=allowed && c.closed;
        if(!allowed || tool!=Tool::Spell){stop();return;}
        V f=horizontal(forward),rightward=cross(f,Z);
        V relative=center-eye;
        // After ignition the grip is allowed to tilt when aiming. Letting
        // the wrist ease back cannot fire: a real return stroke is needed.
        if(hold){
            const double travel=dot(relative-start,direction);
            furthest=std::max(furthest,travel);
            if(c.open || relative.z<start.z-.24){stop();return;}
            if(furthest-travel>.036 && dot(relative-lastRelative,direction)<-.073*dt){
                release=true;hold=false;aligned=false;
            }
            lastRelative=relative;return;
        }
        const bool straight=axis.z>(aligned?.42:.62) &&
            dot(c.normal,rightward)*(side?-1.:1.)>(aligned?.13:.30);
        if(!straight || !c.closed){stop();return;}
        // Do not discard the first 65 ms. A fast short push can be over
        // before that delay elapses, especially on slower game updates.
        if(!aligned){aligned=true;lastRelative=start=relative;direction=f;elapsed=0;return;}
        if(dot(direction,f)<.77){stop();return;}
        elapsed+=dt;
        V delta=relative-start;
        double travel=dot(delta,direction);
        if(travel<0 || length(delta-direction*travel)>.128){
            lastRelative=start=relative;return;
        }
        if(travel>=.047 && dot(relative-lastRelative,direction)>.177*dt){
            press=hold=true;furthest=travel;lastRelative=relative;return;
        }
        lastRelative=relative;
        start=start+direction*(travel*(1-std::exp(-dt/.25)));
    }
public:
    struct Contact {V p{},a{},x{},normal{};bool open=false,closed=false;};
    static bool palm(const Finger& raw,int hand,Contact& c){
        Weapon w;w.side=hand;return w.read(raw,c);
    }
private:
    bool controller=false,aligned=false,pendingCancel=false,pendingPickup=false;
    double elapsed=0,furthest=0;
    V start{},direction{},spin{},previousEye{},lastRelative{};
    bool priorContact=false,releaseArmed=false,shoulderPrimed=false,sentBack=false;
    double gripOpen=0,shoulderTime=0,shoulderStart=0,primeAt=-1;
    V drawAnchor{},throwVelocity{};
    bool drawReady=false,drawNear=false;
    double retrievedAt=-1;
    static V horizontal(V f){return length(flat(f))>.01?unit(flat(f)):Y;}
    static bool finite(V p){return std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z);}
    bool read(const Finger& raw,Contact& c)const{
        if(!raw.valid)return false;
        if(raw.controller){
            if(!finite(raw.grasp.p) || !valid(raw.grasp.r))return false;
            c.p=raw.grasp.p;c.a=raw.grasp.r.z;c.x=raw.grasp.r.x;
            c.normal=c.x*(side?-1.:1.);c.open=!raw.held;c.closed=raw.held;return true;
        }
        if(!raw.hasJoints)return false;
        const auto& j=raw.joints;
        for(V p:j)if(!finite(p))return false;
        V row=(j[5]+j[9]+j[13]+j[17])*.25;
        V distal=row-j[0],span=j[5]-j[17];
        double size=length(distal),width=length(span);
        if(size<.036 || size>.145 || width<.028 || width>.118)return false;
        V f=unit(distal);
        // Project away the stagger of the knuckles. Thumb web fixes radial polarity.
        V edge=span+(j[2]-j[17])*.11;
        edge=edge-f*dot(edge,f);
        if(length(edge)<width*.54)return false;
        c.a=unit(edge);c.x=unit(cross(f,c.a));c.normal=c.x*(side?-1.:1.);
        c.p=row-f*(size*.17)+c.normal*std::clamp(width*.405,.020,.031);
        int curled=0,extended=0;
        for(int k:{5,9,13,17}){
            V a=j[k+1]-j[k],b=j[k+2]-j[k+1],d=j[k+3]-j[k+2];
            double arc=length(a)+length(b)+length(d);
            if(arc<.027 || arc>.16 || length(d)<.003)return false;
            V end=j[k+3]-j[k];
            const double reach=dot(end,f)/arc;
            if(reach<.34 && dot(unit(d),f)<.06 && dot(a+b,c.normal)>.10*arc)++curled;
            if(reach>.51)++extended;
        }
        const int hooked=hooks(raw);
        c.closed=curled>=3 || hooked>=3;
        c.open=extended>=3 && hooked==0;
        return true;
    }
    void stop(){cancel|=hold;hold=aligned=false;}
    void drop(bool toss){
        if(!toss)velocity=spin=V{};
        state=State::Falling;elapsed=0;
    }
    template<class Ground> void fall(double dt,Ground ground){
        while(dt>0){
            double h=std::min(dt,1./120.);dt-=h;
            center=center+velocity*h-Z*(4.905*h*h);velocity=velocity-Z*(9.81*h);
            axis=unit(axis+cross(spin,axis)*h);
            across=across+cross(spin,across)*h;across=unit(across-axis*dot(axis,across));
            double correction=-1.e6;
            auto test=[&](V p,double radius){
                const double z=ground(p);
                if(std::isfinite(z))correction=std::max(correction,z+radius-p.z);
            };
            test(center,.016);test(tip(),tool==Tool::Sword?.002:.045);
            test(center-axis*(tool==Tool::Sword?.15:.52),tool==Tool::Sword?.052:.015);
            if(tool==Tool::Sword){
                for(double s:{-1.,1.}){
                    test(center+axis*.107+across*(s*.111),.013);
                    test(center+axis*.114+cross(axis,across)*(s*(restDepth()-.005)),.005);
                    test(center+axis*.5395+across*(s*(form==BladeForm::Rose?.006:.022)),.006);
                }
            }else{
                // The gilt meridian and the moving gimbals are solid. The
                // optical halo and charge sparks do not support the staff.
                test(tip(),.084);test(tip()+axis*.14,.004);
                for(double s:{-1.,1.})test(tip()+across*(s*.121),.011);
            }
            if(correction>=0){
                // Rest the blade on its side. Keep the hilt reachable and
                // compare both ends against the floor, including stair treads.
                center=center+Z*correction;
                V flatAxis=unit(flat(axis));
                if(length(flatAxis)<.8)flatAxis=unit(flat(across));
                axis=length(flatAxis)>.8?flatAxis:Y;
                across=unit(cross(axis,Z));
                double top=std::max(ground(center),ground(tip()));
                top=std::max(top,ground(center-axis*(tool==Tool::Sword?.15:.52)));
                center.z=top+restDepth();
                velocity=spin=V{};state=State::Grounded;elapsed=0;pendingPickup=false;return;
            }
        }
    }
};
} // namespace ain::play
