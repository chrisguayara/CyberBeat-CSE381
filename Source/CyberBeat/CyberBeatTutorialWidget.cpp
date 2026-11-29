#include "CyberBeatTutorialWidget.h"
#include "Components/TextBlock.h"
#include "Components/Widget.h"



UWidget* UCyberBeatTutorialWidget::GetFadeTarget() const
{
	return PromptBackground ? PromptBackground.Get() : static_cast<UWidget*>(PromptText.Get());
}

void UCyberBeatTutorialWidget::NativeConstruct()
{
	Super::NativeConstruct();
	GetFadeTarget()->SetVisibility(ESlateVisibility::Collapsed);   // nothing to show yet
}

void UCyberBeatTutorialWidget::SetPrompt(const FText& Text, bool bFadeOut)
{
	PromptText->SetText(Text);

	UWidget* Target = GetFadeTarget();
	Target->SetRenderOpacity(1.f);
	Target->SetVisibility(Text.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);

	ShownElapsed = 0.f;
	bFadeEnabled = bFadeOut;
}

void UCyberBeatTutorialWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (!bFadeEnabled) return;

	ShownElapsed += InDeltaTime;
	const float Alpha = 1.f - FMath::Clamp((ShownElapsed - HoldSeconds) / FMath::Max(FadeSeconds, 0.05f), 0.f, 1.f);
	GetFadeTarget()->SetRenderOpacity(Alpha);
}

