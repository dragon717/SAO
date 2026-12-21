#pragma once
#include "Play.h"

namespace ain::play {
struct Pane {
    double x=0,y=0,w=0,h=0,radius=0;
    int id=-1;
    double opacity=1,hot=0,press=0;
    bool hit(double u,double v)const{
        double a=std::abs(u-x)-w*.5+radius,b=std::abs(v-y)-h*.5+radius;
        return opacity>.88 && std::hypot(std::max(a,0.),std::max(b,0.))<=radius;
    }
};
// One logical plane for desktop, eye+pinch selection, controller aim and
// tracked finger contact. The transform is captured when opened.
struct Interface {
    Pose plane{};
    std::array<Pane,28> panels{};
    int count=0,highlight=-1,down=-1;
#if AINCRAD_VISIONOS
    int groundSword=0,groundStaff=0;
    bool lockedTarget=false,withShield=false;
    int pocketHover=-1,pocketPull=-1,pocketCounts[3]{};
    double pocketProgress=0;
#endif
    double opened=0,pressed=-10;
    Page page=Page::Hidden;
    bool contact=false,initialized=false,revive=false;
    static constexpr double ppm=1428.;
    static constexpr bool button(int id){
        return id==3 || id==4 || id==5 || id==8 || (id>=10 && id<=29) ||
            (id>=40 && id<=48) || (id>=61 && id<=63) || (id>=65 && id<=73) ||
            id==75 || id==94 || id==95 || id==97;
    }
    bool enabledButton(int id)const{
        if(!button(id))return false;
        for(int k=0;k<count;k++)if(panels[k].id==id && panels[k].opacity>.83)return true;
        return false;
    }
    void draw(const Session& session);
    int locate(double x,double y)const;
    int selectRay(V start,V dir)const;
    int selectTip(V tip)const;
    bool accept(Command& cmd,int id,InputType type,double time);
    void changeFocus(int id,double time);
};
} // namespace ain::play
