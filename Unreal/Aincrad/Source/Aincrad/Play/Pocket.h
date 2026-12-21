#pragma once
#include "Interface.h"
#include "CurvedGlass.h"
#include "SatchelObjects.h"

namespace ain::play::xr {
// A pocket keeps only a reservation. Gameplay inventory owns the item; a
// cancelled pinch or app interruption never creates a second reward.
struct Pocket {
    int slot=-1,owner=-1,held=-1,hover=-1;
    int selection=-1;
    double selectedUntil=-1,progress=0,hoverAt=0,releasedAt=-1;
    V initial{},axis{},start{};
    Pose item{};
    bool swallowing[2]{};
    static V centre(const Pose& plane,int i){
        return plane.at(arc::point((752.+162.*i-800.)/Interface::ppm,6./Interface::ppm,arc::menuRadius));
    }
    static int locate(const Pose& plane,V p,double depth=.085){
        V local=arc::unwrap(plane.local(p),arc::menuRadius);
        if(std::abs(local.y)>depth)return -1;
        double y=450.-local.z*Interface::ppm;
        if(y<365||y>523)return -1;
        for(int i=0;i<3;i++)if(std::abs(800.+local.x*Interface::ppm-(752.+162.*i))<=75)return i;
        return -1;
    }
    static int project(const Pose& plane,V from,V ray){
        V hit;
        if(!arc::intersect(plane.local(from),plane.r.local(ray),arc::menuRadius,hit))return -1;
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
    void sync(Interface& ui,const Session& s)const{
        ui.pocketHover=hover;ui.pocketPull=slot;ui.pocketProgress=progress;
        for(int i=0;i<3;i++)ui.pocketCounts[i]=count(s,i);
    }
    void clear(){*this=Pocket{};}
    void cancelPull(){slot=owner=selection=-1;progress=0;selectedUntil=-1;}
    void aim(const Session& s,const Interface& ui,V o,V d){
        if(s.page!=Page::Satchel)return;
        selection=project(ui.plane,o,d);selectedUntil=s.elapsed+.19;
    }
    bool process(Session& s,Interface& ui,int j,const Finger& hand,bool press,bool release){
        const bool opened=s.page==Page::Satchel && s.elapsed-ui.opened>.23;
        if(swallowing[j]){
            if(!hand.valid||!hand.held)swallowing[j]=false;
            return true;
        }
        if(owner==j && held>0){
            if(!hand.valid || release || !hand.held){
                releasedAt=s.elapsed;
                s.emit(Sound::Release,item.p,.35,held);
                held=owner=-1;hover=-1;return true;
            }
            item=hand.grasp;return true;
        }
        if(owner==j && (!opened || !hand.valid || release || !hand.held)){
            cancelPull();return true;
        }
        if(!opened || !hand.valid || (owner>=0 && owner!=j))return false;
        int index=locate(ui.plane,hand.grasp.p);
        if(index<0)index=locate(ui.plane,hand.tip);
        if(index<0)index=project(ui.plane,hand.tip,unit(hand.tip-hand.joints[5]));
        if(index<0 && selectedUntil>=s.elapsed)index=selection;
        auto& fruit=s.kept.fruit;
        if(fruit.hand==j && release && locate(ui.plane,hand.grasp.p,.143)==0){
            fruit.stowed=true;fruit.hand=-1;fruit.v={};fruit.settled=true;fruit.dwell=0;
            fruit.waitingFor=-1;fruit.handoffWindow=0;
            ++s.kept.revision;s.emit(Sound::Release,hand.grasp.p,.46);return true;
        }
        if(index>=0 && count(s,index)>0){
            if(index!=hover){hover=index;hoverAt=s.elapsed;}
        }
        if(slot<0 && press && index>=0 && s.kept.fruit.hand<0){
            if(count(s,index)<=0){s.emit(Sound::Denied,hand.grasp.p,.35);swallowing[j]=true;return true;}
            slot=index;owner=j;initial=hand.grasp.p;
            start=centre(ui.plane,slot);
            axis=unit(s.head()-start);progress=0;
            s.emit(Sound::Grip,start,.39,slot);
            return true;
        }
        if(slot<0 || owner!=j)return false;
        item=hand.grasp;
        V delta=hand.grasp.p-initial;
        if(length(delta)>.33 || length(delta-axis*dot(axis,delta))>.17){
            cancelPull();swallowing[j]=true;return true;
        }
        progress=sat((dot(delta,axis)-.008)/.086);
        if(progress<.9999)return true;
        int pulled=slot;
        if(!count(s,pulled)){cancelPull();return true;}
        s.cancel();s.page=Page::Hidden;
        s.emit(Sound::Grip,hand.grasp.p,.63,pulled);
        selection=-1;slot=hover=-1;progress=0;
        if(pulled==0){
            fruit.hand=j;fruit.stowed=false;fruit.offset={};fruit.pose=hand.grasp;
            fruit.armed=true;fruit.settled=false;fruit.dwell=0;fruit.v={};
            fruit.waitingFor=-1;fruit.handoffWindow=0;s.waitOpen[j]=false;
            owner=-1;
        }else{
            held=pulled;item=hand.grasp;
        }
        ++s.kept.revision;return true;
    }
    void draw(Model& g,const Session& s,const Interface& ui)const{
        if(held>0)satchelObject(g,held,item,1.,1.);
        if(s.page!=Page::Satchel)return;
        double open=sat((s.elapsed-ui.opened)/.51);
        if(open<.61)return;
        int i=slot>=0?slot:hover;
        if(i<0 || count(s,i)<=0)return;
        double phase=slot>=0?std::max(.29,progress):.29*smooth((s.elapsed-hoverAt)/.17);
        if(phase<.011)return;
        V mid=centre(ui.plane,i),out=unit(s.head()-mid);
        V p=mid+out*(.018+.034*smooth(phase/.29)+.06*phase);
        if(slot>=0)p=p*(1.-smooth(progress))+item.p*smooth(progress);
        Pose pose{p,ui.plane.r.combine(axes(.15+phase*.28,.06))};
        if(i==0){
            Apple a=s.kept.fruit;a.pose=pose;
            appleMesh(g,a);
        }else satchelObject(g,i,pose,.87+.13*phase,phase);
    }
};
} // namespace ain::play::xr
