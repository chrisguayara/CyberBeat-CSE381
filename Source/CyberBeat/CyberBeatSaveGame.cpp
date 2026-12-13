// Fill out your copyright notice in the Description page of Project Settings.


#include "CyberBeatSaveGame.h"
#include "Kismet/GameplayStatics.h"



UCyberBeatSaveGame* UCyberBeatSaveGame::LoadOrCreate()
{
	UCyberBeatSaveGame* Data = Cast<UCyberBeatSaveGame>(UGameplayStatics::LoadGameFromSlot(SlotName, 0));
	if (!Data)
	{
		Data = Cast<UCyberBeatSaveGame>(UGameplayStatics::CreateSaveGameObject(StaticClass()));
	}
	return Data;
}

const FCyberBeatLevelRecord* UCyberBeatSaveGame::FindRecord(FName LevelName) const
{
	return LevelRecords.Find(LevelName);
}

bool UCyberBeatSaveGame::RecordRun(FName LevelName, int32 Score, bool bFullCombo, bool& bOutNewHighScore)
{
	bOutNewHighScore = false;

	// Custom songs do not save permanent records
	if (LevelName == FName(TEXT("Lvl_Custom"))) return false;
	
	if (Score <= 0)
	{
		return false;
	}

	FCyberBeatLevelRecord& Record = LevelRecords.FindOrAdd(LevelName);

	if (Score > Record.HighScore)
	{
		Record.HighScore = Score;
		bOutNewHighScore = true;
	}
	if (bFullCombo)
	{
		Record.bFullCombo = true;
	}

	return UGameplayStatics::SaveGameToSlot(this, SlotName, 0);
}

