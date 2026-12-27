#pragma once
#include "Play.h"
#include "LiveMap.h"
#include "ArmWindows.h"
#if AINCRAD_VISIONOS || defined(SAO_UI_REHEARSAL)
#define SAO_SPATIAL_UI 1
#else
#define SAO_SPATIAL_UI 0
#endif
#if SAO_SPATIAL_UI
#include "SpatialSettings.h"
#include "GripGuide.h"
#endif

namespace ain::play {
// Release belongs to the original press, even if a menu moved in between.
struct WorldButton {
    bool owned=false;
    void route(Command& c,bool down,bool up,bool available){
        if(down){owned=available;c.press|=owned;}
        if(up){c.release|=owned;owned=false;}
    }
};
// All slider dimensions are in the owning button's artwork coordinates.
// The thumb is a rise in that surface, with no independent pose or depth.
struct Rail {
    double half=0,y=0,x=0,radius=0,flat=0;
    bool active=false;
    double edge(double u,double v)const{
        return std::hypot(std::max(0.,std::abs(u-x)-flat),v-y)-radius;
    }
    double rise(double u,double v)const{
        return (active?.0026:.0018)*smooth(-edge(u,v)/4.8);
    }
};
struct Pane {
    double x=0,y=0,w=0,h=0,radius=0;
    int id=-1;
    double opacity=1,hot=0,press=0,lift=0;
    Rail rail{};
    double cylinder=arc::menuRadius;
    double density()const{return ArmWindows::pixels(ArmWindows::layer(id));}
    bool hit(double u,double v)const{
        double a=std::abs(u-x)-w*.5+radius,b=std::abs(v-y)-h*.5+radius;
        return opacity>.88 && std::hypot(std::max(a,0.),std::max(b,0.))<=radius;
    }
};
// One logical plane for desktop, eye+pinch selection, controller aim and
// tracked finger contact. The transform is captured when opened.
struct Interface {
    Pose plane{};
    using Layer=ArmWindows::Layer;
    ArmWindows windows;
    const Pose& frame(Layer l)const{return l==ArmWindows::Book?plane:windows.get(l).pose;}
    const Pose& frameFor(int id)const{return frame(ArmWindows::layer(id));}
    double radiusFor(Layer l)const{
#if !SAO_SPATIAL_UI
        if(l==ArmWindows::Book)return 0.;
#endif
        return l==ArmWindows::Book?arc::menuRadius:windows.radius;
    }
    V unwrap(Layer l,V point)const{
        const auto q=frame(l).local(point);
        const double r=radiusFor(l);
        return r>0.?arc::unwrap(q,r):q;
    }
    V position(int id,double x,double y,double depth=0.)const{
        const auto l=ArmWindows::layer(id);
        const double r=radiusFor(l),u=(x-800.)/ArmWindows::pixels(l),z=(450.-y)/ArmWindows::pixels(l);
        return frame(l).at(r>0.?arc::point(u,z,r)-heading(u/r)*depth:V{u,-depth,z});
    }
    double inkX(int id,double x)const{return (x+windows.shift(ArmWindows::layer(id)))*1600./windows.width();}
    Layer touchLayer(V tip)const;
    bool projectRay(Layer layer,V start,V dir,V& hit)const;
    int locate(Layer layer,double x,double y)const;
    int movingID()const{
        if(windows.moving!=ArmWindows::Book)return windows.moving==ArmWindows::Map?36:53;
        if(chart.panning)return 32;
#if SAO_SPATIAL_UI
        if(sliding)return activeTrack;
#endif
        return 90;
    }
    LiveMap chart;
    bool locateApple=false,fruitStored=false,fruitHeld=false;
    int gmTab=0;
    bool inspectItems()const{
#if SAO_SPATIAL_UI
        return settings.contacts;
#else
        return deskContacts;
#endif
    }
    bool mapPoint(V point,V& uv)const;
    bool mapRay(V from,V ray,V& uv)const;
    bool mapGrab(int side,V uv,uint64_t touch=0);
    void mapRelease(bool cancel=false);
    static constexpr int maxPanes=64;
    std::array<Pane,maxPanes> panels{};
    int count=0,highlight=-1,down=-1;
    std::array<double,128> warmth{};
#if SAO_SPATIAL_UI
    int groundSword=0,groundStaff=0;
    GripGuide gripGuide;
    SpatialSettings settings;
    // Only the selected object travels, and only along its surface normal.
    int heldControl=-1,previousHold=-1,releasedControl=-1;
    double heldAt=-1,releasedAt=-1,releaseDepth=0,holdFrom=0;
    bool feedbackMoving=false;
    void beginInput(){heldControl=-1;}
    void hold(int id){
        if(control(id) && (heldControl<0 || id==previousHold))heldControl=id;
    }
    void cancelFeedback(){
        highlight=down=heldControl=previousHold=releasedControl=-1;
        warmth.fill(0.);tabPhase.fill(0.);feedbackMoving=false;pressed=-10;
        lastFocus=-1;holdFrom=releaseDepth=0.;
    }
    bool debugDefault=false,controllerMove=false,boundaryFailed=false;
    unsigned settingsRevision=0;
    bool adjust(int id);
    double reach()const{return sliding?capturedReach:settings.reach;}
    static constexpr bool slider(int id){return id==39 || id==74 || id==76 || (id>=121 && id<=125);}
    static constexpr double lengthToEnd(const Pane& p){return p.id==74?travel:p.w*.5-36.;}
    static constexpr double railOffset(int id){return id==74?12.:11.;}
    SettingRange range(int id)const{return id==76?rangeFor(1,1):rangeFor(gmTab,id-121);}
    double level(int id)const{return id==39?chart.zoom():id==74?thumb:range(id).amount(settings);}
    const Pane* panel(int id)const{
        for(int k=0;k<count;k++)if(panels[k].id==id)return &panels[k];
        return nullptr;
    }
    bool canPress(int id,double time)const{
        return enabledButton(id) && !(down==id && time-pressed<.18);
    }
    void feedback(int id,double now){down=id;pressed=now;}
    bool combat=false,inspection=false,closing=false,tabbing=false;
    double openPhase=0,phaseTime=0,closeFrom=0,closeTime=0,tabLimit=1.,bodyBearing=0;
    bool haveBearing=false;
    V seedPixel{800,814,0};
    bool isBook()const{return page!=Page::Hidden && page!=Page::Hold && page!=Page::Start;}
    Pane display(const Pane& tile)const;
    void placeSeed(const Session& s);
    bool interactive(const Pane& tile)const{
        if(ArmWindows::layer(tile.id)!=ArmWindows::Book)return tile.opacity>.94;
        return !closing && display(tile).opacity>.94;
    }
    V openingLean{},previousHand{};
    int mover=-1;
    uint64_t movingTouch=0;
    double anchorYaw=0,atTime=0,dragYaw=0,dragHeight=0,dragDepth=0;
    bool moving(int side)const{return mover==side;}
    static constexpr double trackX=874.,trackY=706.,travel=131.;
    double thumb=0,stretch=0,spring=0;
    bool sliding=false,haveSliderHand=false;
    int activeTrack=-1;
    double capturedReach=.48,startX=0.;
    V sliderHand{};
    bool beginSlider(int hand,uint64_t touch=0,int track=74);
    bool slideDevice(Command& c,V point);
    bool slideX(Command& c,double x);
    bool blocksRay(V from,V direction)const;
    bool slide(Command& c,V point);
    bool slideRay(Command& c,V from,V direction);
    void endMove(){windows.moving=ArmWindows::Book;chart.end(true);mover=-1;movingTouch=0;sliding=false;haveSliderHand=false;activeTrack=-1;}
    bool beginMove(int hand,V point,uint64_t touch=0,int handle=90);
    void moveTo(V point);
    void anchor(const Session& s,bool opening);
    bool lockedTarget=false,withShield=false;
    int pocketHover=-1,pocketPull=-1,pocketObject=-1,pocketCarried=-1,pocketCounts[3]{};
    double pocketProgress=0,pocketFocus=0,pocketGrip=0;
    int pocketMark=-1;
    bool canStow=false;
#endif
    // The resolved focus is visual only. Never use a remembered ID for a tap.
    bool systemReduce=false,warning=false;
    bool reduced()const{
#if SAO_SPATIAL_UI
        return systemReduce || settings.reduceMotion;
#else
        return systemReduce;
#endif
    }
    int lastFocus=-1,swatch=-1;
    double focusAt=-1,focusStamp=-1,swatchMark=1.,ornament=1.;
    static constexpr bool illustrated(int id){
        return id==20 || id==22 || id==23 || id==25 || id==27 || id==29 ||
               (id>=41 && id<=44) || id==46;
    }
    double detail(const Pane& p)const{
        return !reduced() && page!=Page::Hidden && illustrated(p.id)?p.hot*ornament:0.;
    }
    // Update once after resolving both hands. Reversals keep the current pose.
    std::array<double,3> tabPhase{};
    double tabTime=0;
    bool tabsMoving()const{
        for(double t:tabPhase)if(t>0 && t<1)return true;
        return false;
    }
    unsigned tabKey()const{
        unsigned key=0;
        for(double t:tabPhase)key=key*33+unsigned(t*32);
        return key;
    }
    double opened=0,pressed=-10;
    Page page=Page::Hidden;
    bool contact=false,initialized=false,revive=false;
    static constexpr double ppm=ArmWindows::bookDensity;
    static constexpr bool button(int id){
        if(id==30 || id==31 || (id>=33 && id<=35) || id==37 || id==38 ||
           id==49 || id==50 || id==52 || id==54 || id==56 || id==92 || id==93)return true;
#if SAO_SPATIAL_UI
        if(id>=100 && id<=120)return true;
        if(id==77 || id==78 || id==85 || id==127)return true;
#endif
        return id==3 || id==4 || id==5 || id==8 || (id>=10 && id<=29) ||
            (id>=40 && id<=48) || (id>=61 && id<=63) || (id>=65 && id<=73) ||
            id==75 || id==94 || id==95 || id==96 || id==97 || id==98;
    }
#if !SAO_SPATIAL_UI
    bool pointerOnRail=false,deskContacts=false;
    int pointerTrack=-1;
    bool pointerSlider(Command& cmd,V start,V ray,bool pressed,bool held);
    Pane display(const Pane& tile)const{return tile;}
    bool interactive(const Pane& tile)const{return tile.opacity>.83;}
#endif
    bool ready(int id)const{
        for(int k=0;k<count;k++)if(panels[k].id==id && interactive(panels[k]))return true;
        return false;
    }
    static constexpr bool control(int id){
        if(id==36 || id==53)return true;
#if SAO_SPATIAL_UI
        return button(id) || slider(id) || id==32 || id==90 || id==86;
#else
        return button(id) || id==32 || id==39 || id==74;
#endif
    }
    bool enabledButton(int id)const{return button(id) && ready(id);}
    bool enabledControl(int id)const{return control(id) && ready(id);}
    void draw(const Session& session);
    int locate(double x,double y)const;
    int selectRay(V start,V dir)const;
    int selectTip(V tip)const;
    bool accept(Command& cmd,int id,InputType type,double time);
    void changeFocus(int id,double time);
};
} // namespace ain::play
