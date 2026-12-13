// Fill out your copyright notice in the Description page of Project Settings.


#include "CyberBeatLevelSelectWidget.h"
#include "Components/Button.h"
#include "Kismet/GameplayStatics.h"
#include "CyberBeatSaveGame.h"
#include "CyberBeatSongData.h"
#include "Components/TextBlock.h"
#include "CyberBeatCustomSongWidget.h"

void UCyberBeatLevelSelectWidget::NativeConstruct()
{
	Super::NativeConstruct();

	BackButton->OnClicked.AddDynamic(this, &UCyberBeatLevelSelectWidget::HandleBack);

	// Bind button click events
	if (Level1Button)
	{
		Level1Button->OnClicked.AddDynamic(this, &UCyberBeatLevelSelectWidget::LoadLevel1);
	}
	if (Level2Button)
	{
		Level2Button->OnClicked.AddDynamic(this, &UCyberBeatLevelSelectWidget::LoadLevel2);
	}

	if (Level3Button) { Level3Button->OnClicked.AddDynamic(this, &UCyberBeatLevelSelectWidget::LoadLevel3); }


	if (TutorialButton)
	{
		TutorialButton->OnClicked.AddDynamic(this, &UCyberBeatLevelSelectWidget::LoadTutorial);
	}

	if (CustomSongButton)
	{
		CustomSongButton->OnClicked.AddUniqueDynamic(this, &UCyberBeatLevelSelectWidget::HandleCustomSong);
	}

	RefreshLevelInfo();
}

void UCyberBeatLevelSelectWidget::LoadLevel1()
{

	UGameplayStatics::OpenLevel(this, FName(Level1MapName));
}

void UCyberBeatLevelSelectWidget::LoadLevel2()
{

	UGameplayStatics::OpenLevel(this, FName(Level2MapName));
}

void UCyberBeatLevelSelectWidget::HandleBack()
{
	OnBack.Broadcast();
}

void UCyberBeatLevelSelectWidget::LoadTutorial()
{
	UGameplayStatics::OpenLevel(this, FName(TutorialMapName));
}

void UCyberBeatLevelSelectWidget::LoadLevel3() { UGameplayStatics::OpenLevel(this, FName(Level3MapName)); }


FString UCyberBeatLevelSelectWidget::FormatLength(float Seconds)
{
	const int32 Total = FMath::RoundToInt(Seconds);
	return FString::Printf(TEXT("%d:%02d"), Total / 60, Total % 60);
}

void UCyberBeatLevelSelectWidget::RefreshLevelInfo()
{
	const UCyberBeatSaveGame* Save = UCyberBeatSaveGame::LoadOrCreate();

	ApplyLevelInfo(Level1Button, Level1Song.Get(), FName(Level1MapName), Save);
	ApplyLevelInfo(Level2Button, Level2Song.Get(), FName(Level2MapName), Save);
	ApplyLevelInfo(Level3Button, Level3Song.Get(), FName(Level3MapName), Save);
	ApplyLevelInfo(TutorialButton, TutorialSong.Get(), FName(TutorialMapName), Save);
}

void UCyberBeatLevelSelectWidget::ApplyLevelInfo(UButton* Button, const UCyberBeatSongData* Song, FName LevelName, const UCyberBeatSaveGame* Save)
{
	if (!Button || !TooltipWidgetClass) return;

	TArray<FString> Lines;

	if (Song)
	{
		Lines.Add(Song->GetDisplayTitle().ToString());

		const float Length = Song->GetLengthSeconds();
		if (Length > 0.f)
		{
			Lines.Add(FString::Printf(TEXT("Length: %s"), *FormatLength(Length)));
		}
	}

	const FCyberBeatLevelRecord* Record = Save ? Save->FindRecord(LevelName) : nullptr;
	if (Record)
	{
		Lines.Add(FString::Printf(TEXT("High Score: %s"), *FText::AsNumber(Record->HighScore).ToString()));
		if (Record->bFullCombo)
		{
			Lines.Add(TEXT("FULL COMBO!"));
		}
	}
	else
	{
		Lines.Add(TEXT("High Score: --"));
	}

	
	UUserWidget* Tooltip = CreateWidget<UUserWidget>(
		GetOwningPlayer(),
		TooltipWidgetClass
	);

	if (!Tooltip) return;

	
	UTextBlock* TooltipText = Cast<UTextBlock>(
		Tooltip->GetWidgetFromName(TEXT("LevelTooltipText"))
	);

	if (TooltipText)
	{
		TooltipText->SetText(
			FText::FromString(FString::Join(Lines, TEXT("\n")))
		);

		Button->SetToolTip(Tooltip);
	}
}


void UCyberBeatLevelSelectWidget::HandleCustomSong()
{
	if (!CustomSongWidgetClass) return;

	if (!CustomSongWidget)
	{
		CustomSongWidget = CreateWidget<UCyberBeatCustomSongWidget>(GetOwningPlayer(), CustomSongWidgetClass);
	}

	if (!CustomSongWidget) return;

	CustomSongWidget->OnBack.AddUniqueDynamic(this, &UCyberBeatLevelSelectWidget::HandleCustomSongBack);

	CustomSongWidget->AddToViewport();
	SetVisibility(ESlateVisibility::Collapsed);
}

void UCyberBeatLevelSelectWidget::HandleCustomSongBack()
{
	if (CustomSongWidget)
	{
		CustomSongWidget->RemoveFromParent();
	}

	SetVisibility(ESlateVisibility::Visible);
}

