// Only the disposable Mac rehearsal build defines SAO_UI_REHEARSAL.
// Pose samples and commands go through the normal session. A capture can
// restart at any frame by replaying every earlier input, including cancels.
UTexture2D* MenuPanel=nullptr;
FSpatialPane Book,Life,Foe;
field::xr::Pocket Bag;
field::xr::Loadout Kit;
field::xr::Orbit Orbit;
int Processed=-1;
bool MeasureUI=false,AtlasTake=false;
double PrintMs=0.;
int PagePaints=0,CellPaints=0,StatusPaints=0,MenuMeshes=0;
uint64 InkBytes=0;
double Facing=0.;
bool Escaped=false;
field::Pose SlotAnchor{};
int PreviewRole=0;
void MenuInput(FFieldRuntime& L,int n){
    using namespace ain::play;
    auto& s=L.Game;auto& ui=L.UI;
    if(!n){
        FParse::Value(FCommandLine::Get(),TEXT("SAORole="),PreviewRole);
        PreviewRole=FMath::Clamp(PreviewRole,0,1);
        s.tryWardrobe=true;s.clothing.layer=ain::wear::Layer::Cloth;
        if(FParse::Param(FCommandLine::Get(),TEXT("SAOPlate")))s.clothing.layer=ain::wear::Layer::Plate;
        s.mode=Entry::Field;s.page=Page::Hidden;s.arrival.enabled=true;
        s.kept.fruit.stowed=true;s.kept.fruit.settled=true;
        s.kept.fruit.bites=1;s.kept.fruit.cuts[0]={.031,-.026,.019};
        s.kept.ore=2;s.kept.coins=27;
        s.player.yaw=0.;s.player.pitch=-.12;
        ui={};ui.settings.guide=false;ui.draw(s);
    }
    constexpr double dt=1./30.;
    Command c;c.physical=true;c.source=InputType::Replay;
    c.look=true;c.pitch=-.14;c.yaw=Facing;
    ui.beginInput();ui.changeFocus(-1,s.elapsed);
    auto point=[&](int id,bool down=false){
        const auto* p=ui.panel(id);
        if(!p || !ui.interactive(*p))return false;
        const auto tile=ui.display(*p);
        const auto at=ui.position(id,tile.x,tile.y+tile.rail.y);
        const auto hit=ui.selectRay(s.head(),unit(at-s.head()));
        if(hit!=id)return false;
        ui.changeFocus(hit,s.elapsed);
        if(down)ui.hold(hit);
        return true;
    };
    auto tap=[&](int id,int at){
        if(n<at-13 || n>at)return;
        const bool hit=point(id,n>=at-3);
        if(n!=at)return;
        const bool sent=hit && (ui.adjust(id) || ui.accept(c,id,InputType::Replay,s.elapsed));
        UE_LOG(LogTemp,Display,TEXT("SAO_TAKE frame=%d press=%d accepted=%d"),n,id,int(sent));
    };
    // Supply joint observations from the character rig to the same hand
    // skinning path used by the headset. Never issue extra test meshes.
    L.Tracking.begin();
    auto observe=[&](Finger& hand,double reach,double curl,int side=right){
        using Rig=ain::people::Cast;
        const double mirror=side==right?1.:-1.;
        const auto& rig=L.People->Cast.handRig(PreviewRole,side);
        const double turnHand=AtlasTake?smooth((n-710)/44.)-smooth((n-782)/32.):0.;
        const auto dir=unit(ain::V{(-.27-.34*turnHand)*mirror,.87,AtlasTake?-.18+.52*turnHand:.15});
        const auto palm=unit(ain::V{(-.55+.12*turnHand)*mirror,-.06-.61*turnHand,.84});
        auto joints=rig.script(handrig::Pose::Pinch,{},Rig::source(dir),Rig::source(palm),float(curl));
        const auto pinch=Rig::game((joints[4]+joints[8])*.5f);
        const auto target=hand.grasp.p+ain::V{.09*mirror,-.13,-.36}*(1.-reach);
        const double scale=PreviewRole?1.19:1.15;
        ain::hands::Landmarks samples{};
        for(int k=0;k<21;k++)samples[k]=target+(Rig::game(joints[k])-pinch)*scale;
        L.Tracking.sample(s,c,side,samples,s.head(),n/30.,true,Bag.owner==side || s.kept.fruit.hand==side);
        hand=L.Tracking.observed[side];
    };
    if(AtlasTake){
        if(!n){
            s.page=Page::Actions;s.equipped=Tool::Palm;s.kept.fruit=Apple{};
            ui={};ui.settings.guide=false;ui.draw(s);
        }
        tap(30,32);
        if(n==74 || n==75){
            const auto marker=ui.chart.pin(LiveMap::Fruit);
            const auto at=ui.position(32,LiveMap::cx+marker.x,LiveMap::cy+marker.y);
            ain::V uv;
            if(n==74 && ui.mapRay(s.head(),unit(at-s.head()),uv))ui.mapGrab(right,uv);
            if(n==75)ui.mapRelease();
        }
        if(n>=97 && n<126)c.bodyStep=Y*(.11/29.);
        tap(34,142);tap(33,206);
        if(n>=222 && n<254){
            if(n==222)ui.beginSlider(right,0,39);
            const auto& rail=*ui.panel(39);
            const double fraction=.899-.17*smooth((n-222)/16.)+.21*smooth((n-238)/15.);
            ui.slideX(c,rail.x+(2.*fraction-1.)*rail.rail.half);
        }
        if(n==254)ui.endMove();
        if(n==258)ui.mapGrab(right,{});
        if(n>=259 && n<278)ui.chart.pan({71.*smooth((n-259)/18.),-29.*smooth((n-259)/18.),0});
        if(n==278)ui.mapRelease();
        auto moveWindow=[&](int id,int side,int first,int last,double angle,double lift){
            if(n<first || n>last)return;
            const auto& pane=*ui.panel(id);
            const auto at=ui.position(id,pane.x,pane.y,.004)-ui.windows.base;
            if(n==first){
                const int target=ui.selectTip(at+ui.windows.base);
                if(target==id)ui.beginMove(side,at,0,target);
            }
            if(!ui.moving(side))return;
            const double k=smooth((n-first)/double(last-first))-smooth((n-first-1)/double(last-first));
            ui.hold(id);ui.moveTo(turn(at,k*angle)+Z*(lift*k));
            if(n==last){
                ui.endMove();
                UE_LOG(LogTemp,Display,TEXT("SAO_DRAG id=%d map_angle=%.3f gm_angle=%.3f map_height=%.3f gm_height=%.3f"),
                    id,ui.windows.map.yaw,ui.windows.gm.yaw,ui.windows.map.height,ui.windows.gm.height);
            }
        };
        moveWindow(36,left,284,314,-.25,-.020);
        tap(5,334);tap(31,362);tap(50,394);
        moveWindow(53,right,409,440,.33,-.012);
        tap(52,462);tap(54,506);tap(56,542);
        if(n==551 && FParse::Param(FCommandLine::Get(),TEXT("SAOClearHands")))ui.settings.contacts=false;
        if(n>=551 && n<586)c.bodyStep=ain::V{.173,.166,0}/35.;
        if(n>=560 && n<=864){
            const auto p=tray+Z*appleRadius;
            // Approach open, withdraw, then pinch before contact. The item
            // must follow the normal collision and ownership transitions.
            const double first=smooth((n-586)/34.)-smooth((n-639)/22.);
            const double second=smooth((n-676)/32.)-smooth((n-825)/22.);
            const double height=smooth((n-714)/43.)-smooth((n-786)/31.);
            const double range=.195-.15*(first+second);
            Finger hand;
            hand.grasp.p=p-Y*range+ain::V{-.167,-.084,.264}*height;
            const double curl=smooth((n-661)/9.)-smooth((n-821)/6.);
            const double reach=smooth((n-560)/24.)*(1.-smooth((n-845)/19.));
            observe(hand,reach,curl);
        }
        if(n>=874){
            for(int j:{left,right}){
                Finger h;h.grasp.p=s.head()+ain::V{j?.224:-.224,.303,-.40};
                observe(h,smooth((n-874)/30.),.15,j);
            }
        }
        s.advance(L.Base,c,dt);
        ui.draw(s);Bag.sync(ui,s);Orbit.update(s.head(),0,dt,false);
        if(n==75 || n==142 || n==315 || n==396 || n==464 || n==620 || n==670 || n==708 || n==757 || n==828)
            UE_LOG(LogTemp,Display,TEXT("SAO_MAP frame=%d windows=%d target=%d GM=%d touch=%d pinch=%d owner=%d stage=%d z_mm=%.1f"),
               n,int(s.mapOpen)+2*int(s.gmOpen),ui.chart.selected,int(ui.inspectItems()),int(s.contactReport.touching),
               int(c.palms[right].held),s.kept.fruit.hand,int(s.contactReport.stage),s.kept.fruit.pose.p.z*1000.);
        return;
    }
    tap(5,45);tap(10,156);
    if(n>=75 && n<135)point(10+((n-75)/20));
    if(n>=180 && n<410)point(20+(n-180)/23);
    tap(11,442);
    if(n>=470 && n<668)point(40+(n-470)/22);
    tap(12,690);tap(11,705);tap(10,720);tap(12,740);
    // One cancelled apple, one transfer and return, an ore and a pouch.
    auto item=[&](int id,int at,int press,int end,int back,double stroke){
        if(n<at || n>back+10)return;
        if(n==at)SlotAnchor=ui.plane;
        const auto centre=xr::Pocket::centre(SlotAnchor,id);
        const auto out=unit(s.head()-centre);
        const bool committed=end<back-10;
        const double distance=stroke*smooth(double(n-press)/(end-press));
        const double beyond=smooth(double(n-end)/13.);
        const double returnToSlot=committed?smooth((n-back+29.)/28.):0.;
        const double d=distance*(1.-returnToSlot);
        Finger hand;
        const double show=beyond*(1.-returnToSlot);
        hand.grasp.p=centre+out*d+(X*(.037-id*.025)+Z*.023)*show;
        observe(hand,smooth((n-at)/12.)*(1.-smooth((n-back)/10.)),
                     smooth((n-press+7.)/6.)*(1.-smooth((n-back+5.)/6.)));
        const int j=right;
        const auto event=L.Tracking.events[j];
        if(Bag.process(s,ui,j,hand,event==ain::hands::Action::Press,event==ain::hands::Action::Release) &&
           s.kept.fruit.hand!=j)c.palms[j]={};
        if(n==press || n==end || n==back)UE_LOG(LogTemp,Display,
            TEXT("SAO_TAKE frame=%d slot=%d progress=%.3f owner=%d held=%d fruit=%d stored=%d count=%d"),
            n,id,Bag.progress,Bag.owner,Bag.held,s.kept.fruit.hand,int(s.kept.fruit.stowed),Bag.count(s,id));
    };
    item(0,768,792,824,830,.065);
    item(0,842,858,892,986,.098);
    if(n==935 || n==1090)c.order=Order::Satchel;
    item(1,1000,1017,1051,1135,.098);
    item(2,1143,1159,1184,1189,.070);
    tap(5,1210);tap(17,1245);
    tap(65,1283);tap(69,1309);tap(71,1333);
    if(n>=1350 && n<1431){
        if(n==1350)ui.beginSlider(right,0,74);
        const double f=.412+.52*smooth((n-1350)/34.)-.74*smooth((n-1388)/40.);
        ui.slideX(c,ui.trackX+(2.*f-1.)*ui.travel);ui.hold(74);
    }
    if(n==1431)ui.endMove();
    tap(100,1450);tap(107,1488);tap(104,1513);tap(105,1546);tap(101,1578);tap(61,1602);
    tap(13,1622);
    if(n==1626)c.order=Order::Overview;
    tap(13,1662);tap(56,1677);
    if(n>=1680 && n<1875){
        ui.settings.guide=true;
        FingerGrip fingers;fingers.tracked=n>=1698;fingers.loose=n>=1725 && n<1817;
        const double forward=smooth((n-1758)/18.)-smooth((n-1798)/18.);
        const double steer=smooth((n-1771)/24.);
        fingers.centre=s.feet()+turn({-.21-.058*steer,.37+.068*forward,1.13},Facing);
        const auto step=Kit.stick.sample(fingers,s.feet(),left,s.elapsed,Facing,true,false,{},false,true);
        Kit.fingers=fingers;c.bodyStep=step.velocity*dt;
        Facing+=step.yawDelta;c.yaw=Facing;
        Kit.stick.rotateReference({},step.yawDelta);
    }
    if(n==1875){ui.settings.guide=false;c.order=Order::Challenge;}
    if(n==1899 || n==2080){
        const bool accepted=Kit.lockAt(s,s.head(),s.sim.boar.p+Z*.64-s.head(),true);
        UE_LOG(LogTemp,Display,TEXT("SAO_TAKE frame=%d lock=%d accepted=%d"),n,int(Kit.locked),int(accepted));
    }
    if(n==1880)c.order=Order::Arts;
    if(n>=1916 && n<2004)point(41);
    if(n==2010)c.order=Order::Back;
    if(n==2000)UE_LOG(LogTemp,Display,TEXT("SAO_TAKE after_dodge=%d hp=%.2f page=%d"),int(Escaped),s.sim.health,int(s.page));
    if(!Escaped && s.sim.boar.phase==Phase::Tell && n>=1905 && ui.ready(41)){
        c.roll=9;c.rollDirection=X;Escaped=true;
        UE_LOG(LogTemp,Display,TEXT("SAO_TAKE frame=%d dodge=1 page=%d ready=%d"),n,int(s.page),int(ui.ready(41)));
    }
    s.advance(L.Base,c,dt);
    if(n>=1680 && n<1875)ui.gripGuide.sample(left,s.elapsed,Kit.fingers,Kit.stick,s.voluntaryTravel);
    ui.lockedTarget=Kit.locked;ui.draw(s);Bag.sync(ui,s);
    Orbit.update(s.head(),Facing,dt,false);
}
bool MenuFrame(FFieldRuntime& L,UProceduralMeshComponent* window,field::Model& live,int n,
               ain::V& eye,ain::V& target,double& fov){
    using namespace ain::play;
    if(!MenuPanel || Rate!=30)return false;
    if(!Book.Mesh){
        AtlasTake=FParse::Param(FCommandLine::Get(),TEXT("SAOAtlasTake"));
        Book.Mesh=window;Book.Pixels=MenuPanel;
        auto* mat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Runtime/M_Glass.M_Glass"));
        InitPane(window->GetOwner(),mat,Life,ain::display::HealthGlassWidth,ain::display::HealthGlassHeight);
        InitPane(window->GetOwner(),mat,Foe,ain::display::HealthGlassWidth,ain::display::HealthGlassHeight);
    }
    while(Processed<n)MenuInput(L,++Processed);
    auto& ui=L.UI;auto& s=L.Game;
    PagePaints=CellPaints=StatusPaints=MenuMeshes=0;InkBytes=0;
    const auto startPaint=FPlatformTime::Seconds();
    const auto key=glass::geometryKey(ui);
    MenuMeshes=Book.GeometryKey!=key;
    MenuGlass(Book,ui,key);
    L.Print.update(ui,s,MenuPanel->GetSizeX(),MenuPanel->GetSizeY(),false,[&](InkArea area){
        if(area.whole())++PagePaints;else ++CellPaints;
        InkBytes+=uint64(area.w)*area.h*4;
        ReplaceInk(MenuPanel,ui,s,area);
    });
    PrintMs=(FPlatformTime::Seconds()-startPaint)*1000.;
    objects(live,s,false);boar(live,s);
    Bag.draw(live,s,ui);
    if(ui.inspectItems()){ContactInk probe{live,s.head()};probe.shape(s);probe.mesh(L.Base);}
    if(!L.People->FirstView(s,PreviewRole,Facing,L.Tracking.observed,Bag.fruitContact(s)))return false;
    if(n==620 || n==708 || n==757 || n==933){
        const auto& avatar=L.People->Wearer;
        UE_LOG(LogTemp,Display,TEXT("SAO_WEARER role=%d body=%d hands=%d observed=%d/%d"),
            PreviewRole,int(avatar.player.parts[ain::people::Fabric].vertices.size()),
            int(avatar.player.parts[ain::people::Hands].vertices.size()),int(avatar.hands[0]),int(avatar.hands[1]));
    }
    if(!s.kept.fruit.stowed || Bag.visible.index==0){
        Apple apple=s.kept.fruit;
        if(Bag.visible.index==0)apple.pose=Bag.visible.pose;
        const double scale=Bag.visible.index==0?Bag.visible.scale:1.;
        apple.pose.r={apple.pose.r.x*scale,apple.pose.r.y*scale,apple.pose.r.z*scale};
        appleMesh(live,apple);
    }
    ain::display::GlassStatus data;
    data.characterLevel=s.characterLevel;data.maxHP=100;data.hp=int(std::round(s.sim.health));
    auto status=[&](FSpatialPane& pane){
        const auto revision=uint64(data.hp)*512+data.effects+(data.targeted?256:0);
        if(pane.Signature==revision)return;
        std::vector<uint8_t> pixels;paintStatus(data,false,pixels);
        UpdateSurface(pane.Pixels,pixels);pane.Signature=revision;++StatusPaints;
    };
    status(Life);
    const double radius=xr::Orbit::lifeRadius(.66),span=radius*xr::Orbit::lifeAngle;
    ::Surface(Life,Orbit.meter(s.head(),radius),radius,span,span*ain::display::HealthGlassHeight/ain::display::HealthGlassWidth);
    const auto& b=s.sim.boar;
    if(b.active()){
        data.enemy=true;data.targeted=Kit.locked;data.hp=int(std::round(b.hp));status(Foe);
        PlaceEnemyMeter(Foe,b,s.head());
        if(Kit.locked){
            const double settle=ui.warning || ui.reduced()?1.:smooth((s.elapsed-Kit.lastLock)/.195);
            live.band(b.p+Z*1.30,X,Y,.16+.037*(1.-settle),.011,shade(dye::Dew,.74),32);
        }
    }else Foe.Mesh->SetVisibility(false);
    // The recording operator leans twice so the real depth can be judged.
    // These camera marks have no counterpart in the player's headset.
    if(AtlasTake){
        const double aim=smooth((n-543)/44.);
        const double following=smooth((n-348)/21.)-smooth((n-427)/20.)+smooth((n-452)/26.)-smooth((n-506)/20.);
        const double leftLook=smooth((n-32)/27.)-smooth((n-314)/27.);
        const double showGM=smooth((n-505)/22.)-smooth((n-541)/46.);
        const auto down=smooth((n-850)/62.);
        eye=s.head();
        const auto inspect=unit(ain::V{.022-.086*leftLook-.117*following+.012*showGM,.48,-.051});
        const auto close=unit(ain::V{.205,.48,-.389});
        target=eye+inspect*(1.-aim)+(close*(1.-down)+forward(0.,-1.40)*down)*aim;
        fov=98.+4.*aim;
        return true;
    }
    const double opening=smooth((n-40)/23.);
    const double lift=smooth((n-1830)/45.);
    const double lean=.102*(smooth((n-250)/57.)-smooth((n-357)/49.))
                    -.112*(smooth((n-1060)/50.)-smooth((n-1145)/58.));
    eye=s.head()+X*lean;
    const auto middle=s.head()+turn({.034*opening-.085*(1.-opening),.48,-.044-.159*(1.-opening)},Facing);
    target=middle+(s.head()+heading(Facing)*.48-Z*.045-middle)*lift;
    fov=95.+7.*smooth((n-1655)/25.)+2.*lift;
    return true;
}
