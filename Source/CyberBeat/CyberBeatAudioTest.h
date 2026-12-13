#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CyberBeatAudioTest.generated.h"

class USoundWaveProcedural;
class UAudioComponent;

UCLASS()
class CYBERBEAT_API ACyberBeatAudioTest : public AActor
{
    GENERATED_BODY()

public:

    ACyberBeatAudioTest();

protected:

    virtual void BeginPlay() override;

    UPROPERTY(EditAnywhere, Category = "Audio Test")
    FString FilePath;

    UPROPERTY()
    TObjectPtr<USoundWaveProcedural> ImportedSound;

    UPROPERTY()
    TObjectPtr<UAudioComponent> AudioComponent;
};