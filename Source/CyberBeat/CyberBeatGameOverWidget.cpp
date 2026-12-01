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
    
}

void UCyberBeatGameOverWidget::SetHitStatistics(int32 Perfect,int32 Good,int32 Misses)
{
    if (PerfectCountText)
    {
        PerfectCountText->SetText(FText::FromString(FString::Printf(TEXT("PERFECT: %d"), Perfect)));
    }

    if (GoodCountText)
    {
        GoodCountText->SetText(FText::FromString(FString::Printf(TEXT("GOOD: %d"), Good)));
    }

    if (MissCountText)
    {
        MissCountText->SetText(FText::FromString(FString::Printf(TEXT("MISSES: %d"), Misses)));
    }
}