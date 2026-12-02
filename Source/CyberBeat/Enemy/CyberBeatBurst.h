#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CyberBeatBurst.generated.h"

class UStaticMeshComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;

/** A flat glowing ring that grows (or shrinks) and fades. Used for death, teleport and similar pops. */
UCLASS()
class CYBERBEAT_API ACyberBeatBurst : public AActor
{
    GENERATED_BODY()

public:
    ACyberBeatBurst();

    void Init(const FVector& Location, UMaterialInterface* Material, const FLinearColor& Color,
              float InStartSize, float InEndSize, float InDuration, float InPeakIntensity);

    virtual void Tick(float DeltaSeconds) override;

protected:
    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> Mesh;

    UPROPERTY()
    TObjectPtr<UMaterialInstanceDynamic> MID;

    float StartSize = 50.f;
    float EndSize = 300.f;
    float Duration = 0.3f;
    float Elapsed = 0.f;
    float PeakIntensity = 15.f;
};