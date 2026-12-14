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
    StageLocation = GetActorLocation();       // wherever you placed him in the level

    MakePowerup();                            // reuses the charged look: lightning shell + pulsing rim
    BigScale = Mesh->GetRelativeScale3D();
    SmallScale = BigScale * Stage2ScaleFactor;
    BossBaseIntensity = BaseIntensity;
    if (MID) { MID->SetVectorParameterValue(TEXT("RimColor"), BossRimColor); }

    Health = MaxHealth;
    if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
    {
        if (HealthWidgetClass)
        {
            HealthWidget = CreateWidget<UCyberBeatBossHealthWidget>(PC, HealthWidgetClass);
            if (HealthWidget)
            {
                HealthWidget->AddToViewport(10);
                HealthWidget->SetHealth(Health, MaxHealth);
            }
        }
    }

    PlaySfx(AppearSound);
    State = EBossState::Waiting;
    StateTime = 0.f;
}

void ACyberBeatBoss::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (HealthWidget) { HealthWidget->RemoveFromParent(); }
    Super::EndPlay(EndPlayReason);
}

void ACyberBeatBoss::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    if (!IsValid(Manager) || Manager->IsFailed() || State == EBossState::Defeated) return;

    StateTime += DeltaTime;
    Flash = FMath::Max(Flash - DeltaTime * 4.f, 0.f);
    BaseIntensity = BossBaseIntensity + Flash * HitFlashBoost;

    switch (State)
    {
    case EBossState::Waiting:
    {
        const float Delay = (Cycle == 0) ? StartDelay : 1.f;
        if (Manager->HasSongStarted() && StateTime >= Delay) { EnterSummonTelegraph(); }
        break;
    }

    case EBossState::SummonTelegraph:
    {
        const float A = FMath::Clamp(StateTime / (SummonTelegraphSeconds / CycleSpeed()), 0.f, 1.f);
        ShowLaneRamp(PendingLane, A);
        if (A >= 1.f)
        {
            ClearLane(PendingLane);
            LaunchMinion(PendingLane);
            ++MinionsLaunched;
            EnterSummonCooldown();
        }
        break;
    }

    case EBossState::SummonCooldown:
    {
        const bool bLast = MinionsLaunched >= MinionsPerCycle;
        const float Dur = bLast ? (MinionTravelSeconds / CycleSpeed() + 1.f) : (SummonGapSeconds / CycleSpeed());
        if (StateTime >= Dur)
        {
            if (bLast) { EnterShrinking(); } else { EnterSummonTelegraph(); }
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
        if (BossTrack) { BossTrack->SetLaneColor(PendingLane, TelegraphRed, bOn ? 2.5f : 0.f); }
        if (bOn && !bBlinkWasOn) { PlaySfx(WarningBeepSound); }
        bBlinkWasOn = bOn;

        if (StateTime >= Dur)
        {
            ClearLane(PendingLane);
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
        const float Speed = (SpawnRadius - HitRadius) / FMath::Max(RunTime, 0.1f);   // cm per second, constant
        CurrentRadius = FMath::Min(HitRadius + (ArrivalSongTime - Now) * Speed, SpawnRadius);
        UpdateEnemyPosition();

        if (CurrentRadius <= CoreRadius) { ReachedCore(); }
    }
    return true;   // the boss never uses the beat hops
}

// ---------------- state transitions ----------------

void ACyberBeatBoss::EnterSummonTelegraph()
{
    State = EBossState::SummonTelegraph;
    StateTime = 0.f;
    PendingLane = PickLane();
    PlaySfx(SummonSound);
}

void ACyberBeatBoss::EnterSummonCooldown()
{
    State = EBossState::SummonCooldown;
    StateTime = 0.f;
}

void ACyberBeatBoss::EnterShrinking()
{
    State = EBossState::Shrinking;
    StateTime = 0.f;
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
    PendingLane = PickLane();
    bBlinkWasOn = false;
}

void ACyberBeatBoss::EnterRunning()
{
    State = EBossState::Running;
    StateTime = 0.f;

    const float Now = Manager->GetSongTimeSeconds();
    ArrivalSongTime = SnapToBeat(Now + RunTravelSeconds / CycleSpeed());   // moves smoothly, lands on a beat
    RunTime = ArrivalSongTime - Now;

    LaneAngleDeg = PendingLane * 45.f;
    CurrentRadius = SpawnRadius;
    Mesh->SetRelativeScale3D(SmallScale);
    SetActorHiddenInGame(false);
    UpdateEnemyPosition();

    SpawnFx(GetActorLocation(), PoofColor, 450.f);
    SpawnNiagara(SmokeEffect, GetActorLocation());
    PlaySfx(RunAppearSound);
}

void ACyberBeatBoss::EnterGrowing()
{
    State = EBossState::Growing;
    StateTime = 0.f;
    RunsDone = 0;
    MinionsLaunched = 0;
    ++Cycle;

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
    if (!MinionClass) return;

    const float Now = Manager->GetSongTimeSeconds();
    const float Arrival = SnapToBeat(Now + MinionTravelSeconds / CycleSpeed());
    const float AngleDeg = Lane * 45.f;
    const float Rad = FMath::DegreesToRadians(AngleDeg);
    const FVector SpawnLocation = Center + FVector(FMath::Cos(Rad), FMath::Sin(Rad), 0.f) * SpawnRadius;

    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    if (ACyberBeatBasicEnemy* Minion = GetWorld()->SpawnActor<ACyberBeatBasicEnemy>(
            MinionClass, SpawnLocation, FRotator(0.f, AngleDeg + 180.f, 0.f), Params))
    {
        Minion->Init(Manager, Center, AngleDeg, SpawnRadius, HitRadius, Arrival, Arrival - Now);
        Minion->OnKilledNative.AddUObject(this, &ACyberBeatBoss::HandleMinionKilled);
        SpawnFx(SpawnLocation, PoofColor, 400.f);
        SpawnNiagara(SmokeEffect, SpawnLocation);
    }
}

void ACyberBeatBoss::HandleMinionKilled(ACyberBeatBasicEnemy* Minion)
{
    DamageBoss(MinionKillDamage);
}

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
    State = EBossState::Defeated;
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

// ---------------- helpers ----------------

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

float ACyberBeatBoss::CycleSpeed() const
{
    return FMath::Min(FMath::Pow(CycleSpeedUp, static_cast<float>(Cycle)), MaxSpeedMultiplier);
}

float ACyberBeatBoss::SnapToBeat(float SongTime) const
{
    const float Interval = 60.f / FMath::Max(Manager->GetBPM(), 1.f);
    return FMath::CeilToFloat(SongTime / Interval) * Interval;
}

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