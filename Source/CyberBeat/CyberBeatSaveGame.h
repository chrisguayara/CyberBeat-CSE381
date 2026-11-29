// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "CyberBeatSaveGame.generated.h"

/**
 * 
 */
UCLASS()
class CYBERBEAT_API UCyberBeatSaveGame : public USaveGame
{
	GENERATED_BODY()
	
public:
	UPROPERTY() float MasterVolume = 1.f;

	static constexpr const TCHAR* SlotName = TEXT("CyberBeatSettings");

};
