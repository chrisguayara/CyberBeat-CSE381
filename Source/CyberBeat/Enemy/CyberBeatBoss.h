#pragma once

#include "CoreMinimal.h"
#include "Enemy/CyberBeatBasicEnemy.h"
#include "CyberBeatBoss.generated.h"

class ACyberBeatTrack;
class ACyberBeatCharacter;
class UCyberBeatBossHealthWidget;
class UStaticMeshComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class USoundBase;
class UNiagaraSystem;
class UUserWidget;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnBossDefeated);

enum class EBossState : uint8
{
    Intro, Waiting, SummonTelegraph, SummonCooldown, Shrinking, Gone, RunTelegraph, Running, Growing, Defeated
};

struct FPendingEcho
{
    int32 Lane = 0;
    float Arrival = 0.f;
};

UCLASS()
class CYBERBEAT_API ACyberBeatBoss : public ACyberBeatBasicEnemy
{
    GENERATED_BODY()

public:
    ACyberBeatBoss();

    virtual void BeginPlay() override;
    virtual void Tick(float DeltaTime) override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    virtual void Kill() override;

    virtual bool IsTargetable() const override { return State == EBossState::Running; }
    virtual bool IsBoss() const override { return true; }

    UPROPERTY(BlueprintAssignable, Category = "Boss")
    FOnBossDefeated OnBossDefeated;

protected:
    virtual bool UpdateCustomMovement(float Now) override;

    UPROPERTY(VisibleAnywhere, Category = "Components")
    TObjectPtr<UStaticMeshComponent> OutlineMesh;

    // ---- health ----
    UPROPERTY(EditAnywhere, Category = "Boss|Health", meta = (ClampMin = "1")) int32 MaxHealth = 300;
    UPROPERTY(EditAnywhere, Category = "Boss|Health") int32 MinionKillDamage = 5;    
    UPROPERTY(EditAnywhere, Category = "Boss|Health") int32 EchoKillDamage = 10;    
    UPROPERTY(EditAnywhere, Category = "Boss|Health") int32 BossHitDamage = 20;   
    UPROPERTY(EditAnywhere, Category = "Boss|Health") int32 CoreDamageOnReach = 2;
    /** Leave empty. The default bar is built in code. */
    UPROPERTY(EditDefaultsOnly, Category = "Boss|Health") TSubclassOf<UCyberBeatBossHealthWidget> HealthWidgetClass;

    // ---- pacing (seconds, at cycle speed 1) ----
    UPROPERTY(EditAnywhere, Category = "Boss|Pacing") int32 MinionsPerCycle = 8;
    UPROPERTY(EditAnywhere, Category = "Boss|Pacing") int32 RunsPerCycle = 4;
    UPROPERTY(EditAnywhere, Category = "Boss|Pacing") float IntroSeconds = 3.f;
    UPROPERTY(EditAnywhere, Category = "Boss|Pacing") float StartDelay = 6.f;
    /** Song seconds over which everything ramps from relaxed to full speed. */
    UPROPERTY(EditAnywhere, Category = "Boss|Pacing") float EaseInSeconds = 30.f;
    UPROPERTY(EditAnywhere, Category = "Boss|Pacing") float SummonTelegraphSeconds = 1.6f;
    UPROPERTY(EditAnywhere, Category = "Boss|Pacing") float SummonGapSeconds = 1.4f;
    UPROPERTY(EditAnywhere, Category = "Boss|Pacing") float MinionTravelSeconds = 2.2f;
    UPROPERTY(EditAnywhere, Category = "Boss|Pacing") float ShrinkSeconds = 1.2f;
    UPROPERTY(EditAnywhere, Category = "Boss|Pacing") float ReappearDelay = 1.0f;
    UPROPERTY(EditAnywhere, Category = "Boss|Pacing") float RunTelegraphSeconds = 2.0f;
    UPROPERTY(EditAnywhere, Category = "Boss|Pacing") float MinRunTelegraphSeconds = 1.0f;
    UPROPERTY(EditAnywhere, Category = "Boss|Pacing") float RunTravelSeconds = 1.6f;
    UPROPERTY(EditAnywhere, Category = "Boss|Pacing") float GrowSeconds = 1.2f;
    UPROPERTY(EditAnywhere, Category = "Boss|Pacing") float CycleSpeedUp = 1.2f;
    UPROPERTY(EditAnywhere, Category = "Boss|Pacing") float MaxSpeedMultiplier = 1.6f;
    UPROPERTY(EditAnywhere, Category = "Boss|Pacing") float BlinkHz = 3.f;
    UPROPERTY(EditAnywhere, Category = "Boss|Pacing", meta = (ClampMin = "0.01"))
    float BossStepDuration = 0.15f;

    // ---- phase 1 movement ----
    UPROPERTY(EditAnywhere, Category = "Boss|Teleport", meta = (ClampMin = "0.0", ClampMax = "1.0")) float TeleportChance = 0.6f;
    UPROPERTY(EditAnywhere, Category = "Boss|Teleport") float TeleportHideSeconds = 0.3f;

    // ---- multi-lane runs and minion variants ----
    UPROPERTY(EditAnywhere, Category = "Boss|Attacks") int32 MaxMultiLanes = 4;
    UPROPERTY(EditAnywhere, Category = "Boss|Attacks") float MultiLaneOffsetBeats = 2.f;
    UPROPERTY(EditAnywhere, Category = "Boss|Attacks", meta = (ClampMin = "0.0", ClampMax = "1.0")) float FastMinionChance = 0.2f;
    UPROPERTY(EditAnywhere, Category = "Boss|Attacks") float FastMinionScale = 0.6f;
    UPROPERTY(EditAnywhere, Category = "Boss|Attacks") float FastMinionTravelFactor = 0.55f;
    UPROPERTY(EditDefaultsOnly, Category = "Boss|Attacks") TSubclassOf<ACyberBeatBasicEnemy> MinionClass;
    /** Optional smaller, faster look. Falls back to MinionClass. */
    UPROPERTY(EditDefaultsOnly, Category = "Boss|Attacks") TSubclassOf<ACyberBeatBasicEnemy> FastMinionClass;
    /** The extra copies in a multi-lane run. Falls back to MinionClass. */
    UPROPERTY(EditDefaultsOnly, Category = "Boss|Attacks") TSubclassOf<ACyberBeatBasicEnemy> EchoClass;
    /** Minions launched together by one summon . */
    UPROPERTY(EditAnywhere, Category = "Boss|Attacks", meta = (ClampMin = "1")) int32 WaveSize = 2;
    UPROPERTY(EditAnywhere, Category = "Boss|Attacks", meta = (ClampMin = "0")) int32 WaveIncrease = 1;
    UPROPERTY(EditAnywhere, Category = "Boss|Attacks", meta = (ClampMin = "1")) int32 MaxWaveSize = 4;
    /** Minimum beats between any two minion arrivals. */
    UPROPERTY(EditAnywhere, Category = "Boss|Attacks", meta = (ClampMin = "0.5")) float MinionSpacingBeats = 2.f;
    /** Flying minions */
    UPROPERTY(EditDefaultsOnly, Category = "Boss|Attacks") TSubclassOf<ACyberBeatBasicEnemy> FlyingMinionClass;
    UPROPERTY(EditAnywhere, Category = "Boss|Attacks", meta = (ClampMin = "0.0", ClampMax = "1.0")) float FlyingMinionChance = 0.25f;
    UPROPERTY(EditAnywhere, Category = "Boss|Attacks", meta = (ClampMin = "0.0", ClampMax = "1.0")) float FlyingChanceGrowthPerCycle = 0.1f;


    // ---- song timeline (in song seconds) ----
    UPROPERTY(EditAnywhere, Category = "Boss|Song") float SpeedUpStartSeconds = 101.f;
    UPROPERTY(EditAnywhere, Category = "Boss|Song") float SpeedUpRampSeconds = 8.f;
    UPROPERTY(EditAnywhere, Category = "Boss|Song") float OverdriveSpeed = 1.15f;
    /** Real seconds spent in the sped-up part before the fight ends. */
    UPROPERTY(EditAnywhere, Category = "Boss|Song") float OverdriveRealSeconds = 60.f;
    /** true: the level completes when the timeline ends even if he's alive. */
    UPROPERTY(EditAnywhere, Category = "Boss|Song") bool bEndByTimer = true;
    /** Tick this ONLY if the music does not speed up with the game. */
    UPROPERTY(EditAnywhere, Category = "Boss|Song") bool bPitchMusicManually = false;

    // ---- body motion ----
    UPROPERTY(EditAnywhere, Category = "Boss|Motion") float BobAmplitude = 28.f;
    UPROPERTY(EditAnywhere, Category = "Boss|Motion") float BobHz = 0.45f;
    UPROPERTY(EditAnywhere, Category = "Boss|Motion") float SwayAmplitude = 16.f;
    UPROPERTY(EditAnywhere, Category = "Boss|Motion") float SwayHz = 0.3f;
    UPROPERTY(EditAnywhere, Category = "Boss|Motion") float TiltDegrees = 3.5f;
    /** Add 90 or -90 if your model faces sideways when it should face the core. */
    UPROPERTY(EditAnywhere, Category = "Boss|Motion") float FacingYawOffset = 0.f;
    UPROPERTY(EditAnywhere, Category = "Boss|Layout") float BossSpawnRadius = 1500.f;
    UPROPERTY(EditAnywhere, Category = "Boss|Layout") float RunHeight = 100.f;
    UPROPERTY(EditAnywhere, Category = "Boss|Layout") float Stage2ScaleFactor = 0.35f;

    // ---- look ----
    UPROPERTY(EditAnywhere, Category = "Boss|Look") FLinearColor TelegraphYellow = FLinearColor(1.f, 0.9f, 0.1f);
    UPROPERTY(EditAnywhere, Category = "Boss|Look") FLinearColor TelegraphOrange = FLinearColor(1.f, 0.45f, 0.05f);
    UPROPERTY(EditAnywhere, Category = "Boss|Look") FLinearColor TelegraphRed = FLinearColor(1.f, 0.03f, 0.03f);
    UPROPERTY(EditAnywhere, Category = "Boss|Look") float TelegraphGlow = 1.5f;
    UPROPERTY(EditAnywhere, Category = "Boss|Look") FLinearColor BossRimColor = FLinearColor(0.7f, 0.2f, 1.f);
    UPROPERTY(EditAnywhere, Category = "Boss|Look") FLinearColor EnrageRimColor = FLinearColor(1.f, 0.1f, 0.1f);
    UPROPERTY(EditAnywhere, Category = "Boss|Look") float HitFlashBoost = 20.f;
    UPROPERTY(EditAnywhere, Category = "Boss|Look") FLinearColor PoofColor = FLinearColor(0.7f, 0.7f, 0.85f);
    UPROPERTY(EditAnywhere, Category = "Boss|Look") FLinearColor DustColor = FLinearColor(0.6f, 0.5f, 0.4f);
    UPROPERTY(EditAnywhere, Category = "Boss|Look") float ScreechShake = 90.f;
    /** M_BossOutline: Masked, Two Sided, Unlit (see the recipe). */
    UPROPERTY(EditDefaultsOnly, Category = "Boss|Look") TObjectPtr<UMaterialInterface> OutlineMaterial;
    UPROPERTY(EditAnywhere, Category = "Boss|Look") float OutlineIntensity = 4.f;
    UPROPERTY(EditAnywhere, Category = "Boss|Look") float OutlineThickness = 6.f;

    // ---- fx ----
    /** MI_Burst. Used for poofs, dust, screech rings and the death blast. */
    UPROPERTY(EditDefaultsOnly, Category = "Boss|FX") TObjectPtr<UMaterialInterface> FxMaterial;
    UPROPERTY(EditDefaultsOnly, Category = "Boss|FX") TObjectPtr<UNiagaraSystem> SmokeEffect;
    UPROPERTY(EditDefaultsOnly, Category = "Boss|FX") TObjectPtr<UNiagaraSystem> DustEffect;

    // ---- sound slots ----
    UPROPERTY(EditDefaultsOnly, Category = "Boss|Sound") TObjectPtr<USoundBase> AppearSound;
    UPROPERTY(EditDefaultsOnly, Category = "Boss|Sound") TObjectPtr<USoundBase> SummonSound;
    UPROPERTY(EditDefaultsOnly, Category = "Boss|Sound") TObjectPtr<USoundBase> MinionLaunchSound;
    UPROPERTY(EditDefaultsOnly, Category = "Boss|Sound") TObjectPtr<USoundBase> EchoSound;
    UPROPERTY(EditDefaultsOnly, Category = "Boss|Sound") TObjectPtr<USoundBase> ShrinkSound;
    UPROPERTY(EditDefaultsOnly, Category = "Boss|Sound") TObjectPtr<USoundBase> WarningBeepSound;
    UPROPERTY(EditDefaultsOnly, Category = "Boss|Sound") TObjectPtr<USoundBase> RunAppearSound;
    UPROPERTY(EditDefaultsOnly, Category = "Boss|Sound") TObjectPtr<USoundBase> HitSound;
    UPROPERTY(EditDefaultsOnly, Category = "Boss|Sound") TObjectPtr<USoundBase> ScreechSound;
    UPROPERTY(EditDefaultsOnly, Category = "Boss|Sound") TObjectPtr<USoundBase> TeleportSound;
    UPROPERTY(EditDefaultsOnly, Category = "Boss|Sound") TObjectPtr<USoundBase> GrowSound;
    UPROPERTY(EditDefaultsOnly, Category = "Boss|Sound") TObjectPtr<USoundBase> EnrageSound;
    UPROPERTY(EditDefaultsOnly, Category = "Boss|Sound") TObjectPtr<USoundBase> SpeedUpSound;
    UPROPERTY(EditDefaultsOnly, Category = "Boss|Sound") TObjectPtr<USoundBase> DefeatSound;


    UPROPERTY(EditDefaultsOnly, Category = "Boss|UI")
    TSubclassOf<UUserWidget> BossAnnouncementWidgetClass;

    UPROPERTY(EditAnywhere, Category = "Boss|UI", meta = (ClampMin = "0.1"))
    float AnnouncementDuration = 3.f;


private:
    // state transitions
    void EnterSummonTelegraph();
    void EnterSummonCooldown();
    void EnterShrinking();
    void EnterGone();
    void EnterRunTelegraph();
    void EnterRunning();
    void EnterGrowing();

    // gameplay
    void LaunchMinion(int32 Lane);
    ACyberBeatBasicEnemy* SpawnOnLane(TSubclassOf<ACyberBeatBasicEnemy> SpawnClass, int32 Lane, float Arrival);
    void UpdateEchoes();
    void HandleMinionKilled(ACyberBeatBasicEnemy* Minion);
    void HandleEchoKilled(ACyberBeatBasicEnemy* Echo);
    void HitReaction();
    void ReachedCore();
    void DamageBoss(int32 Amount);
    void Defeat();

    // pacing, motion, fx
    int32 PickLane();
    void PickRunLanes();
    void PickStageSpot();
    void StartStageTeleport();
    void UpdateStageTeleport(float DeltaTime);
    float CycleSpeed() const;
    float EaseRamp() const;
    float SnapToBeat(float SongTime) const;
    float ScaleRatio() const;
    void FaceCore();
    void UpdateBodyMotion(float DeltaTime);
    void UpdateOutline();
    void UpdatePlaybackSpeed();
    void ResetPlaybackSpeed();
    void UpdateFightTimer();
    void ShowLaneRamp(int32 Lane, float A);
    void ClearLane(int32 Lane);
    void ClearAllPendingLanes();
    void SpawnFx(const FVector& At, const FLinearColor& Color, float Size, float Duration = 0.4f);
    void SpawnNiagara(UNiagaraSystem* System, const FVector& At);
    void PlaySfx(USoundBase* Sound) const;
    void Shake(float Strength, float Duration);

    EBossState State = EBossState::Intro;
    float StateTime = 0.f;
    int32 Cycle = 0;
    int32 MinionsLaunched = 0;
    int32 RunsDone = 0;
    int32 Health = 0;
    int32 PendingLane = 0;
    int32 LastLane = -1;
    TArray<int32> PendingLanes;
    TArray<FPendingEcho> PendingEchoes;
    bool bMultiRun = false;
    float RunTime = 1.6f;
    float EchoTravel = 1.6f;
    float Flash = 0.f;
    float BossBaseIntensity = 0.6f;
    float MotionTime = 0.f;
    float AppliedSpeed = 1.f;
    bool bBlinkWasOn = false;
    bool bSpedUp = false;

    bool bStageTeleporting = false;
    float TeleportHideLeft = 0.f;
    int32 StageSpotIndex = -1;
    float StageRadius = 1100.f;
    float StageZ = 0.f;

    FVector StageLocation = FVector::ZeroVector;
    FVector BigScale = FVector::OneVector;
    FVector SmallScale = FVector::OneVector;
    FVector MeshBaseLocation = FVector::ZeroVector;
    FRotator MeshBaseRotation = FRotator::ZeroRotator;

    UPROPERTY() TObjectPtr<ACyberBeatTrack> BossTrack;
    UPROPERTY() TObjectPtr<ACyberBeatCharacter> Player;
    UPROPERTY() TObjectPtr<UCyberBeatBossHealthWidget> HealthWidget;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> OutlineMID;


    void ShowBossAnnouncement();
    void HideBossAnnouncement();
    FTimerHandle AnnouncementTimerHandle;

    UPROPERTY()
    TObjectPtr<UUserWidget> BossAnnouncementWidget;

    // Number of beat steps to reach the attack zone.
    int32 RunStepsToHitZone = 1;

    // Distance covered by each step.
    float RunStepDistance = 0.f;

    void PickLanes(int32 Count);
    TArray<int32> WaveLanes;
    float LastMinionArrival = -1000.f;
};