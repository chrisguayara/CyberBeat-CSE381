#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CyberBeatBossHealthWidget.generated.h"

class USizeBox;
class UTextBlock;

/** Builds its own layout in code. No Widget Blueprint is needed. */
UCLASS()
class CYBERBEAT_API UCyberBeatBossHealthWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    void SetHealth(int32 Health, int32 MaxHealth);

protected:
    virtual void NativeOnInitialized() override;
    virtual void NativeConstruct() override;
    virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

    UPROPERTY(EditAnywhere, Category = "Boss") FText BossName = FText::FromString(TEXT("BOSS"));
    UPROPERTY(EditAnywhere, Category = "Boss") float TrailSpeed = 0.5f;
    UPROPERTY(EditAnywhere, Category = "Boss|Layout") float BarWidth = 760.f;
    UPROPERTY(EditAnywhere, Category = "Boss|Layout") float BarHeight = 34.f;
    UPROPERTY(EditAnywhere, Category = "Boss|Layout") float TopOffset = 36.f;
    UPROPERTY(EditAnywhere, Category = "Boss|Layout") FLinearColor BackColor = FLinearColor(0.f, 0.f, 0.f, 0.7f);
    UPROPERTY(EditAnywhere, Category = "Boss|Layout") FLinearColor TrailColor = FLinearColor(1.f, 0.85f, 0.2f, 1.f);
    UPROPERTY(EditAnywhere, Category = "Boss|Layout") FLinearColor FillColor = FLinearColor(1.f, 0.1f, 0.2f, 1.f);

private:
    UPROPERTY() TObjectPtr<USizeBox> FillBox;
    UPROPERTY() TObjectPtr<USizeBox> TrailBox;
    UPROPERTY() TObjectPtr<UTextBlock> NameText;

    float Target = 1.f;
    float Trail = 1.f;
};