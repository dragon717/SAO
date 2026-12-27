// Mac Development only. Capture the game's real UE viewport, after rendering.
// A request has to finish before the next simulation sample is allowed to run.
struct FSAOReel {
    FString Scene,Base;
    ain::visit::Route Route;
    ain::visit::Take Play;
    int LastStudy=-1;
    std::FILE* Events=nullptr;
    uint64 LastSound=0;
#include "People/Direction.inl"
#if defined(SAO_UI_REHEARSAL)
#include "People/MenuTake.inl"
#endif
    TUniquePtr<FArchive> Stream;
    std::FILE* Source=nullptr;
    field::Regions Regions;
    TMap<int32,UProceduralMeshComponent*> Tiles;
    bool DreamLocked=false;
#if !AINCRAD_VISIONOS
    bool Floor1HeroMounted=false;
    TArray<UHierarchicalInstancedStaticMeshComponent*> Floor1HeroHISMs;
    // 在真实一层世界开阔湖畔草坪 (265,-2700) 挂载 R8 实体枝叶/藤灯标杆组（共享 HISM，零破坏现有植被与 VisionOS）
    void MountFloor1HeroCluster(AActor* Owner){
        if(Floor1HeroMounted||!Owner)return;
        Floor1HeroMounted=true;
        auto MakeH=[&](const TCHAR* AssetPath,UMaterialInterface* Mat)->UHierarchicalInstancedStaticMeshComponent*{
            auto* Mesh=LoadObject<UStaticMesh>(nullptr,AssetPath);
            if(!Mesh){UE_LOG(LogTemp,Warning,TEXT("SAO_F1_HERO_MISSING %s"),AssetPath);return nullptr;}
            auto* C=Fixture<UHierarchicalInstancedStaticMeshComponent>(Owner);
            C->SetStaticMesh(Mesh);
            C->SetMobility(EComponentMobility::Movable);
            C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            C->SetCanEverAffectNavigation(false);
            C->SetCastShadow(true);
            C->bCastDynamicShadow=true;
            C->SetCullDistances(0,0);
            C->NumCustomDataFloats=1;
            if(Mat)C->SetMaterial(0,Mat);
            Floor1HeroHISMs.Add(C);
            return C;
        };
        auto* MapleB=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Runtime/FoliageR8/MI_R8_MapleBark.MI_R8_MapleBark"));
        auto* MapleL=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Runtime/FoliageR8/MI_R8_MapleLeaf.MI_R8_MapleLeaf"));
        auto* GinkgoB=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Runtime/FoliageR8/MI_R8_GinkgoBark.MI_R8_GinkgoBark"));
        auto* GinkgoL=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Runtime/FoliageR8/MI_R8_GinkgoLeaf.MI_R8_GinkgoLeaf"));
        auto* VineS=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Runtime/FoliageR8/MI_R8_VineStem.MI_R8_VineStem"));
        auto* IvyL=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Runtime/FoliageR8/MI_R8_IvyLeaf.MI_R8_IvyLeaf"));
        auto* StoneM=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Runtime/FoliageR8/M_R8_StoneMossTest.M_R8_StoneMossTest"));

        auto* mT=MakeH(TEXT("/Game/Runtime/FoliageR8/SM_R8_Maple_Trunk.SM_R8_Maple_Trunk"),MapleB);
        auto* mL=MakeH(TEXT("/Game/Runtime/FoliageR8/SM_R8_Maple_Leaves.SM_R8_Maple_Leaves"),MapleL);
        auto* gT=MakeH(TEXT("/Game/Runtime/FoliageR8/SM_R8_Ginkgo_Trunk.SM_R8_Ginkgo_Trunk"),GinkgoB);
        auto* gL=MakeH(TEXT("/Game/Runtime/FoliageR8/SM_R8_Ginkgo_Leaves.SM_R8_Ginkgo_Leaves"),GinkgoL);
        auto* lP=MakeH(TEXT("/Game/Runtime/FoliageR8/StoneProxy_L1Lamp/StaticMeshes/SM_R8_StoneProxy_L1Lamp.SM_R8_StoneProxy_L1Lamp"),StoneM);
        auto* lS=MakeH(TEXT("/Game/Runtime/FoliageR8/SM_R8_Vine_L1Lamp_Stem.SM_R8_Vine_L1Lamp_Stem"),VineS);
        auto* lL=MakeH(TEXT("/Game/Runtime/FoliageR8/SM_R8_Vine_L1Lamp_Leaves.SM_R8_Vine_L1Lamp_Leaves"),IvyL);

        auto AtWorld=[&](double wx,double wy,double sink,double yawDeg,double scale){
            const double wz=ain::land::field(wx,wy)-sink;
            return FTransform(FRotator(0.f,float(yawDeg),0.f),FieldCM(ain::V{wx,wy,wz}-field::origin),FVector(float(scale)));
        };
        const FTransform tMaple=AtWorld(265.0,-2700.0,0.08,28.0,1.05);
        if(mT&&mL){int32 a=mT->AddInstance(tMaple),b=mL->AddInstance(tMaple);mT->SetCustomDataValue(a,0,0.28f,false);mL->SetCustomDataValue(b,0,0.28f,false);mT->MarkRenderStateDirty();mL->MarkRenderStateDirty();}
        // 银杏置于红枫西南 8.1m（留足红枫 3.85m 环绕净空），远景/平视同框衬托金红分层
        const FTransform tGinkgo=AtWorld(258.8,-2705.2,0.08,-42.0,1.08);
        if(gT&&gL){int32 a=gT->AddInstance(tGinkgo),b=gL->AddInstance(tGinkgo);gT->SetCustomDataValue(a,0,0.42f,false);gL->SetCustomDataValue(b,0,0.42f,false);gT->MarkRenderStateDirty();gL->MarkRenderStateDirty();}
        // 藤灯置于红枫东南 5.4m，转向使攀爬藤面斜朝相机避免直面青色灯环眩光
        const FTransform tLamp=AtWorld(269.0,-2703.6,0.05,135.0,1.0);
        if(lP){lP->SetAffectDistanceFieldLighting(false);lP->AddInstance(tLamp);lP->MarkRenderStateDirty();}
        if(lS){lS->AddInstance(tLamp);lS->MarkRenderStateDirty();}
        if(lL){lL->AddInstance(tLamp);lL->MarkRenderStateDirty();}
        UE_LOG(LogTemp,Display,TEXT("SAO_F1_HERO_MOUNTED count=%d"),Floor1HeroHISMs.Num());
    }
#endif
    bool Landscape(FFieldRuntime& L,ain::V eye,ain::V forward){
        if(!Source){
            auto name=FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()/TEXT("LocalProof/Stream/Field.regions"));
            Source=std::fopen(TCHAR_TO_UTF8(*name),"rb");
            if(!Source||fseeko(Source,0,SEEK_END)!=0)return false;
            if(!Regions.open(uint64(ftello(Source)),[this](uint64_t pos,void* data,size_t bytes){
                return fseeko(Source,off_t(pos),SEEK_SET)==0 && std::fread(data,1,bytes,Source)==bytes;
            }))return false;
        }
        if(!Regions.collision(L.Base,L.Game.player.foot))return false;
#if !AINCRAD_VISIONOS
        // R4 零闪烁稳态铁律：梦幻电影分镜（含 dream_materialize）在首帧前一次性按轨迹中心
        // 预装覆盖全部地形/奇观/桥/河/建筑与植被并永久锁死（locked=true），
        // 录屏期间彻底禁止 Regions.tick 增删页面与 Patch 销毁/降级重传！
        if(IsDreamTake() && !DreamLocked){
            std::vector<ain::V> waypoints;
            ain::V centerWorld{145.,-2860.,10.};
            double detailR=520., groundR=5000.;
            // 严守铁律：preloadSphere 一律传世界坐标 centerWorld，绝不多减 field::origin！groundR 维持 4800..5200m。
            if(Scene==TEXT("dream_dawn")||Scene==TEXT("dream_godrays")){centerWorld={150.,-2900.,8.};waypoints={{136,-2985,6},{148,-2920,8},{157,-2820,8}};detailR=500.;groundR=4900.;}
            else if(Scene==TEXT("dream_water")||Scene==TEXT("dream_river_falls")){centerWorld={65.,-2850.,14.};waypoints={{-142,-2892,35},{-95,-2868,24},{-63,-2858,15},{18,-2856,8},{66,-2844,6},{157,-2820,8},{245,-2790,10},{325,-2722,5}};detailR=540.;groundR=5000.;}
            else if(Scene==TEXT("dream_maple_ginkgo")){centerWorld={105.,-2885.,12.};waypoints={{136,-2965,8},{112,-2900,12},{72,-2858,10},{157,-2820,8}};detailR=520.;groundR=4900.;}
            else if(Scene==TEXT("dream_magic_play")){centerWorld={176.,-2912.,8.};waypoints={{176,-2912,8},{157,-2820,8}};detailR=460.;groundR=4800.;}
            else if(Scene==TEXT("dream_mountain")||Scene==TEXT("dream_vine_arch")){centerWorld={-125.,530.,48.};waypoints={{-106,382,48},{-145,520,48},{-240,660,74},{-80,720,64},{-190,410,58}};detailR=540.;groundR=5200.;}
            else if(Scene==TEXT("dream_twilight")){centerWorld={152.,-2885.,8.};waypoints={{141,-2945,7},{150,-2890,8},{157,-2820,8}};detailR=500.;groundR=4900.;}
            else if(Scene==TEXT("dream_materialize")){centerWorld={180.,-2790.,12.};waypoints={{122,-2928,34},{157,-2820,8},{205,-2765,6},{240,-2725,5}};detailR=540.;groundR=5200.;}
            else if(IsFloor1Panorama()){centerWorld={150.,-2760.,24.};waypoints={{-128,-2958,84},{-63,-2858,16},{66,-2844,10},{157,-2820,10},{265,-2700,8},{382,-2608,16}};detailR=580.;groundR=5200.;}
            else {centerWorld={110.,-2820.,28.};waypoints={{-168,-2972,84},{-120,-2875,28},{-63,-2858,16},{66,-2844,8},{157,-2820,10},{305,-2758,26},{325,-2722,5}};detailR=560.;groundR=5200.;}
            int addedPages=0;
            if(!Regions.preloadSphere(centerWorld,detailR,groundR,
                [&](int id,bool shadow,const std::vector<field::RegionTri>& f){
                    Tiles.Add(id,L.Dressing->Page(shadow,f));
                },addedPages))return false;
            L.Dressing->PreloadAllAndLock(waypoints,115.0);
            DreamLocked=true;
            UE_LOG(LogTemp,Display,TEXT("SAO_DREAM_LOCK scene=%s pages=%d"),*Scene,addedPages);
        }
        if(DreamLocked){
            // 已锁死稳态：仅推进动画时间与波前显示状态，严禁增删地形页或重建植被 Patch。
            L.Dressing->Tick(L.Game,eye,true);
            return true;
        }
#endif
        for(int round=0;round<200;++round){
            int changes=0;
            if(!Regions.tick(eye+field::origin,forward,1./Rate,
                [&](int id,bool shadow,const std::vector<field::RegionTri>& f){
                    Tiles.Add(id,L.Dressing->Page(shadow,f));++changes;
                },[&](int id){
                    if(auto** ptr=Tiles.Find(id)){(*ptr)->DestroyComponent();Tiles.Remove(id);++changes;}
                },120000,Scene!=TEXT("entry_surface") && Scene!=TEXT("ui_motion")))return false;
            if(!changes)break;
        }
        L.Dressing->Tick(L.Game,eye,Scene!=TEXT("entry_surface") && Scene!=TEXT("ui_motion"));
        return true;
    }
    FDelegateHandle Handler;
    int Index=0,Frames=0,Warmup=72,Pending=0,Rate=30,Start=0,Width=0,Height=0,Total=0;
    std::FILE* Raw=nullptr;
    bool Finished=false;
    FSAOReel()=default;
    ~FSAOReel(){
        if(Handler.IsValid())UGameViewportClient::OnScreenshotCaptured().Remove(Handler);
        if(Stream)Stream->Close();
        if(Raw)std::fclose(Raw);
        if(Source)std::fclose(Source);
        if(Events)std::fclose(Events);
    }
    void Finish(bool ok){
        if(Finished)return;
        Finished=true;
        if(Stream){Stream->Close();Stream.Reset();}
        if(Raw){std::fclose(Raw);Raw=nullptr;}
        UE_LOG(LogTemp,Display,TEXT("SAO_CINEMA last=%d size=%dx%d complete=%d"),Index,Width,Height,int(ok));
        FPlatformMisc::RequestExit(false);
    }
    void Capture(int32 W,int32 H,const TArray<FColor>& Pixels){
        if(!Pending || (!Stream&&!Raw) || Finished)return;
        if(W<64||H<64||(Width && (W!=Width||H!=Height))||Pixels.Num()!=W*H){Finish(false);return;}
        if(!Index){
            Width=W;Height=H;
            UE_LOG(LogTemp,Display,TEXT("SAO_CINEMA dimensions=%dx%d"),Width,Height);
        }
#if defined(SAO_UI_REHEARSAL)
        if(Scene==TEXT("ui_motion") && FParse::Param(FCommandLine::Get(),TEXT("SAOTakeStills"))){
            const int n=Start+Index;
            if((AtlasTake && (n==75 || n==142 || (n>=284 && n<=315) || n==396 || (n>=409 && n<=440) || n==464 || n==620 || n==670 || (n>=689 && n<=714) || (n>=750 && n<=765) || n==828)) ||
               n%30==0 || (n>=41 && n<=57) || (n>=148 && n<=170) || (n>=686 && n<=751) ||
               (n>=790 && n<=900) || (n>=977 && n<=994) || (n>=1043 && n<=1056) || (n>=1110 && n<=1146) ||
               (n>=1277 && n<=1291) || (n>=1620 && n<=1638) || (n>=1895 && n<=1950)){
                TArray64<uint8> data;
                FImageUtils::PNGCompressImageArray(W,H,MakeArrayView(Pixels),data);
                const auto file=Base+FString::Printf(TEXT("-%04d.png"),n);
                if(!FFileHelper::SaveArrayToFile(data,*file)){Finish(false);return;}
            }
        }
#endif
        if(Raw){
            const size_t count=size_t(W)*H;
            if(std::fwrite(Pixels.GetData(),sizeof(FColor),count,Raw)!=count){Finish(false);return;}
        }else{
            Stream->Serialize(const_cast<FColor*>(Pixels.GetData()),int64(W)*H*sizeof(FColor));
            if(Stream->IsError()){Finish(false);return;}
        }
        Pending=0;++Index;
        if(Index%90==0)UE_LOG(LogTemp,Display,TEXT("SAO_CINEMA sample=%d"),Index);
    }
    bool StartTake(const FString& Key){
        Scene=Key;
        if(Scene.IsEmpty() || Scene.Len()>28)return false;
        for(TCHAR c:Scene)if(!FChar::IsAlnum(c) && c!=TEXT('_'))return false;
        Frames=8;
        FParse::Value(FCommandLine::Get(),TEXT("SAOFrames="),Frames);
        FParse::Value(FCommandLine::Get(),TEXT("SAOStart="),Start);
        FParse::Value(FCommandLine::Get(),TEXT("SAOFPS="),Rate);
        Total=Frames;
        FParse::Value(FCommandLine::Get(),TEXT("SAOTotal="),Total);
        if(Frames<1||Frames>10800||Start<0||Rate<1||Rate>60)return false;
        auto folder=FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()/TEXT("LocalProof/Reel"));
        IFileManager::Get().MakeDirectory(*folder,true);
        Base=folder/Scene;
        const bool metrics=Scene==TEXT("ui_motion") && FParse::Param(FCommandLine::Get(),TEXT("SAOUIFrameTimes"));
        auto cues=Base+(metrics?TEXT("-frames.csv"):TEXT("-events.csv"));
        Events=std::fopen(TCHAR_TO_UTF8(*cues),"w");
        if(!Events)return false;
        if(!metrics)
            std::fprintf(Events,"frame,time,cue,level,id,distance,pan\n");
        if(Scene==TEXT("tour") || Scene==TEXT("route") || Scene==TEXT("shoreview")){
            FString data=folder/(Scene==TEXT("shoreview")?TEXT("shore.csv"):TEXT("full.csv"));
            if(!Route.read(TCHAR_TO_UTF8(*data)))return false;
        }
#if defined(SAO_UI_REHEARSAL)
        if(metrics){
            MeasureUI=true;
            std::fprintf(Events,"frame,page,game_ms,render_ms,rhi_ms,gpu_ms,menu_ms,full,patches,uploads_bytes,status_uploads,meshes\n");
            return true;
        }
#endif
        if(FParse::Param(FCommandLine::Get(),TEXT("SAOPipe"))){
            auto sock=Base+TEXT(".pipe");
            Raw=std::fopen(TCHAR_TO_UTF8(*sock),"wb");
            if(!Raw)return false;
        }else{
            Stream.Reset(IFileManager::Get().CreateFileWriter(*(Base+TEXT(".bgra"))));
            if(!Stream)return false;
        }
        Handler=UGameViewportClient::OnScreenshotCaptured().AddRaw(this,&FSAOReel::Capture);
        return true;
    }
    void Render(AActor* Pawn,UCameraComponent* Camera,UProceduralMeshComponent* SceneMesh,
                UProceduralMeshComponent* Window,FFieldRuntime& L){
        using namespace ain::play;
        using ain::V;
        using Move=ain::people::Motion;
        if(Finished)return;
        if(Pending){if(++Pending>240)Finish(false);return;}
        if(Index>=Frames){Finish(true);return;}
        if(!L.People || !L.Dressing){Finish(false);return;}
        auto& city=*L.People;
        auto& s=L.Game;
        const bool proof=Scene==TEXT("portrait");
        int frame=Start+Index;
        double t=double(frame)/Rate;
        Window->SetVisibility(false);
        if(Scene!=TEXT("ui_motion")){
            s.mode=Entry::Field;s.page=Page::Hidden;
            if(!IsGameplay())s.elapsed=s.sim.now=t;
        }
        V eye{},target{};double fov=46.;
        Model live;live.volumetric=L.Dressing->Flame.Ready();
        if(Scene==TEXT("ui_motion")){
#if defined(SAO_UI_REHEARSAL)
            if(!Source && !Landscape(L,{},Y)){Finish(false);return;}
            if(!MenuFrame(L,Window,live,frame,eye,target,fov)){Finish(false);return;}
#else
            UE_LOG(LogTemp,Error,TEXT("Use Validation/record_spatial_ui.zsh"));Finish(false);return;
#endif
        }else if(Scene==TEXT("entry_surface")){
            // Offscreen material check only. Never drive a headset camera.
            auto& entry=s.arrival;entry.confirm(s.player.foot);
            entry.phase=sat(frame/double(std::max(1,Total-1)));
            const double up=smooth((entry.phase-.06)/.48);
            eye=s.head()+X*(.18*up);target=eye+forward(-.16*up,-1.42+1.22*up);fov=87.;
            objects(live,s);boar(live,s);
        }else if(IsGameplay()){
            if(!Source && !Landscape(L,{},Y)){Finish(false);return;}
            Shoot(L,live,eye,target,fov,frame);
        }else if(!Route.frames.empty()){
            const bool still=Scene==TEXT("route");
            auto f=Route.view(frame/double(std::max(1,Total-1)));
            s.player=f.player;
            eye=s.head();target=eye+s.aim()*13.;fov=84.;
            city.Populate(s);
            if(still && Warmup==0)UE_LOG(LogTemp,Display,TEXT("SAO_WALK sample=%d original_time=%.2f height=%.2f"),
                              frame,f.time,s.player.foot.z);
        }else{
        const V foot{-1.05,-1.11,0.};
        int k=proof?frame%8:0;
        bool close=proof?k<4:Scene==TEXT("face");
        int person=proof?(k==2||k==6?1:k==7?2:0):0;
        auto motion=proof?(k==4?Move::Ready:k==5?Move::Slash:k==6?Move::Carry:Move::Idle):Move::Idle;
        const double phase=proof?(k==5?.447:.22):std::fmod(t/city.Cast.clips.duration(motion),1.);
        const double yaw=ain::pi+(proof?0.:.16*std::sin(t*.57));
        const double smile=proof?(k==2?.78:.1):smooth((t-2.)/1.8);
        auto& hero=city.Figures[0];
        V focus=foot+V{.14,-1.15,person==1?1.50:1.66};
        city.Cast.evaluate(hero.State,motion,phase,foot,yaw,person,proof?8.433:t,true,
                           k==4||k==5?Tool::Sword:Tool::Palm,1,smile,proof&&k==3?1.:-1.,&focus);
        city.Show(0,person);
        target=close?hero.State.pose.eyes-Z*.038:foot+Z*.923;
        double angle=proof?(k==1?1.06:k==5?-.56:.13):.51*std::sin(t*.85);
        double dist=close?.91:3.57;
        eye=target+V{dist*std::sin(angle),-dist*std::cos(angle),close?.014:.35};
        fov=close?37.:61.;
        drawWeapon(live,hero.State.prop);
        objects(live,s);boar(live,s);
        }
        if(!Landscape(L,eye,unit(target-eye))){Finish(false);return;}
        if(Scene==TEXT("entry_surface")){
            if(!L.Dressing->HoloGrid){Finish(false);return;}
            L.Dressing->EntryWave(s.arrival,s.arrival.phase<1.);
        }
#if !AINCRAD_VISIONOS
        // 在每帧地形分页与 Dressing->Tick 完成后应用梦幻光照时段与《起始之城》波前状态，
        // 确保双天体、体积云雾、路灯、萤火虫与全息网格扫描波前零闪烁同步。
        if(L.DreamLight){
            const EDreamMood mood=DreamMoodFor(Scene);
            if(mood!=EDreamMood::Standard)
                L.DreamLight->ApplyMood(mood,s.elapsed,eye+field::origin,L.Dressing.Get());
            if(Scene==TEXT("dream_materialize")){
                // 第 0~24 帧保持近处稳态实景 + 远处青蓝全息线框（radius=52m）；
                // 第 25~185 帧用指数缓出扫描波前（52m -> 4800m）：近景缓推过桥/溪/湖，远景平滑收束至地平线巨塔，
                // 避免 520m 硬切 bActive=false 造成 f175->176 全图远景瞬跳（实测 MAD 峰值 17.957）；
                // 第 186~240 帧自然全量进入永久稳态 SETTLED，彻底关闭波前与线框。
                const ain::V waveOrigin{122.,-2928.,10.};
                if(frame<186){
                    const float p=frame<=24?0.f:float(smooth((frame-24.)/160.));
                    const float radiusM=52.f*std::pow(92.3f,p);
                    const float bandW=32.f+64.f*p*p;
                    L.DreamLight->ApplyMaterializeWave(true,waveOrigin,radiusM,bandW,0.92f);
                    L.Dressing->SetMaterializeWave(true,waveOrigin,radiusM,bandW,0.92f);
                }else{
                    L.DreamLight->ApplyMaterializeWave(false,waveOrigin,9999.f,10.f,0.f);
                    L.Dressing->SetMaterializeWave(false,waveOrigin,9999.f,10.f,0.f);
                }
            }else if(IsDreamTake()){
                L.DreamLight->ApplyMaterializeWave(false,eye+field::origin,9999.f,10.f,0.f);
                L.Dressing->SetMaterializeWave(false,eye+field::origin,9999.f,10.f,0.f);
            }
        }
#endif
        L.Dressing->Flame.Draw(s,eye,true);
        L.Dressing->Display(SceneMesh,live,s);
#if !AINCRAD_VISIONOS
        if((IsFloor1Panorama()||Scene==TEXT("r9_flora_closeup")||Scene==TEXT("r9_bird_to_eye"))&&!Floor1HeroMounted){
            AActor* Host=Cast<AActor>(SceneMesh->GetOwner());
            MountFloor1HeroCluster(Host?Host:Pawn);
        }
        // 同步动态活树/年轮树桩/攀爬爬山虎/弹坑与碎岩刚体网格（独立 UProceduralMeshComponent，零干扰已 SETTLED 静态区块）。
        if(L.MagicShow)L.MagicShow->Sync(L.Game,L.Dressing->RealLeaf.Get(),nullptr);
#endif
        Camera->SetFieldOfView(float(fov));
        if(Scene==TEXT("neighbors")){
            const int cut=std::clamp(8*frame/std::max(8,Total),0,7);
            Camera->PostProcessSettings.AutoExposureBias=cut==0?-.66f:cut==5?-.83f:cut==1?-.86f:-.52f;
        }
        Camera->PostProcessSettings.DepthOfFieldFocalDistance=float(length(target-eye)*100.);
        const bool active=SpellTake(Scene)!=ain::visit::Action::Recall || Scene==TEXT("fight")||Scene==TEXT("tether")||Scene==TEXT("cut")||Scene==TEXT("meteor")||
            Scene==TEXT("recall")||Scene==TEXT("storm");
        if(IsDreamTake()){
            // 梦幻大场景按构图景别精细设置电影光圈：黄昏略浅虚化前景萤火虫，航拍/山川/巨石拱门/瀑布深景深保证云海、水底与藤蔓纤毫毕现。
            Camera->PostProcessSettings.DepthOfFieldFstop=
                Scene==TEXT("dream_twilight")?6.3f:
                (Scene==TEXT("dream_mountain")||Scene==TEXT("dream_vine_arch")||Scene==TEXT("dream_panoramic")||IsFloor1Panorama())?11.0f:
                (Scene==TEXT("dream_magic_play")?9.0f:8.0f);
        }else{
            Camera->PostProcessSettings.DepthOfFieldFstop=!Route.frames.empty()||active?13.0f:(length(target-eye)<1.3?4.1f:length(target-eye)>4.?7.f:3.2f);
        }
        Pawn->SetActorLocationAndRotation(FieldCM(eye),FieldCM(target-eye).Rotation());
        if(Warmup>0){--Warmup;return;}
        if(proof||Scene==TEXT("route")||Scene==TEXT("stills")||FParse::Param(FCommandLine::Get(),TEXT("SAOGasProbe")))Warmup=6;
        if(Events){
            for(auto& ev:s.events){
                if(ev.serial<=LastSound)continue;
                const double d=ain::length(ev.pos-eye);
                auto right=ain::unit(ain::cross(target-eye,Z));
                double pan=ain::dot(ain::unit(ev.pos-eye),right);
                std::fprintf(Events,"%d,%.5f,%s,%.5f,%d,%.3f,%.4f\n",Index,double(Index)/Rate,cueName(ev.cue),ev.level,ev.id,d,pan);
                LastSound=ev.serial;
            }
        }
        Pending=1;
        FScreenshotRequest::RequestScreenshot(FString(),false,false);
    }
};
