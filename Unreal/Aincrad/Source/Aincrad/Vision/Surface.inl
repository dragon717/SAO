// Included only for visionOS, inside the FieldPawn translation unit.
FProcMeshSection ModelSection(const field::Model& Model){
    FProcMeshSection Section;
    int Count=0;
    for(const auto& Part:Model.w.parts)Count+=int(Part.tris.size());
    Section.bEnableCollision=false;
    Section.ProcVertexBuffer.Reserve(Count*3);
    Section.ProcIndexBuffer.Reserve(Count*3);
    for(const auto& Part:Model.w.parts){
        for(const auto& T:Part.tris)Triangle(Section,T,int(T.tone));
    }
    return Section;
}
void UpdateModel(UProceduralMeshComponent* Mesh,const field::Model& Model){
    auto Section=ModelSection(Model);
    Mesh->SetVisibility(!Section.ProcIndexBuffer.IsEmpty());
    if(!Section.ProcIndexBuffer.IsEmpty())Complete(Mesh,Section);
}
void SpawnFieldShell(AActor* Stage,UMaterialInterface* Finish,UMaterialInterface* GlassMaterial,FFieldRuntime& L){
    auto& V=L.Vision;
    auto surface=[&](UProceduralMeshComponent*& out,int id){
        field::Model geometry;
        if(id<2)field::xr::skyShell(geometry,id==0);else field::xr::safetyFloor(geometry,id==3);
        out=FieldMesh(Stage,Finish,false);UpdateModel(out,geometry);
        out->SetVisibility(id==0||id==2);
        out->SetWorldLocation(FieldCM(L.Game.feet()));
    };
    surface(V.Night,0);surface(V.Sky,1);surface(V.Grid,2);surface(V.Fence,3);
    V.Fruit=FieldMesh(Stage,Finish);V.Props=FieldMesh(Stage,Finish);V.Animal=FieldMesh(Stage,Finish);
    V.Flowers={};
    for(auto& mesh:V.FlowerMesh){
        mesh=FieldMesh(Stage,Finish);
        mesh->SetVisibility(false);
    }
    V.Overlay=FieldMesh(Stage,Finish,false);
    InitPane(Stage,GlassMaterial,V.Hands,ain::display::GestureGlassWidth,ain::display::GestureGlassHeight);
    InitPane(Stage,GlassMaterial,V.Life,ain::display::HealthGlassWidth,ain::display::HealthGlassHeight);
    InitPane(Stage,GlassMaterial,V.Foe,ain::display::HealthGlassWidth,ain::display::HealthGlassHeight);
    InitPane(Stage,GlassMaterial,V.Hint,880,124);
    V.Hint.Mesh->SetTranslucentSortPriority(24);
    auto& ui=L.UI;
    ui.debugDefault=!UE_BUILD_SHIPPING;
    ui.settings=field::loadSpatialSettings(ui.debugDefault);
    ui.settings.bones|=!UE_BUILD_SHIPPING && FParse::Param(FCommandLine::Get(),TEXT("SAOShowBones"));
    ui.settings.diagnostics|=!UE_BUILD_SHIPPING && FParse::Param(FCommandLine::Get(),TEXT("SAOInspection"));
    V.Controls.showBones=ui.settings.bones;
    V.Controls.showStatus=ui.settings.diagnostics;
    V.LastFoot=V.LastSaved=L.Game.player.foot;
}
void ShowHint(FFieldRuntime& L,EFieldHint hint){
    using namespace ain::play;
    auto& view=L.Vision;
    auto& Pane=view.Hint;
    view.Fence->SetVisibility(hint==EFieldHint::Boundary);
    view.Grid->SetVisibility(!view.SawScene || hint!=EFieldHint::Clear);
    if(hint==EFieldHint::Boundary && view.Rescue.active){
        Pane.Mesh->SetVisibility(false);
        view.Fence->SetWorldLocation(FieldCM(L.Game.feet()+Z*.018));
        view.Grid->SetWorldLocation(FieldCM(L.Game.feet()+Z*.025));
        auto& ui=view.Rescue.ui;
        ui.boundaryFailed=view.Rescue.failed;
        const int key=ui.boundaryFailed?1:0;
        if(L.Game.arrival.enabled){
            if(view.RescueKey!=key){
                auto sheet=std::make_shared<SAOSurface::Ink>();
                sheet->width=1280;sheet->height=720;
                field::paintPanel(ui,L.Game,sheet->width,sheet->height,sheet->bgra,&sheet->letters);
                view.Atlas.base=MoveTemp(sheet);view.Atlas.changes.reset();view.RescueKey=key;
                view.Main.Signature=view.Main.GeometryKey=~uint64(0);L.Print.invalidate();
                UE_LOG(LogTemp,Display,TEXT("SAO_BOUNDARY active=1 failed=%d"),key);
            }
            const uint64 pose=uint64(view.Rescue.contact+3);
            if(view.Main.GeometryKey!=pose){
                view.GlassShape=field::glass::surface(ui);view.Main.GeometryKey=pose;
            }
        }else{
            if(view.RescueKey!=key){ReplaceInk(view.Main.Pixels,ui,L.Game);L.Print.invalidate();}
            view.RescueKey=key;MenuGlass(view.Main,ui,127);
        }
        return;
    }
    if(hint!=EFieldHint::Clear){
        view.Fence->SetWorldLocation(FieldCM(L.Game.feet()+Z*.018));
        view.Grid->SetWorldLocation(FieldCM(L.Game.feet()+Z*.025));
        if(Pane.Signature!=uint64(hint)){
            std::vector<uint8_t> pixels;
            field::paintHint(int(hint),pixels);
            UpdateSurface(Pane.Pixels,pixels);Pane.Signature=uint64(hint);
            UE_LOG(LogTemp,Display,TEXT("SAO_FALLBACK hint=%d sceneRetained=1"),int(hint));
        }
        const auto& player=L.Game.player;
        double yaw=player.yaw;
        Surface(Pane,{L.Game.head()+forward(yaw,-.25)*.79,axes(yaw,-.25)},.79,.54,.0761);
    }else{
        Pane.Mesh->SetVisibility(false);Pane.Signature=0;
    }
}
void RefreshPages(FFieldRuntime& L,AActor* Parent,UMaterialInterface* Material,double Dt){
    auto& V=L.Vision;
    auto& S=L.Game;
    if(!V.HaveFloor)return;
    if(!S.arrival.enabled && (S.mode==field::Entry::Idle || (S.mode==field::Entry::Paused&&!V.SawScene)))return;
    const bool arriving=S.arrival.enabled && S.mode!=field::Entry::Field;
    auto sceneryReady=[&](){return !L.Dressing || L.Dressing->Pending.empty();};
    if(arriving && V.AwaitingPages && V.ArrivalFence.IsFenceComplete()){
        V.AwaitingPages=false;
        S.arrival.ready=sceneryReady() && V.Stream.viewReady() && V.Geometry>0 && V.Problem==EFieldHint::Clear;
        if(S.arrival.ready)UE_LOG(LogTemp,Display,TEXT("SAO_ENTRY ready=1 pages=%d triangles=%d"),V.Pages.Num(),V.Geometry);
    }
    const bool First=!V.SawScene;
    if(!First && S.elapsed<V.NextLoad)return;
    const double Start=FPlatformTime::Seconds();
    int loaded=0;
    auto eye=S.head()+field::origin;
    const bool ok=V.Stream.tick(eye,S.aim(),Dt,
        [&](int key,bool shadow,const std::vector<field::RegionTri>& faces){
            UProceduralMeshComponent* Component=nullptr;
            if(L.Dressing)Component=L.Dressing->Page(shadow,faces);
            else{
                Component=FieldMesh(Parent,Material,shadow);
                FProcMeshSection Batch;
                Batch.ProcVertexBuffer.Reserve(int(faces.size())*3);Batch.ProcIndexBuffer.Reserve(int(faces.size())*3);
                for(const auto& face:faces)Triangle(Batch,face.tri,face.shade);
                Complete(Component,Batch);
            }
            V.Pages.Add(key,Component);V.Geometry+=int(faces.size());++loaded;
        },[&](int key){
            if(auto** found=V.Pages.Find(key)){
                auto* Mesh=*found;
                for(int k=0;k<Mesh->GetNumSections();++k)
                    if(auto* Part=Mesh->GetProcMeshSection(k))V.Geometry-=Part->ProcIndexBuffer.Num()/3;
                Mesh->DestroyComponent();V.Pages.Remove(key);
            }
        },First?18000:(arriving || S.mode==field::Entry::Starting?8500:4500));
    if(!ok){S.arrival.ready=false;V.Problem=EFieldHint::ReadFailure;V.NextLoad=S.elapsed+.8;return;}
    V.SawScene=V.Geometry>0;
    if(L.Dressing)L.Dressing->Tick(S,S.head(),false);
    if(arriving){
        if(!V.Stream.viewReady() || loaded || !sceneryReady())S.arrival.ready=false;
        if(V.Stream.viewReady() && sceneryReady() && V.SawScene && !S.arrival.ready && !V.AwaitingPages){
            V.ArrivalFence.BeginFence(FRenderCommandFence::ESyncDepth::RHIThread);V.AwaitingPages=true;
        }
    }
    V.NextLoad=S.elapsed+(loaded || (arriving && !sceneryReady())?0.:.088);
    V.LoadMs+=(FPlatformTime::Seconds()-Start)*1000;
    if(First)UE_LOG(LogTemp,Display,TEXT("SAO_REGION first=%d pages=%d"),V.Geometry,V.Pages.Num());
}
void RefreshStatus(FFieldRuntime& L){
    auto& S=L.Game;auto& V=L.Vision;auto& C=V.Controls;
    auto& O=C.orbit;
    namespace ui=ain::display;
    auto& status=C.glass;
    bool fieldMode=S.mode==field::Entry::Field;
    if(S.sim.health<V.LastHealth)V.LastDamage=S.elapsed;
    V.LastHealth=S.sim.health;
    status.characterLevel=S.characterLevel;
    status.leftDominant=S.dominant==0;status.hp=FMath::RoundToInt(S.sim.health);status.maxHP=100;
    uint32 mask=0;
    if(L.Input.guard)mask|=1;
    if(S.stopped)mask|=2;
    if(S.attack.casting)mask|=4;
    if(S.cooldown>0)mask|=8;
    if(ain::length(field::flat(S.feet()))<42){
        auto terrain=S.sim.at(S.feet());
        if(terrain==field::Surface::Flame)mask|=16;
        if(terrain==field::Surface::Wet||S.sim.weather.rain()>.5)mask|=32;
        if(terrain==field::Surface::Frost)mask|=64;
    }
    if(S.elapsed-V.LastDamage<.83)mask|=128;
    status.effects=mask;
    const auto charge=field::ChargeState::read(S);
    status.charge=std::min(charge.stage==field::ChargeStage::Ready?100:99,int(charge.fill*100.+.5));
    status.stage=int(charge.stage);status.voice=V.Speech.failed?2:V.Speech.ready?1:0;
    status.dragging=O.drag>=0;status.hovered=V.HandleOver;
    auto draw=[&](FSpatialPane& Pane,bool gesture){
        std::vector<uint8_t> pixels;
        field::paintStatus(status,gesture,pixels);UpdateSurface(Pane.Pixels,pixels);
    };
    if(fieldMode){
        uint64 signature=(uint64(status.characterLevel)<<24)+uint64(status.hp)*512+mask;
        if(signature!=V.Life.Signature){draw(V.Life,false);V.Life.Signature=signature;}
        const double radius=field::xr::Orbit::lifeRadius(V.Kit.nearArc);
        const double span=radius*field::xr::Orbit::lifeAngle;
        O.health=O.meter(S.head()-S.headOffset+V.Kit.perspective,radius);
        Surface(V.Life,O.health,radius,span,span*ui::HealthGlassHeight/ui::HealthGlassWidth);
        const auto& b=S.sim.boar;
        if(b.active() && ain::length(b.p-S.feet())<26.){
            auto enemy=status;
            enemy.enemy=true;enemy.targeted=V.Kit.locked;
            enemy.hp=FMath::RoundToInt(b.hp);
            enemy.effects=(b.burn>0?16:0)|(b.wet>0?32:0)|(b.frozen>0?64:0)|(b.reaction>.001?128:0);
            uint64 key=uint64(enemy.hp)*512+enemy.effects+(enemy.targeted?256:0);
            if(V.Foe.Signature!=key){
                std::vector<uint8_t> pixels;field::paintStatus(enemy,false,pixels);
                UpdateSurface(V.Foe.Pixels,pixels);V.Foe.Signature=key;
            }
            PlaceEnemyMeter(V.Foe,b,S.head());
        }else V.Foe.Mesh->SetVisibility(false);
    }else {V.Life.Mesh->SetVisibility(false);V.Foe.Mesh->SetVisibility(false);}
    if(C.showStatus && O.initialized && S.hasTracking && !V.Kit.bodyVisible){
        // Only detached scalar classification results go to the worker. Bone
        // lines and physical tracking never wait for a CoreGraphics redraw.
        auto digest=[](const ui::GlassHand& h)->uint64{
            auto m=std::max_element(h.reading.probabilities.begin(),h.reading.probabilities.end());
            unsigned best=unsigned(m-h.reading.probabilities.begin());
            const uint64 bits=uint64(h.tracked)|(uint64(h.occupied)<<1)|(uint64(h.moving)<<2)|
                (uint64(h.casting)<<3)|(uint64(h.pinched)<<4)|(uint64(h.staff)<<5)|(uint64(h.upright)<<6);
            return bits|(uint64(h.stable)<<7)|(uint64(h.action)<<10)|(uint64(best)<<13)|
                (uint64(std::clamp(int(*m*50+.5f),0,50))<<16)|(uint64(h.weapon)<<23);
        };
        uint64 id=digest(status.left)|(digest(status.right)<<28)|(uint64(status.leftDominant)<<57);
        id^=(uint64(status.charge+128*status.stage+512*status.voice+2048*status.dragging+4096*status.hovered)*0x9e3779b97f4a7c15ull);
        auto& pending=V.PendingStatus;
        if(pending.IsValid()&&pending.IsReady()){
            auto pixels=pending.Get();
            pending=TFuture<std::vector<uint8_t>>{};
            UpdateSurface(V.Hands.Pixels,pixels);V.Hands.Signature=V.PendingSignature;
        }
        if(!pending.IsValid() && V.Hands.Signature!=id && S.elapsed>=V.Hands.Next){
            V.PendingSignature=id;
            pending=Async(EAsyncExecution::ThreadPool,[snapshot=status]{
                std::vector<uint8_t> pixels;field::paintStatus(snapshot,true,pixels);return pixels;
            });
            V.Hands.Next=S.elapsed+.049;
        }
        if(V.Hands.Signature!=~uint64(0))Surface(V.Hands,O.diagnostic,O.range,O.width,O.height);
    }else V.Hands.Mesh->SetVisibility(false);
}
