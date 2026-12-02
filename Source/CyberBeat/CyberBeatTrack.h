// CyberBeatTrack.h
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CyberBeatSongData.h"
#include "CyberBeatTrack.generated.h"


class UStaticMeshComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UMaterialParameterCollection;
class UCyberBeatLevelConfig;

UCLASS()
class ACyberBeatTrack : public AActor
{
    GENERATED_BODY()

public:
    ACyberBeatTrack();

    virtual void OnConstruction(const FTransform& Transform) override;
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;

    float GetTrackRadius() const { return TrackRadius; }
    float GetPlayerRadius() const { return FMath::Max(TrackRadius - PlayerInset, 0.f); }

    static constexpr int32 NumLanes = 8;

    void SetActiveLane(int32 Lane);
    void PulseLane(int32 Lane, EBeatTimingResult Result);
    FVector GetLaneHitLocation(int32 Lane) const;

    /** Base tint of a lane. Glow 0 = no tint, around 1 = clearly lit. */
    void SetLaneColor(int32 Lane, const FLinearColor& Color, float Glow = 0.f);
    void SetLaneBlocked(int32 Lane, bool bBlocked);
    bool IsLaneBlocked(int32 Lane) const { return LaneBlocked.IsValidIndex(Lane) && LaneBlocked[Lane]; }

    void SetFourLaneMode(bool bEnable);

    const UCyberBeatLevelConfig* GetLevelConfig() const;
    bool IsAirAttackUnlocked() const;

    /** Closest unblocked lane to this one (ties go to the higher index). Returns Lane if everything is blocked. */
    int32 GetNearestOpenLane(int32 Lane) const;

    float GetGridRadius() const { return GridRadius > 0.f ? GridRadius : TrackRadius; }

protected:
    UPROPERTY(VisibleAnywhere, Category = "Components")
    TObjectPtr<USceneComponent> Root;

    /** One flat plane carrying the procedural grid material. */
    UPROPERTY(VisibleAnywhere, Category = "Components")
    TObjectPtr<UStaticMeshComponent> GridDisc;

    UPROPERTY(VisibleAnywhere, Category = "Components")
    TArray<TObjectPtr<UStaticMeshComponent>> HitMarkers;

    // ---- Grid ----
    /** M_CyberGrid. */
    UPROPERTY(EditAnywhere, Category = "Grid")
    TObjectPtr<UMaterialInterface> GridMaterial;

    /** Plane size = TrackRadius * 2 * this. The extra area holds the fade-out zone. */
    UPROPERTY(EditAnywhere, Category = "Grid", meta = (ClampMin = "1.0"))
    float GridPadding = 1.3f;

    /** Local Z of the plane. Slightly negative keeps it under the hit markers (no z-fighting). */
    UPROPERTY(EditAnywhere, Category = "Grid", meta = (Units = "cm"))
    float GridZOffset = -1.f;

    /** Temporary alignment test: paints this lane magenta (-1 = off). Visible in the editor viewport. */
    UPROPERTY(EditAnywhere, Category = "Grid", meta = (ClampMin = "-1", ClampMax = "7"))
    int32 DebugLane = -1;

    UPROPERTY(EditAnywhere, Category = "Grid", meta = (ClampMin = "0.0", Units = "cm"))
    float GridRadius = 0.f;

    UPROPERTY(EditAnywhere, Category = "Level")
    TObjectPtr<UCyberBeatLevelConfig> LevelConfig;

    /** Hatch color of blocked lanes. */
    UPROPERTY(EditAnywhere, Category = "Level")
    FLinearColor BlockedColor = FLinearColor(0.6f, 0.05f, 0.05f);

    /** Needs vectors TrackCenter and Lane0..Lane7. */
    UPROPERTY(EditAnywhere, Category = "Grid")
    TObjectPtr<UMaterialParameterCollection> LaneMPC;

    // ---- Track ----
    UPROPERTY(EditAnywhere, Category = "Track", meta = (ClampMin = "100.0", Units = "cm"))
    float TrackRadius = 500.f;

    UPROPERTY(EditAnywhere, Category = "Track", meta = (ClampMin = "0.0", Units = "cm"))
    float PlayerInset = 120.f;

    UPROPERTY(EditAnywhere, Category = "Track", meta = (ClampMin = "1.0", Units = "cm"))
    float MarkerLength = 60.f;

    UPROPERTY(EditAnywhere, Category = "Track", meta = (ClampMin = "1.0", Units = "cm"))
    float MarkerWidth = 120.f;

    UPROPERTY(EditAnywhere, Category = "Track", meta = (ClampMin = "10.0", Units = "cm"))
    float MarkerSize = 140.f;

    /** Instance of M_Glow (GlowColor + Intensity parameters). */
    UPROPERTY(EditAnywhere, Category = "Look")
    TObjectPtr<UMaterialInterface> MarkerMaterial;

    // ---- Glow ----
    UPROPERTY(EditAnywhere, Category = "Glow") FLinearColor MarkerColor  = FLinearColor(0.f, 0.8f, 1.f);
    UPROPERTY(EditAnywhere, Category = "Glow") FLinearColor PerfectColor = FLinearColor(1.f, 0.85f, 0.2f);
    UPROPERTY(EditAnywhere, Category = "Glow") FLinearColor GoodColor    = FLinearColor(0.3f, 0.6f, 1.f);
    UPROPERTY(EditAnywhere, Category = "Glow") FLinearColor MissColor    = FLinearColor(1.f, 0.05f, 0.05f);

    UPROPERTY(EditAnywhere, Category = "Glow") float MarkerIdleIntensity   = 1.5f;
    UPROPERTY(EditAnywhere, Category = "Glow") float MarkerActiveIntensity = 5.f;
    UPROPERTY(EditAnywhere, Category = "Glow") float PulseIntensity        = 20.f;
    UPROPERTY(EditAnywhere, Category = "Glow") float ActiveFadeSpeed       = 25.f;
    UPROPERTY(EditAnywhere, Category = "Glow") float PulseDecay            = 4.f;

    /** Color of the lane the player stands in. */
    UPROPERTY(EditAnywhere, Category = "Glow")
    FLinearColor OverlayColor = FLinearColor(0.f, 1.f, 0.25f);

    /** Glow value (the MPC alpha) for the active lane. The floor tint is about 0.15 x this, the lines about 3 x this. */
    UPROPERTY(EditAnywhere, Category = "Glow", meta = (ClampMin = "0.0", ClampMax = "5.0"))
    float OverlayOpacity = 1.f;

    /** Glow value at the peak of a hit pulse. */
    UPROPERTY(EditAnywhere, Category = "Glow", meta = (ClampMin = "0.0", ClampMax = "5.0"))
    float PulseOpacity = 2.5f;

private:
    void InitLaneState(bool bForce);
    void PushTrackCenter();
    void PushLaneToMPC(int32 Lane);

    UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> MarkerMIDs;

    TArray<float> ActiveAlpha;
    TArray<float> PulseAlpha;
    TArray<FLinearColor> PulseColor;

    TArray<FLinearColor> LaneBaseColor;
    TArray<float> LaneGlow;
    TArray<bool> LaneBlocked;
    TArray<FLinearColor> LastPushed;   // cache so unchanged lanes cost nothing
    TArray<FName> LaneNames;

    FVector LastCenter = FVector(FLT_MAX);
    float LastRadius = -1.f;
    int32 ActiveLane = -1;

    void ApplyLevelConfig();
};