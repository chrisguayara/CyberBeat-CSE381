#include "CyberBeatGameInstance.h"
#include "Misc/Paths.h"
#include "CyberBeatAudioImporter.h"
#include "CyberBeatSongData.h"
#include "Sound/SoundWaveProcedural.h"

void UCyberBeatGameInstance::SetCustomSong(const FString& FilePath, float BPM, float BeatOffset)
{
    CustomSongPath = FilePath;
    CustomSongTitle = FPaths::GetBaseFilename(FilePath);
    CustomSongBPM = BPM;
    CustomSongBeatOffset = BeatOffset;
    bHasCustomSong = true;
}

void UCyberBeatGameInstance::ClearCustomSong()
{
    CustomSongPath.Empty();
    CustomSongTitle.Empty();
    CustomSongBPM = 120.0f;
    CustomSongBeatOffset = 0.0f;
    bHasCustomSong = false;
}

bool UCyberBeatGameInstance::HasCustomSong() const
{
    return bHasCustomSong;
}

FString UCyberBeatGameInstance::GetCustomSongPath() const
{
    return CustomSongPath;
}

FString UCyberBeatGameInstance::GetCustomSongTitle() const
{
    return CustomSongTitle;
}

float UCyberBeatGameInstance::GetCustomSongBPM() const
{
    return CustomSongBPM;
}

float UCyberBeatGameInstance::GetCustomSongBeatOffset() const
{
    return CustomSongBeatOffset;
}

UCyberBeatSongData* UCyberBeatGameInstance::CreateCustomSongData(FString& ErrorMessage)
{
    ErrorMessage.Empty();

    if (!bHasCustomSong)
    {
        ErrorMessage = TEXT("No custom song selected.");
        return nullptr;
    }

    if (!FMath::IsFinite(CustomSongBPM) || CustomSongBPM < 1.0f || CustomSongBPM > 400.0f)
    {
        ErrorMessage = TEXT("Invalid BPM.");
        return nullptr;
    }

    USoundWaveProcedural* ImportedSound = UCyberBeatAudioImporter::ImportWavFile(CustomSongPath, ErrorMessage);

    if (!ImportedSound)
    {
        return nullptr;
    }

    UCyberBeatSongData* SongData = NewObject<UCyberBeatSongData>(this);

    SongData->SongTitle = FText::FromString(CustomSongTitle);
    SongData->MusicTrack = ImportedSound;
    SongData->BPM = CustomSongBPM;
    SongData->AudioStartOffsetSeconds = CustomSongBeatOffset;
    SongData->BeatsPerBar = 4;

    FCyberBeatSection Section;
    Section.Name = TEXT("Custom");
    Section.StartBar = 1;
    Section.EnemyEveryNBeats = 2;

    SongData->Sections.Add(Section);
    SongData->EndBufferSeconds = 1.f;
    SongData->ParseMusicEvents();


    return SongData;
}

