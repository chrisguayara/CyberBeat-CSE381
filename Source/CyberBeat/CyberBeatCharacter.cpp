// Copyright Epic Games, Inc. All Rights Reserved.

#include "CyberBeatCharacter.h"
#include "CyberBeatCore.h"
#include "UObject/ConstructorHelpers.h"
#include "Camera/CameraComponent.h"
#include "Components/DecalComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "Materials/Material.h"
#include "Engine/World.h"
#include "InputCoreTypes.h"
#include "CyberBeatMusicManager.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "CyberBeatPlayerState.h"
#include "CyberBeatGameOverWidget.h"
#include "NiagaraComponent.h"
#include "Engine/Engine.h"
#include "CyberBeatHUDWidget.h"
#include "EngineUtils.h"             
#include "Enemy/CyberBeatBasicEnemy.h"
#include "CyberBeatTrack.h"
#include "DrawDebugHelpers.h"
#include "Sound/SoundBase.h"
#include "Enemy/CyberBeatBeam.h"
#include "CyberBeatCountdownWidget.h"
#include "CyberBeatSaveGame.h"
#include "Enemy/CyberBeatBurst.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"
#include "Enemy/CyberBeatBoss.h"

ACyberBeatCharacter::ACyberBeatCharacter()
{
	// Set size for player capsule
	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.0f);

	// Don't rotate character to camera direction
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	// Configure character movement
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.f, 640.f, 0.f);
	GetCharacterMovement()->bConstrainToPlane = true;
	GetCharacterMovement()->bSnapToPlaneAtStart = true;

	// Create the camera boom component
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));


	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->SetUsingAbsoluteRotation(true);
	CameraBoom->TargetArmLength = 800.f;
	CameraBoom->SetRelativeRotation(FRotator(-60.f, 0.f, 0.f));
	CameraBoom->bDoCollisionTest = false;

	// Create the camera component
	TopDownCameraComponent = CreateDefaultSubobject<UCameraComponent>(TEXT("TopDownCamera"));

	TopDownCameraComponent->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	TopDownCameraComponent->bUsePawnControlRotation = false;

	// Activate ticking in order to update the cursor every frame.
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;
}

void ACyberBeatCharacter::BeginPlay()
{
	Super::BeginPlay();

	MusicManager = Cast<ACyberBeatMusicManager>(
		UGameplayStatics::GetActorOfClass(
			GetWorld(),
			ACyberBeatMusicManager::StaticClass()
		)
	);

	if (MusicManager)
	{
		MusicManager->OnSongFinished.AddDynamic(this, &ACyberBeatCharacter::HandleSongFinished);
		UE_LOG(LogTemp, Warning, TEXT("Music Manager exists"));
	}

	if (ACyberBeatCore* Core = Cast<ACyberBeatCore>(
			UGameplayStatics::GetActorOfClass(GetWorld(), ACyberBeatCore::StaticClass())))
	{
		LastCoreHealth = Core->GetHealth();
		Core->OnHealthChanged.AddDynamic(this, &ACyberBeatCharacter::HandleCoreHealthChanged);
		Core->OnCoreDestroyed.AddDynamic(this, &ACyberBeatCharacter::HandleCoreDestroyed);
	}

	if (ACyberBeatBoss* Boss = Cast<ACyberBeatBoss>(
			UGameplayStatics::GetActorOfClass(GetWorld(), ACyberBeatBoss::StaticClass())))
	{
		Boss->OnBossDefeated.AddDynamic(this, &ACyberBeatCharacter::HandleSongFinished);   // boss dead = level complete
	}


	APlayerController* PC = Cast<APlayerController>(GetController());

	if (PC && HUDWidgetClass)
	{
		HUDWidget = CreateWidget<UCyberBeatHUDWidget>(
			PC,HUDWidgetClass);

		if (HUDWidget)
		{
			HUDWidget->AddToViewport();
		}
	}
	


	GetCharacterMovement()->SetMovementMode(MOVE_None);   

	Track = Cast<ACyberBeatTrack>(UGameplayStatics::GetActorOfClass(GetWorld(), ACyberBeatTrack::StaticClass()));
	if (Track)
	{
		TrackCenter = Track->GetActorLocation();
		TrackRadius = Track->GetPlayerRadius();
	}

	

	// camera stays over the core instead of following you around the ring
	CameraBoom->SetUsingAbsoluteLocation(true);
	CameraBoom->SetWorldLocation(TrackCenter);
	CameraBoom->SetWorldRotation(FRotator(-90.f, 0.f, 0.f));
	CameraBoom->TargetArmLength = 2000.f;
	TopDownCameraComponent->SetFieldOfView(90.f);
	TopDownCameraComponent->bConstrainAspectRatio = true;
	TopDownCameraComponent->SetAspectRatio(1.3f);   // square view

	const FVector Rel = GetActorLocation() - TrackCenter;
	CurrentAngle = TargetAngle = FMath::RadiansToDegrees(FMath::Atan2(Rel.Y, Rel.X));

	CurrentLane = ((FMath::RoundToInt(CurrentAngle / 45.f) % 8) + 8) % 8;
	if (Track) { Track->SetActiveLane(CurrentLane); }

	if (Track && Track->IsLaneBlocked(CurrentLane))
	{
		CurrentLane = Track->GetNearestOpenLane(CurrentLane);
		CurrentAngle = TargetAngle = CurrentLane * 45.f;
		Track->SetActiveLane(CurrentLane);
	}



	if (GetWorld()->GetMapName().Contains(TEXT("Tutorial"))) { bSkipCountdown = true; }
	if (!bSkipCountdown) { StartCountdown(); }

}

void ACyberBeatCharacter::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

	if (UGameplayStatics::IsGamePaused(this)) return;

	if (bCountingDown) { TickCountdown(DeltaSeconds); }

	const APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC) return;


	const bool bW = PC->IsInputKeyDown(EKeys::W);
	const bool bA = PC->IsInputKeyDown(EKeys::A);
	const bool bS = PC->IsInputKeyDown(EKeys::S);
	const bool bD = PC->IsInputKeyDown(EKeys::D);

	const bool bAttack = PC->IsInputKeyDown(EKeys::LeftMouseButton);
	const bool bNewAttack = bAttack && !bAttackWasDown;

	bAttackWasDown = bAttack;

	if (bNewAttack)
	{
		TryAttack(false);
	}

	const bool bAir = PC->IsInputKeyDown(EKeys::RightMouseButton);
	const bool bNewAir = bAir && !bAirAttackWasDown;
	bAirAttackWasDown = bAir;
	if (bNewAir) { TryAttack(true); }

	const bool bNewW = bW && !bWWasDown;
	const bool bNewA = bA && !bAWasDown;
	const bool bNewS = bS && !bSWasDown;
	const bool bNewD = bD && !bDWasDown;

	bWWasDown = bW;
	bAWasDown = bA;
	bSWasDown = bS;
	bDWasDown = bD;

		if (bNewW || bNewA || bNewS || bNewD)
	{
		float HX = 0.f, HY = 0.f;
		if (bW) HX += 1.f;
		if (bS) HX -= 1.f;
		if (bD) HY += 1.f;
		if (bA) HY -= 1.f;

		float NX = 0.f, NY = 0.f;
		if (bNewW) NX += 1.f;
		if (bNewS) NX -= 1.f;
		if (bNewD) NY += 1.f;
		if (bNewA) NY -= 1.f;

		auto TryGo = [&](float X, float Y) -> bool
		{
			if (X == 0.f && Y == 0.f) return false;
			if (Track && Track->IsLaneBlocked(LaneFromAxes(X, Y))) return false;
			TargetAngle = FMath::RadiansToDegrees(FMath::Atan2(Y, X)) + LaneYawOffset;
			return true;
		};

		// If the diagonal is blocked, fall back to the key just pressed (W held, then D, goes to D).
		if (!TryGo(HX, HY) && !TryGo(NX, NY) && (HX != 0.f || HY != 0.f))
		{
			if (Track) { Track->PulseLane(LaneFromAxes(HX, HY), EBeatTimingResult::Miss); }   // red flash
			if (BlockedSound) { UGameplayStatics::PlaySound2D(this, BlockedSound); }
		}
	}

	// If the lane under you gets blocked mid-song (boss), slide to the nearest open one.
	if (Track && Track->IsLaneBlocked(CurrentLane))
	{
		TargetAngle = Track->GetNearestOpenLane(CurrentLane) * 45.f;
	}
	CurrentAngle = TargetAngle;   

	const FVector OldLoc = GetActorLocation();
	bool bLaneChanged = false;

	const int32 NewLane = ((FMath::RoundToInt(TargetAngle / 45.f) % 8) + 8) % 8;
	if (NewLane != CurrentLane)
	{
		CurrentLane = NewLane;
		bLaneChanged = true;
		if (Track) { Track->SetActiveLane(CurrentLane); }
	}

	const float Rad = FMath::DegreesToRadians(CurrentAngle);
	FVector Loc = TrackCenter + FVector(FMath::Cos(Rad), FMath::Sin(Rad), 0.f) * TrackRadius;
	Loc.Z = GetActorLocation().Z;
	SetActorLocation(Loc);
	SetActorRotation(FRotator(0.f, CurrentAngle, 0.f));

	if (bLaneChanged && !bGameEnded)
	{
		SpawnTeleportFX(OldLoc, Loc);
	}

	if (ShakeTimeLeft > 0.f)
	{
		ShakeTimeLeft = FMath::Max(ShakeTimeLeft - DeltaSeconds, 0.f);
		const float Alpha = ShakeTimeLeft / FMath::Max(ShakeDuration, 0.01f);
		const FVector Jitter(FMath::FRandRange(-1.f, 1.f), FMath::FRandRange(-1.f, 1.f), 0.f);
		CameraBoom->SetWorldLocation(TrackCenter + Jitter * ShakeStrength * Alpha);
	}
}


void ACyberBeatCharacter::TryAttack(bool bAirAttack)


{

	if (bAirAttack && Track && !Track->IsAirAttackUnlocked()) return;
	if (bGameEnded || bCountingDown || !bAttackEnabled) return;

	PlayAttackEffect();
	PlayAttackAnimation(bAirAttack);

	if (!MusicManager)
	{
		UE_LOG(LogTemp, Error, TEXT("Music Manager is missing"));
		return;
	}

	const float Now = MusicManager->GetSongTimeSeconds();

	ACyberBeatBasicEnemy* Best = nullptr;
	float BestDiff = TNumericLimits<float>::Max();
	for (TActorIterator<ACyberBeatBasicEnemy> It(GetWorld()); It; ++It)
	{
		ACyberBeatBasicEnemy* Enemy = *It;
		const float LaneDelta = FMath::Abs(FMath::FindDeltaAngleDegrees(TargetAngle, Enemy->GetLaneAngleDeg()));
		if (LaneDelta > 22.5f) continue;
		if (Enemy->RequiresAirAttack() != bAirAttack) continue;   // wrong attack type

		const float Diff = FMath::Abs(Now - Enemy->GetArrivalSongTime());
		if (Diff < BestDiff) { BestDiff = Diff; Best = Enemy; }
	}

	if (SwingSound) { UGameplayStatics::PlaySound2D(this, SwingSound); }

	EBeatTimingResult Result = EBeatTimingResult::Miss;
	float OffsetMs = 0.f;
	FVector FXLocation = Track ? Track->GetLaneHitLocation(CurrentLane) : GetActorLocation();

	if (Best)
	{
		Result = MusicManager->JudgeAgainstTime(Best->GetArrivalSongTime(), OffsetMs);
		if (Result != EBeatTimingResult::Miss)
		{
			FXLocation = Best->GetActorLocation();
			Best->Kill();
			if (HitSound) { UGameplayStatics::PlaySound2D(this, HitSound); }
		}
	}

	// ---- feedback ----
	if (Track) { Track->PulseLane(CurrentLane, Result); }

	UNiagaraSystem* Burst = (Result == EBeatTimingResult::Perfect) ? PerfectHitEffect.Get()
	                      : (Result == EBeatTimingResult::Good)    ? GoodHitEffect.Get() : nullptr;
	if (Burst)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), Burst, FXLocation,
			FRotator::ZeroRotator, FVector(1.f), true, true, ENCPoolMethod::None);
	}

	if (Result == EBeatTimingResult::Miss)
	{
		if (MissSound) { UGameplayStatics::PlaySound2D(this, MissSound); }
		
	}

	if (HUDWidget) { HUDWidget->ShowTiming(Result); }

	if (ACyberBeatPlayerState* ScoreState = GetPlayerState<ACyberBeatPlayerState>())
	{
		ScoreState->RegisterHit(Result);

		// Heal the core when player builds combo
		if (bEnableComboHealing && Result != EBeatTimingResult::Miss && ScoreState->Combo > 0 && ScoreState->Combo % FMath::Max(ComboHealInterval, 1) == 0)
		{
			if (ACyberBeatCore* Core = Cast<ACyberBeatCore>(UGameplayStatics::GetActorOfClass(GetWorld(), ACyberBeatCore::StaticClass())))
			{
				Core->Heal(ComboHealAmount);
			}
		}

	}

	UE_LOG(LogTemp, Warning, TEXT("Attack: %s, offset %.1f ms, enemy %s"),
		Result == EBeatTimingResult::Perfect ? TEXT("Perfect") :
		Result == EBeatTimingResult::Good ? TEXT("Good") : TEXT("Miss"),
		OffsetMs, Best ? TEXT("found") : TEXT("none in lane"));
}

void ACyberBeatCharacter::PlayAttackEffect()
{
	if (!AttackSlashEffect)
	{
		return;
	}

	FVector Forward = GetActorForwardVector();

	FVector SpawnLocation = GetActorLocation() + Forward * 120.0f;
	SpawnLocation.Z += 80.0f;

	FRotator SpawnRotation = GetActorRotation();

	UNiagaraFunctionLibrary::SpawnSystemAtLocation(
		GetWorld(),AttackSlashEffect,SpawnLocation,SpawnRotation,FVector(1.0f),true,true,ENCPoolMethod::None);

}

void ACyberBeatCharacter::HandleSongFinished()
{
	if (bGameEnded) return;
	bGameEnded = true;
	bool bNewHighScore = false;
	bool bFullCombo = false;
	SaveRunResult(true, bNewHighScore, bFullCombo);
	
	ShowEndScreen(SuccessWidgetClass, bNewHighScore, bFullCombo);
}

void ACyberBeatCharacter::HandleCoreDestroyed()
{
	if (bGameEnded) return;
	bGameEnded = true;

	if (MusicManager)
	{
		MusicManager->StartFailSequence();
	}
	bool bNewHighScore = false;
	bool bFullCombo = false;

	SaveRunResult(false, bNewHighScore, bFullCombo);
	
	ShowEndScreen(GameOverWidgetClass, bNewHighScore, bFullCombo);

}

void ACyberBeatCharacter::ShowEndScreen(TSubclassOf<UUserWidget> WidgetClass, bool bNewHighScore, bool bFullCombo)
{
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC || !WidgetClass) return;

	if (UUserWidget* Screen = CreateWidget<UUserWidget>(PC, WidgetClass))
	{

		if (UCyberBeatGameOverWidget* GameOverScreen =Cast<UCyberBeatGameOverWidget>(Screen))
		{
			if (ACyberBeatPlayerState* ScoreState =GetPlayerState<ACyberBeatPlayerState>())
			{
				GameOverScreen->SetFinalScore(ScoreState->TotalScore);

				// Hit statistics
				GameOverScreen->SetHitStatistics(ScoreState->PerfectCount,ScoreState->GoodCount,ScoreState->MissCount);
			}
			GameOverScreen->SetResultFlags(bNewHighScore, bFullCombo);
		}

		Screen->AddToViewport(100);
		PC->bShowMouseCursor = true;

		FInputModeUIOnly Mode;
		Mode.SetWidgetToFocus(Screen->TakeWidget());
		PC->SetInputMode(Mode);
	}
}

void ACyberBeatCharacter::SpawnTeleportFX(const FVector& From, const FVector& To)
{

	if (TeleportBurstMaterial)
    {
        auto SpawnRing = [&](const FVector& At, float Start, float End)
        {
            FVector P = At;
            P.Z = TrackCenter.Z + 3.f;
            if (ACyberBeatBurst* B = GetWorld()->SpawnActor<ACyberBeatBurst>(P, FRotator::ZeroRotator))
            {
                B->Init(P, TeleportBurstMaterial, TeleportBurstColor, Start, End, 0.25f, 12.f);
            }
        };
        SpawnRing(From, 60.f, 260.f);    // pops out where you left
        SpawnRing(To, 260.f, 60.f);      // pulls in where you land
    }
    if (DustEffect)
    {
        FVector P = From;
        P.Z -= GetCapsuleComponent()->GetScaledCapsuleHalfHeight() - 10.f;   // at the feet
        UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), DustEffect, P,
            FRotator::ZeroRotator, FVector(1.f), true, true, ENCPoolMethod::None);
    }

    if (DashTrailMaterial)
    {
        const FVector D = To - From;
        const float Len = D.Size2D();
        if (Len > 1.f)
        {
            const FVector Mid = (From + To) * 0.5f;
            const float AngleDeg = FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X));
            if (ACyberBeatBeam* Trail = GetWorld()->SpawnActor<ACyberBeatBeam>(Mid, FRotator::ZeroRotator))
            {
                Trail->Init(Mid, AngleDeg, Len, DashTrailWidth, DashTrailMaterial, DashTrailColor, DashTrailDuration);
            }
        }
    }
}

void ACyberBeatCharacter::StartCountdown()
{
    APlayerController* PC = Cast<APlayerController>(GetController());
    if (!MusicManager) return;

    if (!PC || !CountdownWidgetClass)
    {
        MusicManager->StartSong();   // no countdown configured, just start
        return;
    }

    CountdownWidget = CreateWidget<UCyberBeatCountdownWidget>(PC, CountdownWidgetClass);
    if (CountdownWidget) { CountdownWidget->AddToViewport(50); }

    bCountingDown = true;
    CountdownRemaining = static_cast<float>(CountdownSeconds);
    LastCountdownNumber = 0;
}

void ACyberBeatCharacter::TickCountdown(float DeltaSeconds)
{
    CountdownRemaining -= DeltaSeconds;

    if (CountdownRemaining > 0.f)
    {
        const int32 N = FMath::CeilToInt(CountdownRemaining);
        if (N != LastCountdownNumber)
        {
            LastCountdownNumber = N;
            if (CountdownWidget) { CountdownWidget->ShowNumber(N); }
        }
    }
    else
    {
        bCountingDown = false;
        if (CountdownWidget) { CountdownWidget->ShowGo(); }   // removes itself after a moment
        if (MusicManager) { MusicManager->StartSong(); }
    }
}

int32 ACyberBeatCharacter::LaneFromAxes(float X, float Y) const
{
    const float Deg = FMath::RadiansToDegrees(FMath::Atan2(Y, X)) + LaneYawOffset;
    return ((FMath::RoundToInt(Deg / 45.f) % 8) + 8) % 8;
}

void ACyberBeatCharacter::SaveRunResult(bool bSongCompleted, bool& bOutNewHighScore, bool& bOutFullCombo)
{
	bOutNewHighScore = false;
	bOutFullCombo = false;
	
		const ACyberBeatPlayerState * ScoreState = GetPlayerState<ACyberBeatPlayerState>();
	if (!ScoreState) return;
	if (!bSongCompleted && !bRecordScoreOnFail) return;
	
			
	
		if (bSongCompleted)
		{
			const ACyberBeatCore * Core = Cast<ACyberBeatCore>(
			UGameplayStatics::GetActorOfClass(GetWorld(), ACyberBeatCore::StaticClass()));
			const bool bCoreUntouched = Core && !Core->HasTakenDamage();
			const bool bLandedHits = (ScoreState->PerfectCount + ScoreState->GoodCount) > 0;
		
			bOutFullCombo = ScoreState->MissCount == 0 && bLandedHits && bCoreUntouched;
		}
	
		if (UCyberBeatSaveGame* Save = UCyberBeatSaveGame::LoadOrCreate())
		{
			const FName LevelName(*UGameplayStatics::GetCurrentLevelName(this));
			Save->RecordRun(LevelName, ScoreState->TotalScore, bOutFullCombo, bOutNewHighScore);
		}
}





void ACyberBeatCharacter::PlayAttackAnimation(bool bAir)
{
    UAnimMontage* Montage = bAir ? AirAttackMontage.Get() : GroundAttackMontage.Get();
    UAnimInstance* Anim = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr;
    if (!Montage || !Anim) return;

    const float Rate = Montage->GetPlayLength() / FMath::Max(AttackAnimSeconds, 0.05f);
    Anim->Montage_Play(Montage, Rate);   // restarts if the same montage is already playing
}

void ACyberBeatCharacter::HandleCoreHealthChanged(int32 Health, int32 MaxHealth)
{
    if (Health < LastCoreHealth) { AddShake(DamageShakeStrength, DamageShakeDuration); }
    LastCoreHealth = Health;
}