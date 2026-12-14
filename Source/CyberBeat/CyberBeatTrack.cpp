// CyberBeatTrack.cpp
#include "CyberBeatTrack.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialParameterCollection.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"
#include "CyberBeatLevelConfig.h"

ACyberBeatTrack::ACyberBeatTrack()
{
    PrimaryActorTick.bCanEverTick = true;

    Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    SetRootComponent(Root);

    static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> PlaneMesh(TEXT("/Engine/BasicShapes/Plane.Plane"));

    GridDisc = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GridDisc"));
    GridDisc->SetupAttachment(Root);
    GridDisc->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    GridDisc->SetCastShadow(false);
    if (PlaneMesh.Succeeded()) { GridDisc->SetStaticMesh(PlaneMesh.Object); }

    for (int32 i = 0; i < NumLanes; ++i)
{
    const FName MarkerName = *FString::Printf(TEXT("HitMarker%d"), i);

    // Create the marker component.
    UStaticMeshComponent* Marker =
        CreateDefaultSubobject<UStaticMeshComponent>(MarkerName);

        
        
    Marker->SetupAttachment(Root);
    Marker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Marker->SetCastShadow(false);

    // Use a plane mesh for the circular ring material.
    if (PlaneMesh.Succeeded())
    {
            Marker->SetStaticMesh(PlaneMesh.Object);
        }

        // Position the marker around the track.
        const float LaneDeg = i * 45.f;
        const float LaneRad = FMath::DegreesToRadians(LaneDeg);

        Marker->SetRelativeLocation(
            FVector(FMath::Cos(LaneRad), FMath::Sin(LaneRad), 0.f) * TrackRadius
            + FVector(0.f, 0.f, 2.f)
        );

        Marker->SetRelativeScale3D(
            FVector(MarkerSize / 100.f, MarkerSize / 100.f, 1.f)
        );

        if (MarkerMaterial)
        {
            Marker->SetMaterial(0, MarkerMaterial);
        }

        // Store the component so the rest of the class can access it.
        HitMarkers.Add(Marker);
    }
}

void ACyberBeatTrack::InitLaneState(bool bForce)
{
    if (!bForce && ActiveAlpha.Num() == NumLanes) return;

    ActiveAlpha.Init(0.f, NumLanes);
    PulseAlpha.Init(0.f, NumLanes);
    PulseColor.Init(FLinearColor::White, NumLanes);

    LaneBaseColor.Init(FLinearColor::Black, NumLanes);
    LaneGlow.Init(0.f, NumLanes);
    LaneBlocked.Init(false, NumLanes);
    LastPushed.Init(FLinearColor(-99.f, -99.f, -99.f, -99.f), NumLanes);   // impossible value, forces the first push

    LaneNames.Reset();
    for (int32 i = 0; i < NumLanes; ++i)
    {
        LaneNames.Add(FName(*FString::Printf(TEXT("Lane%d"), i)));
    }

    LastCenter = FVector(FLT_MAX);
    LastRadius = -1.f;
}

void ACyberBeatTrack::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);

    const float Diameter = GetGridRadius() * 2.f * GridPadding;
    GridDisc->SetRelativeLocation(FVector(0.f, 0.f, GridZOffset));
    GridDisc->SetRelativeRotation(FRotator::ZeroRotator);
    GridDisc->SetRelativeScale3D(FVector(Diameter / 100.f, Diameter / 100.f, 1.f));   // the plane is 100 x 100 cm
    if (GridMaterial) { GridDisc->SetMaterial(0, GridMaterial); }

    for (int32 i = 0; i < NumLanes; ++i)
    {
        const float LaneDeg = i * 45.f;
        const float LaneRad = FMath::DegreesToRadians(LaneDeg);

        if (HitMarkers.IsValidIndex(i) && HitMarkers[i])
        {
            HitMarkers[i]->SetRelativeLocation(
                FVector(FMath::Cos(LaneRad), FMath::Sin(LaneRad), 0.f) * TrackRadius
                + FVector(0.f, 0.f, 2.f));
            HitMarkers[i]->SetRelativeRotation(FRotator(0.f, LaneDeg, 0.f));
            HitMarkers[i]->SetRelativeScale3D(
                FVector(MarkerSize / 100.f, MarkerSize / 100.f, 1.f)
            );
            if (MarkerMaterial) { HitMarkers[i]->SetMaterial(0, MarkerMaterial); }
        }
    }

    // Editor preview: push the grid state so you can see it (and DebugLane) without pressing Play.
    InitLaneState(false);
    ApplyLevelConfig();      // blocked lanes show up in the editor viewport

    if (LaneMPC && GetWorld())
    {
        PushTrackCenter();
        for (int32 i = 0; i < NumLanes; ++i) { PushLaneToMPC(i); }
    }
}

void ACyberBeatTrack::BeginPlay()
{
    Super::BeginPlay();

    InitLaneState(true);   // the PIE world has a fresh MPC instance, so everything is pushed again
    ApplyLevelConfig();

    UE_LOG(LogTemp, Warning, TEXT("TRACK: radius=%.0f gridRadius=%.0f config=%s"),
    TrackRadius, GetGridRadius(), *GetNameSafe(LevelConfig));
    for (int32 i = 0; i < NumLanes; ++i)
    {
        UStaticMeshComponent* M = HitMarkers[i];
        UE_LOG(LogTemp, Warning, TEXT("  marker %d: material=%s visible=%d blocked=%d dist=%.0f"),
            i, M ? *GetNameSafe(M->GetMaterial(0)) : TEXT("null"),
            M ? M->IsVisible() : 0, IsLaneBlocked(i) ? 1 : 0,
            M ? M->GetRelativeLocation().Size2D() : 0.f);
    }

    MarkerMIDs.Reset();
    for (int32 i = 0; i < NumLanes; ++i)
    {
        MarkerMIDs.Add(HitMarkers[i] ? HitMarkers[i]->CreateDynamicMaterialInstance(0) : nullptr);
    }

    if (!LaneMPC)      { UE_LOG(LogTemp, Warning, TEXT("CyberBeatTrack: assign LaneMPC, the grid needs it")); }
    if (!GridMaterial) { UE_LOG(LogTemp, Warning, TEXT("CyberBeatTrack: assign GridMaterial")); }

    PushTrackCenter();
    for (int32 i = 0; i < NumLanes; ++i) { PushLaneToMPC(i); }
}

void ACyberBeatTrack::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    if (ActiveAlpha.Num() != NumLanes) return;

     if (!GetActorLocation().Equals(LastCenter, 0.01) || !FMath::IsNearlyEqual(LastRadius, GetGridRadius()))
    {
        PushTrackCenter();
    }

    for (int32 i = 0; i < NumLanes; ++i)
    {
        ActiveAlpha[i] = FMath::FInterpTo(ActiveAlpha[i], (i == ActiveLane) ? 1.f : 0.f, DeltaSeconds, ActiveFadeSpeed);
        PulseAlpha[i] = FMath::Max(PulseAlpha[i] - DeltaSeconds * PulseDecay, 0.f);

        if (MarkerMIDs.IsValidIndex(i) && MarkerMIDs[i])
        {
            const FLinearColor Color = FMath::Lerp(MarkerColor, PulseColor[i], PulseAlpha[i]);
            const float Intensity = FMath::Lerp(MarkerIdleIntensity, MarkerActiveIntensity, ActiveAlpha[i])
                                  + PulseAlpha[i] * PulseIntensity;
            MarkerMIDs[i]->SetVectorParameterValue(TEXT("GlowColor"), Color);
            MarkerMIDs[i]->SetScalarParameterValue(TEXT("Intensity"), Intensity);
                        const float S = (MarkerSize / 100.f) * (1.f + 0.35f * PulseAlpha[i] + 0.1f * ActiveAlpha[i]);
            HitMarkers[i]->SetRelativeScale3D(FVector(S, S, 1.f));
        }

        PushLaneToMPC(i);   // does nothing unless this lane's value changed
    }
}

void ACyberBeatTrack::PushTrackCenter()
{
    if (!LaneMPC) return;

    const FVector C = GetActorLocation();
    // W carries the grid radius so the shader knows where to fade out.
    UKismetMaterialLibrary::SetVectorParameterValue(this, LaneMPC, TEXT("TrackCenter"),
        FLinearColor(static_cast<float>(C.X), static_cast<float>(C.Y), static_cast<float>(C.Z), GetGridRadius()));

    LastCenter = C;
    LastRadius = GetGridRadius();
}

void ACyberBeatTrack::PushLaneToMPC(int32 Lane)
{
    if (!LaneMPC || !LaneBaseColor.IsValidIndex(Lane) || !ActiveAlpha.IsValidIndex(Lane)) return;

    // The active-lane / pulse effect is layered on top of the base color set by SetLaneColor.
    const float A = ActiveAlpha[Lane];
    const float P = PulseAlpha[Lane];
    const float ActiveGlow = FMath::Max(A * OverlayOpacity, P * PulseOpacity);
    const FLinearColor ActiveColor = FMath::Lerp(OverlayColor, PulseColor[Lane], P);

    const float Weight = ActiveGlow / (ActiveGlow + LaneGlow[Lane] + 1e-4f);
    FLinearColor Color = FMath::Lerp(LaneBaseColor[Lane], ActiveColor, Weight);
    float Glow = FMath::Max(LaneGlow[Lane], ActiveGlow);

    if (Lane == DebugLane)
    {
        Color = FLinearColor(1.f, 0.f, 1.f);
        Glow = 2.f;
    }

    // Shader convention: A = glow, negative A = blocked.
    const float PackedA = LaneBlocked[Lane] ? -FMath::Max(Glow, 0.01f) : Glow;
    const FLinearColor Packed(Color.R, Color.G, Color.B, PackedA);

    if (Packed.Equals(LastPushed[Lane], 0.001f)) return;
    LastPushed[Lane] = Packed;

    UKismetMaterialLibrary::SetVectorParameterValue(this, LaneMPC, LaneNames[Lane], Packed);
}

void ACyberBeatTrack::SetLaneColor(int32 Lane, const FLinearColor& Color, float Glow)
{
    if (!LaneBaseColor.IsValidIndex(Lane)) return;
    LaneBaseColor[Lane] = Color;
    LaneGlow[Lane] = FMath::Max(Glow, 0.f);
    PushLaneToMPC(Lane);
}

void ACyberBeatTrack::SetLaneBlocked(int32 Lane, bool bBlocked)
{
    if (!LaneBlocked.IsValidIndex(Lane)) return;

    LaneBlocked[Lane] = bBlocked;
    LaneBaseColor[Lane] = bBlocked ? BlockedColor : FLinearColor::Black;
    if (HitMarkers.IsValidIndex(Lane) && HitMarkers[Lane])
    {
        HitMarkers[Lane]->SetVisibility(!bBlocked);
    }
    PushLaneToMPC(Lane);
}

void ACyberBeatTrack::SetActiveLane(int32 Lane)
{
    ActiveLane = Lane;
}

void ACyberBeatTrack::PulseLane(int32 Lane, EBeatTimingResult Result)
{
    if (!PulseAlpha.IsValidIndex(Lane)) return;

    switch (Result)
    {
    case EBeatTimingResult::Perfect: PulseColor[Lane] = PerfectColor; PulseAlpha[Lane] = 1.0f; break;
    case EBeatTimingResult::Good:    PulseColor[Lane] = GoodColor;    PulseAlpha[Lane] = 0.6f; break;
    default:                         PulseColor[Lane] = MissColor;    PulseAlpha[Lane] = 0.8f; break;
    }
}

FVector ACyberBeatTrack::GetLaneHitLocation(int32 Lane) const
{
    if (!HitMarkers.IsValidIndex(Lane) || !HitMarkers[Lane]) return GetActorLocation();
    return HitMarkers[Lane]->GetComponentLocation() + FVector(0.f, 0.f, 60.f);
}

void ACyberBeatTrack::ApplyLevelConfig()
{
    if (!LevelConfig || LaneBlocked.Num() != NumLanes) return;

    bool bAnyActive = false;
    for (int32 i = 0; i < NumLanes; ++i) { bAnyActive = bAnyActive || LevelConfig->IsLaneActive(i); }
    if (!bAnyActive)
    {
        UE_LOG(LogTemp, Warning, TEXT("CyberBeatTrack: LevelConfig has no valid active lanes (use 0-7), ignoring it"));
        return;
    }

    for (int32 i = 0; i < NumLanes; ++i)
    {
        SetLaneBlocked(i, !LevelConfig->IsLaneActive(i));
    }
}

const UCyberBeatLevelConfig* ACyberBeatTrack::GetLevelConfig() const
{
    return LevelConfig.Get();
}

bool ACyberBeatTrack::IsAirAttackUnlocked() const
{
    return !LevelConfig || LevelConfig->bAirAttackUnlocked;
}

int32 ACyberBeatTrack::GetNearestOpenLane(int32 Lane) const
{
    Lane = ((Lane % NumLanes) + NumLanes) % NumLanes;
    if (!IsLaneBlocked(Lane)) return Lane;

    for (int32 d = 1; d <= NumLanes / 2; ++d)
    {
        const int32 Up = (Lane + d) % NumLanes;
        const int32 Down = ((Lane - d) % NumLanes + NumLanes) % NumLanes;
        if (!IsLaneBlocked(Up))   return Up;
        if (!IsLaneBlocked(Down)) return Down;
    }
    return Lane;
}

void ACyberBeatTrack::SetFourLaneMode(bool bEnable)
{
    for (int32 i = 1; i < NumLanes; i += 2)   // odd lanes are the diagonals
    {
        const bool bBlockedByConfig = LevelConfig && !LevelConfig->IsLaneActive(i);
        SetLaneBlocked(i, bEnable || bBlockedByConfig);
    }
}