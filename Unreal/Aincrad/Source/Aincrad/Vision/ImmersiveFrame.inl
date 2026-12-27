// Vision-only draw lists. The viewport keeps its existing opaque context even
// if an input sample is rejected. Heavy meshes have independent refresh rates.
void PersistMovement(FFieldRuntime& L){
    auto& V=L.Vision;auto& S=L.Game;
    if(!S.hasTracking || S.mode!=field::Entry::Field)return;
    if(ain::length(S.player.foot-V.LastFoot)>.0001){V.MovedAt=S.elapsed;V.LastFoot=S.player.foot;}
    double moved=ain::length(S.player.foot-V.LastSaved);
    if(moved>.009 && (moved>.72 || S.elapsed-V.MovedAt>.28 || S.elapsed-V.LastRecorded>1.4))V.Dirty=true;
}
void ComposeVision(FFieldRuntime& L,UProceduralMeshComponent* Held,UDirectionalLightComponent* Sun){
    using namespace ain::play;
    auto& V=L.Vision;auto& S=L.Game;auto& UI=L.UI;auto& Control=V.Controls;
    const double started=FPlatformTime::Seconds();
    const bool InGame=S.mode==Entry::Field;
    const bool ShowWorld=V.SawScene;
    if(L.People){
        if(InGame)L.People->Populate(S);else L.People->HideAll();
        if(!V.Kit.bodyVisible || !S.bodyMove || !InGame)L.People->Figures[0].Hide();
        if(InGame && !V.Kit.bodyVisible && V.Problem==EFieldHint::Clear)
            L.People->FirstView(S,L.HeroVariant,Control.orbit.initialized?Control.orbit.yaw:S.player.yaw,L.Tracking.observed,V.Bag.fruitContact(S));
        else L.People->HidePlayer();
    }
    const bool roleHands=InGame && L.People && (L.People->BodyShown || V.Kit.bodyVisible);
    if(roleHands!=V.UsingAvatar){
        V.UsingAvatar=roleHands;
        field::playerHandsVisible(roleHands);
        UE_LOG(LogTemp,Display,TEXT("SAO_FIRST_PERSON present=%d role=%d layer=%d"),
            int(roleHands),L.HeroVariant,int(S.clothing.layer));
    }
    const bool Loading=ShowWorld && S.mode==Entry::Starting;
    if(S.arrival.enabled && L.Dressing){
        const auto& entry=S.arrival;
        if(Loading && L.Dressing->HoloGrid){
            L.Dressing->EntryWave(entry,true);
        }else if(L.Dressing->bWaveActive){
            L.Dressing->EntryWave(entry,false);
        }
    }
    if(!Control.orbit.initialized)Control.orbit.update(S.head()-S.headOffset,S.player.yaw,0,S.dominant==0);
    V.Night->SetVisibility(!ShowWorld);V.Sky->SetVisibility(ShowWorld);
    if(ain::length(S.feet()-V.LastEye)>82.){
        V.Sky->SetWorldLocation(FieldCM(S.feet()));V.LastEye=S.feet();
    }
    const auto& Weather=S.sim.weather;
    if(L.Dressing && L.Dressing->Sky){
        L.Dressing->WeatherSky(S,S.head());
    }else if(ShowWorld && Weather.active && Weather.t<55.){
        if(!V.SkyLoad)V.SkyLoad=UAssetManager::GetStreamableManager().RequestAsyncLoad(
            FSoftObjectPath(TEXT("/Game/Runtime/M_StormSky.M_StormSky")));
        if(!V.StormSky && Weather.shade()>0 && V.SkyLoad && V.SkyLoad->HasLoadCompleted()){
            if(auto* Mat=V.SkyLoad->GetLoadedAsset<UMaterialInterface>()){
                V.ClearSky.Reset(V.Sky->GetMaterial(0));
                V.StormSky=UMaterialInstanceDynamic::Create(Mat,V.Sky);
                V.Sky->SetMaterial(0,V.StormSky);
                V.SkyReadyAt=S.elapsed;
            }
        }
        if(V.StormSky){
            const auto Frame=storm::sample(Weather,S.head());
            const auto Offset=S.head()-storm::cloudCentre(S);
            const auto Fade=smooth((S.elapsed-V.SkyReadyAt)/.75);
            V.StormSky->SetVectorParameterValue(TEXT("LocalEye"),FLinearColor(Offset.x,Offset.y,Offset.z));
            V.StormSky->SetVectorParameterValue(TEXT("Weather"),FLinearColor(Frame.cloud*Fade,Frame.rain,Frame.flash));
            V.StormSky->SetScalarParameterValue(TEXT("PhaseSec"),float(Weather.t));
        }
    }else{
        if(V.StormSky){
            V.Sky->SetMaterial(0,V.ClearSky.Get());
            V.StormSky=nullptr;
            V.ClearSky.Reset();
        }
        V.SkyLoad.Reset();
    }
    const bool waiting=Loading && !S.arrival.enabled && S.elapsed-S.entered<.74;
    ShowHint(L,V.Problem!=EFieldHint::Clear?V.Problem:(waiting?EFieldHint::Preparing:EFieldHint::Clear));
    if(S.arrival.enabled && V.Problem==EFieldHint::Clear)V.Grid->SetVisibility(false);
    if(Loading && !S.arrival.enabled){
        double t=smooth((S.elapsed-S.entered)/.69);
        V.Grid->SetWorldScale3D({1.+3.4*t,1.+3.4*t,1.});
    }else if(!V.Grid->GetComponentScale().Equals(FVector::OneVector))V.Grid->SetWorldScale3D(FVector::OneVector);
#if !UE_BUILD_SHIPPING
    double sectionStart=FPlatformTime::Seconds();
    auto measure=[&](int i){
        double now=FPlatformTime::Seconds();
        V.CostBuckets[i]+=(now-sectionStart)*1000;
        sectionStart=now;
    };
#else
    auto measure=[](int){};
#endif
    const double nearDistance=ain::length(S.feet());
    const bool Local=ShowWorld && nearDistance<58.;
    if(Local){
        bool dynamic=false;
        for(const auto& Block:S.sim.blocks)if(Block.free&&!Block.resting){dynamic=true;break;}
        for(const auto& Log:S.sim.logs)if(Log.falling&&!Log.settled)dynamic=true;
        dynamic|=(S.chestReady()&&(S.kept.chest.closing>=0 || S.kept.worldTime-S.kept.chest.opened<.85 ||
                  S.kept.worldTime-S.kept.chest.stoneAt<.5 || S.kept.worldTime-S.kept.chest.coinsAt<.62));
        if(V.PropsRevision!=S.kept.revision || S.elapsed>=V.PropAt){
            field::Model props;objects(props,S,false);UpdateModel(V.Props,props);
            V.PropsRevision=S.kept.revision;
            V.PropAt=S.elapsed+(dynamic?.026:S.attack.index>=0||!S.sim.bolts.empty()?.067:.29);
        }
        V.Props->SetVisibility(true);
        measure(0);
        const auto& pig=S.sim.boar;
        double distance=ain::length(pig.p-S.feet());
        bool inView=distance<2.1 || dot(unit(pig.p+Z*.61-S.head()),S.aim())>-.38;
        if(distance<32. && inView && (pig.phase!=Phase::Down||pig.timer<1.25)){
            // One immutable pose in flight. No UObject or live simulation on the worker.
            if(V.PendingBoar.IsValid() && V.PendingBoar.IsReady()){
                auto section=V.PendingBoar.Consume();
                if(!V.DiscardBoar){
                    V.Animal->SetVisibility(!section.ProcIndexBuffer.IsEmpty());
                    if(!section.ProcIndexBuffer.IsEmpty())Complete(V.Animal,section);
                }
            }
            if(S.elapsed>=V.BoarAt && !V.PendingBoar.IsValid()){
                V.DiscardBoar=false;
                V.PendingBoar=Async(EAsyncExecution::ThreadPool,[pig,now=S.sim.now,eye=S.head()]{
                    field::Model animal;boarPose(animal,pig,now,eye);
                    return ModelSection(animal);
                });
                V.BoarAt=S.elapsed+((pig.towed || pig.flight>0)?.015:pig.phase==Phase::Graze && pig.reaction<=0?(distance>5.?.062:.038):
                    (distance>12.?.044:.021));
            }
        }else {V.Animal->SetVisibility(false);V.DiscardBoar=true;V.BoarAt=0;}
    }else{
        V.DiscardBoar=true;V.Animal->SetVisibility(false);V.Props->SetVisibility(false);V.BoarAt=0;V.PropAt=0;
    }
    measure(1);
    // The fruit travels independently of the home sector. Its shape changes
    // only on a bite. Position changes require a component transform alone.
    const auto& apple=S.kept.fruit;
    const bool lifted=V.Bag.visible.index==0;
    const auto& fruitPose=lifted?V.Bag.visible.pose:apple.pose;
    bool showApple=ShowWorld && (lifted || (!apple.stowed && (apple.hand>=0 || ain::length(apple.pose.p-S.head())<23.)));
    V.Fruit->SetVisibility(showApple);
    if(showApple){
        if(V.LastBites!=apple.bites){
            Apple localApple=apple;localApple.pose={};
            field::Model fruit;appleMesh(fruit,localApple);UpdateModel(V.Fruit,fruit);
            V.LastBites=apple.bites;
        }
        const auto& R=fruitPose.r;
        V.Fruit->SetWorldScale3D(FVector(lifted?V.Bag.visible.scale:1.));
        V.Fruit->SetWorldLocationAndRotation(FieldCM(fruitPose.p),
            FRotationMatrix::MakeFromXY(FieldCM(R.y),FieldCM(R.x)).ToQuat());
    }
    if(InGame)V.Flowers.sync(S,[&](int i,const field::Model& m){
#if !UE_BUILD_SHIPPING
        ++V.FlowerChanges;
#endif
        if(V.Flowers.visible[i])UpdateModel(V.FlowerMesh[i],m);
        else V.FlowerMesh[i]->ClearMeshSection(0);
    });
    if(InGame)V.Scorch.sync(S,[&](int i,const field::Model& marks){
        auto*& mesh=V.ScorchMesh[i];
        if(!mesh)mesh=FieldMesh(Held->GetOwner(),Held->GetMaterial(0));
        UpdateModel(mesh,marks);
    });
    for(int i=0;i<decltype(V.Flowers)::count;++i){
        V.FlowerMesh[i]->SetVisibility(InGame&&V.Flowers.visible[i]);
        if(V.ScorchMesh[i])V.ScorchMesh[i]->SetVisibility(InGame&&V.Scorch.visible[i]);
    }
    measure(2);
    if(L.Dressing){
        if(InGame)L.Dressing->Flame.Draw(S,S.head(),false);
        else L.Dressing->Flame.Hide();
    }
    if(InGame){
        field::Model Gear;Gear.volumetric=L.Dressing && L.Dressing->Flame.Ready();
        auto& kit=V.Kit;
        if(kit.bodyVisible && S.bodyMove && S.bodySpan>.0){
            V.HideRigid();
            if(L.People){
                using Move=ain::people::Motion;
                const int k=S.bodyMove;
                const auto style=k==11?Move::Recoil:k>=8?Move::Roll:Move::Slash;
                auto& actor=L.People->Figures[0];
                const double yaw=S.bodyYaw+(k==8?-.5:k==9?.5:0.)*ain::pi;
                if(!actor.Visible || S.elapsed>=actor.Next){
                    auto& suit=actor.State.wardrobe;
                    suit.enabled=S.tryWardrobe;
                    suit.kit=S.clothing;
                    suit.floorZ=S.feet().z;
                    suit.wind=S.sim.weather.cloudDirection*(S.sim.weather.shade()*4.1);
                    suit.rain=S.sim.weather.rain();
                    const auto tool=kit.active().owned()?S.equipped:Tool::Palm;
                    const unsigned take=k==8?53:k==9?54:k==12?55:k==10?10:k==11?11:8;
                    const double progress=sat(S.bodyAge/S.bodySpan);
                    const ain::V attention=S.sim.boar.p+Z*.64;
                    if(L.People->LoadedRole!=L.HeroVariant ||
                       !L.People->Cast.player(actor.State,L.People->Player,take,progress,S.feet(),S.player.yaw,
                                             S.sim.now,false,tool,S.dominant,kit.locked?&attention:nullptr)){
                        if(style==Move::Roll)
                            L.People->Cast.evaluateRoll(actor.State,progress,S.feet(),yaw,S.player.yaw,L.HeroVariant,
                                S.sim.now,false,tool,S.dominant);
                        else L.People->Cast.evaluate(actor.State,style,progress,S.feet(),yaw,L.HeroVariant,S.sim.now,
                            false,tool,S.dominant);
                    }
                    L.People->Show(0,L.HeroVariant);actor.Next=S.elapsed+(style==Move::Roll?0.:.021);
                }
                actor.State.prop.form=kit.sword.form;
                drawWeapon(Gear,actor.State.prop,dye::Inlay);
                ain::people::SwordHarness straps(actor.State.pose,int(S.clothing.layer));
                straps.draw(Gear,kit.sword);straps.draw(Gear,kit.second);
            }else{
                avatar::draw(Gear,S.feet(),S.bodyYaw,S.bodyMove,sat(S.bodyAge/S.bodySpan),
                    ain::length(flat(S.feet()-S.bodyStart)),kit.active().owned()?S.equipped:Tool::Palm,S.dominant,
                    S.sim.now,S.sim.boar.phase==Phase::Down?.52:0.,
                    ain::length(flat(S.feet()-S.bodyStart))/std::max(.1,S.bodyAge));
            }
        }else{
            // FieldCM swaps X/Y. A single rigid transform carries the grip,
            // wrap, guard and blade together, with stable object-space texture UVs.
            auto rigid=[&](int slot,int variant,Pose pose){
                auto*& mesh=V.Rigid[slot];
                if(!mesh)mesh=FieldMesh(Held->GetOwner(),Held->GetMaterial(0));
                if(V.Variant[slot]!=variant){
                    Model local;
                    if(slot==2)drawShield(local,{},{},variant!=0);
                    else if(slot==3){
                        Weapon wand;wand.tool=Tool::Spell;
                        field::smith::StarStaff(local,wand).wood();
                    }else{
                        Weapon blade;blade.tool=Tool::Sword;
                        blade.form=static_cast<BladeForm>(variant>>1);
                        blade.state=(variant&1)?Weapon::State::Sheathed:Weapon::State::Gripped;
                        drawWeapon(local,blade);
                    }
                    UpdateModel(mesh,local);V.Variant[slot]=variant;
                }
                mesh->SetWorldLocationAndRotation(FieldCM(pose.p),
                    FRotationMatrix::MakeFromXY(FieldCM(pose.r.y),FieldCM(pose.r.x)).ToQuat());
                mesh->SetVisibility(true);
            };
            auto sword=[&](int slot,const Weapon& w){
                if(!w.visible() || w.state==Weapon::State::Lost){
                    if(V.Rigid[slot])V.Rigid[slot]->SetVisibility(false);
                    return;
                }
                rigid(slot,2*int(w.form)+int(w.onBack()),{w.center,{w.across,cross(w.axis,w.across),w.axis}});
                const double fill=slot==0 && S.attack.tool==Tool::Sword && S.attack.casting?
                    sat(S.attack.charge/1.14):0.;
                drawWeapon(Gear,w,dye::Inlay,fill,true);
            };
            sword(0,kit.sword);sword(1,kit.second);
            constexpr int colors[]={dye::Orange,dye::Ice,dye::Dew,dye::Green,dye::Heat,dye::Indigo,dye::Glacier,dye::Gold,dye::Flare,dye::Blue};
            if(kit.staff.visible() && kit.staff.state!=Weapon::State::Lost){
                auto& wand=kit.staff;
                rigid(3,0,{wand.center,{wand.across,cross(wand.axis,wand.across),wand.axis}});
                drawWeapon(Gear,wand,colors[std::clamp(S.magic,0,9)],ChargeState::read(S).fill,true);
            }else if(V.Rigid[3])V.Rigid[3]->SetVisibility(false);
            if((!kit.second.owned() && (kit.shield||S.page==Page::Hidden))||kit.shieldDropped||kit.shieldFalling){
                rigid(2,int(kit.shieldArmed),{kit.shieldCentre,kit.shieldAxes()});
            }else if(V.Rigid[2])V.Rigid[2]->SetVisibility(false);
            if(kit.sword.stowCue()){
                ain::V at=kit.sword.socket(S.head(),kit.homeForward);
                Gear.band(at,unit(cross(kit.homeForward,Z)),Z,.067,.005,shade(dye::Gold),26);
            }
            if(kit.streak>1){
                for(int i=1;i<kit.streak;i++){
                    double f=1.-i/6.;
                    Gear.line(kit.trail[i],kit.trail[i-1],.0029*f,.006*f,shade(dye::Dew,.26+.4*f),5);
                }
            }
        }
        if(S.attack.index>=0 || !S.sim.bolts.empty() || S.sim.weather.active ||
           (!S.events.empty()&&S.elapsed-S.events.back().time<10.) || S.sim.spreads>0){
            drawArts(Gear,S,GroundPass::Animated);drawWeather(Gear,S);
        }
        measure(3);
        if(L.Dressing)L.Dressing->Display(Held,Gear,S);else UpdateModel(Held,Gear);
    }else{
        Held->SetVisibility(false);V.HideRigid();
        if(L.Dressing)L.Dressing->HideMist();
    }
    measure(4);
    field::Model Debug;
    if(Control.showBones&&!V.Kit.bodyVisible){
        for(int j=0;j<2;j++)if(Control.visible[j]){
            auto markers=Control.joints[j];
            if(L.People && L.People->BodyShown && L.People->Wearer.hands[j]){
                const auto& wearer=L.People->Wearer;
                for(int k=0;k<21;k++)markers[xr::HandFrame::indices[k]]=wearer.world(wearer.player.fingers[j].joints[k]);
            }
            xr::handLines(Debug,markers,S.head());
        }
    }
    if(!V.Kit.bodyVisible)V.Bag.draw(Debug,S,UI);
    if(InGame && UI.inspectItems() && !V.Kit.bodyVisible){
        field::ContactInk probe{Debug,S.head()};probe.shape(S);probe.mesh(L.Base);
        for(const auto* gear:{&V.Kit.sword,&V.Kit.staff,&V.Kit.second})if(gear->grounded())
            probe.reach(gear->center,.098,probe.colour(gear->pickupArmed()?ContactStage::Touch:ContactStage::Reach));
        if(!V.Kit.shield && !V.Kit.shieldFalling && !V.Kit.second.owned())
            probe.reach(V.Kit.shieldCentre,.121,probe.colour(V.Kit.shieldArmed?ContactStage::Touch:ContactStage::Reach));
    }
    if(InGame && !V.Kit.bodyVisible)V.Kit.tether.draw(Debug,S,L.Input);
    if(InGame && Control.orbit.drag<0 && V.Bag.owner<0){
        auto sight=xr::aim(S,L.Input,Control.source);
        if(V.Kit.locked){
            sight.valid=true;sight.contact=true;sight.point=S.sim.boar.p+Z*.63;
            ain::V marker=S.sim.boar.p+Z*1.3;
            const double settle=UI.warning || UI.reduced()?1.:smooth((S.elapsed-V.Kit.lastLock)/.195);
            Debug.band(marker,X,Y,.16+.037*(1.-settle),.011,shade(xr::Contact,.74),32);
        }
        xr::reticle(Debug,S,sight,Control.pull);
    }
    UpdateModel(V.Overlay,Debug);
    measure(5);
    V.ActorMs+=(FPlatformTime::Seconds()-started)*1000;
    if(UI.count>0){
        auto& P=V.Main;
        const int w=P.Pixels->GetSizeX(),h=P.Pixels->GetSizeY();
        const bool native=S.arrival.enabled;
        if(native || S.mode==Entry::Field){
            // Key the pose we actually publish, including the last frame at rest.
            const auto key=field::glass::geometryKey(UI);
            if(native){
                P.Mesh->SetVisibility(false);
                if(P.GeometryKey!=key){
                    V.GlassShape=field::glass::surface(UI);P.GeometryKey=key;
                    ++V.SurfaceBuilds;
                }
            }else MenuGlass(P,UI,key);
        }else{
            P.GeometryKey=~uint64(0);
            Surface(P,UI.plane,arc::menuRadius,1600./field::Interface::ppm,900./field::Interface::ppm);
        }
        if(native){
            V.Atlas.update(L.Print,UI,S,w,h,[&](SAOSurface::Ink& sheet,InkArea area){
                field::paintPanel(UI,S,w,h,sheet.bgra,&sheet.letters,area);
            });
        }else L.Print.update(UI,S,w,h,false,[&](InkArea area){ReplaceInk(P.Pixels,UI,S,area);});
    }else {V.Main.Mesh->SetVisibility(false);L.Print.invalidate();}
    RefreshStatus(L);
    float intensity=float(4.19-3.11*S.sim.weather.shade());
    if(!FMath::IsNearlyEqual(Sun->Intensity,intensity,.03f))Sun->SetIntensity(intensity);
#if !UE_BUILD_SHIPPING
    V.BuildMs+=(FPlatformTime::Seconds()-started)*1000;
    V.PeakMs=FMath::Max(V.PeakMs,double((FPlatformTime::Seconds()-started)*1000));
    ++V.Frames;
    if(S.elapsed>=V.NextInfo){
        UE_LOG(LogTemp,Display,TEXT("SAO_PERF frames=%d avg_ms{compose=%.2f dynamic=%.2f load=%.2f input=%.2f} peak=%.2f pages=%d tris=%d no_pose=%d boundary=%d"),
            V.Frames,V.BuildMs/V.Frames,V.ActorMs/V.Frames,V.LoadMs/V.Frames,V.ControlMs/V.Frames,
            V.PeakMs,V.Pages.Num(),V.Geometry,V.Lost,V.Bounds);
        UE_LOG(LogTemp,Display,TEXT("SAO_INK total_full=%d total_patches=%d total_pixels=%llu total_surfaces=%d"),
            L.Print.full,L.Print.patches,static_cast<unsigned long long>(L.Print.pixels),V.SurfaceBuilds);
        UE_LOG(LogTemp,Display,TEXT("SAO_HAND samples=%d input_ms=%.3f peak_ms=%.3f over_5ms=%d poll_ms=%.2f max_gap_ms=%.2f"),
            V.InputSamples,V.ControlMs/FMath::Max(1,V.InputSamples),V.PeakInputMs,V.OverBudget,
            V.PollSum/FMath::Max(1,V.PollIntervals),V.MaxPoll);
        V.InputSamples=V.OverBudget=V.PollIntervals=0;
        V.PeakInputMs=V.PollSum=V.MaxPoll=0;
        auto& cost=V.CostBuckets;
        int blooms=0;
        for(const auto& cell:S.sim.ground)if(cell.type==ain::play::Surface::Bloom)++blooms;
        UE_LOG(LogTemp,Display,TEXT("SAO_PERF_PARTS avg_ms{props=%.3f boar=%.3f fruit_flowers=%.3f gear_fx_build=%.3f held_upload=%.3f overlay=%.3f} bloom_cells=%d flower_changes=%d"),
            cost[0]/V.Frames,cost[1]/V.Frames,cost[2]/V.Frames,cost[3]/V.Frames,cost[4]/V.Frames,cost[5]/V.Frames,blooms,V.FlowerChanges);
        for(double& value:cost)value=0;
        V.FlowerChanges=0;
        V.BuildMs=V.ActorMs=V.LoadMs=V.ControlMs=V.PeakMs=0;V.Frames=0;V.Lost=V.Bounds=0;
        V.NextInfo=S.elapsed+5.;
    }
#endif
}
