#include "Enemy/CyberBeatBurst.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

ACyberBeatBurst::ACyberBeatBurst()
{
    PrimaryActorTick.bCanEverTick = true;

    Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
    SetRootComponent(Mesh);
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetCastShadow(false);

    static ConstructorHelpers::FObjectFinder<UStaticMesh> PlaneMesh(TEXT("/Engine/BasicShapes/Plane.Plane"));
    if (PlaneMesh.Succeeded()) { Mesh->SetStaticMesh(PlaneMesh.Object); }
}

void ACyberBeatBurst::Init(const FVector& Location, UMaterialInterface* Material, const FLinearColor& Color,
                           float InStartSize, float InEndSize, float InDuration, float InPeakIntensity)
{
    StartSize = InStartSize;
    EndSize = InEndSize;
    Duration = FMath::Max(InDuration, 0.05f);
    PeakIntensity = InPeakIntensity;

    SetActorLocation(Location);
    SetActorScale3D(FVector(StartSize / 100.f, StartSize / 100.f, 1.f));   // the plane is 100 x 100 cm

    if (Material) { Mesh->SetMaterial(0, Material); }
    MID = Mesh->CreateDynamicMaterialInstance(0);
    if (MID)
    {
        MID->SetVectorParameterValue(TEXT("GlowColor"), Color);
        MID->SetScalarParameterValue(TEXT("Intensity"), PeakIntensity);
    }
}

void ACyberBeatBurst::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    Elapsed += DeltaSeconds;
    const float A = FMath::Clamp(Elapsed / Duration, 0.f, 1.f);
    const float Ease = 1.f - (1.f - A) * (1.f - A);          // fast start, slow finish
    const float Size = FMath::Lerp(StartSize, EndSize, Ease);

    SetActorScale3D(FVector(Size / 100.f, Size / 100.f, 1.f));
    if (MID) { MID->SetScalarParameterValue(TEXT("Intensity"), PeakIntensity * (1.f - A) * (1.f - A)); }

    if (A >= 1.f) { Destroy(); }
}