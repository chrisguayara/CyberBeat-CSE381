// Fill out your copyright notice in the Description page of Project Settings.


#include "CyberBeatTitleWidget.h"

#include "Components/Button.h"
#include "Kismet/KismetSystemLibrary.h"

void UCyberBeatTitleWidget::NativeConstruct()
{
    Super::NativeConstruct();
    PlayButton->OnClicked.AddDynamic(this, &UCyberBeatTitleWidget::HandlePlay);
    SettingsButton->OnClicked.AddDynamic(this, &UCyberBeatTitleWidget::HandleSettings);
    QuitButton->OnClicked.AddDynamic(this, &UCyberBeatTitleWidget::HandleQuit);
}

void UCyberBeatTitleWidget::HandleQuit()
{
    UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false);
}