// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CyberBeatLevelSelectWidget.generated.h"

/**
 * 
 */

class UButton;
class UCyberBeatSongData;
class UCyberBeatSaveGame;
class UTextBlock;
class UCyberBeatCustomSongWidget;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnLevelSelectBack);
UCLASS()
class CYBERBEAT_API UCyberBeatLevelSelectWidget : public UUserWidget
{
	GENERATED_BODY()
	
public: 
    UPROPERTY(BlueprintAssignable)
    FOnLevelSelectBack OnBack;

protected:

	//initialize UI
	virtual void NativeConstruct() override;

    UPROPERTY(meta = (BindWidget))
    UButton* Level1Button;

    UPROPERTY(meta = (BindWidget))
    UButton* Level2Button;

    UPROPERTY(meta = (BindWidget))
    UButton* TutorialButton;

    UPROPERTY(meta = (BindWidgetOptional))
    UButton* Level3Button;


    // Button click functions
    UFUNCTION()
    void LoadLevel1();

    UFUNCTION()
    void LoadLevel2();

    UFUNCTION()
    void LoadLevel3();


    UFUNCTION()
    void LoadTutorial();

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<class UButton> BackButton;

    UFUNCTION()
    void HandleBack();

    // Map names, used to open the levels and to look up their saved high scores
    static constexpr const TCHAR * Level1MapName = TEXT("/Game/TopDown/Lvl_TopDown");
    static constexpr const TCHAR * Level2MapName = TEXT("/Game/TopDown/Lvl_TopDown2");
    static constexpr const TCHAR * TutorialMapName = TEXT("/Game/TopDown/Lvl_Tutorial");
    static constexpr const TCHAR* Level3MapName = TEXT("/Game/TopDown/Lvl_BossLevel");
    
       
    UPROPERTY(EditDefaultsOnly, Category = "Level Info")
    TObjectPtr<UCyberBeatSongData> Level1Song;
    
    UPROPERTY(EditDefaultsOnly, Category = "Level Info")
    TObjectPtr<UCyberBeatSongData> Level2Song;
    
    UPROPERTY(EditDefaultsOnly, Category = "Level Info")
    TObjectPtr<UCyberBeatSongData> Level3Song;
        
    UPROPERTY(EditDefaultsOnly, Category = "Level Info")
    TObjectPtr<UCyberBeatSongData> TutorialSong;
  
    void RefreshLevelInfo();
  
    void ApplyLevelInfo(UButton * Button, const UCyberBeatSongData * Song, FName LevelName, const UCyberBeatSaveGame * Save);

    static FString FormatLength(float Seconds);

    // Custom  tooltip
    UPROPERTY(EditDefaultsOnly, Category = "Level Info")
    TSubclassOf<UUserWidget> TooltipWidgetClass;
    
 
    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UButton> CustomSongButton;

    UPROPERTY(EditDefaultsOnly, Category = "Custom Song")
    TSubclassOf<UCyberBeatCustomSongWidget> CustomSongWidgetClass;

    UPROPERTY()
    TObjectPtr<UCyberBeatCustomSongWidget> CustomSongWidget;

    UFUNCTION()
    void HandleCustomSong();

    UFUNCTION()
    void HandleCustomSongBack();


};
