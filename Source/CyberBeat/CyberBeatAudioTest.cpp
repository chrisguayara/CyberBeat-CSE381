#include "CyberBeatAudioTest.h"
#include "CyberBeatAudioImporter.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWaveProcedural.h"

ACyberBeatAudioTest::ACyberBeatAudioTest()
{
    PrimaryActorTick.bCanEverTick = false;

    AudioComponent = CreateDefaultSubobject<UAudioComponent>(TEXT("AudioComponent"));
    SetRootComponent(AudioComponent);

    AudioComponent->bAutoActivate = false;
}


void ACyberBeatAudioTest::BeginPlay()
{
    Super::BeginPlay();

    if (!UCyberBeatAudioImporter::OpenWavFileDialog(FilePath))
    {
        UE_LOG(LogTemp, Warning, TEXT("No audio file selected."));
        return;
    }

    FString ErrorMessage;

    ImportedSound = UCyberBeatAudioImporter::ImportWavFile(FilePath, ErrorMessage);

    if (!ImportedSound)
    {
        UE_LOG(LogTemp, Error, TEXT("Audio import failed: %s"), *ErrorMessage);
        return;
    }

    AudioComponent->SetSound(ImportedSound);
    AudioComponent->Play();

    UE_LOG(LogTemp, Warning, TEXT("Playing imported audio: %s"), *FilePath);
}

