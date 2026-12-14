#include "CyberBeatBossHealthWidget.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"

void UCyberBeatBossHealthWidget::NativeConstruct()
{
    Super::NativeConstruct();
    if (NameText) { NameText->SetText(BossName); }
    HealthBar->SetPercent(1.f);
    if (TrailBar) { TrailBar->SetPercent(1.f); }
}

void UCyberBeatBossHealthWidget::SetHealth(int32 Health, int32 MaxHealth)
{
    Target = (MaxHealth > 0) ? FMath::Clamp(static_cast<float>(Health) / MaxHealth, 0.f, 1.f) : 0.f;
    HealthBar->SetPercent(Target);
}

void UCyberBeatBossHealthWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
    Super::NativeTick(MyGeometry, InDeltaTime);
    if (TrailBar)
    {
        Trail = FMath::FInterpConstantTo(Trail, Target, InDeltaTime, TrailSpeed);
        TrailBar->SetPercent(Trail);
    }
}