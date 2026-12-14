#include "CyberBeatBossHealthWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/SizeBox.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"

void UCyberBeatBossHealthWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    if (!WidgetTree || WidgetTree->RootWidget) return;

    UCanvasPanel* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("Canvas"));
    WidgetTree->RootWidget = Canvas;

    USizeBox* Frame = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("Frame"));
    Frame->SetWidthOverride(BarWidth);
    Frame->SetHeightOverride(BarHeight);

    UCanvasPanelSlot* FrameSlot = Canvas->AddChildToCanvas(Frame);
    FrameSlot->SetAnchors(FAnchors(0.5f, 0.f, 0.5f, 0.f));
    FrameSlot->SetAlignment(FVector2D(0.5f, 0.f));
    FrameSlot->SetPosition(FVector2D(0.f, TopOffset));
    FrameSlot->SetAutoSize(true);

    UOverlay* Overlay = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("Overlay"));
    Frame->AddChild(Overlay);

    // dark background
    UBorder* Back = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Back"));
    Back->SetBrushColor(BackColor);
    UOverlaySlot* BackSlot = Overlay->AddChildToOverlay(Back);
    BackSlot->SetHorizontalAlignment(HAlign_Fill);
    BackSlot->SetVerticalAlignment(VAlign_Fill);

    // a colored bar whose width we set from code
    auto MakeBar = [&](const TCHAR* Name, const FLinearColor& Color) -> USizeBox*
    {
        USizeBox* Box = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), Name);
        Box->SetWidthOverride(BarWidth);
        UBorder* Fill = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
        Fill->SetBrushColor(Color);
        Box->AddChild(Fill);
        UOverlaySlot* S = Overlay->AddChildToOverlay(Box);
        S->SetHorizontalAlignment(HAlign_Left);
        S->SetVerticalAlignment(VAlign_Fill);
        return Box;
    };
    TrailBox = MakeBar(TEXT("TrailBox"), TrailColor);   // drawn first, so it sits behind
    FillBox = MakeBar(TEXT("FillBox"), FillColor);

    NameText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("NameText"));
    NameText->SetText(BossName);
    NameText->SetJustification(ETextJustify::Center);
    NameText->SetColorAndOpacity(FSlateColor(FLinearColor::White));
    UOverlaySlot* TextSlot = Overlay->AddChildToOverlay(NameText);
    TextSlot->SetHorizontalAlignment(HAlign_Center);
    TextSlot->SetVerticalAlignment(VAlign_Center);
}

void UCyberBeatBossHealthWidget::NativeConstruct()
{
    Super::NativeConstruct();
    SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UCyberBeatBossHealthWidget::SetHealth(int32 Health, int32 MaxHealth)
{
    Target = (MaxHealth > 0) ? FMath::Clamp(static_cast<float>(Health) / MaxHealth, 0.f, 1.f) : 0.f;
    if (FillBox) { FillBox->SetWidthOverride(BarWidth * Target); }
}

void UCyberBeatBossHealthWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
    Super::NativeTick(MyGeometry, InDeltaTime);
    Trail = FMath::FInterpConstantTo(Trail, Target, InDeltaTime, TrailSpeed);
    if (TrailBox) { TrailBox->SetWidthOverride(BarWidth * Trail); }
}