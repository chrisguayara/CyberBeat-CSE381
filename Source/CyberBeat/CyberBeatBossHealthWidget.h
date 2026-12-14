#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CyberBeatBossHealthWidget.generated.h"

class UProgressBar;
class UTextBlock;

UCLASS(Abstract)
class CYBERBEAT_API UCyberBeatBossHealthWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    void SetHealth(int32 Health, int32 MaxHealth);

protected:
    virtual void NativeConstruct() override;
    virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

    UPROPERTY(meta = (BindWidget)) TObjectPtr<UProgressBar> HealthBar;
    /** Optional second bar behind HealthBar that drains slowly after a hit. */
    UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UProgressBar> TrailBar;
    UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> NameText;

    UPROPERTY(EditAnywhere, Category = "Boss") FText BossName = FText::FromString(TEXT("BOSS"));
    UPROPERTY(EditAnywhere, Category = "Boss") float TrailSpeed = 0.5f;

private:
    float Target = 1.f;
    float Trail = 1.f;
};