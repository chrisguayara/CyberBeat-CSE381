#pragma once

#include "CoreMinimal.h"
#include "Enemy/CyberBeatBasicEnemy.h"
#include "CyberBeatBoss.generated.h"

class ACyberBeatTrack;
class ACyberBeatCharacter;
class UCyberBeatBossHealthWidget;
class USoundBase;
class UNiagaraSystem;
class UMaterialInterface;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnBossDefeated);

enum class EBossState : uint8
{
    Waiting, SummonTelegraph, SummonCooldown, Shrinking, Gone, RunTelegraph, Running, Growing, Defeated
};

UCLASS()
class CYBERBEAT_API ACyberBeatBoss : public ACyberBeatBasicEnemy
{
    GENERATED_BODY()

public:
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

    // ---- health and damage ----
    UPROPERTY(EditAnywhere, Category = "Boss|Health", meta = (ClampMin = "1")) int32 MaxHealth = 80;
    UPROPERTY(EditAnywhere, Category = "Boss|Health") int32 MinionKillDamage = 3;
    UPROPERTY(EditAnywhere, Category = "Boss|Health") int32 BossHitDamage = 14;
    UPROPERTY(EditAnywhere, Category = "Boss|Health") int32 CoreDamageOnReach = 2;
    UPROPERTY(EditDefaultsOnly, Category = "Boss|Health") TSubclassOf<UCyberBeatBossHealthWidget> HealthWidgetClass;

    // ---- pacing (seconds, at cycle speed 1) ----
    UPROPERTY(EditAnywhere, Category = "Boss|Pacing") int32 MinionsPerCycle = 8;
    UPROPERTY(EditAnywhere, Category = "Boss|Pacing") int32 RunsPerCycle = 4;
    UPROPERTY(EditAnywhere, Category = "Boss|Pacing") float StartDelay = 3.f;
    UPROPERTY(EditAnywhere, Category = "Boss|Pacing") float SummonTelegraphSeconds = 1.6f;
    UPROPERTY(EditAnywhere, Category = "Boss|Pacing") float SummonGapSeconds = 1.4f;
    UPROPERTY(EditAnywhere, Category = "Boss|Pacing") float MinionTravelSeconds = 2.2f;
    UPROPERTY(EditAnywhere, Category = "Boss|Pacing") float ShrinkSeconds = 1.2f;
    UPROPERTY(EditAnywhere, Category = "Boss|Pacing") float ReappearDelay = 1.0f;
    UPROPERTY(EditAnywhere, Category = "Boss|Pacing") float RunTelegraphSeconds = 2.0f;
    UPROPERTY(EditAnywhere, Category = "Boss|Pacing") float MinRunTelegraphSeconds = 1.0f;
    UPROPERTY(EditAnywhere, Category = "Boss|Pacing") float RunTravelSeconds = 1.6f;
    UPROPERTY(EditAnywhere, Category = "Boss|Pacing") float GrowSeconds = 1.2f;
    UPROPERTY(EditAnywhere, Category = "Boss|Pacing") float CycleSpeedUp = 1.25f;
    UPROPERTY(EditAnywhere, Category = "Boss|Pacing") float MaxSpeedMultiplier = 2.f;
    UPROPERTY(EditAnywhere, Category = "Boss|Pacing") float BlinkHz = 3.f;

    // ---- layout ----
    UPROPERTY(EditAnywhere, Category = "Boss|Layout") float BossSpawnRadius = 1500.f;
    UPROPERTY(EditAnywhere, Category = "Boss|Layout") float RunHeight = 100.f;
    UPROPERTY(EditAnywhere, Category = "Boss|Layout") float Stage2ScaleFactor = 0.35f;
    UPROPERTY(EditDefaultsOnly, Category = "Boss|Layout") TSubclassOf<ACyberBeatBasicEnemy> MinionClass;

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

    /** MI_Burst. Used for poofs, dust, screech rings and the death blast. */
    UPROPERTY(EditDefaultsOnly, Category = "Boss|FX") TObjectPtr<UMaterialInterface> FxMaterial;
    UPROPERTY(EditDefaultsOnly, Category = "Boss|FX") TObjectPtr<UNiagaraSystem> SmokeEffect;
    UPROPERTY(EditDefaultsOnly, Category = "Boss|FX") TObjectPtr<UNiagaraSystem> DustEffect;

    // ---- sound slots ----
    UPROPERTY(EditDefaultsOnly, Category = "Boss|Sound") TObjectPtr<USoundBase> AppearSound;        // boss enters the level
    UPROPERTY(EditDefaultsOnly, Category = "Boss|Sound") TObjectPtr<USoundBase> SummonSound;        // lane chosen, ramp starts
    UPROPERTY(EditDefaultsOnly, Category = "Boss|Sound") TObjectPtr<USoundBase> MinionLaunchSound;  // poof, minion appears
    UPROPERTY(EditDefaultsOnly, Category = "Boss|Sound") TObjectPtr<USoundBase> ShrinkSound;        // stage 2 begins
    UPROPERTY(EditDefaultsOnly, Category = "Boss|Sound") TObjectPtr<USoundBase> WarningBeepSound;   // each red blink
    UPROPERTY(EditDefaultsOnly, Category = "Boss|Sound") TObjectPtr<USoundBase> RunAppearSound;     // boss lands on a lane
    UPROPERTY(EditDefaultsOnly, Category = "Boss|Sound") TObjectPtr<USoundBase> HitSound;           // player hits the boss
    UPROPERTY(EditDefaultsOnly, Category = "Boss|Sound") TObjectPtr<USoundBase> ScreechSound;       // after every hit
    UPROPERTY(EditDefaultsOnly, Category = "Boss|Sound") TObjectPtr<USoundBase> TeleportSound;      // dust away
    UPROPERTY(EditDefaultsOnly, Category = "Boss|Sound") TObjectPtr<USoundBase> GrowSound;          // back to stage 1
    UPROPERTY(EditDefaultsOnly, Category = "Boss|Sound") TObjectPtr<USoundBase> EnrageSound;        // each faster cycle
    UPROPERTY(EditDefaultsOnly, Category = "Boss|Sound") TObjectPtr<USoundBase> DefeatSound;

private:
    void EnterSummonTelegraph();
    void EnterSummonCooldown();
    void EnterShrinking();
    void EnterGone();
    void EnterRunTelegraph();
    void EnterRunning();
    void EnterGrowing();

    void LaunchMinion(int32 Lane);
    void HandleMinionKilled(ACyberBeatBasicEnemy* Minion);
    void HitReaction();
    void ReachedCore();
    void DamageBoss(int32 Amount);
    void Defeat();

    int32 PickLane();
    float CycleSpeed() const;
    float SnapToBeat(float SongTime) const;
    void ShowLaneRamp(int32 Lane, float A);
    void ClearLane(int32 Lane);
    void SpawnFx(const FVector& At, const FLinearColor& Color, float Size, float Duration = 0.4f);
    void SpawnNiagara(UNiagaraSystem* System, const FVector& At);
    void PlaySfx(USoundBase* Sound) const;
    void Shake(float Strength, float Duration);

    EBossState State = EBossState::Waiting;
    float StateTime = 0.f;
    int32 Cycle = 0;
    int32 MinionsLaunched = 0;
    int32 RunsDone = 0;
    int32 Health = 0;
    int32 PendingLane = 0;
    int32 LastLane = -1;
    float RunTime = 1.6f;
    float Flash = 0.f;
    float BossBaseIntensity = 0.6f;
    bool bBlinkWasOn = false;

    FVector StageLocation = FVector::ZeroVector;
    FVector BigScale = FVector::OneVector;
    FVector SmallScale = FVector::OneVector;

    UPROPERTY() TObjectPtr<ACyberBeatTrack> BossTrack;
    UPROPERTY() TObjectPtr<ACyberBeatCharacter> Player;
    UPROPERTY() TObjectPtr<UCyberBeatBossHealthWidget> HealthWidget;
};