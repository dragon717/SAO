#pragma once
#include "Interface.h"
#include "CurvedGlass.h"
#include "SatchelObjects.h"
#include "AppleGrip.h"

namespace ain::play::xr {
// A pinch reserves a slot. The adventure save owns the objects and currency.
// A return is presentation only, with no delayed transactions.
struct Pocket {
    int slot=-1,owner=-1,held=-1,hover=-1,hoverHand=-1,lastDominant=-1;
    int selection=-1,selectionHand=-1;
    double selectedUntil=-1,progress=0,hoverAt=-1,focus=0,last=-1;
    V initial{},axis{};
    Pose item{};
    bool swallowing[2]{},padGrip[2]{},raised=false;
    struct Lift {
        int index=-1;
        Pose pose{};
        double scale=1.;
    } visible;
    AppleGrip fruitContact(const Session& s)const{
        AppleGrip grip(s.kept.fruit);
        if(visible.index==0)grip.lifting(visible.pose,visible.scale,owner);
        return grip;
    }
    int returning=-1,stowHand=-1,mark=-1;
    double lastStow=-1,squeeze=0.;
    double releasedAt=-1,from=0,resume=0;
    Pose releasePose{};
    static V centre(const Pose& plane,int i){
        return plane.at(arc::point((752.+162.*i-800.)/Interface::ppm,6./Interface::ppm,arc::menuRadius));
    }
    static int locate(const Pose& plane,V p,double depth=.085){
        V local=arc::unwrap(plane.local(p),arc::menuRadius);
        if(!std::isfinite(dot(local,local)) || std::abs(local.y)>depth)return -1;
        double y=450.-local.z*Interface::ppm;
        if(y<365||y>523)return -1;
        for(int i=0;i<3;i++)if(std::abs(800.+local.x*Interface::ppm-(752.+162.*i))<=75)return i;
        return -1;
    }
    static int project(const Pose& plane,V start,V ray){
        V hit;
        if(!arc::intersect(plane.local(start),plane.r.local(ray),arc::menuRadius,hit))return -1;
        return locate(plane,plane.at(hit));
    }
    static bool fruitAvailable(const Session& s){
        const auto& a=s.kept.fruit;
        return a.hand<0 && (a.stowed || (a.settled && length(a.pose.p-s.head())<1.38 && length(a.pose.p-tray)<.18));
    }
    int count(const Session& s,int i)const{
        if(i==0)return fruitAvailable(s)?1:0;
        if(i==1)return std::max(0,s.kept.ore-(held==1?1:0));
        return held==2?0:s.kept.coins;
    }
    // Rotate from the thumbnail camera to the live palm. A linear blend
    // of the axes would squash an item when the palm turns through 180°.
    static Basis rotate(Basis a,Basis b,double t){
        if(t<=0. || !valid(b))return a;
        if(t>=1.)return b;
        const Basis r=b.combine(a.inverse());
        const double cosine=std::clamp((r.x.x+r.y.y+r.z.z-1.)*.5,-1.,1.);
        if(cosine>.9999999)return b;
        V skew={r.y.z-r.z.y,r.z.x-r.x.z,r.x.y-r.y.x};
        V pole=unit(skew);
        if(cosine<-.99999){
            V v=r.x+X;
            for(auto col:{r.y+Y,r.z+Z})if(dot(col,col)>dot(v,v))v=col;
            pole=unit(dot(v,skew)<0.?-v:v);
        }
        const double angle=std::acos(cosine)*t,c=std::cos(angle),d=std::sin(angle);
        auto spin=[&](V v){return v*c+cross(pole,v)*d+pole*(dot(v,pole)*(1.-c));};
        return {spin(a.x),spin(a.y),spin(a.z)};
    }
    Lift lift(const Interface& ui,const Session& s,int i,double t,Pose palm)const{
        const SatchelView view(i,s.kept.fruit);
        const double u=(752.+162.*i-800.)/Interface::ppm;
        const Basis face=ui.plane.r.combine(axes(u/arc::menuRadius));
        // The 106 px image occupies y=384..490. Match its projection before
        // the palm starts to turn it, including the last bite and the stem.
        const double size=106./(view.span*Interface::ppm);
        const V mid=ui.plane.at(arc::point(u,13./Interface::ppm-view.offset*size,arc::menuRadius));
        const V toward=s.head()-mid;
        const double ratio=std::clamp(.034/std::max(.16,dot(toward,-face.y)),.0,.22);
        const V surface=mid+toward*ratio;
        const double w=smooth(t);
        // The first part emerges from the glass. The endpoint is precisely
        // the pose used by stepObjects or the carried ore / coin pouch.
        Pose pose{surface+(palm.p-surface)*w,rotate(face.combine(view.frame.inverse()),palm.r,w)};
        const double scale=size*(1.-ratio);
        return {i,pose,scale+(1.-scale)*w};
    }
    double remaining(double now)const{
        return returning<0?0.:from*(1.-smooth((now-releasedAt)/.195));
    }
    void putBack(int index,double t,Pose at,double now){
        returning=t>0.?index:-1;from=t;releasePose=at;releasedAt=now;
    }
    void cancelPull(){
        slot=selection=selectionHand=-1;
        if(held<0)owner=-1;
        progress=resume=0;raised=false;selectedUntil=-1;
    }
    void clear(){*this=Pocket{};}
    void sync(Interface& ui,const Session& s,bool show=true){
        const double dt=last<0?0.:std::clamp(s.elapsed-last,0.,.15);
        last=s.elapsed;
        visible={};
        if(s.mode!=Entry::Field || !s.hasTracking || s.defeated() ||
           (lastDominant>=0 && lastDominant!=s.dominant))clear();
        lastDominant=s.dominant;
        if(s.page!=Page::Satchel || !show){
            cancelPull();hover=hoverHand=returning=stowHand=mark=-1;focus=squeeze=0.;
        }
        if(slot>=0 && count(s,slot)<=0){swallowing[owner]=true;cancelPull();}
        if(slot>=0){hover=slot;hoverHand=owner;hoverAt=s.elapsed;}
        const bool aimed=hover>=0 && count(s,hover)>0 && (slot>=0 || s.elapsed-hoverAt<=.065);
        focus=(ui.reduced() || ui.warning)?double(aimed):sat(focus+dt*(aimed?1./.145:-1./.118));
        if(!aimed && focus<=0.)hover=hoverHand=-1;
        if(returning>=0 && (ui.reduced() || ui.warning || remaining(s.elapsed)<=0. || count(s,returning)<=0))returning=-1;
        const int i=slot>=0?slot:returning;
        const double t=slot>=0?progress:remaining(s.elapsed);
        if(i>=0 && (t>.00001 || raised) && ui.ready(7) && show)
            visible=lift(ui,s,i,t,slot>=0?item:releasePose);
        ui.pocketHover=hover;ui.pocketPull=slot;ui.pocketProgress=t;
        ui.pocketCarried=held>0?held:s.kept.fruit.hand>=0?0:-1;
        ui.pocketObject=visible.index;ui.pocketFocus=smooth(focus);
        ui.canStow=ui.ready(7) && (held>0 || (stowHand>=0 && s.kept.fruit.hand==stowHand && s.elapsed-lastStow<.11));
        const int cue=slot>=0?slot:ui.canStow?ui.pocketCarried:-1;
        if(cue>=0 && mark!=cue){mark=cue;squeeze=0.;}
        squeeze=ui.reduced() || ui.warning?double(cue>=0):sat(squeeze+dt*(cue>=0?1./.075:-1./.105));
        if(cue<0 && squeeze<=0.)mark=-1;
        ui.pocketMark=mark;ui.pocketGrip=smooth(squeeze);
        for(int k=0;k<3;k++)ui.pocketCounts[k]=count(s,k);
    }
    void aim(const Session& s,const Interface& ui,V o,V d,int side=-1){
        if(s.page!=Page::Satchel || !ui.ready(7) || owner>=0)return;
        const int id=project(ui.plane,o,d);
        if(id<0){
            if(side==selectionHand){selection=-1;selectedUntil=-1.;}
            return;
        }
        selection=id;selectionHand=side;selectedUntil=s.elapsed+.19;
    }
    bool aimedAt(const Session& s,int j)const{
        return selection>=0 && selectedUntil>=s.elapsed && (selectionHand<0 || selectionHand==j);
    }
    bool process(Session& s,Interface& ui,int j,const Finger& hand,bool press,bool release){
        const bool opened=s.mode==Entry::Field && s.page==Page::Satchel && ui.ready(7);
        const bool usable=hand.valid && valid(hand.grasp.r) && length(hand.grasp.p-s.head())<1.73;
        if(swallowing[j]){
            if(!usable || !hand.held)swallowing[j]=false;
            return true;
        }
        if(owner==j && held>0){
            if(!usable || release || !hand.held){
                if(opened && usable)putBack(held,1.,hand.grasp,s.elapsed);
                if(usable)s.emit(Sound::Release,item.p,.35,held);
                held=owner=hover=hoverHand=-1;focus=0.;return true;
            }
            item=hand.grasp;return true;
        }
        if(owner==j && (!opened || !usable || release || !hand.held)){
            if(opened)putBack(slot,progress,item,s.elapsed);
            cancelPull();hover=hoverHand=-1;focus=0.;return true;
        }
        if(!opened || !usable || (owner>=0 && owner!=j))return false;
        int index=locate(ui.plane,hand.grasp.p);
        if(index<0)index=locate(ui.plane,hand.tip);
        if(index<0 && aimedAt(s,j))index=selection;
        if(index<0 && hand.hasJoints)index=project(ui.plane,hand.tip,unit(hand.tip-hand.joints[5]));
        auto& fruit=s.kept.fruit;
        if(fruit.hand==j){
            // A controller must still point at this slot on release. Never
            // reuse an old ray after it moved off the apple or changed hands.
            const bool aimed=aimedAt(s,j) && selection==0 &&
                (!hand.controller || selectedUntil-s.elapsed>=.18999);
            stowHand=locate(ui.plane,hand.grasp.p,.143)==0 || aimed?j:-1;
            lastStow=s.elapsed;
        }
        if(fruit.hand==j && release && stowHand==j){
            stowHand=selection=selectionHand=-1;selectedUntil=-1.;
            putBack(0,1.,fruit.pose,s.elapsed);
            fruit.stowed=true;fruit.hand=-1;fruit.v={};fruit.settled=true;fruit.dwell=0;
            fruit.waitingFor=-1;fruit.handoffWindow=0;
            ++s.kept.revision;s.emit(Sound::Release,hand.grasp.p,.46);return true;
        }
        if(fruit.hand>=0)return false;
        if(slot<0 && index>=0 && count(s,index)>0 &&
           (press || hoverHand<0 || hoverHand==j || s.elapsed-hoverAt>.065)){
            if(hover!=index)focus=0.;
            hover=index;hoverHand=j;hoverAt=s.elapsed;
        }
        if(slot<0 && press && index>=0){
            if(count(s,index)<=0){s.emit(Sound::Denied,hand.grasp.p,.35);swallowing[j]=true;return true;}
            slot=index;owner=j;initial=hand.grasp.p;item=index==0?fruit.inPalm(hand):hand.grasp;
            const V start=centre(ui.plane,slot);
            axis=unit(s.head()-start);
            resume=progress=returning==index?remaining(s.elapsed):0.;
            raised=resume>0.;
            if(raised)item=releasePose;
            returning=-1;selection=-1;
            s.emit(Sound::Grip,start,.39,slot);
            return true;
        }
        if(slot<0 || owner!=j)return false;
        V delta=hand.grasp.p-initial;
        if(length(delta)>.33 || length(delta-axis*dot(axis,delta))>.17){
            putBack(slot,progress,item,s.elapsed);
            cancelPull();swallowing[j]=true;return true;
        }
        const double pull=dot(delta,axis);
        // The two millimetres either side of the lift point absorb hand
        // tremor. No alternating thumbnail/mesh while holding the pinch.
        if(!resume){
            if(pull>.010)raised=true;else if(pull<.006)raised=false;
        }
        progress=raised?sat((pull-.008)/.086):0.;
        item=slot==0?fruit.inPalm(hand):hand.grasp;
        if(resume>0.){
            // Regrabbing a nearly settled hand pose still needs a deliberate
            // stroke. Use the same fraction for pose, orientation and commit.
            const double distance=std::clamp(length(releasePose.p-initial)*.42,.036,.086);
            const double fraction=sat(pull/std::max(distance,(1.-resume)*.086));
            const double blend=smooth(fraction);
            progress=pull<0.?sat(resume+pull/.086):resume+(1.-resume)*fraction;
            item.p=releasePose.p+(item.p-releasePose.p)*blend;
            item.r=rotate(releasePose.r,item.r,blend);
            if(fraction<1.)return true;
        }
        if(progress<.99999)return true;
        const int pulled=slot;
        if(!count(s,pulled)){cancelPull();swallowing[j]=true;return true;}
        if(j==s.dominant)s.cancel();
        s.page=Page::Hidden;
        s.emit(Sound::Grip,hand.grasp.p,.63,pulled);
        cancelPull();hover=hoverHand=-1;focus=0.;
        if(pulled==0){
            fruit.hand=j;fruit.stowed=false;fruit.pose=fruit.inPalm(hand);
            fruit.offset={hand.grasp.local(fruit.pose.p),hand.grasp.r.inverse().combine(fruit.pose.r)};
            fruit.armed=true;fruit.settled=false;fruit.dwell=0;fruit.v={};
            fruit.waitingFor=-1;fruit.handoffWindow=0;s.waitOpen[j]=false;
        }else{
            held=pulled;owner=j;item=hand.grasp;
        }
        ++s.kept.revision;return true;
    }
    // Apples use the existing rigid fruit component, even during the lift.
    void draw(Model& g,const Session&,const Interface&)const{
        if(held>0)satchelObject(g,held,item);
        else if(visible.index>0)satchelObject(g,visible.index,visible.pose,visible.scale);
    }
};
} // namespace ain::play::xr
