// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CyberBeatTitleWidget.generated.h"
class UButton;
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnTitleAction);

/**
 * 
 */
UCLASS()
class CYBERBEAT_API UCyberBeatTitleWidget : public UUserWidget
{
	GENERATED_BODY()
	

public:
    UPROPERTY(BlueprintAssignable) FOnTitleAction OnPlay;
    UPROPERTY(BlueprintAssignable) FOnTitleAction OnSettings;
protected:
    virtual void NativeConstruct() override;

    UPROPERTY(meta = (BindWidget)) TObjectPtr<UButton> PlayButton;
    UPROPERTY(meta = (BindWidget)) TObjectPtr<UButton> SettingsButton;
    UPROPERTY(meta = (BindWidget)) TObjectPtr<UButton> QuitButton;

    UFUNCTION() void HandlePlay() { OnPlay.Broadcast(); }
    UFUNCTION() void HandleSettings() { OnSettings.Broadcast(); }
    UFUNCTION() void HandleQuit();


};
