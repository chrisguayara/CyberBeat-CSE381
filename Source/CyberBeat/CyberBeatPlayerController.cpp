// Copyright Epic Games, Inc. All Rights Reserved.

#include "CyberBeatPlayerController.h"
#include "GameFramework/Pawn.h"
#include "Blueprint/AIBlueprintHelperLibrary.h"
#include "NiagaraSystem.h"
#include "NiagaraFunctionLibrary.h"
#include "CyberBeatCharacter.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "Navigation/PathFollowingComponent.h"
#include "InputActionValue.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "CyberBeat.h"
#include "CyberBeatLevelSelectWidget.h"
#include "CyberBeatPauseMenu.h"
#include "CyberBeatMusicManager.h"
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"
#include "CyberBeatTitleWidget.h"
#include "CyberBeatSettingsWidget.h"
#include "CyberBeatSaveGame.h"
#include "Sound/SoundMix.h"
#include "Sound/SoundClass.h"
#include "CyberBeatCountdownWidget.h"
#include "HAL/PlatformTime.h"

ACyberBeatPlayerController::ACyberBeatPlayerController()
{
	
	// configure the controller
	bShowMouseCursor = true;
	DefaultMouseCursor = EMouseCursor::Default;
	
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bTickEvenWhenPaused = true;
	bShouldPerformFullTickWhenPaused = true;
}

void ACyberBeatPlayerController::BeginPlay()
{
	Super::BeginPlay();
	if (const UCyberBeatSaveGame* Saved = Cast<UCyberBeatSaveGame>(
		UGameplayStatics::LoadGameFromSlot(UCyberBeatSaveGame::SlotName, 0)))
	{
		ApplyAudioSettings(Saved);
	}

	if (GetWorld()->GetMapName().Contains(TEXT("MainMenu")))
	{
		ShowTitle();
	}
	else
	{
		bShowMouseCursor = false;

		FInputModeGameAndUI InputMode;
		InputMode.SetHideCursorDuringCapture(false);
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		SetInputMode(InputMode);
	
	}

}

void ACyberBeatPlayerController::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!bResumeCountingDown) return;

	const double Remaining = ResumeCountdownEndTime - FPlatformTime::Seconds();

	if (Remaining <= 0.0)
	{
		FinishResumeCountdown();
		return;
	}

	const int32 Number = FMath::CeilToInt(Remaining);

	if (Number != LastResumeCountdownNumber)
	{
		LastResumeCountdownNumber = Number;

		if (ResumeCountdownWidget)
		{
			ResumeCountdownWidget->ShowNumber(Number);
		}
	}
}


void ACyberBeatPlayerController::SetupInputComponent()
{
	// set up gameplay key bindings
	Super::SetupInputComponent();

	// Only set up input on local player controllers
	if (IsLocalPlayerController())
	{
		// Add Input Mapping Context
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
		{
			Subsystem->AddMappingContext(DefaultMappingContext, 0);
		}

		// Set up action bindings
		if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(InputComponent))
		{

			if (PauseAction)
			{
				EnhancedInputComponent->BindAction(PauseAction, ETriggerEvent::Started, this, &ACyberBeatPlayerController::TogglePause);
			}

		}
		else
		{
			UE_LOG(LogCyberBeat, Error, TEXT("'%s' Failed to find an Enhanced Input Component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
		}
	}
}



void ACyberBeatPlayerController::TogglePause()
{
	if (bResumeCountingDown) return;

	if (GetWorld()->GetMapName().Contains(TEXT("MainMenu"))) return;

	
	if (PauseMenu && PauseMenu->IsInViewport())
	{
		PauseMenu->Resume();
		return;
	}

	if (const ACyberBeatCharacter* Char = Cast<ACyberBeatCharacter>(GetPawn()))
	{
		if (!Char->CanPause()) return;
	}


	for (TActorIterator<ACyberBeatMusicManager> It(GetWorld()); It; ++It)
	{
		if (It->IsFailed()) return;
	}

	if (!PauseMenuClass) return;

	for (TActorIterator<ACyberBeatMusicManager> It(GetWorld()); It; ++It)
	{
		It->PauseMusic();
	}
	UGameplayStatics::SetGamePaused(this, true);

	PauseMenu = CreateWidget<UCyberBeatPauseMenu>(this, PauseMenuClass);
	PauseMenu->AddToViewport();

	FInputModeGameAndUI InputMode;
	InputMode.SetWidgetToFocus(PauseMenu->TakeWidget());
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(InputMode);
	bShowMouseCursor = true;
}

void ACyberBeatPlayerController::ShowMenu(UUserWidget* Widget)
{
	if (ActiveMenu) ActiveMenu->RemoveFromParent();
	ActiveMenu = Widget;
	if (!Widget) return;

	Widget->AddToViewport();
	bShowMouseCursor = true;
	FInputModeUIOnly Mode;
	Mode.SetWidgetToFocus(Widget->TakeWidget());
	SetInputMode(Mode);
}

void ACyberBeatPlayerController::ShowTitle()
{
	if (!TitleWidgetClass) return;
	UCyberBeatTitleWidget* W = CreateWidget<UCyberBeatTitleWidget>(this, TitleWidgetClass);
	W->OnPlay.AddDynamic(this, &ACyberBeatPlayerController::ShowLevelSelect);
	W->OnSettings.AddDynamic(this, &ACyberBeatPlayerController::ShowSettings);
	ShowMenu(W);
}

void ACyberBeatPlayerController::ShowLevelSelect()
{
	if (!LevelSelectWidgetClass) return;
	LevelSelectWidget = CreateWidget<UCyberBeatLevelSelectWidget>(this, LevelSelectWidgetClass);
	LevelSelectWidget->OnBack.AddDynamic(this, &ACyberBeatPlayerController::ShowTitle);
	ShowMenu(LevelSelectWidget);
}

void ACyberBeatPlayerController::ShowSettings()
{
	if (!SettingsWidgetClass) return;
	UCyberBeatSettingsWidget* W = CreateWidget<UCyberBeatSettingsWidget>(this, SettingsWidgetClass);
	W->OnBack.AddDynamic(this, &ACyberBeatPlayerController::ShowTitle);
	ShowMenu(W);
}

void ACyberBeatPlayerController::ApplyAudioSettings(const UCyberBeatSaveGame* Data)
{
	if (!Data || !SettingsMix) return;


	USoundClass* Master = LoadObject<USoundClass>(nullptr, TEXT("/Engine/EngineSounds/Master.Master"));
	if (!Master) return;

	UGameplayStatics::PushSoundMixModifier(this, SettingsMix);
	UGameplayStatics::SetSoundMixClassOverride(
		this, SettingsMix, Master,
		FMath::Clamp(Data->MasterVolume, 0.f, 1.f),1.f, 0.f, true);  
}


void ACyberBeatPlayerController::StartResumeCountdown()
{
	if (bResumeCountingDown) return;

	UGameplayStatics::SetGamePaused(this, true);

	if (!ResumeCountdownWidgetClass)
	{
		FinishResumeCountdown();
		return;
	}

	ResumeCountdownWidget = CreateWidget<UCyberBeatCountdownWidget>(this, ResumeCountdownWidgetClass);

	if (!ResumeCountdownWidget)
	{
		FinishResumeCountdown();
		return;
	}

	bResumeCountingDown = true;

	ResumeCountdownEndTime = FPlatformTime::Seconds() + ResumeCountdownSeconds;
	LastResumeCountdownNumber = ResumeCountdownSeconds;

	ResumeCountdownWidget->AddToViewport(100);
	ResumeCountdownWidget->ShowNumber(LastResumeCountdownNumber);

	bShowMouseCursor = false;
}

void ACyberBeatPlayerController::FinishResumeCountdown()
{
	bResumeCountingDown = false;

	UGameplayStatics::SetGamePaused(this, false);

	for (TActorIterator<ACyberBeatMusicManager> It(GetWorld()); It; ++It)
	{
		It->ResumeMusic();
	}

	if (ResumeCountdownWidget)
	{
		ResumeCountdownWidget->ShowGo();
		ResumeCountdownWidget = nullptr;
	}

	FInputModeGameAndUI InputMode;
	InputMode.SetHideCursorDuringCapture(false);
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(InputMode);

	bShowMouseCursor = false;
}

