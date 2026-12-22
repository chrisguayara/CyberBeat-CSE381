#include "Enemy/CyberBeatBoss.h"
#include "Enemy/CyberBeatBurst.h"
#include "CyberBeatMusicManager.h"
#include "CyberBeatTrack.h"
#include "CyberBeatCore.h"
#include "CyberBeatCharacter.h"
#include "CyberBeatBossHealthWidget.h"
#include "Blueprint/UserWidget.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"

ACyberBeatBoss::ACyberBeatBoss()
{
    OutlineMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("OutlineMesh"));
    OutlineMesh->SetupAttachment(Mesh);
    OutlineMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    OutlineMesh->SetCastShadow(false);
    OutlineMesh->SetVisibility(false);
}

void ACyberBeatBoss::BeginPlay()
{
    Super::BeginPlay();

    Manager = Cast<ACyberBeatMusicManager>(
        UGameplayStatics::GetActorOfClass(GetWorld(), ACyberBeatMusicManager::StaticClass()));
    BossTrack = Cast<ACyberBeatTrack>(
        UGameplayStatics::GetActorOfClass(GetWorld(), ACyberBeatTrack::StaticClass()));

    Center = BossTrack ? BossTrack->GetActorLocation() : GetActorLocation();
    HitRadius = BossTrack ? BossTrack->GetTrackRadius() : 500.f;
    Center.Z += RunHeight;
    SpawnRadius = BossSpawnRadius;
    CurrentRadius = SpawnRadius;

    // Where you placed him sets his stage ring (distance from the core) and height.
    StageLocation = GetActorLocation();
    StageZ = StageLocation.Z;
    const float Dx = StageLocation.X - Center.X;
    const float Dy = StageLocation.Y - Center.Y;
    StageRadius = FMath::Sqrt(Dx * Dx + Dy * Dy);
    if (StageRadius < 300.f) { StageRadius = 1100.f; }

    MakePowerup();                            // lightning shell + pulsing rim
    BigScale = Mesh->GetRelativeScale3D();
    SmallScale = BigScale * Stage2ScaleFactor;
    MeshBaseLocation = Mesh->GetRelativeLocation();
    MeshBaseRotation = Mesh->GetRelativeRotation();
    BossBaseIntensity = BaseIntensity;
    if (MID) { MID->SetVectorParameterValue(TEXT("RimColor"), BossRimColor); }

    // emissive outline: a copy of the mesh pushed out along its normals (see M_BossOutline)
    if (OutlineMaterial && Mesh->GetStaticMesh())
    {
        OutlineMesh->SetStaticMesh(Mesh->GetStaticMesh());
        OutlineMesh->SetRelativeTransform(FTransform::Identity);
        OutlineMID = UMaterialInstanceDynamic::Create(OutlineMaterial, this);
        for (int32 s = 0; s < OutlineMesh->GetNumMaterials(); ++s) { OutlineMesh->SetMaterial(s, OutlineMID); }
        OutlineMesh->SetVisibility(true);
    }

    Health = MaxHealth;
    if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
    {
        UClass* WidgetClass = HealthWidgetClass ? HealthWidgetClass.Get() : UCyberBeatBossHealthWidget::StaticClass();
        HealthWidget = CreateWidget<UCyberBeatBossHealthWidget>(PC, WidgetClass);
        if (HealthWidget)
        {
            HealthWidget->AddToViewport(10);
            HealthWidget->SetHealth(Health, MaxHealth);
        }
    }

    // He grows in from nothing while the countdown runs.
    Mesh->SetRelativeScale3D(FVector::ZeroVector);
    PlaySfx(AppearSound);
    SpawnFx(StageLocation, PoofColor, 700.f, 0.6f);
    SpawnNiagara(SmokeEffect, StageLocation);
    State = EBossState::Intro;
    StateTime = 0.f;
}

void ACyberBeatBoss::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    ResetPlaybackSpeed();
    if (HealthWidget) { HealthWidget->RemoveFromParent(); }

    GetWorldTimerManager().ClearTimer(AnnouncementTimerHandle);
    HideBossAnnouncement();
    Super::EndPlay(EndPlayReason);
}

void ACyberBeatBoss::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    if (!IsValid(Manager) || State == EBossState::Defeated) return;
    if (Manager->IsFailed()) { ResetPlaybackSpeed(); return; }

    StateTime += DeltaTime;
    Flash = FMath::Max(Flash - DeltaTime * 4.f, 0.f);
    BaseIntensity = BossBaseIntensity + Flash * HitFlashBoost;

    UpdatePlaybackSpeed();
    UpdateFightTimer();
    if (State == EBossState::Defeated) return;

    FaceCore();
    UpdateBodyMotion(DeltaTime);
    UpdateOutline();
    UpdateStageTeleport(DeltaTime);
    UpdateEchoes();

    switch (State)
    {
    case EBossState::Intro:
    {
        const float A = FMath::Clamp(StateTime / FMath::Max(IntroSeconds, 0.1f), 0.f, 1.f);
        Mesh->SetRelativeScale3D(FMath::Lerp(FVector::ZeroVector, BigScale, FMath::InterpEaseInOut(0.f, 1.f, A, 2.f)));

        if (A >= 1.f)
        {
            PlaySfx(ScreechSound);
            Shake(ScreechShake * 0.6f, 0.4f);

            ShowBossAnnouncement();

            State = EBossState::Waiting;
            StateTime = 0.f;
        }

        break;
    }

    case EBossState::Waiting:
    {
        const float Delay = (Cycle == 0) ? StartDelay : 1.f;
        if (Manager->HasSongStarted() && StateTime >= Delay) { EnterSummonTelegraph(); }
        break;
    }

    case EBossState::SummonTelegraph:
    {
        const float Dur = (SummonTelegraphSeconds / CycleSpeed()) * (1.f + 0.5f * (1.f - EaseRamp()));
        const float A = FMath::Clamp(StateTime / Dur, 0.f, 1.f);
        for (int32 L : WaveLanes) { ShowLaneRamp(L, A); }
        if (A >= 1.f)
        {
            for (int32 L : WaveLanes)
            {
                ClearLane(L);
                LaunchMinion(L);
                ++MinionsLaunched;
            }
            EnterSummonCooldown();
        }
        break;
    }

    case EBossState::SummonCooldown:
    {
        const bool bLast = MinionsLaunched >= MinionsPerCycle;
        const float BeatSeconds = 60.f / FMath::Max(Manager->GetBPM(), 1.f);
        const float StaggerExtra = FMath::Max(WaveLanes.Num() - 1, 0) * MinionSpacingBeats * BeatSeconds;
        const float Dur = bLast ? (MinionTravelSeconds / CycleSpeed() + 1.f + StaggerExtra)
            : (SummonGapSeconds / CycleSpeed()) * (1.f + (1.f - EaseRamp()));
        if (StateTime >= Dur)
        {
            if (bLast) { EnterShrinking(); }
            else { EnterSummonTelegraph(); }
        }
        break;
    }

    case EBossState::Shrinking:
    {
        const float A = FMath::Clamp(StateTime / ShrinkSeconds, 0.f, 1.f);
        Mesh->SetRelativeScale3D(FMath::Lerp(BigScale, SmallScale, FMath::InterpEaseInOut(0.f, 1.f, A, 2.f)));
        if (A >= 1.f) { EnterGone(); }
        break;
    }

    case EBossState::Gone:
        if (StateTime >= ReappearDelay / CycleSpeed()) { EnterRunTelegraph(); }
        break;

    case EBossState::RunTelegraph:
    {
        const float Dur = FMath::Max(RunTelegraphSeconds / CycleSpeed(), MinRunTelegraphSeconds);
        const bool bOn = FMath::Fmod(StateTime * BlinkHz, 1.f) < 0.5f;
        if (BossTrack)
        {
            for (int32 L : PendingLanes) { BossTrack->SetLaneColor(L, TelegraphRed, bOn ? 2.5f : 0.f); }
        }
        if (bOn && !bBlinkWasOn) { PlaySfx(WarningBeepSound); }
        bBlinkWasOn = bOn;

        if (StateTime >= Dur)
        {
            ClearAllPendingLanes();
            EnterRunning();
        }
        break;
    }

    case EBossState::Running:
        break;   // moved by UpdateCustomMovement during Super::Tick

    case EBossState::Growing:
    {
        const float A = FMath::Clamp(StateTime / GrowSeconds, 0.f, 1.f);
        Mesh->SetRelativeScale3D(FMath::Lerp(SmallScale, BigScale, FMath::InterpEaseInOut(0.f, 1.f, A, 2.f)));
        if (A >= 1.f)
        {
            State = EBossState::Waiting;
            StateTime = 0.f;
        }
        break;
    }

    default:
        break;
    }
}

bool ACyberBeatBoss::UpdateCustomMovement(float Now)
{
    if (State == EBossState::Running)
    {
        UpdateBeatMovement(Now);
        UpdateEnemyPosition();

        if (CurrentRadius <= CoreRadius)
        {
            ReachedCore();
        }
    }

    return true;
}

// ---------------- state transitions ----------------

void ACyberBeatBoss::EnterSummonTelegraph()
{
    State = EBossState::SummonTelegraph;
    StateTime = 0.f;
    const int32 Wanted = FMath::Clamp(WaveSize + Cycle * WaveIncrease, 1, FMath::Max(MaxWaveSize, 1));
    PickLanes(Wanted);
    PendingLane = WaveLanes[0];
    PlaySfx(SummonSound);
}

void ACyberBeatBoss::PickLanes(int32 Count)
{
    WaveLanes.Reset();
    WaveLanes.Add(PickLane()); 

    TArray<int32> Open;
    for (int32 i = 0; i < ACyberBeatTrack::NumLanes; ++i)
    {
        if (i != WaveLanes[0] && (!BossTrack || !BossTrack->IsLaneBlocked(i))) { Open.Add(i); }
    }
    for (int32 i = Open.Num() - 1; i > 0; --i) { Open.Swap(i, FMath::RandRange(0, i)); }
    for (int32 i = 0; i < Open.Num() && WaveLanes.Num() < Count; ++i) { WaveLanes.Add(Open[i]); }
}


void ACyberBeatBoss::EnterSummonCooldown()
{
    State = EBossState::SummonCooldown;
    StateTime = 0.f;
    if (FMath::FRand() < TeleportChance) { StartStageTeleport(); }
}

void ACyberBeatBoss::EnterShrinking()
{
    State = EBossState::Shrinking;
    StateTime = 0.f;
    bStageTeleporting = false;
    SetActorHiddenInGame(false);
    PlaySfx(ShrinkSound);
    PlaySfx(ScreechSound);
    Shake(ScreechShake, 0.4f);
}

void ACyberBeatBoss::EnterGone()
{
    State = EBossState::Gone;
    StateTime = 0.f;
    const FVector At = GetActorLocation();
    SpawnFx(At, DustColor, 500.f);
    SpawnNiagara(DustEffect, At);
    PlaySfx(TeleportSound);
    SetActorHiddenInGame(true);
}

void ACyberBeatBoss::EnterRunTelegraph()
{
    State = EBossState::RunTelegraph;
    StateTime = 0.f;
    PickRunLanes();
    bBlinkWasOn = false;
}

void ACyberBeatBoss::EnterRunning()
{
    State = EBossState::Running;
    StateTime = 0.f;

    const float Now = Manager->GetSongTimeSeconds();

    ArrivalSongTime = SnapToBeat(Now + RunTravelSeconds / CycleSpeed());
    RunTime = ArrivalSongTime - Now;
    EchoTravel = RunTime;

    StepInterval = (60.f / FMath::Max(Manager->GetBPM(), 1.f)) * FMath::Max(BeatsPerMove, 1);
    BeatMoveDuration = FMath::Min(BeatMoveDuration, StepInterval);
    TotalSteps = FMath::Max(1, FMath::CeilToInt(RunTime / StepInterval));
    StepDistance = (SpawnRadius - HitRadius) / TotalSteps;

    LastHopLevel = INT32_MAX;


    PendingLane = PendingLanes.Num() > 0 ? PendingLanes[0] : 0;
    LaneAngleDeg = PendingLane * 45.f;
    CurrentRadius = SpawnRadius;
    Mesh->SetRelativeScale3D(SmallScale);
    SetActorHiddenInGame(false);
    UpdateEnemyPosition();

    SpawnFx(GetActorLocation(), PoofColor, 450.f);
    SpawnNiagara(SmokeEffect, GetActorLocation());
    PlaySfx(RunAppearSound);

    // The other lanes get a copy each, a few beats apart, so a human can actually reach them.
    if (bMultiRun)
    {
        const float BeatInterval = 60.f / FMath::Max(Manager->GetBPM(), 1.f);
        for (int32 i = 1; i < PendingLanes.Num(); ++i)
        {
            FPendingEcho Echo;
            Echo.Lane = PendingLanes[i];
            Echo.Arrival = ArrivalSongTime + i * MultiLaneOffsetBeats * BeatInterval;
            PendingEchoes.Add(Echo);
        }
    }
}

void ACyberBeatBoss::EnterGrowing()
{
    State = EBossState::Growing;
    StateTime = 0.f;
    RunsDone = 0;
    MinionsLaunched = 0;
    ++Cycle;

    PickStageSpot();
    bStageTeleporting = false;
    SetActorLocation(StageLocation);
    Mesh->SetRelativeScale3D(SmallScale);
    SetActorHiddenInGame(false);

    SpawnFx(StageLocation, PoofColor, 600.f);
    SpawnNiagara(SmokeEffect, StageLocation);
    PlaySfx(GrowSound);
    PlaySfx(EnrageSound);
    if (MID) { MID->SetVectorParameterValue(TEXT("RimColor"), EnrageRimColor); }
}

// ---------------- gameplay ----------------

void ACyberBeatBoss::LaunchMinion(int32 Lane)
{
    PlaySfx(MinionLaunchSound);

    const float FlyChance = FMath::Min(FlyingMinionChance + FlyingChanceGrowthPerCycle * Cycle, 0.6f);
    const bool bFlying = FlyingMinionClass.Get() != nullptr && FMath::FRand() < FlyChance;

    const float FastChance = FMath::Min(FastMinionChance + 0.08f * Cycle, 0.6f);
    const bool bFast = !bFlying && FMath::FRand() < FastChance;   // flying minions are never also "fast"

    float Travel = (MinionTravelSeconds / CycleSpeed()) * (1.f + 0.4f * (1.f - EaseRamp()));
    if (bFast) { Travel *= FastMinionTravelFactor; }
    float Arrival = SnapToBeat(Manager->GetSongTimeSeconds() + Travel);
    const float Spacing = MinionSpacingBeats * (60.f / FMath::Max(Manager->GetBPM(), 1.f));
    Arrival = FMath::Max(Arrival, LastMinionArrival + Spacing);
    LastMinionArrival = Arrival;

    TSubclassOf<ACyberBeatBasicEnemy> SpawnClass = MinionClass;
    if (bFlying) { SpawnClass = FlyingMinionClass; }
    else if (bFast && FastMinionClass.Get() != nullptr) { SpawnClass = FastMinionClass; }

    if (ACyberBeatBasicEnemy* Minion = SpawnOnLane(SpawnClass, Lane, Arrival))
    {
        if (bFast) { Minion->SetActorScale3D(FVector(FastMinionScale)); }
        Minion->OnKilledNative.AddUObject(this, &ACyberBeatBoss::HandleMinionKilled);
    }
}

ACyberBeatBasicEnemy* ACyberBeatBoss::SpawnOnLane(TSubclassOf<ACyberBeatBasicEnemy> SpawnClass, int32 Lane, float Arrival)
{
    if (!SpawnClass) return nullptr;

    const float Now = Manager->GetSongTimeSeconds();
    const float AngleDeg = Lane * 45.f;
    const float Rad = FMath::DegreesToRadians(AngleDeg);
    const FVector SpawnLocation = Center + FVector(FMath::Cos(Rad), FMath::Sin(Rad), 0.f) * SpawnRadius;

    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    ACyberBeatBasicEnemy* Enemy = GetWorld()->SpawnActor<ACyberBeatBasicEnemy>(
        SpawnClass, SpawnLocation, FRotator(0.f, AngleDeg + 180.f, 0.f), Params);
    if (Enemy)
    {
        Enemy->Init(Manager, Center, AngleDeg, SpawnRadius, HitRadius, Arrival, FMath::Max(Arrival - Now, 0.3f));
        SpawnFx(SpawnLocation, PoofColor, 400.f);
        SpawnNiagara(SmokeEffect, SpawnLocation);
    }
    return Enemy;
}

void ACyberBeatBoss::UpdateEchoes()
{
    if (PendingEchoes.Num() == 0) return;

    const float Now = Manager->GetSongTimeSeconds();
    for (int32 i = PendingEchoes.Num() - 1; i >= 0; --i)
    {
        if (Now >= PendingEchoes[i].Arrival - EchoTravel)
        {
            PlaySfx(EchoSound);
            TSubclassOf<ACyberBeatBasicEnemy> SpawnClass = EchoClass.Get() ? EchoClass : MinionClass;
            if (ACyberBeatBasicEnemy* Echo = SpawnOnLane(SpawnClass, PendingEchoes[i].Lane, PendingEchoes[i].Arrival))
            {
                Echo->OnKilledNative.AddUObject(this, &ACyberBeatBoss::HandleEchoKilled);
            }
            PendingEchoes.RemoveAtSwap(i);
        }
    }
}

void ACyberBeatBoss::HandleMinionKilled(ACyberBeatBasicEnemy* Minion) { DamageBoss(MinionKillDamage); }
void ACyberBeatBoss::HandleEchoKilled(ACyberBeatBasicEnemy* Echo)     { DamageBoss(EchoKillDamage); }

void ACyberBeatBoss::Kill()
{
    if (State != EBossState::Running) return;

    PlaySfx(HitSound);
    DamageBoss(BossHitDamage);
    if (State != EBossState::Defeated) { HitReaction(); }
}

void ACyberBeatBoss::ReachedCore()
{
    if (ACyberBeatCore* Core = Cast<ACyberBeatCore>(
            UGameplayStatics::GetActorOfClass(GetWorld(), ACyberBeatCore::StaticClass())))
    {
        Core->ApplyDamage(CoreDamageOnReach);
    }
    HitReaction();
}

void ACyberBeatBoss::HitReaction()
{
    const FVector At = GetActorLocation();
    PlaySfx(ScreechSound);
    Shake(ScreechShake, 0.35f);
    SpawnFx(At, EnrageRimColor, 500.f);
    SpawnFx(At, DustColor, 350.f, 0.6f);
    SpawnNiagara(DustEffect, At);
    PlaySfx(TeleportSound);
    SetActorHiddenInGame(true);

    ++RunsDone;
    if (RunsDone >= RunsPerCycle)
    {
        EnterGrowing();
    }
    else
    {
        State = EBossState::Gone;
        StateTime = 0.f;
    }
}

void ACyberBeatBoss::DamageBoss(int32 Amount)
{
    if (State == EBossState::Defeated) return;

    Health = FMath::Max(Health - Amount, 0);
    Flash = 1.f;
    if (HealthWidget) { HealthWidget->SetHealth(Health, MaxHealth); }
    if (Health <= 0) { Defeat(); }
}

void ACyberBeatBoss::Defeat()
{
    if (State == EBossState::Defeated) return;
    State = EBossState::Defeated;

    ResetPlaybackSpeed();
    PendingEchoes.Reset();
    ClearAllPendingLanes();
    if (BossTrack) { for (int32 i = 0; i < ACyberBeatTrack::NumLanes; ++i) { ClearLane(i); } }

    // Clear every remaining enemy so nothing hits the core after the win.
    TArray<ACyberBeatBasicEnemy*> Others;
    for (TActorIterator<ACyberBeatBasicEnemy> It(GetWorld()); It; ++It)
    {
        if (*It != this) { Others.Add(*It); }
    }
    for (ACyberBeatBasicEnemy* E : Others) { if (IsValid(E)) { E->PlayDeathEffect(); E->Destroy(); } }

    const FVector At = GetActorLocation();
    SpawnFx(At, EnrageRimColor, 1200.f, 0.8f);
    SpawnFx(At, PoofColor, 800.f, 0.6f);
    SpawnNiagara(DustEffect, At);
    PlaySfx(DefeatSound);
    Shake(ScreechShake * 1.6f, 0.7f);
    SetActorHiddenInGame(true);

    OnBossDefeated.Broadcast();
}

// ---------------- lanes, spots, teleport ----------------

int32 ACyberBeatBoss::PickLane()
{
    TArray<int32> Open;
    for (int32 i = 0; i < ACyberBeatTrack::NumLanes; ++i)
    {
        if (!BossTrack || !BossTrack->IsLaneBlocked(i)) { Open.Add(i); }
    }
    if (Open.Num() > 1) { Open.Remove(LastLane); }
    if (Open.Num() == 0) { return 0; }

    LastLane = Open[FMath::RandRange(0, Open.Num() - 1)];
    return LastLane;
}

void ACyberBeatBoss::PickRunLanes()
{
    PendingLanes.Reset();

    // Later in each cycle (and in later cycles) the runs fan out over several lanes.
    bMultiRun = RunsDone >= RunsPerCycle - (Cycle + 1);

    TArray<int32> Open;
    for (int32 i = 0; i < ACyberBeatTrack::NumLanes; ++i)
    {
        if (!BossTrack || !BossTrack->IsLaneBlocked(i)) { Open.Add(i); }
    }
    if (Open.Num() == 0) { Open.Add(0); }

    const int32 Count = bMultiRun ? FMath::Min3(2 + Cycle, MaxMultiLanes, Open.Num()) : 1;
    if (Open.Num() > Count) { Open.Remove(LastLane); }
    for (int32 i = Open.Num() - 1; i > 0; --i) { Open.Swap(i, FMath::RandRange(0, i)); }

    for (int32 i = 0; i < Count && i < Open.Num(); ++i) { PendingLanes.Add(Open[i]); }
    PendingLane = PendingLanes[0];
    LastLane = PendingLane;
}

void ACyberBeatBoss::PickStageSpot()
{
    // 8 spots between the lanes, so he never stands in a lane path.
    int32 Index = StageSpotIndex;
    while (Index == StageSpotIndex) { Index = FMath::RandRange(0, 7); }
    StageSpotIndex = Index;

    const float Ang = FMath::DegreesToRadians(22.5f + Index * 45.f);
    StageLocation = FVector(Center.X + FMath::Cos(Ang) * StageRadius,
                            Center.Y + FMath::Sin(Ang) * StageRadius, StageZ);
}

void ACyberBeatBoss::StartStageTeleport()
{
    const FVector From = GetActorLocation();
    SpawnFx(From, DustColor, 500.f);
    SpawnNiagara(DustEffect, From);
    PlaySfx(TeleportSound);

    PickStageSpot();
    SetActorLocation(StageLocation);
    SetActorHiddenInGame(true);
    bStageTeleporting = true;
    TeleportHideLeft = TeleportHideSeconds;
}

void ACyberBeatBoss::UpdateStageTeleport(float DeltaTime)
{
    if (!bStageTeleporting) return;

    TeleportHideLeft -= DeltaTime;
    if (TeleportHideLeft <= 0.f)
    {
        bStageTeleporting = false;
        SetActorHiddenInGame(false);
        SpawnFx(StageLocation, PoofColor, 600.f);
        SpawnNiagara(SmokeEffect, StageLocation);
        PlaySfx(TeleportSound);
    }
}

// ---------------- motion, outline, timeline ----------------

float ACyberBeatBoss::ScaleRatio() const
{
    return (BigScale.X > KINDA_SMALL_NUMBER) ? FMath::Clamp(Mesh->GetRelativeScale3D().X / BigScale.X, 0.f, 1.f) : 1.f;
}

void ACyberBeatBoss::FaceCore()
{
    const FVector To = Center - GetActorLocation();
    if (To.SizeSquared2D() < 1.f) return;
    SetActorRotation(FRotator(0.f, FMath::RadiansToDegrees(FMath::Atan2(To.Y, To.X)) + FacingYawOffset, 0.f));
}

void ACyberBeatBoss::UpdateBodyMotion(float DeltaTime)
{
    MotionTime += DeltaTime;
    const float Ratio = ScaleRatio();
    const float Bob  = FMath::Sin(MotionTime * BobHz * TWO_PI) * BobAmplitude * Ratio;
    const float Sway = FMath::Sin(MotionTime * SwayHz * TWO_PI + 1.3f) * SwayAmplitude * Ratio;
    const float Roll = FMath::Sin(MotionTime * SwayHz * TWO_PI) * TiltDegrees;

    Mesh->SetRelativeLocation(MeshBaseLocation + FVector(0.f, Sway, Bob));
    Mesh->SetRelativeRotation(MeshBaseRotation + FRotator(0.f, 0.f, Roll));
}

void ACyberBeatBoss::UpdateOutline()
{
    if (!OutlineMID) return;

    const bool bAlert = (State == EBossState::SummonTelegraph || State == EBossState::RunTelegraph);
    const float Pulse = 0.65f + 0.35f * FMath::Sin(MotionTime * (bAlert ? 9.f : 3.f));
    OutlineMID->SetVectorParameterValue(TEXT("OutlineColor"), Cycle == 0 ? BossRimColor : EnrageRimColor);
    OutlineMID->SetScalarParameterValue(TEXT("Intensity"), OutlineIntensity * Pulse * (bAlert ? 1.5f : 1.f));
    OutlineMID->SetScalarParameterValue(TEXT("Thickness"), OutlineThickness * FMath::Max(ScaleRatio(), 0.3f));
}

float ACyberBeatBoss::CycleSpeed() const
{
    return FMath::Min(FMath::Pow(CycleSpeedUp, static_cast<float>(Cycle)), MaxSpeedMultiplier);
}

float ACyberBeatBoss::EaseRamp() const
{
    return FMath::Clamp(Manager->GetSongTimeSeconds() / FMath::Max(EaseInSeconds, 1.f), 0.f, 1.f);
}

float ACyberBeatBoss::SnapToBeat(float SongTime) const
{
    const float Interval = 60.f / FMath::Max(Manager->GetBPM(), 1.f);
    return FMath::CeilToFloat(SongTime / Interval) * Interval;
}

void ACyberBeatBoss::UpdatePlaybackSpeed()
{
    if (!Manager->HasSongStarted()) return;

    const float T = Manager->GetSongTimeSeconds();
    float Target = 1.f;
    if (T >= SpeedUpStartSeconds)
    {
        if (!bSpedUp)
        {
            bSpedUp = true;
            PlaySfx(SpeedUpSound);
            Shake(ScreechShake * 0.7f, 0.5f);
            SpawnFx(GetActorLocation(), EnrageRimColor, 900.f, 0.6f);
        }
        const float A = FMath::Clamp((T - SpeedUpStartSeconds) / FMath::Max(SpeedUpRampSeconds, 0.1f), 0.f, 1.f);
        Target = FMath::Lerp(1.f, OverdriveSpeed, A);
    }

    if (!FMath::IsNearlyEqual(Target, AppliedSpeed, 0.002f))
    {
        AppliedSpeed = Target;
        UGameplayStatics::SetGlobalTimeDilation(this, Target);   // song time follows world time, so charts stay in sync
        if (bPitchMusicManually) { Manager->SetMusicPitch(Target); }
    }
}

void ACyberBeatBoss::ResetPlaybackSpeed()
{
    if (FMath::IsNearlyEqual(AppliedSpeed, 1.f, 0.002f)) return;
    AppliedSpeed = 1.f;
    if (GetWorld()) { UGameplayStatics::SetGlobalTimeDilation(this, 1.f); }
    if (bPitchMusicManually && IsValid(Manager)) { Manager->SetMusicPitch(1.f); }
}

void ACyberBeatBoss::UpdateFightTimer()
{
    if (!bEndByTimer || !Manager->HasSongStarted()) return;

    const float EndSongTime = SpeedUpStartSeconds + OverdriveRealSeconds * OverdriveSpeed;
    if (Manager->GetSongTimeSeconds() >= EndSongTime) { Defeat(); }
}

// ---------------- helpers ----------------

void ACyberBeatBoss::ShowLaneRamp(int32 Lane, float A)
{
    if (!BossTrack) return;
    const FLinearColor C = (A < 0.5f)
        ? FMath::Lerp(TelegraphYellow, TelegraphOrange, A * 2.f)
        : FMath::Lerp(TelegraphOrange, TelegraphRed, (A - 0.5f) * 2.f);
    BossTrack->SetLaneColor(Lane, C, TelegraphGlow * (0.6f + 0.8f * A));
}

void ACyberBeatBoss::ClearLane(int32 Lane)
{
    if (BossTrack) { BossTrack->SetLaneColor(Lane, FLinearColor::Black, 0.f); }
}

void ACyberBeatBoss::ClearAllPendingLanes()
{
    for (int32 L : PendingLanes) { ClearLane(L); }
}

void ACyberBeatBoss::SpawnFx(const FVector& At, const FLinearColor& Color, float Size, float Duration)
{
    if (!FxMaterial) return;
    if (ACyberBeatBurst* B = GetWorld()->SpawnActor<ACyberBeatBurst>(At, FRotator::ZeroRotator))
    {
        B->Init(At, FxMaterial, Color, Size * 0.2f, Size, Duration, 14.f);
    }
}

void ACyberBeatBoss::SpawnNiagara(UNiagaraSystem* System, const FVector& At)
{
    if (!System) return;
    UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), System, At,
        FRotator::ZeroRotator, FVector(1.f), true, true, ENCPoolMethod::None);
}

void ACyberBeatBoss::PlaySfx(USoundBase* Sound) const
{
    if (Sound) { UGameplayStatics::PlaySound2D(this, Sound); }
}

void ACyberBeatBoss::Shake(float Strength, float Duration)
{
    if (!Player) { Player = Cast<ACyberBeatCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)); }
    if (Player) { Player->AddShake(Strength, Duration); }
}


void ACyberBeatBoss::ShowBossAnnouncement()
{
    if (!BossAnnouncementWidgetClass || BossAnnouncementWidget) return;

    APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
    if (!PC) return;

   
    BossAnnouncementWidget = CreateWidget<UUserWidget>(PC, BossAnnouncementWidgetClass);
    if (!BossAnnouncementWidget) return;

    BossAnnouncementWidget->AddToViewport(100);


    GetWorldTimerManager().SetTimer(AnnouncementTimerHandle, this, &ACyberBeatBoss::HideBossAnnouncement, AnnouncementDuration, false);
}

void ACyberBeatBoss::HideBossAnnouncement()
{

    if (BossAnnouncementWidget)
    {
        BossAnnouncementWidget->RemoveFromParent();
        BossAnnouncementWidget = nullptr;
    }
}