#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "FieldPawn.generated.h"
class UCameraComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;
class USoundBase;
class UTexture2D;
class UDirectionalLightComponent;
struct FFieldRuntime;

UCLASS()
class AFieldPawn : public APawn
{
    GENERATED_BODY()
public:
    AFieldPawn();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
private:
    void Compose();
    void ApplyPose();
    void SaveJourney();
    void Suspend();
    void Resume();
    void Desktop(float DeltaSeconds,APlayerController* PC);
    void Tracked(float DeltaSeconds,APlayerController* PC);
    TSharedPtr<FFieldRuntime> State;
    UPROPERTY() TObjectPtr<UCameraComponent> Eyes;
    UPROPERTY() TObjectPtr<AActor> Stage;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Actors;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Glass;
    UPROPERTY() TObjectPtr<UMaterialInterface> Finish;
    UPROPERTY() TObjectPtr<UMaterialInterface> Surfaces;
    UPROPERTY() TArray<TObjectPtr<USoundBase>> ImpactLibrary;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Optics;
    UPROPERTY() TObjectPtr<UTexture2D> Panel;
    UPROPERTY() TObjectPtr<UDirectionalLightComponent> KeyLight;
    UPROPERTY() TArray<TObjectPtr<USoundBase>> Library;
};
