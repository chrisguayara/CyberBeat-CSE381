#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "CyberBeatGameInstance.generated.h"

class UCyberBeatSongData;

UCLASS()
class CYBERBEAT_API UCyberBeatGameInstance : public UGameInstance
{
    GENERATED_BODY()

public:

    void SetCustomSong(const FString& FilePath, float BPM, float BeatOffset = 0.0f);
    void ClearCustomSong();

    bool HasCustomSong() const;
    FString GetCustomSongPath() const;
    FString GetCustomSongTitle() const;
    float GetCustomSongBPM() const;
    float GetCustomSongBeatOffset() const;
    UCyberBeatSongData* CreateCustomSongData(FString& ErrorMessage);

 

private:

    bool bHasCustomSong = false;
    FString CustomSongPath;
    FString CustomSongTitle;
    float CustomSongBPM = 120.0f;
    float CustomSongBeatOffset = 0.0f;
};

