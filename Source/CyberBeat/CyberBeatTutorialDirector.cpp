#include "CyberBeatTutorialDirector.h"
#include "CyberBeatTutorialWidget.h"
#include "CyberBeatCharacter.h"
#include "CyberBeatTrack.h"
#include "CyberBeatMusicManager.h"
#include "Enemy/CyberBeatBasicEnemy.h"
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"

static const TCHAR* const LaneKeys[8] = { TEXT("W"), TEXT("W + D"), TEXT("D"), TEXT("D + S"),
										  TEXT("S"), TEXT("S + A"), TEXT("A"), TEXT("A + W") };

static const TCHAR* const LaneDirs[8] = { TEXT("up"), TEXT("up-right"), TEXT("right"), TEXT("down-right"),
										  TEXT("down"), TEXT("down-left"), TEXT("left"), TEXT("up-left") };

void ACyberBeatTutorialDirector::BeginPlay()
{
	Super::BeginPlay();

	
	if (bBasicTutorial)
	{
		MoveTargets = { 4,0 };
	}

	Player = Cast<ACyberBeatCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	Track = Cast<ACyberBeatTrack>(UGameplayStatics::GetActorOfClass(this, ACyberBeatTrack::StaticClass()));
	Music = Cast<ACyberBeatMusicManager>(UGameplayStatics::GetActorOfClass(this, ACyberBeatMusicManager::StaticClass()));

	if (PromptClass)
	{
		Prompt = CreateWidget<UCyberBeatTutorialWidget>(GetWorld()->GetFirstPlayerController(), PromptClass);
		if (Prompt) Prompt->AddToViewport(20);
	}

	BuildHints();

	if (Player) Player->SetAttackEnabled(false);
	ShowMovePrompt();
}


void ACyberBeatTutorialDirector::BuildHints()
{
	Hints.Reset();

	if (CustomHints.Num() > 0)
	{
		for (const FTutorialHintEntry& E : CustomHints)
		{
			FHint H;
			H.Time = FirstBeatSeconds + (E.Bar - 1) * 4 * SecondsPerBeat;
			H.Text = E.Text;
			H.bUnlockDiagonals = E.bUnlockDiagonals;
			Hints.Add(H);
		}
		Hints.StableSort([](const FHint& A, const FHint& B) { return A.Time < B.Time; });
		return;
	}

	AddHint(3, TEXT("Left click when the enemy reaches the red line"));
	AddHint(6, TEXT("Move to the enemy's lane first, then click"));
	AddHint(9, TEXT("Now switch lanes between hits"));
	AddHint(30, TEXT("Tutorial complete!"));

	
	
}

void ACyberBeatTutorialDirector::AddHint(int32 Bar, const TCHAR* Text, bool bUnlockDiagonals)
{
	FHint H;
	H.Time = FirstBeatSeconds + (Bar - 1) * 4 * SecondsPerBeat;   
	H.Text = FText::FromString(Text);
	H.bUnlockDiagonals = bUnlockDiagonals;
	Hints.Add(H);
}

void ACyberBeatTutorialDirector::ShowMovePrompt()
{
	if (!Prompt || !MoveTargets.IsValidIndex(MoveIndex)) return;
	const int32 Lane = MoveTargets[MoveIndex] % 8;
	const TCHAR* Together = (Lane % 2 == 1) ? TEXT(" together") : TEXT("");
	Prompt->SetPrompt(FText::FromString(FString::Printf(
		TEXT("Press %s%s to move %s"), LaneKeys[Lane], Together, LaneDirs[Lane])), false);
}

void ACyberBeatTutorialDirector::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!Player || !Track || !Music) return;

	switch (Phase)
	{
	case EPhase::Move:
	{
		const int32 Target = MoveTargets.IsValidIndex(MoveIndex) ? MoveTargets[MoveIndex] : 0;

		PulseTimer -= DeltaSeconds;
		if (PulseTimer <= 0.f)
		{
			Track->PulseLane(Target, EBeatTimingResult::Good);
			PulseTimer = 0.8f;
		}

		if (Player->GetCurrentLane() == Target)
		{
			++MoveIndex;
			PulseTimer = 0.f;
			if (MoveIndex >= MoveTargets.Num())
			{
				if (Prompt) Prompt->SetPrompt(FText::FromString(TEXT("Get ready to attack")));
				Phase = EPhase::Wait;
			}
			else { ShowMovePrompt(); }
		}
		break;
	}

	case EPhase::Wait:
		WaitTimer += DeltaSeconds;
		if (WaitTimer >= PauseBeforeSong)
		{
			Player->SetAttackEnabled(true);
			Music->StartSong();
			Phase = EPhase::Attack;
		}
		break;

	case EPhase::Attack:
	{
		const float SongNow = Music->GetSongTimeSeconds();
		const float Now = SongNow + PromptLeadSeconds;

		while (Hints.IsValidIndex(HintIndex) && Now >= Hints[HintIndex].Time)
		{
			const FHint& H = Hints[HintIndex];
			if (Prompt) Prompt->SetPrompt(H.Text);
			if (H.bUnlockDiagonals)
			{
				for (int32 L = 1; L < 8; L += 2) { Track->SetLaneBlocked(L, false); }  
			}
			++HintIndex;
		}

		UpdateGuide(DeltaSeconds, SongNow);
		break;
	}
	}
}

void ACyberBeatTutorialDirector::UpdateGuide(float DeltaSeconds, float SongNow)
{
	if (!Prompt || !Player || !Track) return;

	ACyberBeatBasicEnemy* Next = nullptr;
	if (SongNow >= GuideStartSongTime - GuideLookAheadSeconds && SongNow <= GuideEndSongTime)
	{
		for (TActorIterator<ACyberBeatBasicEnemy> It(GetWorld()); It; ++It)
		{

			if (bBasicTutorial && It->RequiresAirAttack())
			{
				continue;
			}

			
			const int32 EnemyLane =((FMath::RoundToInt(It->GetLaneAngleDeg() / 45.f) % 8) + 8) % 8;

			if (bBasicTutorial && EnemyLane != 0 && EnemyLane != 4)
			{
				continue;
			}

			const float Arrival = It->GetArrivalSongTime();
			if (Arrival < GuideStartSongTime || Arrival > GuideEndSongTime) continue;
			if (Arrival < SongNow - 0.2f) continue;   
			if (!Next || Arrival < Next->GetArrivalSongTime()) { Next = *It; }
		}
	}

	if (!Next || Next->GetArrivalSongTime() - SongNow > GuideLookAheadSeconds)
	{
		if (bGuideShowing)
		{
			Prompt->SetPrompt(FText::GetEmpty());
			bGuideShowing = false;
			LastGuideMessage.Empty();
		}
		return;
	}

	const int32 Lane = ((FMath::RoundToInt(Next->GetLaneAngleDeg() / 45.f) % 8) + 8) % 8;
	const bool bAir = Next->RequiresAirAttack();
	const TCHAR* Click = bAir ? TEXT("RIGHT click") : TEXT("LEFT click");
	const TCHAR* Kind = bAir ? TEXT("flying") : TEXT("ground");

	if (Player->GetCurrentLane() == Lane)
	{
		// already in the right lane: no prompt
		if (bGuideShowing)
		{
			Prompt->SetPrompt(FText::GetEmpty());
			bGuideShowing = false;
			LastGuideMessage.Empty();
		}
		return;
	}

	const TCHAR* Together = (Lane % 2 == 1) ? TEXT(" together") : TEXT("");
	FString Msg = FString::Printf(TEXT("Press %s%s to move %s"),
		LaneKeys[Lane], Together, LaneDirs[Lane]);

	GuidePulseTimer -= DeltaSeconds;
	if (GuidePulseTimer <= 0.f)
	{
		Track->PulseLane(Lane, EBeatTimingResult::Good);
		GuidePulseTimer = 0.8f;
	}

	if (Msg != LastGuideMessage)
	{
		Prompt->SetPrompt(FText::FromString(Msg));
		LastGuideMessage = Msg;
	}
	bGuideShowing = true;
}
