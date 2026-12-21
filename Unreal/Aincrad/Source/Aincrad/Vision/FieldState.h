#pragma once
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "Play/Storm.h"
#include "Vision/ImmersiveArt.h"
#include "SpatialLens.h"
#include "Play/LegacySpell.h"
#include "Play/Regions.h"
#include "Vision/Battle.h"
#include "Play/StaffSpeech.h"
#include "Play/Avatar.h"
#include "Async/Async.h"
#include "Math/RotationMatrix.h"
#include "GameFramework/WorldSettings.h"

struct FSpatialPane {
    UProceduralMeshComponent* Mesh=nullptr;
    UTexture2D* Pixels=nullptr;
    double Radius=0,Next=0;
    bool Compact=false;
    uint64 Signature=~uint64(0);
};
enum class EFieldHint : uint8 { Clear,Preparing,Tracking,Boundary,ReadFailure };
struct FFieldVision {
    ain::play::xr::SpatialState Controls;
    ain::play::Regions Stream;
    ain::play::xr::Pocket Bag;
    ain::play::xr::Loadout Kit;
    TSharedPtr<SAOOptics::ILayer> Optics;
    TSharedPtr<FStreamableHandle> SkyLoad;
    TStrongObjectPtr<UMaterialInterface> ClearSky;
    UMaterialInstanceDynamic* StormSky=nullptr; // Held by Sky's material slot.
    double SkyReadyAt=0.;
    double Lifts[128]{},HandleLift=0;
    bool HandleOver=false;
#if !UE_BUILD_SHIPPING
    double CostBuckets[6]{};
    double PeakInputMs=0,LastPoll=0,PollSum=0,MaxPoll=0;
    int InputSamples=0,OverBudget=0,PollIntervals=0;
    int FlowerChanges=0;
    int SpatialAction=-1,LastTarget=0;
    double LastInputReport=-1,RequestedMove=0,ActualMove=0;
#endif
    TFuture<std::vector<uint8_t>> PendingStatus;
    uint64 PendingSignature=0;
    int StatusVersion=0;
    bool VoiceEnabled=false;
    ain::play::xr::StaffSpeech Speech;
    double LastArmAt=0.,ReachEstimate=.565;
    bool DragButton=false;
    std::FILE* Source=nullptr;
    TMap<int32,UProceduralMeshComponent*> Pages;
    UProceduralMeshComponent *Grid=nullptr,*Fence=nullptr,*Sky=nullptr,*Night=nullptr,
        *Animal=nullptr,*Fruit=nullptr,*Props=nullptr,*Overlay=nullptr;
    ain::play::GroundRows<ain::play::GroundPass::Flowers> Flowers;
    ain::play::GroundRows<ain::play::GroundPass::Scorch> Scorch;
    UProceduralMeshComponent* FlowerMesh[decltype(Flowers)::count]{};
    UProceduralMeshComponent* ScorchMesh[decltype(Scorch)::count]{};
    // Sword pair, shield, then the static staff frame. Only its orbiting
    // rings, facets and spell light need to be resubmitted every frame.
    UProceduralMeshComponent* Rigid[4]{};
    int Variant[4]{-1,-1,-1,-1};
    TFuture<FProcMeshSection> PendingBoar;
    bool DiscardBoar=false;
    void HideRigid(){for(auto* mesh:Rigid)if(mesh)mesh->SetVisibility(false);}
    FSpatialPane Hands,Life,Foe,Hint,Main;
    EFieldHint Problem=EFieldHint::Clear;
    double PropAt=0,BoarAt=0,NextLoad=0,FrameBudget=0,NextInfo=2,PointTime=-1;
    double LastDamage=-10,LastHealth=100;
    double MissingSince=-1,ControllerSeen[2]{},LastTapContact=-1;
    int LastBites=-1;
    bool ControllerReady[2]{},TapLeft=false;
    double MovedAt=-1,LastRecorded=-10,NextAttempt=0;
    double BuildMs=0,ActorMs=0,LoadMs=0,ControlMs=0,PeakMs=0;
    int Frames=0,Lost=0,Bounds=0,Geometry=0,AtRest=0,LastMeshes=0;
    bool HaveDisk=false,HaveFloor=false,SawScene=false,RestoreFacing=false,Dirty=false;
    bool ShowPhysical=false,NeedsFrame=true,HasPhysicalPose=false,ForceStatus=false;
    ain::V LastFoot{},LastSaved{},LastEye{},LastHeading{},LastHandLocal[2]{};
    uint64 PropsRevision=~uint64(0);
    ~FFieldVision(){if(Source)std::fclose(Source);}
    bool open(){
        Source=ain::play::regionBundle();
        if(!Source||fseeko(Source,0,SEEK_END)!=0)return false;
        auto end=ftello(Source);
        if(end<=0)return false;
        return Stream.open(uint64(end),[this](uint64_t where,void* out,size_t n){
            return fseeko(Source,off_t(where),SEEK_SET)==0 && std::fread(out,1,n,Source)==n;
        });
    }
};
