// Fill out your copyright notice in the Description page of Project Settings.


#include "CyberBeatAudioImporter.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Sound/SoundWave.h"
#include "Sound/SoundWaveProcedural.h"
#if PLATFORM_WINDOWS
#include "Windows/AllowWindowsPlatformTypes.h"
#include <commdlg.h>
#include "Windows/HideWindowsPlatformTypes.h"
#endif


USoundWaveProcedural* UCyberBeatAudioImporter::ImportWavFile(const FString& FilePath, FString& ErrorMessage)
{
    ErrorMessage.Empty();

    // check file extension
    if (!FPaths::GetExtension(FilePath).Equals(TEXT("wav"), ESearchCase::IgnoreCase))
    {
        ErrorMessage = TEXT("Only WAV files are supported.");
        return nullptr;
    }

    // Load file into memory
    TArray<uint8> FileData;

    if (!FFileHelper::LoadFileToArray(FileData, *FilePath))
    {
        ErrorMessage = TEXT("Failed to load audio file.");
        return nullptr;
    }

    // Parse WAV header
    FWaveModInfo WaveInfo;

    if (!WaveInfo.ReadWaveInfo(FileData.GetData(), FileData.Num()))
    {
        ErrorMessage = TEXT("Invalid WAV file.");
        return nullptr;
    }

    // Validate WAV information
    if (!WaveInfo.pBitsPerSample || !WaveInfo.pFormatTag || !WaveInfo.pChannels || !WaveInfo.pSamplesPerSec || !WaveInfo.SampleDataStart)
    {
        ErrorMessage = TEXT("Missing WAV information.");
        return nullptr;
    }

    if (*WaveInfo.pFormatTag != 1 || *WaveInfo.pBitsPerSample != 16)
    {
        ErrorMessage = TEXT("Only 16-bit PCM WAV files are supported.");
        return nullptr;
    }

    const int32 NumChannels = *WaveInfo.pChannels;
    const int32 SampleRate = *WaveInfo.pSamplesPerSec;
    const int32 AudioDataSize = WaveInfo.SampleDataSize;

    if ((NumChannels != 1 && NumChannels != 2) || SampleRate <= 0 || AudioDataSize <= 0 || AudioDataSize % (NumChannels * 2) != 0)
    {
        ErrorMessage = TEXT("Unsupported or invalid audio data.");
        return nullptr;
    }

    // Calculate song duration
    const float Duration = static_cast<float>(AudioDataSize) / (SampleRate * NumChannels * 2.0f);

    USoundWaveProcedural* SoundWave = NewObject<USoundWaveProcedural>(GetTransientPackage());

    if (!SoundWave)
    {
        ErrorMessage = TEXT("Failed to create sound wave.");
        return nullptr;
    }

    SoundWave->SetSampleRate(SampleRate);
    SoundWave->NumChannels = NumChannels;
    SoundWave->Duration = Duration;
    SoundWave->bLooping = false;


    SoundWave->QueueAudio(WaveInfo.SampleDataStart, AudioDataSize);


    return SoundWave;
}

bool UCyberBeatAudioImporter::OpenWavFileDialog(FString& SelectedFilePath)
{
    SelectedFilePath.Empty();

#if PLATFORM_WINDOWS

    WCHAR FileName[4096] = {};

    OPENFILENAMEW Dialog = {};

    Dialog.lStructSize = sizeof(Dialog);
    Dialog.hwndOwner = GetActiveWindow();
    Dialog.lpstrFile = FileName;
    Dialog.nMaxFile = UE_ARRAY_COUNT(FileName);
    Dialog.lpstrFilter = L"WAV Audio Files (*.wav)\0*.wav\0\0";
    Dialog.lpstrTitle = L"Select Custom Song";
    Dialog.lpstrDefExt = L"wav";
    Dialog.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR | OFN_EXPLORER;

    if (GetOpenFileNameW(&Dialog))
    {
        SelectedFilePath = FString(FileName);
        return true;
    }

#endif

    return false;
}

