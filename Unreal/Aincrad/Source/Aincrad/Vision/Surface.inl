// Included only for visionOS, inside the FieldPawn translation unit.
void UpdateSurface(UTexture2D* Image,const std::vector<uint8_t>& Pixels){
    const int W=Image->GetSizeX(),H=Image->GetSizeY();
    if(Pixels.size()!=size_t(W*H*4))return;
    auto* Bytes=static_cast<uint8*>(FMemory::Malloc(Pixels.size()));
    FMemory::Memcpy(Bytes,Pixels.data(),Pixels.size());
    auto* Rect=new FUpdateTextureRegion2D(0,0,0,0,W,H);
    Image->UpdateTextureRegions(0,1,Rect,W*4,4,Bytes,
        [](uint8* Data,const FUpdateTextureRegion2D* Regions){FMemory::Free(Data);delete Regions;});
}

void InitPane(AActor* Parent,UMaterialInterface* Material,FSpatialPane& Pane,int W,int H){
    auto* GlassMaterial=UMaterialInstanceDynamic::Create(Material,Parent);
    Pane.Pixels=UTexture2D::CreateTransient(W,H,PF_B8G8R8A8);
    Pane.Pixels->SRGB=true;Pane.Pixels->NeverStream=true;Pane.Pixels->Filter=TF_Bilinear;
    Pane.Pixels->UpdateResource();
    GlassMaterial->SetTextureParameterValue(TEXT("Panel"),Pane.Pixels);
    Pane.Mesh=FieldMesh(Parent,GlassMaterial,false);
    Pane.Mesh->SetTranslucentSortPriority(12);
    Pane.Mesh->SetVisibility(false);
}
void Surface(FSpatialPane& Pane,const field::Pose& Plane,double Radius,double Width,double Height,bool compact=false){
    // A single static curved strip. Moving a panel only updates the component
    // transform, never replaces its render resource for a head rotation.
    if(std::abs(Pane.Radius-Radius)>.001 || compact!=Pane.Compact){
        Pane.Compact=compact;
        Pane.Radius=Radius;
        FProcMeshSection Shape;
        constexpr int Slices=48;
        for(int i=0;i<=Slices;i++){
            double u=i/double(Slices);
            if(compact)u=.402+u*.196;
            double a=Width*(u-.5);
            for(int j=0;j<2;j++){
                FProcMeshVertex Vertex;
                double v=compact?.842+j*.131:double(j);
                Vertex.Position=FieldCM(field::arc::point(a,(.5-v)*Height,Radius));
                Vertex.Normal=-FieldCM(field::heading(a/Radius)).GetSafeNormal();
                Vertex.Tangent=FProcMeshTangent(FieldCM(field::heading(a/Radius+ain::pi/2)).GetSafeNormal(),false);
                Vertex.Color=FColor::White;Vertex.UV0=FVector2D(u,v);
                Shape.SectionLocalBox+=Vertex.Position;Shape.ProcVertexBuffer.Add(Vertex);
            }
            if(i>0){
                uint32 start=uint32(2*(i-1));
                for(unsigned k:{0u,3u,2u,0u,1u,3u})Shape.ProcIndexBuffer.Add(start+k);
            }
        }
        Complete(Pane.Mesh,Shape);
    }
    const auto rotation=FRotationMatrix::MakeFromXY(FieldCM(Plane.r.y),FieldCM(Plane.r.x)).ToQuat();
    Pane.Mesh->SetWorldLocationAndRotation(FieldCM(Plane.p),rotation);
    Pane.Mesh->SetVisibility(true);
}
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
    V.Controls.showBones=!UE_BUILD_SHIPPING && !FParse::Param(FCommandLine::Get(),TEXT("SAONoBones"));
    V.Controls.showStatus=!UE_BUILD_SHIPPING && !FParse::Param(FCommandLine::Get(),TEXT("SAONoInspection"));
    V.LastFoot=V.LastSaved=L.Game.player.foot;
}
void ShowHint(FFieldRuntime& L,EFieldHint hint){
    using namespace ain::play;
    auto& view=L.Vision;
    auto& Pane=view.Hint;
    view.Fence->SetVisibility(hint==EFieldHint::Boundary);
    view.Grid->SetVisibility(!view.SawScene || hint!=EFieldHint::Clear);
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
    if(!V.HaveFloor || S.mode==field::Entry::Idle || (S.mode==field::Entry::Paused&&!V.SawScene))return;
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
        },First?18000:(S.mode==field::Entry::Starting?8500:4500));
    if(!ok){V.Problem=EFieldHint::ReadFailure;V.NextLoad=S.elapsed+.8;return;}
    V.SawScene=true;
    if(L.Dressing)L.Dressing->Tick(S,S.head(),false);
    V.NextLoad=S.elapsed+(loaded?0.:.088);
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
        uint64 signature=uint64(status.hp)*512+mask;
        if(signature!=V.Life.Signature){draw(V.Life,false);V.Life.Signature=signature;}
        const double reach=std::round(V.Kit.nearArc*50.)/50.;
        const double width=reach*(2*ain::pi/3.);
        // The centre of curvature is the wearer's own vertical body axis.
        // Head pitch never rotates the meter out of sight.
        double yaw=O.yaw;
        auto meterOrigin=S.head()+field::Z*(reach*.66+.101);
        if(V.Kit.bodyVisible){
            meterOrigin=S.feet()+field::Z*2.07;
            yaw=S.bodyYaw+ain::pi;
        }
        O.health={meterOrigin+field::heading(yaw)*reach,field::axes(yaw)};
        Surface(V.Life,O.health,reach,width,.247);
        const auto& b=S.sim.boar;
        if(b.phase!=field::Phase::Down && b.phase!=field::Phase::Lost && ain::length(b.p-S.feet())<26.){
            auto enemy=status;
            enemy.enemy=true;enemy.targeted=V.Kit.locked;
            enemy.hp=FMath::RoundToInt(b.hp);
            enemy.effects=(b.burn>0?16:0)|(b.wet>0?32:0)|(b.frozen>0?64:0)|(b.reaction>.001?128:0);
            uint64 key=uint64(enemy.hp)*512+enemy.effects+(enemy.targeted?256:0);
            if(V.Foe.Signature!=key){
                std::vector<uint8_t> pixels;field::paintStatus(enemy,false,pixels);
                UpdateSurface(V.Foe.Pixels,pixels);V.Foe.Signature=key;
            }
            // This arc follows the animal's right shoulder; no viewer-facing
            // billboard. Reversing the plane lets an observer read its outside.
            double side=std::atan2(b.facing.x,b.facing.y)+.82;
            auto centre=b.p+field::Z*1.43;
            field::Pose plane{centre+field::heading(side)*reach,field::axes(side+ain::pi)};
            Surface(V.Foe,plane,-reach,width,.244);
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
