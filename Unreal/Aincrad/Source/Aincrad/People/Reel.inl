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
    TUniquePtr<FArchive> Stream;
    std::FILE* Source=nullptr;
    field::Regions Regions;
    TMap<int32,UProceduralMeshComponent*> Tiles;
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
        for(int round=0;round<200;++round){
            int changes=0;
            if(!Regions.tick(eye+field::origin,forward,1./Rate,
                [&](int id,bool shadow,const std::vector<field::RegionTri>& f){
                    Tiles.Add(id,L.Dressing->Page(shadow,f));++changes;
                },[&](int id){
                    if(auto** ptr=Tiles.Find(id)){(*ptr)->DestroyComponent();Tiles.Remove(id);++changes;}
                },120000,true))return false;
            if(!changes)break;
        }
        L.Dressing->Tick(L.Game,eye,true);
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
        auto cues=Base+TEXT("-events.csv");
        Events=std::fopen(TCHAR_TO_UTF8(*cues),"w");
        if(!Events)return false;
        std::fprintf(Events,"frame,time,cue,level,id,distance,pan\n");
        if(Scene==TEXT("tour") || Scene==TEXT("route") || Scene==TEXT("shoreview")){
            FString data=folder/(Scene==TEXT("shoreview")?TEXT("shore.csv"):TEXT("full.csv"));
            if(!Route.read(TCHAR_TO_UTF8(*data)))return false;
        }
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
        s.mode=Entry::Field;s.page=Page::Hidden;
        if(!IsGameplay())s.elapsed=s.sim.now=t;
        V eye{},target{};double fov=46.;
        Model live;live.volumetric=L.Dressing->Flame.Ready();
        if(IsGameplay()){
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
        L.Dressing->Flame.Draw(s,eye,true);
        L.Dressing->Display(SceneMesh,live,s);
        Camera->SetFieldOfView(float(fov));
        Camera->PostProcessSettings.DepthOfFieldFocalDistance=float(length(target-eye)*100.);
        const bool active=SpellTake(Scene)!=ain::visit::Action::Recall || Scene==TEXT("fight")||Scene==TEXT("tether")||Scene==TEXT("cut")||Scene==TEXT("meteor")||
            Scene==TEXT("recall")||Scene==TEXT("storm");
        Camera->PostProcessSettings.DepthOfFieldFstop=!Route.frames.empty()||active?13.0f:(length(target-eye)<1.3?4.1f:length(target-eye)>4.?7.f:3.2f);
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
