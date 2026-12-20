#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/Pawn.h"
#include "Spatial/Space.h"
#include "InputRecovery.h"
#include "AincradMode.generated.h"

class UCameraComponent;
class UDirectionalLightComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class APlayerController;

UCLASS()
class AAincradMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AAincradMode();
};

UCLASS()
class AAincradWalker : public APawn
{
    GENERATED_BODY()
public:
    AAincradWalker();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
private:
    void ApplyPose();
    void Suspend();
    void Resume();
    FInputRecovery Recovery;
    FTrackedPinch LeftPinch, RightPinch;
    void SetViewBlocked(APlayerController* PC, bool bBlocked);
    bool bHaveOrigin = false;
    bool bOutside = false;
    FVector InitialHead = FVector::ZeroVector;
    double SpawnYaw = 0;
    ain::World Model;
    ain::Player Walker;
    UPROPERTY() TObjectPtr<UCameraComponent> Eyes;
    UPROPERTY() TObjectPtr<AActor> Stage;
    // Optional opaque material reading linear monochrome VertexColor.
    UPROPERTY(EditDefaultsOnly, Category="Aincrad")
    TObjectPtr<UMaterialInterface> SurfaceMaterial;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> MobileSky;
    UPROPERTY() TObjectPtr<UDirectionalLightComponent> FillLight;
};
