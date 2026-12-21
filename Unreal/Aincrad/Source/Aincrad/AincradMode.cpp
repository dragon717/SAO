#include "AincradMode.h"
#include "FieldPawn.h"
#include "Misc/CommandLine.h"

#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "IXRTrackingSystem.h"
#include "GameFramework/PlayerController.h"
#include "HeadMountedDisplayFunctionLibrary.h"
#include "HeadMountedDisplayTypes.h"
#include "Misc/CoreDelegates.h"
#include "InputCoreTypes.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"

namespace
{
#if AINCRAD_VISIONOS
bool ReadPinch(UObject* Context, EControllerHand Hand, FTrackedPinch& Pinch)
{
    FXRHandTrackingState Pose;
    // Only the distance matters, so either tracking or world space works at 100 uu/m.
    UHeadMountedDisplayFunctionLibrary::GetHandTrackingState(Context, EXRSpaceType{}, Hand, Pose);
    const int32 Thumb = static_cast<int32>(EHandKeypoint::ThumbTip);
    const int32 Index = static_cast<int32>(EHandKeypoint::IndexTip);
    const auto& Keys = Pose.HandKeyLocations;
    if (!Pose.bValid || Pose.TrackingStatus != ETrackingStatus::Tracked ||
        !Keys.IsValidIndex(Thumb) || !Keys.IsValidIndex(Index) ||
        Keys[Thumb].IsNearlyZero() || Keys[Index].IsNearlyZero())
        return Pinch.Update(false, 0);
    return Pinch.Update(true, FVector::Distance(Keys[Thumb], Keys[Index]));
}
#endif

FVector Centimeters(const ain::V& Point)
{
    return FVector(Point.y, Point.x, Point.z) * 100.0;
}

template<class T>
T* StageComponent(AActor* Stage)
{
    T* Component = NewObject<T>(Stage);
    Component->SetMobility(EComponentMobility::Movable);
    if (Stage->GetRootComponent())
        Component->SetupAttachment(Stage->GetRootComponent());
    else
        Stage->SetRootComponent(Component);
    Stage->AddInstanceComponent(Component);
    Component->RegisterComponent();
    return Component;
}

// Reuse the palette across *all* chunks. An authored vertex-color material
// needs just one section per chunk and can retain the full tonal range.
constexpr int32 PaletteSize = 8;
constexpr int32 BatchLimit = 16384;

void BuildSurface(AActor* Stage, const ain::World& Model, UMaterialInterface* Surface)
{
    UMaterialInterface* Palette[PaletteSize] = {};
    if (Surface)
        Palette[0] = Surface;
    else
    {
        auto* Base = LoadObject<UMaterialInterface>(nullptr,
            TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
        if (!Base) UE_LOG(LogTemp, Warning, TEXT("Aincrad: missing gray material"));
        for (int32 I = 0; Base && I < PaletteSize; ++I)
        {
            auto* Gray = UMaterialInstanceDynamic::Create(Base, Stage);
            const float Value = (I + .5f) / PaletteSize;
            Gray->SetVectorParameterValue(TEXT("Color"), FLinearColor(Value, Value, Value));
            Palette[I] = Gray;
        }
    }

    TArray<const ain::Tri*> Bins[PaletteSize];
    int32 Count = 0;
    int32 Band = -1;
    auto Flush = [&]()
    {
        if (!Count) return;
        auto* Mesh = NewObject<UProceduralMeshComponent>(Stage);
        Mesh->SetupAttachment(Stage->GetRootComponent());
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetCanEverAffectNavigation(false);
#if AINCRAD_VISIONOS
        // Keep the complete silhouette. Only near levels need dynamic shadows.
        Mesh->SetCastShadow(Band <= 2);
#endif
        int32 Slot = 0;
        for (int32 I = 0; I < PaletteSize; ++I)
        {
            if (!Bins[I].Num()) continue;
            FProcMeshSection Section;
            Section.ProcVertexBuffer.Reserve(3 * Bins[I].Num());
            Section.ProcIndexBuffer.Reserve(3 * Bins[I].Num());
            for (const ain::Tri* Face : Bins[I])
            {
                const FVector A = Centimeters(Face->a);
                const FVector B = Centimeters(Face->b);
                const FVector C = Centimeters(Face->c);
                // Swapping east and north already reverses winding for UE.
                const FVector N = FVector::CrossProduct(C - A, B - A).GetSafeNormal();
                if (N.IsNearlyZero()) continue;
                const FVector Tangent = (B - A).GetSafeNormal();
                const uint8 Tone = static_cast<uint8>(FMath::Clamp(
                    FMath::RoundToInt(Face->tone * 255.), 0, 255));
                for (const FVector& Point : {A, B, C})
                {
                    FProcMeshVertex Vertex;
                    Vertex.Position = Point;
                    Vertex.Normal = N;
                    Vertex.Tangent = FProcMeshTangent(Tangent, false);
                    Vertex.Color = FColor(Tone, Tone, Tone);
                    Section.SectionLocalBox += Point;
                    Section.ProcIndexBuffer.Add(Section.ProcVertexBuffer.Add(Vertex));
                }
            }
            Bins[I].Reset();
            Section.bEnableCollision = false;
            Mesh->SetProcMeshSection(Slot, Section);
            if (Palette[I]) Mesh->SetMaterial(Slot, Palette[I]);
            ++Slot;
        }
        Stage->AddInstanceComponent(Mesh);
        Mesh->RegisterComponent();
        Count = 0;
    };

    for (const auto& Part : Model.parts)
    {
        // Separate the two playable levels. Upper decks share four-floor bands.
        const int32 NextBand = Part.floor <= 2 ? Part.floor : 3 + (Part.floor - 3) / 4;
        if (Band != NextBand) Flush();
        Band = NextBand;
        for (const auto& Face : Part.tris)
        {
            const int32 Bin = Surface ? 0 : FMath::Clamp(
                FMath::FloorToInt(Face.tone * PaletteSize), 0, PaletteSize - 1);
            Bins[Bin].Add(&Face);
            if (++Count == BatchLimit) Flush();
        }
    }
    Flush();
}
}

AAincradMode::AAincradMode()
{
    DefaultPawnClass = FParse::Param(FCommandLine::Get(),TEXT("AincradSurvey")) ? AAincradWalker::StaticClass() : AFieldPawn::StaticClass();
}

AAincradWalker::AAincradWalker()
{
    PrimaryActorTick.bCanEverTick = true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("TrackingOrigin")));
    Eyes = CreateDefaultSubobject<UCameraComponent>(TEXT("Eyes"));
    Eyes->SetupAttachment(GetRootComponent());
    Eyes->bUsePawnControlRotation = false;
#if AINCRAD_VISIONOS
    Eyes->bLockToHmd = true;
#else
    Eyes->bLockToHmd = false;
#endif
    Eyes->SetFieldOfView(90.f);
}

void AAincradWalker::BeginPlay()
{
    Super::BeginPlay();
    ain::build(Model);
    Walker = ain::spawn();
    SpawnYaw = Walker.yaw;
    FCoreDelegates::ApplicationWillDeactivateDelegate.AddUObject(this, &AAincradWalker::Suspend);
    FCoreDelegates::ApplicationWillEnterBackgroundDelegate.AddUObject(this, &AAincradWalker::Suspend);
    FCoreDelegates::ApplicationHasEnteredForegroundDelegate.AddUObject(this, &AAincradWalker::Resume);
    FCoreDelegates::ApplicationHasReactivatedDelegate.AddUObject(this, &AAincradWalker::Resume);

    // Geometry stays fixed in world space while the pawn follows the shared solver.
    Stage = GetWorld()->SpawnActor<AActor>();
    StageComponent<USceneComponent>(Stage);
    BuildSurface(Stage, Model, SurfaceMaterial);
#if AINCRAD_VISIONOS
    // Mobile forward does not guarantee a full-screen atmosphere pass. Back the
    // real openings with an inward-facing sky box outside the entire structure.
    auto* SkyBox = StageComponent<UProceduralMeshComponent>(Stage);
    SkyBox->SetCastShadow(false);
    SkyBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    SkyBox->SetCanEverAffectNavigation(false);
    FProcMeshSection SkySection;
    for (const FVector& Axis : {FVector::ForwardVector, FVector::RightVector, FVector::UpVector})
    {
        const FVector U(Axis.Z, Axis.X, Axis.Y);
        const FVector V = FVector::CrossProduct(Axis, U);
        for (const double Sign : {-1., 1.})
        {
            const FVector C = Axis * Sign;
            const FVector H = U * Sign;
            const int32 Start = SkySection.ProcVertexBuffer.Num();
            for (const FVector& P : {C-H-V, C+H-V, C+H+V, C-H+V})
            {
                FProcMeshVertex Vertex;
                Vertex.Position = P * 1800000.;
                Vertex.Normal = FVector::UpVector;
                SkySection.SectionLocalBox += Vertex.Position;
                SkySection.ProcVertexBuffer.Add(Vertex);
            }
            for (const int32 I : {0,1,2,0,2,3})
                SkySection.ProcIndexBuffer.Add(Start + I);
        }
    }
    SkyBox->SetProcMeshSection(0, SkySection);
    if (auto* Base = LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")))
    {
        MobileSky = UMaterialInstanceDynamic::Create(Base, Stage);
        SkyBox->SetMaterial(0, MobileSky);
    }
#else
    StageComponent<USkyAtmosphereComponent>(Stage);
#endif
    auto* Sun = StageComponent<UDirectionalLightComponent>(Stage);
    Sun->SetWorldRotation(FRotator(-42, -30, 0));
    Sun->SetAtmosphereSunLight(true);
    Sun->SetIntensity(6.f);
#if !AINCRAD_VISIONOS
    FillLight = StageComponent<UDirectionalLightComponent>(Stage);
    FillLight->SetWorldRotation(FRotator(-32, 148, 0));
    FillLight->SetAtmosphereSunLight(false);
    FillLight->SetCastShadows(false);
    FillLight->SetIntensity(2.5f);
#endif
    auto* Sky = StageComponent<USkyLightComponent>(Stage);
    Sky->SetWorldLocation(Centimeters(ain::plaza) + FVector::UpVector * 300.f);
    Sky->SetCastShadows(false);
    ApplyPose();
    Sky->RecaptureSky();
}

void AAincradWalker::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    APlayerController* PC = Cast<APlayerController>(GetController());
    if (!PC || !PC->IsLocalController()) return;
    if (Recovery.Suspended) return;
#if AINCRAD_VISIONOS
    using HMD = UHeadMountedDisplayFunctionLibrary;
    if (!HMD::IsHeadMountedDisplayEnabled() || !GEngine || !GEngine->XRSystem.IsValid() ||
        !GEngine->XRSystem->HasValidTrackingPosition())
    {
        SetViewBlocked(PC, true);
        return;
    }
    FRotator Head;
    FVector Position;
    HMD::GetOrientationAndPosition(Head, Position);
    if (Position.ContainsNaN() || Head.ContainsNaN())
    {
        SetViewBlocked(PC, true);
        return;
    }
    if (!bHaveOrigin)
    {
        InitialHead = Position;
        bHaveOrigin = true;
    }
    const FRotator Basis(0, FMath::RadiansToDegrees(SpawnYaw), 0);
    const FVector Delta = Basis.RotateVector(Position - InitialHead);
    const ain::V Lateral{Delta.Y / 100., Delta.X / 100., 0};
    auto HasRoom = [&](const ain::Player& Candidate)
    {
        return ClearHeadPath(ain::length(Lateral), [&](double T)
        {
            return ain::canStand(Model, Candidate, Candidate.foot + Lateral * T);
        });
    };
    SetViewBlocked(PC, !HasRoom(Walker));
    if (bOutside) return;
    // Read heading for locomotion only. UCameraComponent owns the tracked pose.
    Walker.yaw = SpawnYaw + FMath::DegreesToRadians(Head.Yaw);
    Walker.pitch = FMath::DegreesToRadians(Head.Pitch);
#endif
    bool bHeld = false;
    if (Recovery.AwaitNeutral)
    {
        for (const FKey& Key : {EKeys::W,EKeys::A,EKeys::S,EKeys::D,
                                EKeys::Left,EKeys::Right,EKeys::Up,EKeys::Down})
            bHeld |= PC->IsInputKeyDown(Key);
    }
    if (!Recovery.Accept(true, bHeld))
    {
        ApplyPose();
        return;
    }
    auto Axis = [PC](const FKey& Positive, const FKey& Negative) -> double
    {
        return int(PC->IsInputKeyDown(Positive)) - int(PC->IsInputKeyDown(Negative));
    };
#if !AINCRAD_VISIONOS
    float DX = 0, DY = 0;
    PC->GetInputMouseDelta(DX, DY);
    Walker.yaw += DX * 0.0025 + Axis(EKeys::Right, EKeys::Left) * DeltaSeconds * 1.8;
    Walker.pitch = FMath::Clamp(Walker.pitch + DY * 0.0025 +
        Axis(EKeys::Up, EKeys::Down) * DeltaSeconds * 1.4, -1.55, 1.55);
#endif
    ain::Input Commands{Axis(EKeys::W, EKeys::S), Axis(EKeys::D, EKeys::A),
                        false};
#if AINCRAD_VISIONOS
    ReadPinch(this, EControllerHand::Left, LeftPinch);
    ReadPinch(this, EControllerHand::Right, RightPinch);
    if (LeftPinch.Held || RightPinch.Held) Commands.forward = 1;
#endif
    ain::Player Next = Walker;
    ain::step(Model, Next, Commands, FMath::Min(DeltaSeconds, .1f));
#if AINCRAD_VISIONOS
    // Reject synthetic travel into a wall. Never correct the tracked camera.
    if (!HasRoom(Next)) return;
#endif
    Walker = Next;
    ApplyPose();
}

void AAincradWalker::ApplyPose()
{
    const FVector EyeAnchor = Centimeters({Walker.foot.x, Walker.foot.y, Walker.eyeZ});
#if AINCRAD_VISIONOS
    const FRotator Basis(0, FMath::RadiansToDegrees(SpawnYaw), 0);
    SetActorLocationAndRotation(EyeAnchor - Basis.RotateVector(InitialHead), Basis);
#else
    SetActorLocationAndRotation(EyeAnchor,
        FRotator(FMath::RadiansToDegrees(Walker.pitch), FMath::RadiansToDegrees(Walker.yaw), 0));
#endif
    const float SkyBlend = static_cast<float>(ain::skyMix(Walker));
    if (FillLight)
        FillLight->SetLightColor(FMath::Lerp(FLinearColor(.88f, .94f, 1.f),
            FLinearColor(1.f, .83f, .67f), SkyBlend));
    if (MobileSky)
        MobileSky->SetVectorParameterValue(TEXT("Color"), FMath::Lerp(
            FLinearColor(.33f, .58f, .88f), FLinearColor(.91f, .65f, .46f), SkyBlend));
}

void AAincradWalker::SetViewBlocked(APlayerController* PC, bool bBlocked)
{
    if (bBlocked != bOutside)
    {
        bOutside = bBlocked;
        // Mobile LDR may ignore the post-process fade. Hide geometry as a fallback.
        Stage->SetActorHiddenInGame(bOutside);
        if (PC->PlayerCameraManager)
        {
            if (bOutside)
                PC->PlayerCameraManager->SetManualCameraFade(1.f, FLinearColor::Black, false);
            else
                PC->PlayerCameraManager->StopCameraFade();
        }
    }
    if (bOutside)
    {
        LeftPinch = {};
        RightPinch = {};
        Recovery.Accept(false, false);
    }
}

void AAincradWalker::Suspend()
{
    LeftPinch = {};
    RightPinch = {};
    Recovery.Suspend();
}

void AAincradWalker::Resume()
{
    Recovery.Resume();
}

void AAincradWalker::EndPlay(const EEndPlayReason::Type Reason)
{
    FCoreDelegates::ApplicationWillDeactivateDelegate.RemoveAll(this);
    FCoreDelegates::ApplicationWillEnterBackgroundDelegate.RemoveAll(this);
    FCoreDelegates::ApplicationHasEnteredForegroundDelegate.RemoveAll(this);
    FCoreDelegates::ApplicationHasReactivatedDelegate.RemoveAll(this);
    if (IsValid(Stage)) Stage->Destroy();
    Super::EndPlay(Reason);
}
