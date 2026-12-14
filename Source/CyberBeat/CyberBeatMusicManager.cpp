#include "CyberBeatMusicManager.h"

#include "Sound/SoundBase.h"
#include "Components/AudioComponent.h"

#include "Quartz/QuartzSubsystem.h"
#include "Quartz/AudioMixerClockHandle.h"
#include "CyberBeatGameInstance.h"
#include "Enemy/CyberBeatBasicEnemy.h"
#include "EngineUtils.h"


ACyberBeatMusicManager::ACyberBeatMusicManager()
{
    PrimaryActorTick.bCanEverTick = true;
}

void ACyberBeatMusicManager::BeginPlay()
{
    Super::BeginPlay();

    // Load custom song if enabled
    if (bUseCustomSong)
    {
        UCyberBeatGameInstance* GI = Cast<UCyberBeatGameInstance>(GetGameInstance());

        if (!GI || !GI->HasCustomSong())
        {
            UE_LOG(LogTemp, Error, TEXT("No custom song selected."));
            return;
        }

        FString ErrorMessage;
        SongData = GI->CreateCustomSongData(ErrorMessage);

        if (!SongData)
        {
            UE_LOG(LogTemp, Error, TEXT("Failed to create custom song: %s"), *ErrorMessage);
            return;
        }
    }

    if (!SongData || !SongData->MusicTrack) return;

    SongData->ParseMusicEvents();

    UQuartzSubsystem* QuartzSubsystem = GetWorld()->GetSubsystem<UQuartzSubsystem>();
    if (!QuartzSubsystem) return;

    FQuartzClockSettings ClockSettings;
    UQuartzClockHandle* NewClockHandle =
        QuartzSubsystem->CreateNewClock(this, FName("CyberBeatClock"), ClockSettings, true, true);
    if (!NewClockHandle) return;

    ClockHandle = NewClockHandle;

    FQuartzQuantizationBoundary ImmediateBoundary;
    FOnQuartzCommandEventBP EmptyCommandDelegate;
    NewClockHandle->SetBeatsPerMinute(this, ImmediateBoundary, EmptyCommandDelegate, NewClockHandle, SongData->BPM);

    FOnQuartzMetronomeEventBP BeatDelegate;
    BeatDelegate.BindUFunction(this, FName("HandleQuartzBeat"));
    NewClockHandle->SubscribeToQuantizationEvent(this, EQuartzCommandQuantization::Beat, BeatDelegate, NewClockHandle);

    // NOTE: the clock is no longer started here, StartSong() does it.

    MusicComponent = NewObject<UAudioComponent>(this);
    if (MusicComponent)
    {
        MusicComponent->SetSound(SongData->MusicTrack);
        MusicComponent->bAutoActivate = false;
        MusicComponent->RegisterComponent();
        MusicComponent->OnAudioFinished.AddDynamic(this, &ACyberBeatMusicManager::HandleAudioFinished);
    }

    UE_LOG(LogTemp, Warning, TEXT("Music Manager ready. BPM: %.1f"), SongData->BPM);

    if (bStartMusicAutomatically || bStartPending)
    {
        StartSong();
    }
}

void ACyberBeatMusicManager::HandleQuartzBeat(
    FName ClockName,EQuartzCommandQuantization QuantizationType,
    int32 NumBars,int32 Beat,float BeatFraction)
{

    if (bSongFinished || bFailed || bEnding) return;

    CurrentBeat++;
    UE_LOG(LogTemp, Warning,
        TEXT("Beat count: %d"),
        CurrentBeat);
    OnBeat.Broadcast(CurrentBeat);
}

void ACyberBeatMusicManager::EndPlay(
    const EEndPlayReason::Type EndPlayReason
)
{


    if (MusicComponent)
    {
        bEnding = true;
        MusicComponent->Stop();
    }

    if (ClockHandle)
    {
        UQuartzClockHandle* ClockHandleRaw = ClockHandle.Get();
        ClockHandleRaw->StopClock(this, true, ClockHandleRaw);
    }

    Super::EndPlay(EndPlayReason);
}


float ACyberBeatMusicManager::GetSongTimeSeconds() const
{

    if (!bSongStarted || !SongData || !GetWorld()) return 0.f;

    if (bSongFinished)
    {
        return SongData->GetLengthSeconds() - SongData->AudioStartOffsetSeconds;
    }

    const double ElapsedTime = GetWorld()->GetTimeSeconds() - MusicStartTime;

    return static_cast<float>(ElapsedTime - SongData->AudioStartOffsetSeconds);
}

EBeatTimingResult ACyberBeatMusicManager::JudgeInput(
    float& TimingOffset
) const
{
    TimingOffset = 0.0f;

    if (!SongData || !MusicComponent || !MusicComponent->IsPlaying())
    {
        return EBeatTimingResult::Miss;
    }

    const float CurrentTime = GetSongTimeSeconds();

    float BestDifference = TNumericLimits<float>::Max();

    bool bFoundTimingEvent = false;

    for (const FCyberBeatMusicEvent& Event : SongData->MusicEvents)
    {
        if (Event.EventType == EMusicEventType::SectionStart)
        {
            continue;
        }

        const float Difference = CurrentTime - Event.TimeSeconds;

        if (FMath::Abs(Difference) < FMath::Abs(BestDifference))
        {
            BestDifference = Difference;
            bFoundTimingEvent = true;
        }
    }

    if (!bFoundTimingEvent)
    {
        return EBeatTimingResult::Miss;
    }


    TimingOffset = BestDifference * 1000.0f;

    const float AbsoluteDifference = FMath::Abs(TimingOffset);

    if (AbsoluteDifference <= SongData->PerfectWindowMs)
    {
        return EBeatTimingResult::Perfect;
    }

    if (AbsoluteDifference <= SongData->GoodWindowMs)
    {
        return EBeatTimingResult::Good;
    }

    return EBeatTimingResult::Miss;
}

bool ACyberBeatMusicManager::GetMusicIndicatorData(
	float& TimeUntilNextEvent, float& TimeSinceLastEvent, float& EventInterval,
	bool& bNextIsAccent, bool& bLastWasAccent
) const
{

    TimeUntilNextEvent = 0.0f;
    TimeSinceLastEvent = -1.0f;
    EventInterval = 1.0f;
    bNextIsAccent = false;
    bLastWasAccent = false;

    if (!SongData || SongData->MusicEvents.Num() == 0)
    {
        return false;
    }

    const float CurrentSongTime = GetSongTimeSeconds();

    const FCyberBeatMusicEvent* PreviousEvent = nullptr;
    const FCyberBeatMusicEvent* NextEvent = nullptr;

    // Find the previous and next playable music events.
    for (const FCyberBeatMusicEvent& Event : SongData->MusicEvents)
    {
        if (Event.EventType == EMusicEventType::SectionStart)
        {
            continue;
        }

        if (Event.TimeSeconds <= CurrentSongTime)
        {
            PreviousEvent = &Event;
        }
        else
        {
            NextEvent = &Event;
            break;
        }
    }

    if (!NextEvent) return false;

    TimeUntilNextEvent = NextEvent->TimeSeconds - CurrentSongTime;
    bNextIsAccent = (NextEvent->EventType == EMusicEventType::Accent);

    if (PreviousEvent)
    {
        TimeSinceLastEvent = CurrentSongTime - PreviousEvent->TimeSeconds;
        EventInterval = NextEvent->TimeSeconds - PreviousEvent->TimeSeconds;
        bLastWasAccent = (PreviousEvent->EventType == EMusicEventType::Accent);
    }
    else
    {
    
        EventInterval = FMath::Max(NextEvent->TimeSeconds, 0.001f);
    }

    EventInterval = FMath::Max(EventInterval, 0.001f);

    return true;
}


const TArray<FCyberBeatMusicEvent>& ACyberBeatMusicManager::GetMusicEvents() const
{
    static const TArray<FCyberBeatMusicEvent> Empty;
    return SongData ? SongData->MusicEvents : Empty;
}

EBeatTimingResult ACyberBeatMusicManager::JudgeAgainstTime(float TargetSongTime, float& TimingOffsetMs) const
{
    TimingOffsetMs = 0.f;
    if (!SongData || !MusicComponent || !MusicComponent->IsPlaying()) return EBeatTimingResult::Miss;

    TimingOffsetMs = (GetSongTimeSeconds() - TargetSongTime) * 1000.f;
    const float Abs = FMath::Abs(TimingOffsetMs);
    if (Abs <= SongData->PerfectWindowMs) return EBeatTimingResult::Perfect;
    if (Abs <= SongData->GoodWindowMs)    return EBeatTimingResult::Good;
    return EBeatTimingResult::Miss;
}

void ACyberBeatMusicManager::StartFailSequence()
{
    if (bFailed) return;
    FrozenSongTime = GetSongTimeSeconds();   // capture before flipping the flag
    bFailed = true;
    FailElapsed = 0.f;
}

void ACyberBeatMusicManager::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    // Detect the end of a custom song
 
    if (bUseCustomSong && bSongStarted && !bSongFinished && !bFailed && !bEnding && MusicComponent && SongData)
    {
        
        const float ElapsedTime = GetWorld()->GetTimeSeconds() - MusicStartTime;
        const float Duration = SongData->GetLengthSeconds();

        if (Duration > 0.f && ElapsedTime >= Duration)
        {

            MusicComponent->Stop();
            HandleAudioFinished();
            return;
        }
    }



    if (!bFailed || !MusicComponent) return;

    FailElapsed += DeltaTime;
    const float Alpha = FMath::Clamp(FailElapsed / FailSlowdownSeconds, 0.f, 1.f);

    // Tape-stop: pitch and speed drop together, volume fades at the end
    MusicComponent->SetPitchMultiplier(FMath::Lerp(1.f, FailMinPitch, Alpha));
    MusicComponent->SetVolumeMultiplier(FMath::Lerp(1.f, 0.f, Alpha * Alpha));

    if (Alpha >= 1.f && MusicComponent->IsPlaying())
    {
        MusicComponent->Stop();
    }
}

void ACyberBeatMusicManager::HandleAudioFinished()
{
	if (bFailed || bEnding || bSongFinished) return;
	bSongFinished = true;

    // Stop generating beat events once the song finishes.
    if (UQuartzClockHandle* Handle = ClockHandle.Get())
    {
        Handle->StopClock(this, true, Handle);
    }

    if (bUseCustomSong)
    {
        for (TActorIterator<ACyberBeatBasicEnemy> It(GetWorld()); It; ++It)
        {
            It->Destroy();
        }
    }


	OnSongFinished.Broadcast();
}

float ACyberBeatMusicManager::GetSongDurationSeconds() const
{
    if (!MusicComponent || !MusicComponent->GetSound())
    {
        return 0.f;
    }

    return MusicComponent->GetSound()->GetDuration();
}   

void ACyberBeatMusicManager::StartSong()
{
    if (bSongStarted) return;

    // Called before BeginPlay finished (actor BeginPlay order isn't guaranteed): remember and start later.
    if (!MusicComponent)
    {
        bStartPending = true;
        return;
    }

    bSongStarted = true;
    bStartPending = false;

    if (UQuartzClockHandle* Clock = ClockHandle.Get())
    {
        Clock->StartClock(this, Clock);
    }

    MusicStartTime = GetWorld()->GetTimeSeconds();
    MusicComponent->Play();
}

void ACyberBeatMusicManager::PauseMusic()
{
    if (MusicComponent) MusicComponent->SetPaused(true);
    if (ClockHandle)
    {
        UQuartzClockHandle* Handle = ClockHandle;
        Handle->PauseClock(this, Handle);
    }
}

void ACyberBeatMusicManager::ResumeMusic()
{
    if (MusicComponent) MusicComponent->SetPaused(false);
    if (ClockHandle)
    {
        UQuartzClockHandle* Handle = ClockHandle;
        Handle->ResumeClock(this, Handle);
    }
}


void ACyberBeatMusicManager::SetMusicPitch(float Pitch)
{
    if (MusicComponent) { MusicComponent->SetPitchMultiplier(Pitch); }
}