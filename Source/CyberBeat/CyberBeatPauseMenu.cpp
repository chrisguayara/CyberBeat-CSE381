// Fill out your copyright notice in the Description page of Project Settings.


#include "CyberBeatPauseMenu.h"
#include "Components/Button.h"
#include "Kismet/GameplayStatics.h"
#include "CyberBeatMusicManager.h"
#include "EngineUtils.h"
#include "CyberBeatSettingsWidget.h"
#include "CyberBeatPlayerController.h"
#include "Engine/World.h"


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
    const FString CurrentPath = UWorld::RemovePIEPrefix(GetWorld()->GetOutermost()->GetName());
    UGameplayStatics::OpenLevel(this, FName(*CurrentPath));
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

    ACyberBeatPlayerController* PC = Cast<ACyberBeatPlayerController>(GetOwningPlayer());

    if (!PC) return;

    RemoveFromParent();

    PC->StartResumeCountdown();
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

