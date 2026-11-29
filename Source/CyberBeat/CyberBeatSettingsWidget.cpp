// Fill out your copyright notice in the Description page of Project Settings.


#include "CyberBeatSettingsWidget.h"
#include "CyberBeatSaveGame.h"
#include "CyberBeatPlayerController.h"
#include "Components/Slider.h"
#include "Components/Button.h"
#include "Kismet/GameplayStatics.h"

void UCyberBeatSettingsWidget::NativeConstruct()
{
    Super::NativeConstruct();

    Data = Cast<UCyberBeatSaveGame>(UGameplayStatics::LoadGameFromSlot(UCyberBeatSaveGame::SlotName, 0));
    if (!Data) Data = Cast<UCyberBeatSaveGame>(UGameplayStatics::CreateSaveGameObject(UCyberBeatSaveGame::StaticClass()));

    MasterSlider->SetValue(Data->MasterVolume);
    MasterSlider->OnValueChanged.AddDynamic(this, &UCyberBeatSettingsWidget::OnMaster);
    BackButton->OnClicked.AddDynamic(this, &UCyberBeatSettingsWidget::HandleBack);
}

void UCyberBeatSettingsWidget::OnMaster(float V) { Data->MasterVolume = V; Commit(); }




void UCyberBeatSettingsWidget::Commit()
{
    UGameplayStatics::SaveGameToSlot(Data, UCyberBeatSaveGame::SlotName, 0);
    if (ACyberBeatPlayerController* PC = Cast<ACyberBeatPlayerController>(GetOwningPlayer()))
    {
        PC->ApplyAudioSettings(Data);
    }
}

void UCyberBeatSettingsWidget::HandleBack() { OnBack.Broadcast(); }


