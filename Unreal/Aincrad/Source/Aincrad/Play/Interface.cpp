#include "Interface.h"
#if SAO_SPATIAL_UI
#include "CurvedGlass.h"
#include "RailHit.h"
#endif
namespace ain::play {
bool Interface::projectRay(Layer layer,V start,V dir,V& hit)const{
    if(!initialized || (layer!=ArmWindows::Book && !windows.get(layer).open))return false;
    const auto& mount=frame(layer);
    V a=mount.local(start),d=mount.r.local(dir);
    const double radius=radiusFor(layer);
    if(d.y<.016)return false;
    if(!radius){
        const double t=-a.y/d.y;
        if(t<0. || t>3.67)return false;
        hit=a+d*t;
    }else if(!arc::intersect(a,d,radius,hit))return false;
    return true;
}
Interface::Layer Interface::touchLayer(V tip)const{
    for(auto layer:{ArmWindows::Map,ArmWindows::GM}){
        if(!windows.get(layer).open)continue;
        const auto q=unwrap(layer,tip);
        const double x=800.+q.x*ArmWindows::density,y=450.-q.z*ArmWindows::density;
        if(std::abs(q.y)>.18 || std::abs(x-ArmWindows::mid(layer))>ArmWindows::halfWidth(layer)+12.)continue;
        if(locate(layer,x,y)>=0)return layer;
    }
    return ArmWindows::Book;
}
bool Interface::mapPoint(V point,V& uv)const{
    if(!ready(32))return false;
    const auto q=unwrap(ArmWindows::Map,point);
    uv={800.+q.x*ArmWindows::density-LiveMap::cx,450.-q.z*ArmWindows::density-LiveMap::cy,0};
    return std::isfinite(dot(q,q)) && std::abs(q.y)<.12;
}
bool Interface::mapRay(V from,V ray,V& uv)const{
    V hit;
    return projectRay(ArmWindows::Map,from,ray,hit) && mapPoint(windows.map.pose.at(hit),uv);
}
bool Interface::mapGrab(int side,V uv,uint64_t touch){
    if(!ready(32) || !std::isfinite(dot(uv,uv)) || chart.panning || std::abs(uv.x)>LiveMap::halfW || std::abs(uv.y)>LiveMap::halfH)return false;
#if SAO_SPATIAL_UI
    if(mover>=0)return false;
    mover=side;movingTouch=touch;
#else
    (void)side;(void)touch;
#endif
    chart.begin(uv);return true;
}
void Interface::mapRelease(bool cancel){
    chart.end(cancel);
#if SAO_SPATIAL_UI
    endMove();
#endif
}
#if SAO_SPATIAL_UI
bool Interface::adjust(int id){
    if(!enabledButton(id) || sliding)return false;
    if(page==Page::Appearance && (id==77 || id==78)){
        auto r=range(76);
        settings.sensitivity=r.value(settings.sensitivity+(id==77?-r.nudge:r.nudge));
        settings.clamp();++settingsRevision;return true;
    }
    if(!windows.gm.open || !ready(id))return false;
    auto& p=settings;
    if(id==85 && systemReduce)return false;
    if(id==49)gmTab=3;
    else if(id==50)p.contacts=!p.contacts;
    else if(id==85)p.reduceMotion=!p.reduceMotion;
    else if(id>=103 && id<=105)gmTab=id-103;
    else if(id==102){
        const SpatialSettings defaults;
        if(gmTab==0){
            p.blur=defaults.blur;p.blurMix=defaults.blurMix;p.refraction=defaults.refraction;
            p.thickness=defaults.thickness;p.response=defaults.response;p.reduceMotion=false;
        }else if(gmTab==1){
            p.sensitivity=defaults.sensitivity;p.reach=defaults.reach;p.bones=debugDefault;p.diagnostics=false;p.guide=p.direct=true;
        }else if(gmTab==2)p.duration=defaults.duration;
        else p.contacts=false;
    }else if(id>=106 && id<=115){
        const int row=(id-106)/2;
        const double sign=(id%2)?1.:-1.;
        const auto r=rangeFor(gmTab,row);
        p.*r.member=r.value(p.*r.member+sign*r.nudge);
    }else if(id==116)p.bones=!p.bones;
    else if(id==117)p.diagnostics=!p.diagnostics;
    else if(id==118)p.guide=!p.guide;
    else if(id==119)p.direct=!p.direct;
    else return false;
    p.clamp();
    dragDepth=std::max(.30-reach(),dragDepth);
    ++settingsRevision;
    return true;
}
bool Interface::blocksRay(V from,V direction)const{
    for(auto layer:{ArmWindows::Book,ArmWindows::Map,ArmWindows::GM}){
        V q;
        if(!projectRay(layer,from,direction,q))continue;
        const V hit=arc::unwrap(q,radiusFor(layer));
        for(int k=0;k<count;k++){
            if(ArmWindows::layer(panels[k].id)!=layer)continue;
            auto tile=display(panels[k]);
            if(tile.opacity<.115 || tile.id==88 || tile.id==55)continue;
            tile.opacity=1.;
            if(tile.hit(800.+hit.x*tile.density(),450.-hit.z*tile.density()))return true;
        }
    }
    return false;
}
bool Interface::beginSlider(int hand,uint64_t touch,int track){
    if(mover>=0 || !slider(track) || !enabledControl(track))return false;
    const Pane* rail=panel(track);
    if(!rail)return false;
    capturedReach=settings.reach;
    startX=rail->x+(level(track)-.5)*2.*lengthToEnd(*rail);
    sliding=true;activeTrack=track;mover=hand;movingTouch=touch;haveSliderHand=false;
    return true;
}
bool Interface::slide(Command& c,V point){
    if(!sliding || (c.order!=Order::None && c.order!=Order::TintValue))return false;
    const auto* rail=panel(activeTrack);
    if(!rail)return false;
    const V local=unwrap(ArmWindows::layer(activeTrack),point);
    if(!std::isfinite(dot(local,local)) || std::abs(local.y)>.107)return false;
    return slideX(c,800.+local.x*rail->density());
}
bool Interface::slideX(Command& c,double x){
    const auto* rail=panel(activeTrack);
    if(!sliding || !rail || !std::isfinite(x) ||
       (c.order!=Order::None && c.order!=Order::TintValue))return false;
    const double t=sat(.5+(x-rail->x)/(2.*lengthToEnd(*rail)));
    startX=x;
    if(activeTrack==39)chart.setZoom(t);
    else if(activeTrack==74){c.parameter=t;c.order=Order::TintValue;}
    else if(range(activeTrack).set(settings,t)){
        dragDepth=std::max(.30-settings.reach,dragDepth);
        ++settingsRevision;
    }
    return true;
}
bool Interface::slideDevice(Command& c,V point){
    if(!sliding || !std::isfinite(dot(point,point)))return false;
    if(!haveSliderHand){sliderHand=point;haveSliderHand=true;return true;}
    const double dx=dot(point-sliderHand,frameFor(activeTrack).r.x);
    sliderHand=point;
    const Pane* rail=panel(activeTrack);
    if(!rail || std::abs(dx)>.25)return false;
    startX=std::clamp(startX+dx*rail->density(),rail->x-lengthToEnd(*rail),rail->x+lengthToEnd(*rail));
    return slideX(c,startX);
}
bool Interface::slideRay(Command& c,V from,V direction){
    const auto* rail=panel(activeTrack);
    if(!sliding || !rail)return false;
    const auto& host=frameFor(activeTrack);
    const V rayStart=host.local(from),dir=host.r.local(direction);
    V pixel;
    if(glass::railHit(*rail,display(*rail),settings,rayStart,dir,pixel))return slideX(c,pixel.x);
    // Keep capture beyond either end, including a fast drag off the glass.
    V q;
    if(!arc::intersect(rayStart,dir,rail->cylinder,q))return false;
    return slide(c,host.at(q));
}
bool Interface::beginMove(int hand,V point,uint64_t touch,int handle){
    if(mover>=0 || !enabledControl(handle) || !std::isfinite(dot(point,point)))return false;
    if(handle!=90 && !windows.begin(handle,point))return false;
    mover=hand;previousHand=point;movingTouch=touch;return true;
}
void Interface::moveTo(V point){
    if(windows.moving!=ArmWindows::Book){
        if(!windows.drag(point))endMove();
        return;
    }
    V step=plane.r.local(point-previousHand);
    if(sliding || mover<0 || !(length(step)<.24)){endMove();return;}
    previousHand=point;
    dragYaw=std::clamp(dragYaw+step.x/(reach()+dragDepth),-1.16,1.16);
    dragHeight=std::clamp(dragHeight+step.z,-.29,.14);
    dragDepth=std::clamp(dragDepth+step.y,std::max(-.11,.30-reach()),.10);
}
void Interface::anchor(const Session& s,bool opening){
    atTime=s.elapsed;
    if(opening){
        openingLean=s.headOffset;anchorYaw=s.player.yaw;
        dragYaw=dragHeight=dragDepth=0;
    }
    const double yaw=anchorYaw+dragYaw;
    plane={s.head()-s.headOffset+openingLean+heading(yaw)*(reach()+dragDepth)+Z*(dragHeight-.062),axes(yaw)};
}
void Interface::placeSeed(const Session& s){
    double yaw=(windows.any()?windows.baseYaw:haveBearing?bodyBearing:s.player.yaw)+(s.dominant==right?-1.:1.)*.30;
    const Pose pocket{s.head()-s.headOffset+heading(yaw)*reach()-Z*.061,axes(yaw)};
    if(page==Page::Hidden && !closing){plane=pocket;return;}
    V closed=pocket.at(arc::point(0.,(450.-814.)/ppm,arc::menuRadius));
    V offset=arc::unwrap(plane.local(closed),arc::menuRadius);
    seedPixel={800.+offset.x*ppm,450.-offset.z*ppm,offset.y};
}
Pane Interface::display(const Pane& tile)const{
    Pane p=tile;
    if(!isBook() || ArmWindows::layer(p.id)!=ArmWindows::Book)return p;
    const bool tab=p.id==5 || (p.id>=10 && p.id<=13);
    const double row=sat((p.y-199.)/510.);
    const double offset=tab?.075:.36+.24*row+.08*sat((p.x-637.)/440.);
    double t=tabbing?(tab?1.:sat((openPhase-.25*row)/.75)):sat((openPhase-offset)/(tab?.54:.32));
    if(!tab)t=std::min(t,sat((tabLimit-.25*row)/.75));
    double amount=smooth(t);
    const double ascent=tabbing?1.:smooth(openPhase/.34);
    V seed=seedPixel+(V{572.,211.,0.}-seedPixel)*ascent;
    if(p.id==5){
        p.x=seed.x;p.y=seed.y;p.lift=-seed.z;
        p.opacity=ascent;
        return p;
    }
    // Keep the upper face of the glass a few millimetres above the rim.
    if(p.id==90){
        p.opacity*=tabbing?1.:smooth((openPhase-.66)/.34);
        p.w*=.23+.77*p.opacity;
        return p;
    }
    const V source=tab?seed:V{572.,page==Page::Spells?313.5:page==Page::Arts?404.5:
                                  page==Page::Satchel?495.5:211.,0.};
    const double settle=1.+.034*std::sin(2.*pi*(t-.53))*smooth((t-.48)/.22)*(1.-smooth((t-.78)/.22));
    p.x=source.x+(p.x-source.x)*amount;
    p.y=source.y+(p.y-source.y)*amount;
    // Move the rail as one column. Stagger only its opacity so the
    // swords and flap cannot pass through one another on reversal.
    p.w*=settle*(tab?amount:.13+.87*amount);
    p.h*=settle*(tab?amount:.32+.68*amount);
    p.radius=std::min({p.radius,p.w*.5,p.h*.5});
    const double reveal=.47+.14*row;
    p.opacity*=tab?smooth((amount-reveal)/(1.-reveal)):amount;
    return p;
}
#endif
void Interface::draw(const Session& s){
    const bool quiet=reduced();
    const bool changed=!initialized || page!=s.page;
    const bool danger=s.sim.boar.phase==Phase::Tell || s.sim.boar.phase==Phase::Rush;
    const double tabDelta=std::max(0.,s.elapsed-tabTime);
    tabTime=s.elapsed;
    warning=danger;fruitStored=s.kept.fruit.stowed;fruitHeld=s.kept.fruit.hand>=0;
    ornament=quiet?0.:sat(ornament+(danger?-tabDelta/.08:tabDelta/.145));
#if !SAO_SPATIAL_UI
    if(changed || s.mode!=Entry::Field || !s.hasTracking)pointerOnRail=false;
#endif
#if SAO_SPATIAL_UI
    combat=s.canPlay() && s.sim.boar.active();
    const bool field=s.mode==Entry::Field;
    if(s.page==Page::Appearance){
        const double target=s.kept.glass.amount();
        if(page!=s.page){thumb=target;stretch=spring=0.;}
        const double delta=std::clamp(s.elapsed-atTime,0.,.09);
        if(delta>.00001){
            const double pull=std::clamp((target-thumb)*.25/delta,-1.,1.);
            const int n=std::max(1,int(std::ceil(delta*120.)));
            for(int j=0;j<n;j++){
                spring+=((pull-stretch)*690.-spring*32.)*(delta/n);
                stretch=std::clamp(stretch+spring*(delta/n),-1.,1.);
            }
            if(std::abs(stretch)<.001 && std::abs(spring)<.023)stretch=spring=0.;
        }
        if(quiet)stretch=spring=0.;
        thumb=target;
    }else if(!closing){stretch=spring=0.;}
    const bool reopening=closing && s.page!=Page::Hidden;
    // A foreground book may temporarily occlude a tool, without changing
    // the selected tool. Only a real ownership change cancels a capture.
    if(page!=s.page || !s.canPlay() || windows.front!=ArmWindows::requested(s))endMove();
    if(!quiet && initialized && isBook() && field && s.page==Page::Hidden){
        if(!closing){
            if(tabbing)tabLimit=openPhase;
            closing=true;closeFrom=tabbing?1.:openPhase;closeTime=s.elapsed;tabbing=false;
            highlight=down=-1;
        }
        openPhase=std::max(0.,closeFrom-(s.elapsed-closeTime)/.26);
        if(openPhase>0){
            anchor(s,false);placeSeed(s);return;
        }
    }
    closing=false;
    const bool opening=!initialized || page==Page::Hidden || page==Page::Start || page==Page::Hold ||
                       (s.defeated()&&!revive) || reopening;
    if(field && s.page!=Page::Hidden){
        anchor(s,opening && !reopening);
        if(page!=s.page || opening){
            tabbing=!opening && !s.defeated();
            phaseTime=s.elapsed-(reopening?openPhase*.32:0.);
            if(!reopening)tabLimit=1.;
        }
        if(!reopening)tabLimit=quiet?1.:sat(tabLimit+tabDelta/.235);
        openPhase=(s.defeated() || quiet)?1.:sat((s.elapsed-phaseTime)/(tabbing?.235:.32));
    }else openPhase=0.;
#endif
    if(!initialized||page!=s.page){
#if SAO_SPATIAL_UI
        // Capture once per opening. Switching tabs while leaning keeps the same glass.
        if(s.mode!=Entry::Field || s.page==Page::Hidden)
            plane={s.head()+heading(s.player.yaw)*reach()-Z*.062,axes(s.player.yaw)};
#else
        plane={s.head()+heading(s.player.yaw)*.70-Z*.062,axes(s.player.yaw)};
#endif
#if SAO_SPATIAL_UI
        if(page==Page::Hidden || s.page==Page::Hidden || s.page==Page::Hold || s.page==Page::Start)
            cancelFeedback();
#endif
        initialized=true;page=s.page;opened=s.elapsed;
        highlight=down=-1;contact=false;
    }
    const bool wasMap=windows.map.open;
#if SAO_SPATIAL_UI
    windows.sync(s,reach());
#else
    windows.sync(s,.58);
#endif
    if(page!=Page::Hidden)windows.reserveBook(plane);
    if(changed || !windows.map.open || !s.hasTracking)chart.end(true);
    if(windows.map.open){
        chart.sample(s,!wasMap || locateApple);
        if(locateApple){chart.focus(LiveMap::Fruit);locateApple=false;}
    }
    if(changed)lastFocus=-1;
    int focus=highlight;
#if SAO_SPATIAL_UI
    if(heldControl>=0)focus=heldControl;
    feedbackMoving=false;
#endif
    if(focus>=0){lastFocus=focus;focusAt=s.elapsed;}
    else if(s.elapsed-focusAt<.038)focus=lastFocus;
    else lastFocus=-1;
    for(int j=0;j<int(warmth.size());j++){
        auto& v=warmth[j];
        if(!v && focus!=j)continue;
        v=quiet?double(focus==j):sat(v+(focus==j?tabDelta/.145:-tabDelta/.115));
#if SAO_SPATIAL_UI
        feedbackMoving|=v>0. && v<1.;
#endif
    }
    const auto& glass=s.kept.glass;
    const int key=int(std::round(glass.hue*8.));
    const int selected=page==Page::Appearance && glass.mode==GlassMode::Tint && key>=0 && key<8 &&
        std::abs(glass.hue-key/8.)<.01?65+key:-1;
    if(changed || quiet || danger || selected<0)swatchMark=1.;
    else if(swatch!=selected)swatchMark=0.;
    else swatchMark=sat(swatchMark+tabDelta/.19);
    swatch=selected;
#if SAO_SPATIAL_UI
    if(previousHold!=heldControl){
        if(previousHold>=0){
            releasedControl=previousHold;releasedAt=s.elapsed;
            releaseDepth=holdFrom+(1.-holdFrom)*smooth((s.elapsed-heldAt)/.072);
        }
        if(heldControl>=0){
            const Pane* old=panel(heldControl);
            holdFrom=old?old->press:0.;heldAt=s.elapsed;
        }
        previousHold=heldControl;
    }
    if(s.elapsed-releasedAt>.155)releasedControl=-1;
    feedbackMoving|=releasedControl>=0 || (heldControl>=0 && s.elapsed-heldAt<=.072);
#endif
    for(int j=0;j<3;j++){
        auto& t=tabPhase[j];
        if(quiet || s.mode!=Entry::Field || page==Page::Hidden || page==Page::Hold || page==Page::Start)t=0;
        else if(danger)t=sat(t-tabDelta/.08);
        else{
            const double enter=j==0?.248:.165,leave=j==0?.175:.125;
            t=sat(t+(focus==10+j?tabDelta/enter:-tabDelta/leave));
        }
    }
    revive=s.defeated();
    const double dt=s.elapsed-opened;
    count=0;
    auto add=[&](int id,double x,double y,double w,double h,double radius,double opacity=1.){
        const double active=id!=32 && control(id)?smooth(warmth[id]):0.;
        double press=down==id?smooth(1-std::abs(s.elapsed-pressed-.087)/.17):0.;
#if SAO_SPATIAL_UI
        // Atlas UVs and the hit shape never grow into the adjacent button.
        // Motion is normal to the glass, including the small return overshoot.
        const double age=s.elapsed-pressed;
        press=down==id?(age<.06?smooth(age/.06):1.-smooth((age-.06)/.10)-
            .21*std::sin(pi*sat((age-.16)/.08))):0.;
        if(id==heldControl)press=holdFrom+(1.-holdFrom)*smooth((s.elapsed-heldAt)/.072);
        else if(id==releasedControl && releaseDepth>0.){
            const double up=s.elapsed-releasedAt;
            press=releaseDepth*(1.-smooth(up/.09)-.16*std::sin(pi*sat((up-.09)/.065)));
        }
        if(s.mode==Entry::Field && ArmWindows::layer(id)==ArmWindows::Book)radius=id==7?36.:.5*std::min(w,h);
#endif
        Pane& pane=panels[count++];
        pane={x,y,w,h,radius,id,opacity,active,quiet?0.:press};
        if(ArmWindows::layer(id)!=ArmWindows::Book){
            pane.cylinder=windows.radius;
            pane.radius=radius;
            if(ArmWindows::toolbar(id))pane.lift=.009;
        }
#if SAO_SPATIAL_UI
        if(slider(id)){
            auto& rail=pane.rail;
            rail.half=lengthToEnd(pane);
            rail.x=(level(id)*2.-1.)*rail.half;
            rail.y=railOffset(id);
            rail.active=sliding && activeTrack==id;
            const double stretchAmount=id==74?std::abs(stretch):0.;
            rail.radius=(id==74?12.:10.5)*(rail.active?1.10:1.)/(1.+.12*stretchAmount);
            rail.flat=(rail.active?7.5:6.)+5.*stretchAmount;
        }
#else
        if(id==74 || id==39){
            auto& rail=pane.rail;
            rail.half=w*.5-32.;rail.y=12.;
            rail.x=((id==39?chart.zoom():s.kept.glass.amount())*2.-1.)*rail.half;
            rail.active=pointerOnRail && pointerTrack==id;
            rail.flat=pointerOnRail?7.5:5.5;rail.radius=pointerOnRail?11.:10.;
        }
#endif
    };
    if(page==Page::Start || page==Page::Hold || (s.mode==Entry::Starting&&s.elapsed-s.entered<.38)){
#if SAO_SPATIAL_UI
        if(s.arrival.enabled){
            // The same three glass controls stay anchored in the real room.
            const bool leaving=s.mode==Entry::Starting;
            const double alpha=leaving?1.-smooth((s.elapsed-s.entered)/.27):smooth(dt/.30);
            if(alpha>.015){
                add(2,800,502,555,94,47,alpha);
                add(3,800,609,299,82,41,alpha);
                if(!leaving)add(19,800,696,263,58,29,alpha);
            }
            return;
        }
#endif
        double f=page==Page::Start?smooth(dt/.51):page==Page::Hold?1.:1.-smooth((s.elapsed-s.entered)/.38);
        double y=402.+(1.-f)*6;
        add(1,800,y-111*f,99,99,49.5,f);
        add(2,800,y+7,178+428*f,115,57.5,f);
        add(3,800,y+8+117*f,104+205*f,84,42,f);
#if SAO_SPATIAL_UI
        if(page==Page::Start)add(19,800,y+9+205*f,248,47,23.5,f);
#endif
        return;
    }
#if SAO_SPATIAL_UI
    if(s.arrival.enabled && s.mode==Entry::Starting && !s.arrival.ready){
        add(87,800,579,396,62,31);
        return;
    }
#endif
    if(s.mode!=Entry::Field)return;
#if !SAO_SPATIAL_UI
    add(4,228,76,354,72,36);
    add(5,800,820,258,70,35);
#else
    placeSeed(s);
    if(page==Page::Hidden){
        add(5,800,814,78,70,20);
        if(combat){
            const double inward=s.dominant==right?1.:-1.;
            add(40+s.technique,800+inward*148.,814,178,70,12);
            add(20+s.magic,800+inward*339.,814,178,70,12);
        }
        if(settings.guide && !windows.any() && !controllerMove && gripGuide.step() && s.kept.fruit.handoffWindow<=0 &&
            !(s.chestReady() && !s.kept.chest.claimed && length(s.chestHandle()-s.head())<=2.03))
            add(88,800+(s.dominant==right?1.:-1.)*reach()*.28*ppm,613,582,94,47);
    }else{
        add(90,852,132,204,46,20);
        add(5,572,211,74,68,18);
    }
#endif
    // One curved sheet, one row of edge controls. The two independent
    // windows retain their own position while only the front one is drawn.
    if(windows.any()){
        const bool map=windows.map.open;
        const double x=map?LiveMap::cx:898.;
        add(map?57:58,x,432,590,562,40);
        const double titleWidth=windows.stacked?318.:482.;
        add(map?36:53,x-274.+titleWidth*.5,195,titleWidth,66,18);
        if(windows.stacked)add(map?92:93,x+125,195,150,60,25);
        add(map?54:56,x+245,195,62,62,31);
        if(map){
            add(32,LiveMap::cx,LiveMap::cy,2.*LiveMap::halfW,2.*LiveMap::halfH,24);
            add(37,x-239,660,62,62,31);add(39,x,660,394,70,20);add(38,x+239,660,62,62,31);
            add(59,x,767,510,76,38);
            for(int i=0;i<3;i++)add(33+i,x+(i-1)*162.,767,157,62,28);
        }else{
#if SAO_SPATIAL_UI
            add(101,x-131,664,228,60,18);
            add(102,x+117,664,244,60,18);
            const int rows=gmTab==0?5:gmTab==1?2:gmTab==2?1:0;
            for(int i=0;i<rows;i++){
                const double y=266.+i*66.;
                add(121+i,x-75,y,374,60,16);
                add(106+2*i,x+151,y,60,60,30);add(107+2*i,x+222,y,60,60,30);
            }
            if(gmTab==0)add(85,x,596,522,60,18);
            else if(gmTab==1){
                for(int i=0;i<4;i++)add(116+i,x,398+66*i,522,60,18);
            }else if(gmTab==2){
                add(126,x,410,530,76,18);add(120,x,527,390,64,20);
            }
#endif
            if(gmTab==3){
                add(50,x,282,532,76,20);
                add(51,x,436,535,218,24);
                add(52,x,589,488,66,22);
            }
#if SAO_SPATIAL_UI
            constexpr int tabs[]={103,104,105,49};
            add(91,x,767,528,76,38);
            for(int i=0;i<4;i++)add(tabs[i],x+(i-1.5)*128.,767,124,62,24);
#else
            add(91,x,767,186,76,38);
            add(49,x,767,166,62,24);
#endif
        }
    }
    if(page==Page::Hidden){
        if(inspectItems() && !windows.any()){
            double x=800.;
#if SAO_SPATIAL_UI
            x+=(s.dominant==right?1.:-1.)*reach()*.225*ppm;
#endif
            add(55,x,303,458,82,41);
        }
        if(s.chestReady() && !s.kept.chest.claimed && s.kept.chest.closing<0 && length(s.chestHandle()-s.head())<=2.03)add(8,800,715,232,59,29.5);
        if(s.kept.fruit.handoffWindow>0)add(9,800,688,345,54,27);
        return;
    }
#if SAO_SPATIAL_UI
    const double f=1.;
    auto reveal=[](double){return 1.;};
#else
    const double f=quiet?1.:smooth(dt/.29);
    auto reveal=[&](double x){return quiet?1.:smooth(x*1.4);};
#endif
    for(int i=0;i<4;i++){
        double k=reveal((dt-.04*i)/.34);
        add(10+i,800-226*k,450+(i-1.5)*91*k,68+9*k,68+9*k,34+4.5*k,k);
    }
    if(page==Page::Actions){
#if SAO_SPATIAL_UI
        add(30,785,767,217,61,30.5);
        add(31,1016,767,217,61,30.5);
        add(95,900,690,448,59,12,f);
        add(89,900,215,458,68,14,f);
#else
        add(30,702,716,192,63,31.5,f);add(31,911,716,192,63,31.5,f);
#endif
        for(int i=0;i<5;i++){
            double k=reveal((dt-.036*i)/.295);
#if SAO_SPATIAL_UI
            add(14+i,875+25*k,460+(i-2.)*78,446,68,12,k);
#else
            add(14+i,579+228*k,450+(i-2.)*88*k,110+206*k,69,34.5,k);
#endif
        }
    }else if(page==Page::Spells || page==Page::Arts){
        bool swords=page==Page::Arts;
        int n=swords?9:10,base=swords?40:20;
        add(6,574+327*f,209,180+355*f,71,35.5,f);
        for(int i=0;i<n;i++){
            double k=reveal((dt-.032*(i%5)-.081*(i/5))/.33);
            add(base+i,574+(i/5==0?179.:438.)*k,453+((i%5)-2)*81*k,69+173*k,69,34.5,k);
        }
    }else if(page==Page::Appearance){
#if SAO_SPATIAL_UI
        add(60,884,202,506,62,31);
        add(76,820,279,366,65,32.5);
        add(77,1048,279,62,62,31);
        add(78,1124,279,62,62,31);
        add(96,714,355,178,58,29);
        add(98,903,355,178,58,29);
        add(100,1067,355,128,58,29);
        for(int i=0;i<3;i++)add(61+i,703+172*i,436,158,66,33);
        add(64,875,530,506,95,47.5);
        for(int i=0;i<8;i++)add(65+i,651+i*64,619,54,54,27);
        add(73,667,trackY,67,67,33.5);
        add(74,trackX,trackY,326,90,45);
        add(75,1081,trackY,67,67,33.5);
#else
        add(60,574+310*f,212,152+354*f,76,38,f);
        for(int i=0;i<3;i++)add(61+i,574+(129+172*i)*f,328,64+94*f,70,35,f);
        add(64,574+301*f,439,134+372*f,113,43,f);
        for(int i=0;i<8;i++)add(65+i,574+(77+i*64)*f,551,54,54,27,f);
        add(73,574+86*f,648,67,67,33.5,f);
        add(74,574+301*f,648,130+196*f,67,33.5,f);
        add(75,574+516*f,648,67,67,33.5,f);
#endif
        for(int i=0;i<count;i++)if(panels[i].id==61+int(s.kept.glass.mode))panels[i].hot=.78;
    }else if(page==Page::Satchel){
#if SAO_SPATIAL_UI
        add(89,900,215,458,68,14,f);
        add(7,914,442.5,536,285,34,f);
        // The shadow is a temporary recall affordance, not an inventory slot.
        if(groundSword>0)add(94,groundStaff>0?792:914,622,214,56,28,f);
        if(groundStaff>0)add(97,groundSword>0?1038:914,622,214,56,28,f);
#else
        add(7,578+288*f,423,148+284*f,209,44,f);
#endif
    }
}
int Interface::locate(double x,double y)const{
    return locate(ArmWindows::Book,x,y);
}
int Interface::locate(Layer layer,double x,double y)const{
    for(int i=count-1;i>=0;--i){
        const auto& panel=panels[i];
        if(ArmWindows::layer(panel.id)!=layer || !interactive(panel))continue;
        auto tile=display(panel);
#if SAO_SPATIAL_UI
        if(slider(tile.id) && std::abs(y-tile.y-railOffset(tile.id))>23.)continue;
#else
        if((tile.id==74 || tile.id==39) && std::abs(y-tile.y-tile.rail.y)>18.)continue;
#endif
        if((control(tile.id) || tile.id==7) && tile.hit(x,y))return tile.id;
    }
    return -1;
}
int Interface::selectRay(V start,V dir)const{
    double closest=3.68;
    int result=-1;
    for(auto layer:{ArmWindows::Book,ArmWindows::Map,ArmWindows::GM}){
        V hit;
        if(!projectRay(layer,start,dir,hit))continue;
        const auto& host=frame(layer);
        const double distance=length(host.at(hit)-start);
        if(distance>=closest)continue;
        const double r=radiusFor(layer);
        const auto q=r>0.?arc::unwrap(hit,r):hit;
        const double x=800.+q.x*ArmWindows::pixels(layer),y=450.-q.z*ArmWindows::pixels(layer);
        int target=locate(layer,x,y);
#if SAO_SPATIAL_UI
        if(layer!=ArmWindows::Book || page==Page::Appearance){
            if(slider(target))target=-1;
            for(int k=0;k<count;k++){
                const auto& ink=panels[k];
                if(ArmWindows::layer(ink.id)!=layer || !slider(ink.id) || !interactive(ink))continue;
                const auto p=display(ink);
                if(std::abs(x-p.x)>p.w*.5+68 || std::abs(y-p.y)>p.h*.5+68)continue;
                V pixel;
                if(glass::railHit(ink,p,settings,host.local(start),host.r.local(dir),pixel)){
                    target=std::abs(pixel.y-ink.y-ink.rail.y)<=23.?ink.id:-1;
                    break;
                }
            }
        }
#endif
        if(target>=0){closest=distance;result=target;}
    }
    return result;
}
#if !SAO_SPATIAL_UI
bool Interface::pointerSlider(Command& cmd,V start,V ray,bool press,bool held){
    if(!held && !press){pointerOnRail=false;return false;}
    const int id=pointerOnRail?pointerTrack:selectRay(start,ray);
    if((!pointerOnRail && !press) || (id!=39 && id!=74))return false;
    const auto layer=ArmWindows::layer(id);
    V hit;
    if(!projectRay(layer,start,ray,hit))return false;
    const double x=800.+(layer!=ArmWindows::Book?arc::unwrap(hit,windows.radius):hit).x*ArmWindows::pixels(layer);
    pointerTrack=id;
    if(!std::isfinite(x))return false;
    for(int i=0;i<count;i++){
        const auto& p=panels[i];
        if(p.id!=id || !interactive(p) || p.rail.half<=0.)continue;
        if(id==39){chart.setZoom(.5+(x-p.x)/(2.*p.rail.half));pointerOnRail=held;return true;}
        cmd.parameter=sat(.5+(x-p.x)/(2.*p.rail.half));
        cmd.order=Order::TintValue;cmd.source=InputType::Desktop;pointerOnRail=held;
        return true;
    }
    pointerOnRail=false;return false;
}
#endif
int Interface::selectTip(V tip)const{
    if(!initialized)return -1;
    const auto layer=touchLayer(tip);
    const V q=unwrap(layer,tip);
    if(q.y<-.024 || q.y>.038)return -1;
    return locate(layer,800.+q.x*ArmWindows::pixels(layer),450.-q.z*ArmWindows::pixels(layer));
}
void Interface::changeFocus(int id,double now){
#if SAO_SPATIAL_UI
    if(now!=focusStamp || id<0 || highlight<0 || highlight!=lastFocus || id==lastFocus)highlight=control(id)?id:-1;
    focusStamp=now;
#else
    highlight=id;
#endif
    if(now-pressed>.24)down=-1;
}
bool Interface::accept(Command& cmd,int id,InputType type,double now){
    if(id<0 || (now-pressed<.18 && down==id))return false;
    bool visible=false;
    for(int k=0;k<count;k++)if(panels[k].id==id && interactive(panels[k]))visible=true;
    if(!visible)return false;
    if(id==3)cmd.order=page==Page::Hold?Order::Resume:Order::Enter;
    else if(id==5 && page!=Page::Actions)cmd.order=Order::Overview;
    else if(id==5||id==4||id==13)cmd.order=Order::Back;
    else if(id==10)cmd.order=Order::Spells;
    else if(id==11)cmd.order=Order::Arts;
    else if(id==12)cmd.order=Order::Satchel;
    else if(id==14)cmd.order=revive?Order::Resume:Order::Challenge;
    else if(id==15)cmd.order=Order::Palm;
    else if(id==16)cmd.order=Order::Swap;
    else if(id==17)cmd.order=Order::Appearance;
    else if(id==52 && (fruitStored || fruitHeld))cmd.order=Order::Satchel;
    else if(id==30 || id==52){locateApple=id==52;cmd.order=Order::Map;}
    else if(id==31){if(!windows.gm.open)gmTab=3;cmd.order=Order::GM;}
    else if(id==33)chart.nearMe();
    else if(id==34)chart.overview();
    else if(id==35)chart.next();
    else if(id==37 || id==38)chart.setZoom(chart.zoom()+(id==37?-.075:.075));
    else if(id==92)cmd.order=Order::GM;
    else if(id==93)cmd.order=Order::Map;
    else if(id==54)cmd.order=Order::CloseMap;
    else if(id==56)cmd.order=Order::CloseGM;
#if !SAO_SPATIAL_UI
    else if(id==49)gmTab=3;
    else if(id==50)deskContacts=!deskContacts;
#endif
    else if(id==100){if(!windows.gm.open)gmTab=0;cmd.order=Order::GM;}
    else if(id==101)cmd.order=Order::Appearance;
    else if(id==18)cmd.order=Order::Leave;
    else if(id==61)cmd.order=Order::ClearGlass;
    else if(id==62)cmd.order=Order::AdaptiveGlass;
    else if(id==63)cmd.order=Order::TintGlass;
    else if(id>=65 && id<=72){cmd.order=Order::Hue;cmd.parameter=(id-65)/8.;}
    else if(id==73 || id==75){cmd.order=Order::TintStep;cmd.parameter=id==73?-.075:.075;}
    else if(id==8)cmd.order=Order::Open;
    else if(id>=20 && id<30){cmd.book=Tool::Spell;cmd.choose=id-20;}
    else if(id>=40 && id<49){cmd.book=Tool::Sword;cmd.choose=id-40;}
    else return false;
    cmd.source=type;pressed=now;down=id;return true;
}
} // namespace ain::play
