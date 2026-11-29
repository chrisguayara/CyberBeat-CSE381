// Fill out your copyright notice in the Description page of Project Settings.


#include "CyberBeatPauseMenu.h"
#include "Components/Button.h"
#include "Kismet/GameplayStatics.h"
#include "CyberBeatMusicManager.h"
#include "EngineUtils.h"
#include "CyberBeatSettingsWidget.h"

void UCyberBeatPauseMenu::NativeConstruct()
{
    Super::NativeConstruct();
    ResumeButton->OnClicked.AddDynamic(this, &UCyberBeatPauseMenu::OnResume);
    RestartButton->OnClicked.AddDynamic(this, &UCyberBeatPauseMenu::OnRestart);
    MenuButton->OnClicked.AddDynamic(this, &UCyberBeatPauseMenu::OnMenu);
    SettingsButton->OnClicked.AddDynamic(this, &UCyberBeatPauseMenu::OnSettings);
}


void UCyberBeatPauseMenu::OnRestart()
{
    UGameplayStatics::SetGamePaused(this, false);
    UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this)));
}

void UCyberBeatPauseMenu::OnMenu()
{
    UGameplayStatics::SetGamePaused(this, false);
    UGameplayStatics::OpenLevel(this, MainMenuLevelName);
}

void UCyberBeatPauseMenu::OnResume() { Resume(); }

void UCyberBeatPauseMenu::Resume()
{

    if (SettingsWidget)
    {
        SettingsWidget->RemoveFromParent();
        SettingsWidget = nullptr;
    }

    APlayerController* PC = GetOwningPlayer();
    UGameplayStatics::SetGamePaused(this, false);
    for (TActorIterator<ACyberBeatMusicManager> It(GetWorld()); It; ++It) It->ResumeMusic();

    FInputModeGameAndUI InputMode;
    InputMode.SetHideCursorDuringCapture(false);
    InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
    PC->SetInputMode(InputMode);
    PC->SetShowMouseCursor(false);

    RemoveFromParent();
}

void UCyberBeatPauseMenu::OnSettings()
{
    if (!SettingsWidgetClass) return;

    SettingsWidget = CreateWidget<UCyberBeatSettingsWidget>(GetOwningPlayer(), SettingsWidgetClass);
    SettingsWidget->OnBack.AddDynamic(this, &UCyberBeatPauseMenu::CloseSettings);
    SettingsWidget->AddToViewport(10);              
    SetVisibility(ESlateVisibility::Collapsed);   
}

void UCyberBeatPauseMenu::CloseSettings()
{
    if (SettingsWidget)
    {
        SettingsWidget->RemoveFromParent();
        SettingsWidget = nullptr;
    }
    SetVisibility(ESlateVisibility::Visible);
}

