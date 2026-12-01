// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CyberBeatGameOverWidget.generated.h"

class UTextBlock;
/**
 * 
 */
UCLASS()
class CYBERBEAT_API UCyberBeatGameOverWidget : public UUserWidget
{
	GENERATED_BODY()
	

public:

    UFUNCTION(BlueprintCallable, Category = "Game Over")
    void SetFinalScore(int32 Score);

    UFUNCTION(BlueprintCallable, Category = "Game Over")
    void SetResultFlags(bool bNewHighScore, bool bFullCombo);
protected:

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> FinalScoreText;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UTextBlock> ResultBadgeText;

};


