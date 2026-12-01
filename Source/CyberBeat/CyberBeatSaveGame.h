// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "CyberBeatSaveGame.generated.h"

/**
 * 
 */

USTRUCT(BlueprintType)
struct FCyberBeatLevelRecord
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Record")
	int32 HighScore = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Record")
	bool bFullCombo = false;
};

UCLASS()
class CYBERBEAT_API UCyberBeatSaveGame : public USaveGame
{
	GENERATED_BODY()
	
public:
	UPROPERTY() float MasterVolume = 1.f;

	static constexpr const TCHAR* SlotName = TEXT("CyberBeatSettings");
	UPROPERTY() TMap<FName, FCyberBeatLevelRecord> LevelRecords;

	static UCyberBeatSaveGame* LoadOrCreate();

	const FCyberBeatLevelRecord* FindRecord(FName LevelName) const;

	bool RecordRun(FName LevelName, int32 Score, bool bFullCombo, bool& bOutNewHighScore);


};
