// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CyberBeatSettingsWidget.generated.h"


class UButton;
class USlider;
class UCyberBeatSaveGame;
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnSettingsBack);
/**
 * 
 */
UCLASS()
class CYBERBEAT_API UCyberBeatSettingsWidget : public UUserWidget
{
	GENERATED_BODY()
	

public:
    UPROPERTY(BlueprintAssignable) FOnSettingsBack OnBack;
protected:
    virtual void NativeConstruct() override;

    UPROPERTY(meta = (BindWidget)) TObjectPtr<USlider> MasterSlider;
    UPROPERTY(meta = (BindWidget)) TObjectPtr<UButton> BackButton;

    UPROPERTY() TObjectPtr<UCyberBeatSaveGame> Data;

    UFUNCTION() void OnMaster(float V);

    UFUNCTION() void HandleBack();
    void Commit();


};
