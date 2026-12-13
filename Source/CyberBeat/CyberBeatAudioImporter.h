// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "CyberBeatAudioImporter.generated.h"

/**
 * 
 */
class USoundWaveProcedural;
UCLASS()
class CYBERBEAT_API UCyberBeatAudioImporter : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
	
public:

	UFUNCTION(BlueprintCallable, Category = "CyberBeat|Audio")
	static USoundWaveProcedural* ImportWavFile(const FString& FilePath, FString& ErrorMessage);

	static bool OpenWavFileDialog(FString& SelectedFilePath);
};

