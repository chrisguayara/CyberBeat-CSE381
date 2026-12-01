#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "CyberBeatLevelConfig.generated.h"

UCLASS(BlueprintType)
class CYBERBEAT_API UCyberBeatLevelConfig : public UDataAsset
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Level")
    FText LevelTitle;

    /** Lanes the player can use. 0=W 1=W+D 2=D 3=S+D 4=S 5=S+A 6=A 7=W+A. Empty = all eight. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lanes")
    TArray<int32> ActiveLanes;

    /** The second attack. When false, no flying enemies spawn. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Abilities")
    bool bAirAttackUnlocked = true;

    // Spawner tuning. When a config is assigned, these override the spawner actor's own values.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawning", meta = (ClampMin = "1"))
    int32 BeatStride = 1;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawning", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float FlyingChance = 0.3f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawning", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float SwitchingChance = 0.2f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawning", meta = (ClampMin = "0"))
    int32 MaxPowerups = 4;

    bool IsLaneActive(int32 Lane) const { return ActiveLanes.Num() == 0 || ActiveLanes.Contains(Lane); }
};