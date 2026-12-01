// Fill out your copyright notice in the Description page of Project Settings.


#include "CyberBeatGameOverWidget.h"
#include "Components/TextBlock.h"


void UCyberBeatGameOverWidget::SetFinalScore(int32 Score)
{
    if (FinalScoreText)
    {
        FinalScoreText->SetText(FText::FromString(
            FString::Printf(TEXT("FINAL SCORE: %d"), Score)));
    }
}

void UCyberBeatGameOverWidget::SetResultFlags(bool bNewHighScore, bool bFullCombo)
{
    TArray<FString> Lines;
    if (bFullCombo) { Lines.Add(TEXT("FULL COMBO!")); }
    if (bNewHighScore) { Lines.Add(TEXT("NEW HIGH SCORE!")); }

    const FString Message = FString::Join(Lines, TEXT("\n"));

    if (ResultBadgeText)
    {
        ResultBadgeText->SetText(FText::FromString(Message));
        ResultBadgeText->SetVisibility(Lines.Num() > 0 ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
    }
    else if (FinalScoreText && Lines.Num() > 0)
    {
        FinalScoreText->SetText(FText::FromString(FinalScoreText->GetText().ToString() + TEXT("\n") + Message));
    }
}

