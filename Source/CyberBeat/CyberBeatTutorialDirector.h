#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CyberBeatTutorialDirector.generated.h"

class ACyberBeatCharacter;
class ACyberBeatTrack;
class ACyberBeatMusicManager;
class UCyberBeatTutorialWidget;
USTRUCT(BlueprintType)
struct FTutorialHintEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, meta = (ClampMin = "1")) int32 Bar = 1;
	UPROPERTY(EditAnywhere) FText Text;
	UPROPERTY(EditAnywhere) bool bUnlockDiagonals = false;
};

UCLASS()
class CYBERBEAT_API ACyberBeatTutorialDirector : public AActor
{
	GENERATED_BODY()
public:
	ACyberBeatTutorialDirector() { PrimaryActorTick.bCanEverTick = true; }
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

protected:
	UPROPERTY(EditAnywhere, Category = "Tutorial") TSubclassOf<UCyberBeatTutorialWidget> PromptClass;

	UPROPERTY(EditAnywhere, Category = "Tutorial")
	bool bBasicTutorial = false;

	
	UPROPERTY(EditAnywhere, Category = "Tutorial") TArray<FTutorialHintEntry> CustomHints;

	UPROPERTY(EditAnywhere, Category = "Tutorial") TArray<int32> MoveTargets = { 2, 4, 6, 0 };

	UPROPERTY(EditAnywhere, Category = "Tutorial", meta = (Units = "s")) float PauseBeforeSong = 1.5f;

	/** Each hint shows this many seconds before its time */
	UPROPERTY(EditAnywhere, Category = "Tutorial", meta = (Units = "s")) float PromptLeadSeconds = 1.5f;

	
	UPROPERTY(EditAnywhere, Category = "TutorialTiming", meta = (Units = "s")) float FirstBeatSeconds = 0.081f;
	UPROPERTY(EditAnywhere, Category = "TutorialTiming", meta = (Units = "s")) float SecondsPerBeat = 0.483871f;

	UPROPERTY(EditAnywhere, Category = "TutorialGuide", meta = (Units = "s")) float GuideStartSongTime = 17.f;
	UPROPERTY(EditAnywhere, Category = "TutorialGuide", meta = (Units = "s")) float GuideEndSongTime = 27.5f;
	UPROPERTY(EditAnywhere, Category = "TutorialGuide", meta = (ClampMin = "0.5", Units = "s")) float GuideLookAheadSeconds = 2.f;

private:
	struct FHint
	{
		float Time = 0.f;
		FText Text;
		bool bUnlockDiagonals = false;
	};
	TArray<FHint> Hints;

	enum class EPhase { Move, Wait, Attack };
	EPhase Phase = EPhase::Move;

	int32 MoveIndex = 0;
	int32 HintIndex = 0;
	float PulseTimer = 0.f;
	float WaitTimer = 0.f;

	bool bGuideShowing = false;
	float GuidePulseTimer = 0.f;
	FString LastGuideMessage;

	UPROPERTY() TObjectPtr<ACyberBeatCharacter> Player;
	UPROPERTY() TObjectPtr<ACyberBeatTrack> Track;
	UPROPERTY() TObjectPtr<ACyberBeatMusicManager> Music;
	UPROPERTY() TObjectPtr<UCyberBeatTutorialWidget> Prompt;

	void BuildHints();
	void AddHint(int32 Bar, const TCHAR* Text, bool bUnlockDiagonals = false);
	void ShowMovePrompt();
	void UpdateGuide(float DeltaSeconds, float SongNow);
};