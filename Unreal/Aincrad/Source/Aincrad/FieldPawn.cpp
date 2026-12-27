#include "FieldPawn.h"
#include "InputRecovery.h"
#include "UnrealClient.h"
#include "HAL/PlatformMisc.h"
#include "Camera/CameraComponent.h"
#if WITH_EDITOR
#include "AssetCompilingManager.h"
#endif
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#if !AINCRAD_VISIONOS
#include "Components/VolumetricCloudComponent.h"
#include "Components/LocalFogVolumeComponent.h"
#include "Components/RectLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#endif
#include "Camera/PlayerCameraManager.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"
#include "HeadMountedDisplayFunctionLibrary.h"
#include "IXRTrackingSystem.h"
#include "Engine/GameViewportClient.h"
#include "InputCoreTypes.h"
#include "Misc/CoreDelegates.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "Sound/SoundBase.h"
#include "Play/Draw.h"
#include "Play/HandFrame.h"
#include "People/Resident.h"
#include "People/FirstPerson.h"
#include "People/Grove.h"
#include "People/Tour.h"
#include "People/Trade.h"
#include "People/TownLife.h"
#include "Play/Combustion.h"
#include "Play/Storm.h"
#include "People/ActionTake.h"
#include "Play/Plants.h"
#include "UObject/StrongObjectPtr.h"
#if !UE_BUILD_SHIPPING && PLATFORM_MAC
#include "SpatialLens.h"
#endif
#include "Play/StageInput.h"
#include "Play/ContactInk.h"
#include "Play/PlayerLook.h"
#include "Play/LivingVine.h"
#include "Spatial/Finish.h"
#include "Spatial/Climate.h"

#if AINCRAD_VISIONOS
#include "Vision/FieldState.h"
#elif defined(SAO_UI_REHEARSAL)
#include "RenderTimer.h"
#include "DynamicRHI.h"
#include "ImageUtils.h"
#include "Vision/SpatialPane.h"
#include "Vision/Battle.h"
#include "Vision/ImmersiveArt.h"
#include "Play/GlassSurface.h"
#include "Math/RotationMatrix.h"
#endif
namespace field=ain::play;
namespace {struct FResidentScene;struct FSAOReel;struct FFieldDressing;struct FDreamLighting;struct FMagicPlayShow;}
struct FFieldRuntime
{
#if AINCRAD_VISIONOS
    FFieldVision Vision;
    int HeroVariant=0;
    bool LookApplied=false;
    void ApplyEntrance(){
        if(LookApplied)return;
        const int saved=field::entranceLook();
        if(saved<0)return;
        const auto pick=field::PlayerLook::decode(saved);
        HeroVariant=pick.hero;
        Game.tryWardrobe=true;
        Game.clothing.layer=pick.layer;
        LookApplied=true;
        UE_LOG(LogTemp,Display,TEXT("SAO_TRAVELER hero=%d layer=%d"),HeroVariant,int(pick.layer));
    }
#endif
    ain::World Base;
    field::Session Game;
    TSharedPtr<FResidentScene> People;
    TSharedPtr<FFieldDressing> Dressing;
#if !AINCRAD_VISIONOS
    // Mac 次世代大气、体积云雾、飞瀑水幕与三大电影布光控制器（VisionOS 路径严格隔离）
    TSharedPtr<FDreamLighting> DreamLight;
    // 实机可破坏世界（树/土/山体）与年轮生长/时间魔法独立动态渲染器（不碰静态 SETTLED 区块）
    TSharedPtr<FMagicPlayShow> MagicShow;
#endif
#if PLATFORM_MAC && !UE_BUILD_SHIPPING
    TSharedPtr<FSAOReel> Reel;
#endif
    field::Interface UI;
    field::Command Input;
    field::WorldButton AttackButton[2]{},MouseAttack{};
    field::xr::HandFrame Tracking;
    std::vector<field::Packet> Messages;
    field::Finger Pad[2]{};
    double Stick[2][2]{},LastHandChange[2]{};
    bool Trigger[2]{},Button[2]{},Back[2]{},HasPose=false,Paused=false,Neutral=false,Latched[2]{};
    bool bDeskHold=false,bBitePose=false,bListening=false,bWaitingSave=false;
    int DeskHand=1;
    int ProbeFrame=-1;
#if !UE_BUILD_SHIPPING && PLATFORM_MAC
    TSharedPtr<SAOOptics::ILayer> VerifyLens;
#endif
    int Ticks=0,TrackedFrames=0;
    double FrameStart=0;
    double VoiceUntil=0,NextSave=0,Turn=0,CurrentReach=.56;
    uint64 Heard=0,SavedRevision=0,PendingTap=0;
    int TapTarget=-1;
    FVector Initial=FVector::ZeroVector;
    FString Path;
    field::InkPlan Print;
#if !AINCRAD_VISIONOS
    uint64 PanelLayout=0;
#endif
};
namespace {
FVector FieldCM(ain::V p){return FVector(p.y*100.,p.x*100.,p.z*100.);}
ain::V LocalMetres(FVector P){return {P.Y*.01,P.X*.01,P.Z*.01};}
template<typename T>
T* Fixture(AActor* Owner){
    T* Item=NewObject<T>(Owner);
    Item->SetMobility(EComponentMobility::Movable);
    if(Owner->GetRootComponent())Item->SetupAttachment(Owner->GetRootComponent());
    else Owner->SetRootComponent(Item);
    Owner->AddInstanceComponent(Item);
    Item->RegisterComponent();
    return Item;
}
UProceduralMeshComponent* FieldMesh(AActor* Stage,UMaterialInterface* Material,bool Shadow=true){
    auto* Output=Fixture<UProceduralMeshComponent>(Stage);
    Output->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Output->SetCanEverAffectNavigation(false);
    Output->SetCastShadow(Shadow);
    if(Material)Output->SetMaterial(0,Material);
    return Output;
}
void Triangle(FProcMeshSection& Buffer,const ain::Tri& T,int Shade,ain::V offset={}){
    const FVector A=FieldCM(T.a+offset),B=FieldCM(T.b+offset),C=FieldCM(T.c+offset);
    const FVector Normal=FVector::CrossProduct(C-A,B-A).GetSafeNormal();
    if(Normal.IsNearlyZero())return;
#if AINCRAD_VISIONOS
    auto Paint=Shade>=128?field::avatar::material(Shade):Shade>=field::xr::Thumb?field::xr::light(Shade):field::pigment(Shade);
#else
    auto Paint=field::pigment(Shade);
#endif
    const float gain=FMath::Clamp(float((T.tone-std::floor(T.tone))*1.455),.142f,1.25f);
    FColor Color=FLinearColor(float(Paint.r)*gain,float(Paint.g)*gain,float(Paint.b)*gain,
                              FMath::Clamp(float(Paint.glow*.25),0.f,1.f)).ToFColor(false);
    FProcMeshVertex Vert;
    int surface=0;
    double repeat=1.9;
    float rough=.676f;
    using namespace ain::play::dye;
    switch(Shade){
        // 地表草甸与湖岸湿草统一映射至草岩图集槽位 5，配合 M_Land 顶点色表达干湿色差。
        case Grass:surface=5;repeat=5.2;rough=.90f;break;
        case 29:surface=5;repeat=4.4;rough=.84f;break; // Finish::Spring（湖岸湿润草滩）
        case Setts:surface=1;repeat=2.46;break;
        case Marble:case Chalk:case Stone:surface=2;repeat=3.4;break;
        case Wall:case Terra:surface=6;repeat=3.38;break;
        case Sand:case Dirt:surface=8;repeat=3.2;rough=.88f;break;
        case Brass:case DarkGold:case Iron:case Steel:case Silver:case Gold:surface=3;repeat=1.16;break;
        case Wood:case Grain:case Bark:case BarkFace:surface=7;repeat=2.16;break;
        case Rough:case Basalt:case Slate:surface=4;repeat=3.1;rough=.86f;break;
        default:break;
    }
    Vert.UV1=FVector2D(surface,rough);
    if(Shade>=Rime && Shade<=Condensation)Vert.UV2=FVector2D(Shade-Rime+1,T.tone-Shade);
    const FVector absolute=Normal.GetAbs();
    const bool top=absolute.Z>=FMath::Max(absolute.X,absolute.Y);
    const FVector along=top||absolute.X<=absolute.Y?FVector::ForwardVector:FVector::RightVector;
    const FVector down=top?FVector::RightVector:-FVector::UpVector;
    const FVector tangent=(along-Normal*FVector::DotProduct(along,Normal)).GetSafeNormal();
    auto project=[&](const FVector& P){
        return FVector2D(FVector::DotProduct(P,along),FVector::DotProduct(P,down))/(repeat*100.);
    };
    const auto uv=project(A);
    const FVector2D tile(std::floor(uv.X),std::floor(uv.Y));
    Vert.Normal=Normal;Vert.Tangent=FProcMeshTangent(tangent,FVector::DotProduct(FVector::CrossProduct(Normal,tangent),down)<0.);
    Vert.Color=Color;
    for(const FVector& Pos:{A,B,C}){
        Vert.Position=Pos;
        Vert.UV0=project(Pos)-tile;
        Buffer.SectionLocalBox+=Pos;
        Buffer.ProcIndexBuffer.Add(Buffer.ProcVertexBuffer.Add(Vert));
    }
}
void Complete(UProceduralMeshComponent* Mesh,FProcMeshSection& Buffer){
    Buffer.bEnableCollision=false;Mesh->SetProcMeshSection(0,Buffer);
}
#if !AINCRAD_VISIONOS
void BuildFields(AActor* Stage,UMaterialInterface* Material,const ain::World& World){
    // One copy of the floor-one context and the same metre-based survey.
    // Thin far decorations do not need shadow casters on mobile.
    FProcMeshSection B;
    auto flush=[&](bool shadow=true){
        if(!B.ProcIndexBuffer.Num())return;
        Complete(FieldMesh(Stage,Material,shadow),B);B=FProcMeshSection{};
    };
    for(const auto& Region:World.parts){
        if(Region.floor!=1 && Region.floor!=2)continue;
        if(Region.name=="F02.Plate" || Region.name=="F02.Boundary")continue;
        bool far=Region.name.find("Basal.")==0 || Region.name.find("Shell.")==0;
        if(far)continue;
        for(const auto& T:Region.tris){
            const ain::V p=(T.a+T.b+T.c)/3.-field::origin;
            bool ground=Region.name=="F01.Terrain" || Region.name=="F01.Plate" || Region.name=="F01.Lake";
            if(!ground && ain::dot(p,p)>1750.*1750.)continue;
            if(Region.name=="F01.Plate" && p.z< -11.)continue;
            int key=int(ain::finishOf(Region,T));
            if(Region.name=="F01.Terrain" && field::inPond(p))key=5;
            Triangle(B,T,key,-field::origin);
            if(B.ProcVertexBuffer.Num()>66000)flush(!ground);
        }
        flush(Region.name!="F01.Terrain" && Region.name!="F01.Plate");
    }
    field::Model scenery;
    field::scenery(scenery);
    for(auto& piece:scenery.w.parts){
        const bool foliage=piece.name=="NorthFields.Bracken";
        int i=0;
        for(const auto& T:piece.tris){
#if AINCRAD_VISIONOS
            if(foliage && ((i++/9)%3!=0) && T.a.y>8.)continue;
#else
            (void)i;
#endif
            Triangle(B,T,int(T.tone));
            if(B.ProcVertexBuffer.Num()>72000)flush(!foliage);
        }
        flush(!foliage);
    }
}
void PlacePanel(UProceduralMeshComponent* Target,const field::Interface& UI,uint64& layout){
    const auto& plane=UI.plane;
    const auto rotation=FRotationMatrix::MakeFromXY(FieldCM(plane.r.y),FieldCM(plane.r.x)).ToQuat();
    Target->SetWorldLocationAndRotation(FieldCM(plane.p),rotation);
    field::InkPlan::Hash key;
    const auto& windows=UI.windows;
    for(auto layer:{field::ArmWindows::Map,field::ArmWindows::GM}){
        const auto& w=windows.get(layer);
        key.add(w.open);
        if(!w.open)continue;
        const auto p=plane.local(w.pose.p);
        const auto x=plane.r.local(w.pose.r.x);
        key.number(p.x);key.number(p.y);key.number(p.z);key.number(x.x);key.number(x.y);
    }
    if(layout==key.v && Target->GetNumSections()>0)return;
    layout=key.v;
    FProcMeshSection shape;
    auto strip=[&](int id,double start,double end,int slices){
        const int base=shape.ProcVertexBuffer.Num();
        for(int i=0;i<=slices;i++){
            const double x=start+(end-start)*i/slices;
            for(int j=0;j<2;j++){
                FProcMeshVertex v;
                const auto point=UI.position(id,x,900.*j);
                const auto normal=ain::unit(UI.position(id,x,900.*j,.001)-point);
                v.Position=FieldCM(plane.local(point));v.Color=FColor::White;
                v.Normal=FieldCM(plane.r.local(normal)).GetSafeNormal();
                v.Tangent=FProcMeshTangent(FieldCM(plane.r.local(ain::cross(field::Z,normal))).GetSafeNormal(),false);
                v.UV0={UI.inkX(id,x)/1600.,double(j)};
                shape.SectionLocalBox+=v.Position;shape.ProcVertexBuffer.Add(v);
            }
            if(i)for(int k:{0,3,2,0,1,3})shape.ProcIndexBuffer.Add(base+2*(i-1)+k);
        }
    };
    strip(5,0.,windows.any()?1350.:1600.,1);
    if(windows.map.open)strip(32,617.,1217.,36);
    if(windows.gm.open)strip(53,598.,1198.,36);
    Complete(Target,shape);
}
#endif
void ReplaceInk(UTexture2D* Panel,const field::Interface& UI,const field::Session& S,field::InkArea Area={}){
    int32 W=Panel->GetSizeX(),H=Panel->GetSizeY();
    std::vector<uint8_t> Pixels;
    if(Area.whole())Area={0,0,W,H};
    field::paintPanel(UI,S,W,H,Pixels,nullptr,Area);
    W=Area.w;H=Area.h;
    if(Pixels.size()!=size_t(W*H*4))return;
    auto* Bytes=static_cast<uint8*>(FMemory::Malloc(Pixels.size()));
    FMemory::Memcpy(Bytes,Pixels.data(),Pixels.size());
    auto* Rect=new FUpdateTextureRegion2D(Area.x,Area.y,0,0,W,H);
    Panel->UpdateTextureRegions(0,1,Rect,W*4,4,Bytes,
        [](uint8* Data,const FUpdateTextureRegion2D* Regions){FMemory::Free(Data);delete Regions;});
}
#include "People/Residents.inl"
#include "People/Embers.inl"
#include "People/Dressing.inl"
#if !AINCRAD_VISIONOS
#include "People/DreamLighting.inl"
#include "People/MagicPlayShow.inl"
#endif
#if SAO_SPATIAL_UI
#include "Vision/MenuGlass.inl"
#endif
#if PLATFORM_MAC && !UE_BUILD_SHIPPING
#include "People/Reel.inl"
#endif
#if AINCRAD_VISIONOS
#include "Vision/Surface.inl"
#include "Vision/Optics.inl"
#include "Vision/ImmersiveFrame.inl"
#endif
}
AFieldPawn::AFieldPawn(){
    PrimaryActorTick.bCanEverTick=true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("FieldOrigin")));
    Eyes=CreateDefaultSubobject<UCameraComponent>(TEXT("Eyes"));
    Eyes->SetupAttachment(GetRootComponent());Eyes->bUsePawnControlRotation=false;
    Eyes->bLockToHmd=AINCRAD_VISIONOS!=0;Eyes->SetFieldOfView(88.f);
}
void AFieldPawn::BeginPlay(){
    Super::BeginPlay();
    State=MakeShared<FFieldRuntime>();
    auto& L=*State;
#if !AINCRAD_VISIONOS
    if(!FParse::Param(FCommandLine::Get(),TEXT("SAOStreamCapture")))ain::build(L.Base);
#endif
    L.Path=FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("SaveGames/FirstFloor.v6"));
#if AINCRAD_VISIONOS
    L.Game.kept.fruit.stowed=true;
#endif
    bool Clean=FParse::Param(FCommandLine::Get(),TEXT("NewVisit"));
    if(Clean)L.Path.Empty();
#if !UE_BUILD_SHIPPING && !AINCRAD_VISIONOS
    if(FParse::Param(FCommandLine::Get(),TEXT("SAOProbe"))){L.ProbeFrame=0;L.Path.Empty();}
#if PLATFORM_MAC
    FString ReelName;
    if(FParse::Value(FCommandLine::Get(),TEXT("SAOReel="),ReelName)){
        L.Path.Empty();L.ProbeFrame=-1;
        L.Reel=MakeShared<FSAOReel>();
        if(!L.Reel->StartTake(ReelName)){L.Reel->Finish(false);return;}
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("SAOLensProof"))){
        L.ProbeFrame=0;L.Path.Empty();L.VerifyLens=SAOOptics::Create();
    }
#endif
#endif
    TArray<uint8> File;
    FString ReadPath=L.Path;
    for(const TCHAR* Legacy : {TEXT("SaveGames/FirstFloor.v5"),TEXT("SaveGames/FirstFloor.v4")}){
        if(ReadPath.IsEmpty() || IFileManager::Get().FileExists(*ReadPath))break;
        ReadPath=FPaths::Combine(FPaths::ProjectSavedDir(),Legacy);
    }
    if(!ReadPath.IsEmpty() && FFileHelper::LoadFileToArray(File,*ReadPath) && File.Num()>0){
        std::vector<uint8_t> copy(File.GetData(),File.GetData()+File.Num());
        if(L.Game.load(copy)){
            FDateTime stamp=IFileManager::Get().GetTimeStamp(*ReadPath);
            L.Game.offline(FMath::Clamp((FDateTime::UtcNow()-stamp).GetTotalSeconds(),0.,86400.*7.));
            L.SavedRevision=L.Game.kept.revision;
#if AINCRAD_VISIONOS
            L.Vision.RestoreFacing=true;
#endif
        }
    }
#if AINCRAD_VISIONOS
    L.ApplyEntrance();
#endif
    FString TrialArmour;
    if(FParse::Value(FCommandLine::Get(),TEXT("SAOArmor="),TrialArmour)){
        using Layer=ain::wear::Layer;
        if(TrialArmour.Equals(TEXT("cloth"),ESearchCase::IgnoreCase)){
            L.Game.tryWardrobe=true;L.Game.clothing.layer=Layer::Cloth;
        }
        if(TrialArmour.Equals(TEXT("soft"),ESearchCase::IgnoreCase)){
            L.Game.tryWardrobe=true;L.Game.clothing.layer=Layer::Quilted;
        }
        if(TrialArmour.Equals(TEXT("hard"),ESearchCase::IgnoreCase)){
            L.Game.tryWardrobe=true;L.Game.clothing.layer=Layer::Plate;
        }
        UE_LOG(LogTemp,Display,TEXT("SAO_WEAR enabled=%d layer=%d"),int(L.Game.tryWardrobe),int(L.Game.clothing.layer));
    }
    Stage=GetWorld()->SpawnActor<AActor>();Fixture<USceneComponent>(Stage);
    Finish=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Runtime/M_Field.M_Field"));
    auto* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Runtime/M_Glass.M_Glass"));
    if(!Finish||!Material){UE_LOG(LogTemp,Error,TEXT("SAO missing runtime materials"));return;}
#if AINCRAD_VISIONOS
    auto& View=L.Vision;
    if(!FParse::Param(FCommandLine::Get(),TEXT("SAONoOptics")))View.Optics=SAOOptics::Create();
    L.Game.arrival.enabled=View.Optics && View.Optics->CompositesGlass();
    View.VoiceEnabled=field::voiceOptIn();
    L.People=MakeShared<FResidentScene>();
    if(!L.People->Open(Stage))L.People.Reset();
    else L.People->OpenPlayer(L.HeroVariant);
    UE_LOG(LogTemp,Display,TEXT("SAO_CAST loaded=%d"),int(L.People.IsValid()));
    const bool FromSource=field::avatarReady();
    UE_LOG(LogTemp,Display,TEXT("SAO_AVATAR mesh=%d"),int(FromSource));
    View.HaveDisk=View.open();
    View.HaveFloor=View.HaveDisk&&View.Stream.collision(L.Base,L.Game.player.foot);
    View.Problem=View.HaveFloor?EFieldHint::Clear:EFieldHint::ReadFailure;
    L.Dressing=MakeShared<FFieldDressing>();
    if(!L.Dressing->Open(Stage))L.Dressing.Reset();
    Surfaces=L.Dressing?L.Dressing->Ground.Get():LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Runtime/M_FieldMobile.M_FieldMobile"));
    if(!Surfaces)Surfaces=Finish;
    SpawnFieldShell(Stage,Finish,Material,L);
    if(L.Dressing && L.Dressing->Sky)View.Sky->SetMaterial(0,L.Dressing->Sky.Get());
    L.Vision.Props->SetMaterial(0,Surfaces);
    for (const TCHAR* cue:{TEXT("sweep"),TEXT("edge"),TEXT("ash"),TEXT("collapse"),TEXT("rime"),TEXT("fault"),TEXT("ink"),TEXT("lift"),TEXT("plunge"),TEXT("pearls")}){
        ImpactLibrary.Add(LoadObject<USoundBase>(nullptr,*FString::Printf(TEXT("/Game/Runtime/Audio/Legacy_%s.Legacy_%s"),cue,cue)));
    }
    UE_LOG(LogTemp,Display,TEXT("SAO_BOOT pages=%d collision=%d resume=%d near_cm=%.2f scale=%.2f"),
            int(View.HaveDisk),int(L.Base.faces.size()),int(View.RestoreFacing),float(GNearClippingPlane),
            GetWorld()->GetWorldSettings()->WorldToMeters);
#else
#if PLATFORM_MAC && !UE_BUILD_SHIPPING
    if(L.Reel){
        L.People=MakeShared<FResidentScene>();
        L.Dressing=MakeShared<FFieldDressing>();
        if(!L.People->Open(Stage) || !L.Dressing->Open(Stage)){L.Reel->Finish(false);return;}
        Surfaces=L.Dressing->Ground.Get();
    }else if(!L.Reel)
#endif
    BuildFields(Stage,Finish,L.Base);
#endif
    Actors=FieldMesh(Stage,L.Dressing?L.Dressing->Ground.Get():Finish.Get());
    Optics=UMaterialInstanceDynamic::Create(Material,this);
    Glass=FieldMesh(Stage,Optics,false);
#if AINCRAD_VISIONOS
    Panel=UTexture2D::CreateTransient(2048,1152,PF_B8G8R8A8);
    L.Vision.Main.Mesh=Glass;L.Vision.Main.Pixels=Panel;
    Glass->SetTranslucentSortPriority(9);
#elif defined(SAO_UI_REHEARSAL)
    Panel=UTexture2D::CreateTransient(2048,1152,PF_B8G8R8A8);
    Glass->SetTranslucentSortPriority(9);
#else
    Panel=UTexture2D::CreateTransient(1600,900,PF_B8G8R8A8);
#endif
    Panel->SRGB=true;
    Panel->NeverStream=true;Panel->Filter=TF_Bilinear;Panel->UpdateResource();
    Optics->SetTextureParameterValue(TEXT("Panel"),Panel);
    for(int i=0;i<=int(field::Sound::Foot);++i){
        const FString Cue=UTF8_TO_TCHAR(field::cueName(field::Sound(i)));
        Library.Add(LoadObject<USoundBase>(nullptr,*FString::Printf(TEXT("/Game/Runtime/Audio/%s.%s"),*Cue,*Cue)));
    }
    KeyLight=Fixture<UDirectionalLightComponent>(Stage);
    KeyLight->SetWorldRotation(FRotator(-41.,54.,0));KeyLight->SetIntensity(5.73f);
    KeyLight->SetLightColor(FLinearColor(1,.898f,.741f));
    KeyLight->SetAtmosphereSunLight(true);
    KeyLight->SetDynamicShadowDistanceMovableLight(4400.f);
    auto* Fill=Fixture<USkyLightComponent>(Stage);Fill->SetCastShadows(false);
    Fill->SetIntensity(1.01f);Fill->SetWorldLocation({0,0,700});
#if !AINCRAD_VISIONOS
    auto* SkyAtmo=Fixture<USkyAtmosphereComponent>(Stage);
    L.DreamLight=MakeShared<FDreamLighting>();
    L.DreamLight->Init(Stage,KeyLight,Fill,SkyAtmo,Eyes);
    L.MagicShow=MakeShared<FMagicPlayShow>();
    L.MagicShow->Init(Stage,L.Dressing?L.Dressing->RealLeaf.Get():nullptr,Finish);
#else
    // Do not bake black cubemaps while the entry shell is loading.
    KeyLight->SetDynamicShadowDistanceMovableLight(1900.f);
    KeyLight->SetDynamicShadowCascades(2);
    KeyLight->SetIntensity(4.19f);
    Fill->SetIntensity(1.33f);
#endif
#if PLATFORM_MAC && !UE_BUILD_SHIPPING
    if(L.Reel){
        // 仅非梦幻旧镜头保留历史基线曝光与补光，确保回归零漂移；
        // 梦幻分镜（dream_* / f1_*）完全交由 FDreamLighting 按黄金晨曦/翡翠正午/紫罗兰黄昏精准掌控。
        if(!L.Reel->IsDreamTake()){
            auto* Key=Fixture<UDirectionalLightComponent>(Stage);
            Key->SetWorldRotation(FRotator(-29.,-35.,0));Key->SetIntensity(1.19f);
            Key->SetLightColor(FLinearColor(1.,.847,.72));Key->SetCastShadows(false);
            Fill->SetIntensity(.85f);
            KeyLight->SetDynamicShadowDistanceMovableLight(9200.f);
            auto& post=Eyes->PostProcessSettings;
            post.bOverride_VignetteIntensity=true;post.VignetteIntensity=.31f;
            post.bOverride_AutoExposureMethod=true;post.AutoExposureMethod=AEM_Manual;
            post.bOverride_AutoExposureBias=true;post.AutoExposureBias=-1.08f;
            post.bOverride_AutoExposureApplyPhysicalCameraExposure=true;
            post.AutoExposureApplyPhysicalCameraExposure=false;
            post.bOverride_ColorSaturation=true;
            post.ColorSaturation=FVector4(1.,.99,1.,.96);
            post.bOverride_DepthOfFieldFocalDistance=true;
            post.bOverride_DepthOfFieldFstop=true;
            post.bOverride_DepthOfFieldSensorWidth=true;post.DepthOfFieldSensorWidth=36.f;
            Eyes->PostProcessBlendWeight=1.f;
        }else{
            auto& post=Eyes->PostProcessSettings;
            post.bOverride_DepthOfFieldFocalDistance=true;
            post.bOverride_DepthOfFieldFstop=true;
            post.bOverride_DepthOfFieldSensorWidth=true;post.DepthOfFieldSensorWidth=36.f;
            Eyes->PostProcessBlendWeight=1.f;
        }
#if WITH_EDITOR
        FAssetCompilingManager::Get().FinishAllCompilation();
#endif
    }else if(L.DreamLight){
        // 桌面互动游玩默认开启翡翠正午，让玩家打开即进入次世代梦幻大气与水体体验。
        L.DreamLight->ApplyMood(EDreamMood::EmeraldNoon,0.0,L.Game.head()+field::origin,L.Dressing.Get());
    }
#endif
    FCoreDelegates::ApplicationWillDeactivateDelegate.AddUObject(this,&AFieldPawn::Suspend);
    FCoreDelegates::ApplicationHasReactivatedDelegate.AddUObject(this,&AFieldPawn::Resume);
    FCoreDelegates::ApplicationWillEnterBackgroundDelegate.AddUObject(this,&AFieldPawn::Suspend);
    FCoreDelegates::ApplicationHasEnteredForegroundDelegate.AddUObject(this,&AFieldPawn::Resume);
#if defined(SAO_UI_REHEARSAL)
    if(L.Reel)L.Reel->MenuPanel=Panel;
#endif
    L.UI.systemReduce=field::systemReducesMotion();
    L.UI.draw(L.Game);ApplyPose();
    Compose();
#if !AINCRAD_VISIONOS
    Fill->RecaptureSky();
#endif
    field::beginNative();
    UE_LOG(LogTemp,Display,TEXT("SAO_FIELD_START objects=%d sound_slots=%d"),int(L.Base.parts.size()),Library.Num());
}
void AFieldPawn::Desktop(float Dt,APlayerController* PC){
    auto& L=*State;auto& S=L.Game;auto& C=L.Input;auto& UI=L.UI;
    auto key=[&](const FKey& K){return PC->IsInputKeyDown(K);};
    auto pressed=[&](const FKey& K){return PC->WasInputKeyJustPressed(K);};
    auto released=[&](const FKey& K){return PC->WasInputKeyJustReleased(K);};
    auto axis=[&](const FKey& A,const FKey& B){return double(key(A))-double(key(B));};
    const bool Menu=S.page!=field::Page::Hidden || S.toolsOpen();
    float DX=0,DY=0;PC->GetInputMouseDelta(DX,DY);
    C.look=true;
    C.yaw=S.player.yaw+(Menu?0:DX*.0025)+axis(EKeys::Right,EKeys::Left)*Dt*1.74;
    C.pitch=S.player.pitch+(Menu?0:DY*.0025)+axis(EKeys::Up,EKeys::Down)*Dt*1.32;
    C.drive=axis(EKeys::W,EKeys::S);C.strafe=axis(EKeys::D,EKeys::A);C.guard=key(EKeys::G);
    bool leftMouse=pressed(EKeys::LeftMouseButton);
    int id=-1;
    if(Menu){
        float U,V;
        if(PC->GetMousePosition(U,V)){
            FVector At,Ray;
            if(PC->DeprojectScreenPositionToWorld(U,V,At,Ray)){
                const auto from=LocalMetres(At),direction=ain::unit(LocalMetres(Ray));
                id=UI.selectRay(from,direction);
#if !SAO_SPATIAL_UI
                if(field::ArmWindows::handle(id) && leftMouse){
                    ain::V hit;const auto layer=field::ArmWindows::layer(id);
                    if(UI.projectRay(layer,from,direction,hit))
                        UI.windows.begin(id,UI.frame(layer).at(hit)-UI.windows.base);
                }
                if(UI.windows.moving!=field::ArmWindows::Book && key(EKeys::LeftMouseButton)){
                    ain::V hit;const auto layer=UI.windows.moving;
                    if(UI.projectRay(layer,from,direction,hit))UI.windows.drag(UI.frame(layer).at(hit)-UI.windows.base);
                }else if(id==32 || UI.chart.panning){
                    ain::V uv;
                    if(UI.mapRay(from,direction,uv)){
                        if(leftMouse && id==32)UI.mapGrab(0,uv);
                        if(UI.chart.panning && !UI.chart.pan(uv))UI.mapRelease(true);
                    }else if(UI.chart.panning)UI.mapRelease(true);
                }
                if(!UI.chart.panning && UI.windows.moving==field::ArmWindows::Book &&
                   UI.pointerSlider(C,from,direction,leftMouse,key(EKeys::LeftMouseButton)))id=UI.pointerTrack;
#endif
            }
        }
        UI.changeFocus(id,S.elapsed);
#if !SAO_SPATIAL_UI
        if(!key(EKeys::LeftMouseButton)){
            UI.pointerOnRail=false;UI.windows.moving=field::ArmWindows::Book;
            if(UI.chart.panning)UI.mapRelease(!released(EKeys::LeftMouseButton));
        }
#endif
        if(leftMouse && id!=74 && id!=39 && id!=32)UI.accept(C,id,field::InputType::Desktop,S.elapsed);
    }
    if(pressed(EKeys::Enter)||pressed(EKeys::Gamepad_FaceButton_Bottom))
        C.order=S.mode==field::Entry::Idle?field::Order::Enter:S.mode==field::Entry::Paused?field::Order::Resume:field::Order::Challenge;
    if(pressed(EKeys::Escape) || pressed(EKeys::RightMouseButton)){C.order=field::Order::Back;C.cancel=!Menu;}
    if(pressed(EKeys::Tab))C.order=field::Order::Spells;
    if(pressed(EKeys::B))C.order=field::Order::Arts;
    if(pressed(EKeys::I))C.order=field::Order::Satchel;
    if(pressed(EKeys::P))C.order=S.mode==field::Entry::Paused?field::Order::Resume:field::Order::Leave;
    if(pressed(EKeys::T))C.order=field::Order::Appearance;
    if(S.canPlay() && pressed(EKeys::M))C.order=S.mapOpen?field::Order::CloseMap:field::Order::Map;
    if(S.canPlay() && pressed(EKeys::F9)){UI.gmTab=3;C.order=S.gmOpen?field::Order::CloseGM:field::Order::GM;}
    if(pressed(EKeys::Q))C.order=field::Order::Swap;
    if(pressed(EKeys::K))C.order=field::Order::Chop;
    if(pressed(EKeys::R))C.order=field::Order::Restart;
    if(pressed(EKeys::O))C.order=field::Order::Open;
    if(pressed(EKeys::E))C.interact=true;
    const FKey Digits[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine,EKeys::Zero};
    for(int32 I=0;I<10;I++)if(pressed(Digits[I])){
        if(I==3 && (key(EKeys::LeftShift)||key(EKeys::RightShift))){
            // Shift+4 触发独立时间催熟魔法：令前方范围内的活树年轮暴长并抽枝成参天古木。
            S.applyTimeGrowAt(S.feet()+field::heading(S.player.yaw)*6.0,11.0,22.0);
        }else{
            C.choose=I;C.book=S.page==field::Page::Arts?field::Tool::Sword:field::Tool::Spell;
        }
    }
    if(S.canPlay()){
        L.MouseAttack.route(C,leftMouse,released(EKeys::LeftMouseButton),!Menu);
        C.press|=pressed(EKeys::F);
        C.release|=released(EKeys::F);
        double forward=PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftY);
        double side=PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftX);
        if(std::abs(forward)>.16)C.drive=forward;
        if(std::abs(side)>.16)C.strafe=side;
    }
    else L.MouseAttack={};
    if(pressed(EKeys::H) && S.kept.fruit.hand>=0){
        L.DeskHand=1-S.kept.fruit.hand;C.trade=true;
    }
    if(pressed(EKeys::Z)){
        if(S.kept.fruit.hand<0){
            if(ain::length(S.kept.fruit.pose.p-S.head())<1.36){
                L.DeskHand=S.dominant;L.bDeskHold=true;L.bBitePose=false;
            }
        }else L.bDeskHold=false;
    }
    if(pressed(EKeys::X) && L.bDeskHold)L.bBitePose=!L.bBitePose;
    C.bite=pressed(EKeys::C);C.rollApple=key(EKeys::V);
    auto basis=field::axes(S.player.yaw,S.player.pitch);
    for(int j=0;j<2;j++){
        int side=j?1:-1;
        auto& H=C.palms[j];H.valid=true;
        H.grasp={S.head()+basis.world({side*.203,.436,-.187}),basis};
        if(L.bDeskHold && j==L.DeskHand){
            H.held=true;
            ain::V target=S.head()+basis.world({side*.115,.413,-.059});
            if(L.bBitePose)target=S.mouth();
            if(key(EKeys::LeftShift))target=field::tray+field::Z*.089;
            H.grasp.p=S.kept.fruit.hand<0 || C.trade?S.kept.fruit.pose.p:
                S.kept.fruit.pose.p+field::clampLength(target-S.kept.fruit.pose.p,Dt*1.47);
        }
        H.tip=H.grasp.p+basis.y*.086;
    }
}
void AFieldPawn::Tracked(float Dt,APlayerController* PC){
#if AINCRAD_VISIONOS
#include "Vision/HandInput.inl"
#else
    Desktop(Dt,PC);
#endif
}
void AFieldPawn::Tick(float DeltaSeconds){
    Super::Tick(DeltaSeconds);
    if(!State || !Actors || State->Paused)return;
    auto* PC=Cast<APlayerController>(GetController());
    if(!PC||!PC->IsLocalController())return;
    auto& L=*State;
#if PLATFORM_MAC && !UE_BUILD_SHIPPING
    if(L.Reel){
        PC->bShowMouseCursor=false;
        L.Reel->Render(this,Eyes,Actors,Glass,L);
        // 梦幻时段激活时由 FDreamLighting 掌控主阳强度，禁止旧逻辑用 5.73 硬覆盖。
        if(!L.DreamLight || !L.DreamLight->IsDreamActive()){
            KeyLight->SetIntensity(float(5.73-4.41*L.Game.sim.weather.shade()));
        }
        return;
    }
#endif
#if AINCRAD_VISIONOS
    if(!L.LookApplied){
        L.ApplyEntrance();
        if(L.LookApplied && L.People)L.People->OpenPlayer(L.HeroVariant);
    }
#endif
    if(L.Ticks==0)L.FrameStart=FPlatformTime::Seconds();
    ++L.Ticks;
    L.Input={};
    float Dt=FMath::Min(DeltaSeconds,.083333f);
    Tracked(Dt,PC);
#if !UE_BUILD_SHIPPING && !AINCRAD_VISIONOS
    if(L.ProbeFrame>=0){
        Dt=1.f/30.f;int n=L.ProbeFrame++;
        L.Input={};L.Input.source=field::InputType::Replay;
        L.Input.look=true;L.Input.pitch=.014;L.Input.yaw=.031;
        if(n==72)L.Input.order=field::Order::Enter;
        if(n==183)L.Input.order=field::Order::Spells;
        if(n==230){L.Input.choose=1;L.Input.book=field::Tool::Spell;}
        if(n==276)L.Input.order=field::Order::Challenge;
        if(n==310)L.Input.order=field::Order::Arts;
        if(n==366)L.Input.order=field::Order::Back;
        if(n==405)L.Input.order=field::Order::Appearance;
#if PLATFORM_MAC
        if(L.VerifyLens){
            if(n==40||n==81||n==126){
                const FString File=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("QA")/FString::Printf(TEXT("Optics-%04d.png"),n));
                IFileManager::Get().MakeDirectory(*FPaths::GetPath(File),true);
                FScreenshotRequest::RequestScreenshot(File,false,false);
                UE_LOG(LogTemp,Display,TEXT("SAO_CAPTURE optics=%d"),n);
            }
            if(n>134)FPlatformMisc::RequestExit(false);
        }else
#endif
        if(n==50 || n==175 || n==215 || n==339 || n==430){
            const FString TargetFile=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("QA")/FString::Printf(TEXT("Field-%04d.png"),n));
            IFileManager::Get().MakeDirectory(*FPaths::GetPath(TargetFile),true);
            FScreenshotRequest::RequestScreenshot(TargetFile,false,false);
            UE_LOG(LogTemp,Display,TEXT("SAO_CAPTURE %d"),n);
        }
        if(n>453)FPlatformMisc::RequestExit(false);
    }
#endif
    const auto Before=L.Game.mode;
    const auto PreviousMenu=L.Game.page;
    const auto PreviousBites=L.Game.kept.fruit.bites;
#if AINCRAD_VISIONOS && !UE_BUILD_SHIPPING
    const auto BeforeMove=L.Game.feet();
    const bool WasDefeated=L.Game.defeated();
#endif
#if AINCRAD_VISIONOS
    L.Game.arrival.duration=L.UI.settings.duration;
    if(!L.Input.tracked)L.Game.arrival.ready=false;
#endif
    L.Game.advance(L.Base,L.Input,Dt);
#if AINCRAD_VISIONOS
    {
        auto& view=L.Vision;
        auto& guide=L.UI.gripGuide;
        const int side=1-L.Game.dominant;
        if(L.Game.mode==field::Entry::Field && !L.UI.controllerMove){
            const auto prior=guide.cue;
            const auto& kit=view.Kit;
            guide.sample(side,L.Game.elapsed,kit.fingers,kit.stick,L.Game.voluntaryTravel);
            if(prior!=guide.cue){
                UE_LOG(LogTemp,Display,TEXT("SAO_GRIP hand=%d step=%d cue=%d tracked=%d loose=%d ready=%d offset_mm=%.1f travel_mm=%.1f"),
                    side,guide.step(),int(guide.cue),int(kit.fingers.tracked),int(kit.fingers.loose),
                    int(kit.stick.ready),ain::length(kit.stick.filtered)*1000.,guide.travel*1000.);
            }
        }else if(!guide.done)guide.reset(side);
    }
#endif
#if AINCRAD_VISIONOS && !UE_BUILD_SHIPPING
    if(WasDefeated && !L.Game.defeated()){
        UE_LOG(LogTemp,Display,TEXT("SAO_RECOVERY active=1 hp=%d shift_cm=%.2f"),int32(FMath::RoundToInt(L.Game.sim.health)),100.*ain::length(L.Game.feet()-BeforeMove));
    }
    if(L.Game.mode==field::Entry::Field){
        auto& report=L.Vision;const auto& kit=report.Kit;
        if(L.UI.inspectItems()){
            const auto& probe=L.Game.contactReport;
            const auto& apple=L.Game.kept.fruit;
            const int surface=int(L.Game.fruitSupport());
            const int state=int(probe.stage)+(probe.side+1)*16+(apple.hand+1)*64+
                int(probe.touching)*256+int(probe.gripping)*512+int(probe.obstructed)*1024+surface*2048;
            if(state!=report.ItemState){
                report.ItemState=state;
                UE_LOG(LogTemp,Display,TEXT("SAO_ITEM stage=%d hand=%d touch=%d gripping=%d owner=%d obstructed=%d support=%d"),
                    int(probe.stage),probe.side,int(probe.touching),int(probe.gripping),apple.hand,int(probe.obstructed),surface);
            }
        }else report.ItemState=-1;
        const double wish=ain::length(L.Input.bodyStep);
        if(L.Input.oneCut || (L.Input.jab && L.Game.lastContact>L.Game.elapsed-Dt-.0001) ||
            L.Input.release || L.Input.treasurePick || (L.Input.grabbing!=field::Species::None && report.LastTarget!=int(L.Input.grabbing))){
            UE_LOG(LogTemp,Display,TEXT("SAO_ACTION skill=%d cut=%d punch=%d grab=%d release=%d selected=%d treasure=%d"),
                L.Game.equipped==field::Tool::Spell?L.Game.magic:L.Game.technique,int(L.Input.oneCut),
                int(L.Input.jab),int(L.Input.grabbing),int(L.Input.release),int(L.Input.worldPin),L.Input.treasurePick);
        }
        report.LastTarget=int(L.Input.grabbing);
        report.RequestedMove+=wish;
        if(wish>.00001)report.ActualMove+=ain::length(field::flat(L.Game.feet()-BeforeMove));
        const int action=int(kit.active().state)+(kit.motion.active?16:0)+(kit.motion.pushing?32:0)+
            (kit.shield?64:0)+(kit.shieldFalling?128:0)+(kit.shieldDropped?256:0)+
            (L.Game.attack.casting?512:0)+(L.Game.equipped==field::Tool::Spell?1024:0)+
            (kit.active().upright()?2048:0)+(report.Controls.orbit.drag>=0?4096:0);
        // State transitions and aggregate distances only. No hand coordinates,
        // voice transcripts or images of the room are recorded.
        if((action!=report.SpatialAction && L.Game.elapsed-report.LastInputReport>.10) ||
           (report.RequestedMove>.01 && L.Game.elapsed-report.LastInputReport>.7) || L.Input.release || L.Input.press){
            UE_LOG(LogTemp,Display,TEXT("SAO_CONTROL tool=%d grip=%d shield=%d pull=%d push=%d move_cm=%.1f/%.1f staff_ready=%d casting=%d fire=%d ui=%d"),
                int(L.Game.equipped),int(kit.active().state),kit.shield?1:(kit.shieldFalling?2:(kit.shieldDropped?3:0)),
                int(kit.motion.active&&!kit.motion.pushing),int(kit.motion.pushing),100.*report.ActualMove,100.*report.RequestedMove,
                int(kit.staff.upright()),int(L.Game.attack.casting),int(L.Input.release),int(L.Game.page));
            report.SpatialAction=action;report.LastInputReport=L.Game.elapsed;report.RequestedMove=report.ActualMove=0;
        }
    }
#endif
#if !UE_BUILD_SHIPPING
    if(L.Input.tracked)++L.TrackedFrames;
    if(L.Ticks==1 || L.Ticks==8 || L.Ticks==60 || L.Ticks==300 || L.Ticks%900==0){
        UE_LOG(LogTemp,Display,TEXT("SAO_RUNTIME ticks=%d tracked=%d wall=%.2fs mode=%d"),
               L.Ticks,L.TrackedFrames,FPlatformTime::Seconds()-L.FrameStart,int(L.Game.mode));
    }
#endif
    if(Before!=L.Game.mode || PreviousMenu!=L.Game.page || PreviousBites!=L.Game.kept.fruit.bites ||
        L.Game.kept.revision!=L.SavedRevision)L.bWaitingSave=true;
    if(L.bWaitingSave && L.Game.elapsed>=L.NextSave)SaveJourney();
#if AINCRAD_VISIONOS
    // Never turn off the world because of a tracking gap or a blocked lean.
    // Stop input and display the last valid scene with an explicit cue.
    if(!L.Game.hasTracking || L.Vision.Problem!=EFieldHint::Clear){
        ShowHint(L,L.Vision.Problem==EFieldHint::Clear?EFieldHint::Tracking:L.Vision.Problem);
        if(L.People)L.People->HideAll();
        if(L.Dressing)L.Dressing->Flame.Hide();
        L.Vision.Overlay->SetVisibility(false);
        Actors->SetVisibility(false);L.Vision.HideRigid();L.Vision.DiscardBoar=true;
        L.Vision.Hands.Mesh->SetVisibility(false);
        if(L.Vision.Optics){
            if(L.Game.arrival.enabled)PublishOptics(L);
            else L.Vision.Optics->Submit({});
        }
        return;
    }
    RefreshPages(L,Stage,Surfaces,Dt);
    PersistMovement(L);
    if(L.Vision.Dirty && L.Game.elapsed>=L.NextSave)SaveJourney();
#else
    Stage->SetActorHiddenInGame(!L.Game.hasTracking);
    if(!L.Game.hasTracking)return;
#endif
    if(AINCRAD_VISIONOS || PreviousMenu!=L.Game.page)L.UI.systemReduce=field::systemReducesMotion();
    L.UI.draw(L.Game);
#if AINCRAD_VISIONOS
    L.Vision.Bag.sync(L.UI,L.Game,!L.Vision.Kit.bodyVisible);
#endif
    if(PreviousMenu!=L.Game.page || Before!=L.Game.mode){
        UE_LOG(LogTemp,Display,TEXT("SAO navigation mode=%d page=%d"),int(L.Game.mode),int(L.Game.page));
    }
#if !AINCRAD_VISIONOS
    bool bWantPointer=L.Game.page!=field::Page::Hidden || L.Game.toolsOpen();
    if(PC->bShowMouseCursor!=bWantPointer || L.Game.elapsed<.12){
        PC->bShowMouseCursor=bWantPointer;
        if(bWantPointer)PC->SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
        else PC->SetInputMode(FInputModeGameOnly());
    }
#endif
    ApplyPose();Compose();
}
void AFieldPawn::ApplyPose(){
    auto& L=*State;
    const auto& P=L.Game.player;
    FVector Head=FieldCM({P.foot.x-field::origin.x,P.foot.y-field::origin.y,P.eyeZ-field::origin.z});
#if AINCRAD_VISIONOS
    FRotator Basis(0,FMath::RadiansToDegrees(L.Turn),0);
    L.Vision.Kit.perspective=L.Vision.Kit.cameraShift(L.Game,L.Base);
    SetActorLocationAndRotation(Head+FieldCM(L.Vision.Kit.perspective)-Basis.RotateVector(L.Initial),Basis);
#else
    SetActorLocationAndRotation(Head,FRotator(FMath::RadiansToDegrees(P.pitch),FMath::RadiansToDegrees(P.yaw),0));
#endif
}
void AFieldPawn::Compose(){
    auto& L=*State;auto& S=L.Game;
#if AINCRAD_VISIONOS
    ComposeVision(L,Actors,KeyLight);
    PublishOptics(L);
#else
    field::Model mesh;
    field::encounter(mesh,S);
    if(L.UI.inspectItems() && S.canPlay()){
        field::ContactInk probe{mesh,S.head()};probe.shape(S);probe.mesh(L.Base);
    }
    FProcMeshSection Section;
    for(const auto& part:mesh.w.parts)
        for(const auto& t:part.tris)Triangle(Section,t,int(t.tone));
    Complete(Actors,Section);
    auto& ui=L.UI;
    Glass->SetVisibility(ui.count>0);
    if(!ui.count)L.Print.invalidate();
    if(ui.count){
        const bool hud=S.page==field::Page::Hidden;
        if(hud){
            const double yaw=ui.windows.any()?ui.windows.baseYaw:S.player.yaw;
            ui.plane={S.head()+field::heading(yaw)*.70-field::Z*.061,field::axes(yaw)};
        }
        PlacePanel(Glass,ui,L.PanelLayout);
        L.Print.update(ui,S,Panel->GetSizeX(),Panel->GetSizeY(),false,[&](field::InkArea area){
            ReplaceInk(Panel,ui,S,area);
        });
    }
    if(!L.DreamLight || !L.DreamLight->IsDreamActive()){
        KeyLight->SetIntensity(float(5.73-4.41*S.sim.weather.shade()));
    }else{
        // 桌面互动模式下每帧更新动态路灯吸附与天光重捕获状态
        L.DreamLight->ApplyMood(L.DreamLight->CurrentMood,S.elapsed,S.head()+field::origin,L.Dressing.Get());
    }
    if(L.MagicShow){
        L.MagicShow->Sync(S,L.Dressing?L.Dressing->RealLeaf.Get():nullptr,Finish);
    }
#if !UE_BUILD_SHIPPING && PLATFORM_MAC
    if(L.VerifyLens){
        using namespace SAOOptics;
        TArray<FPane> test;
        auto f=field::axes(S.player.yaw,S.player.pitch);
        if(L.ProbeFrame>56){
            auto p=S.head()+f.y*2.+f.x*.22+f.z*.26;
            auto q=S.head()+f.y*2.-f.x*.63+f.z*.05;
            test.Add({FieldCM(p),FieldCM(f.x*.34),FieldCM(f.z*.34),EKind::Water,1,1,1,.75});
            test.Add({FieldCM(q),FieldCM(f.x*.26),FieldCM(f.z*.26),EKind::Singularity,1,1,1,2.1});
            auto t=S.head()+f.y*1.8+f.x*.59-f.z*.24;
            test.Add({FieldCM(t),FieldCM(f.x*.488),FieldCM(f.z*.144),EKind::Panel,.8f,1,1,.63});
        }
        if(FParse::Param(FCommandLine::Get(),TEXT("SAOLensBoundsTest")) && L.ProbeFrame>56){
            // Keep the visible reference panes. The extra panes project wholly
            // beyond just one edge and must have no influence on their crop.
            const auto look=field::axes(S.player.yaw,S.player.pitch);
            for(auto shift:{look.x*5.,-look.x*5.,look.z*5.,-look.z*5.})
                test.Add({FieldCM(S.head()+look.y*1.6+shift),FieldCM(look.x*.22),
                          FieldCM(look.z*.11),EKind::Panel,.8f,1,1,.63});
        }
        L.VerifyLens->Submit(MoveTemp(test));
    }
#endif
    #endif
    for(const auto& event:S.events){
        if(event.serial<=L.Heard)continue;
        L.Heard=event.serial;
        int I=int(event.cue);
#if AINCRAD_VISIONOS
        int old=-1;
        switch(event.cue){
            case field::Sound::Swipe:old=0;break;
            case field::Sound::Edge:old=1;break;
            case field::Sound::Hit:if(event.id!=-11)old=1;break;
            case field::Sound::Ignition:old=2;break;
            case field::Sound::Rumble:old=event.id==4?5:3;break;
            case field::Sound::Ice:old=4;break;
            case field::Sound::Arc:old=6;break;
            case field::Sound::Wind:old=7;break;
            case field::Sound::Splash:old=field::inPond(event.pos)?8:9;break;
            default:break;
        }
        if(ImpactLibrary.IsValidIndex(old)&&ImpactLibrary[old]){
            float pitch=old==0?float(.86+.38*event.level):float(.961+.079*field::noise(unsigned(event.serial)*677u));
            UGameplayStatics::PlaySoundAtLocation(this,ImpactLibrary[old],FieldCM(event.pos),
                float(event.level*.71),pitch);
            continue;
        }
#endif
        if(!Library.IsValidIndex(I) || !Library[I])continue;
        if(event.cue==field::Sound::Enter || event.cue==field::Sound::Touch ||
           event.cue==field::Sound::Dismiss || event.cue==field::Sound::Reveal)
            UGameplayStatics::PlaySound2D(this,Library[I],float(event.level*.72));
        else UGameplayStatics::PlaySoundAtLocation(this,Library[I],FieldCM(event.pos),float(event.level*.61),1.f);
    }
}
void AFieldPawn::SaveJourney(){
    if(!State || State->Game.mode==field::Entry::Idle || State->Path.IsEmpty())return;
    auto& L=*State;
    std::vector<uint8_t> bytes;
    if(!L.Game.save(bytes))return;
    IFileManager::Get().MakeDirectory(*FPaths::GetPath(L.Path),true);
    TArray<uint8> data;
    data.Append(bytes.data(),int(bytes.size()));
    FString pending=L.Path+TEXT(".new");
    if(FFileHelper::SaveArrayToFile(data,*pending) && IFileManager::Get().Move(*L.Path,*pending,true)){
        L.SavedRevision=L.Game.kept.revision;
#if AINCRAD_VISIONOS
        L.Vision.Dirty=false;
        L.Vision.LastSaved=L.Game.player.foot;
        L.Vision.LastRecorded=L.Game.elapsed;
#endif
        L.bWaitingSave=false;L.NextSave=L.Game.elapsed+.65;
    }
}
void AFieldPawn::Suspend(){
    if(!State||State->Paused)return;
    field::endNative();auto& L=*State;
#if AINCRAD_VISIONOS
    if(L.Vision.UsingAvatar){field::playerHandsVisible(false);L.Vision.UsingAvatar=false;}
    if(L.People)L.People->HidePlayer();
    if(L.Vision.StoredSettings!=L.UI.settingsRevision)field::saveSpatialSettings(L.UI.settings);
    L.Vision.Controls.cancel();L.UI.endMove();L.Vision.Bag.clear();L.Vision.Kit.clearInput();
    for(auto& finger:L.Vision.Fingers)finger.cancel();
    L.UI.cancelFeedback();L.Vision.Rescue.reset();L.Vision.RescueKey=-1;
    L.Vision.Speech.stop();
    L.Vision.ControllerReady[0]=L.Vision.ControllerReady[1]=false;
    L.Vision.RestoreFacing=true;
#endif
    L.Game.rest();L.HasPose=false;L.Neutral=true;L.Paused=true;
    L.AttackButton[0]=L.AttackButton[1]=L.MouseAttack={};
    L.Pad[0]=L.Pad[1]={};L.Tracking.reset();
    L.PendingTap=0;L.bListening=false;L.bDeskHold=false;L.bBitePose=false;
    L.Stick[0][0]=L.Stick[0][1]=L.Stick[1][0]=L.Stick[1][1]=0;
    SaveJourney();
}
void AFieldPawn::Resume(){
    if(!State || !State->Paused)return;
    State->Paused=false;State->HasPose=false;State->UI.initialized=false;
    field::beginNative();
}
void AFieldPawn::EndPlay(const EEndPlayReason::Type Reason){
    Suspend();
    FCoreDelegates::ApplicationWillDeactivateDelegate.RemoveAll(this);
    FCoreDelegates::ApplicationHasReactivatedDelegate.RemoveAll(this);
    FCoreDelegates::ApplicationWillEnterBackgroundDelegate.RemoveAll(this);
    FCoreDelegates::ApplicationHasEnteredForegroundDelegate.RemoveAll(this);
    if(IsValid(Stage))Stage->Destroy();
    State.Reset();
    Super::EndPlay(Reason);
}
