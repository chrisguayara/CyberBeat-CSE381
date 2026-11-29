#pragma once
#include "Blueprint/UserWidget.h"
#include "CyberBeatTutorialWidget.generated.h"

class UTextBlock;
class UWidget;

UCLASS()
class CYBERBEAT_API UCyberBeatTutorialWidget : public UUserWidget
{
	GENERATED_BODY()
public:
	/** bFadeOut = false keeps the text up until the next message. */
	void SetPrompt(const FText& Text, bool bFadeOut = true);

protected:
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UPROPERTY(meta = (BindWidget)) TObjectPtr<UTextBlock> PromptText;

	UPROPERTY(EditAnywhere, Category = "Prompt", meta = (ClampMin = "0.0", Units = "s"))
	float HoldSeconds = 5.f;

	
	UPROPERTY(EditAnywhere, Category = "Prompt", meta = (ClampMin = "0.05", Units = "s"))
	float FadeSeconds = 1.f;
	virtual void NativeConstruct() override;


	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UWidget> PromptBackground;

private:
	float ShownElapsed = 999.f;  
	bool bFadeEnabled = true;
	UWidget* GetFadeTarget() const;
};