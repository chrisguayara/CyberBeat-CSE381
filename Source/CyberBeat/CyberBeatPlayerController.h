// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "CyberBeatPlayerController.generated.h"

class UInputAction;
class UCyberBeatPauseMenu;
class UNiagaraSystem;
class UInputMappingContext;
class UInputAction;
class UPathFollowingComponent;
class UCyberBeatLevelSelectWidget;
class UCyberBeatTitleWidget;
class UCyberBeatSettingsWidget;
class UCyberBeatSaveGame;
class UUserWidget;
class USoundMix;
class UCyberBeatCountdownWidget;

DECLARE_LOG_CATEGORY_EXTERN(LogTemplateCharacter, Log, All);

/**
 *  Player controller for a top-down perspective game.
 *  Implements point and click based controls
 */
UCLASS()
class ACyberBeatPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ACyberBeatPlayerController();
	void ApplyAudioSettings(const UCyberBeatSaveGame* Data);
	void StartResumeCountdown();

	virtual void Tick(float DeltaSeconds) override;

protected:


	// UI initialization
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;

	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputMappingContext> DefaultMappingContext;

	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputAction> PauseAction;


	// Level selection widget
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UCyberBeatLevelSelectWidget> LevelSelectWidgetClass;

	UPROPERTY()
	TObjectPtr<UCyberBeatLevelSelectWidget> LevelSelectWidget;



	UPROPERTY(EditAnywhere, Category = "UI")
	TSubclassOf<UCyberBeatPauseMenu> PauseMenuClass;

	UPROPERTY()
	TObjectPtr<UCyberBeatPauseMenu> PauseMenu;

	void TogglePause();

	UPROPERTY(EditDefaultsOnly, Category = "UI") TSubclassOf<UCyberBeatTitleWidget> TitleWidgetClass;
	UPROPERTY(EditDefaultsOnly, Category = "UI") TSubclassOf<UCyberBeatSettingsWidget> SettingsWidgetClass;
	UPROPERTY() TObjectPtr<UUserWidget> ActiveMenu;


	UPROPERTY(EditDefaultsOnly, Category = "Audio")
	TObjectPtr<USoundMix> SettingsMix;

	void ShowMenu(UUserWidget* Widget);
	UFUNCTION() void ShowTitle();
	UFUNCTION() void ShowLevelSelect();
	UFUNCTION() void ShowSettings();

	
	UPROPERTY(EditDefaultsOnly, Category = "Resume Countdown")
	TSubclassOf<UCyberBeatCountdownWidget> ResumeCountdownWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category = "Resume Countdown", meta = (ClampMin = "1"))
	int32 ResumeCountdownSeconds = 3;

	UPROPERTY()
	TObjectPtr<UCyberBeatCountdownWidget> ResumeCountdownWidget;

	bool bResumeCountingDown = false;

	double ResumeCountdownEndTime = 0.0;

	int32 LastResumeCountdownNumber = 0;

	void FinishResumeCountdown();


};


