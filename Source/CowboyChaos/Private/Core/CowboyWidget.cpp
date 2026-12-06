// CowboyChaos - Core (comun echipei)

#include "Core/CowboyWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/ProgressBar.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Styling/CoreStyle.h"

void UCowboyWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	EnsureWidgetTree();
}

TSharedRef<SWidget> UCowboyWidget::RebuildWidget()
{
	// Pentru widget-uri create fara PlayerContext, NativeOnInitialized nu ruleaza - construim aici.
	EnsureWidgetTree();
	return Super::RebuildWidget();
}

void UCowboyWidget::EnsureWidgetTree()
{
	if (RootCanvas || !WidgetTree)
	{
		return;
	}
	RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("RootCanvas"));
	WidgetTree->RootWidget = RootCanvas;
	BuildWidgetTree();
}

UTextBlock* UCowboyWidget::MakeText(const FText& Text, int32 FontSize, const FLinearColor& Color, bool bBold)
{
	UTextBlock* Block = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Block->SetText(Text);
	Block->SetFont(FCoreStyle::GetDefaultFontStyle(bBold ? "Bold" : "Regular", FontSize));
	Block->SetColorAndOpacity(FSlateColor(Color));
	Block->SetShadowOffset(FVector2D(1.5f, 1.5f));
	Block->SetShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.85f));
	return Block;
}

UProgressBar* UCowboyWidget::MakeBar(const FLinearColor& FillColor)
{
	UProgressBar* Bar = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass());
	Bar->SetFillColorAndOpacity(FillColor);
	Bar->SetPercent(1.f);
	return Bar;
}

UBorder* UCowboyWidget::MakePanel(const FLinearColor& Background, const FMargin& InPadding)
{
	UBorder* Panel = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Panel->SetBrushColor(Background);
	Panel->SetPadding(InPadding);
	return Panel;
}

UButton* UCowboyWidget::MakeButton(const FText& Label, int32 FontSize)
{
	UButton* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	Button->SetBackgroundColor(FLinearColor(0.55f, 0.33f, 0.15f, 1.f)); // maro "western"
	UTextBlock* Text = MakeText(Label, FontSize, FLinearColor::White, true);
	Text->SetJustification(ETextJustify::Center);
	Button->AddChild(Text);
	return Button;
}

USizeBox* UCowboyWidget::WrapInSize(UWidget* Content, float Width, float Height)
{
	USizeBox* Box = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	if (Width > 0.f)
	{
		Box->SetWidthOverride(Width);
	}
	if (Height > 0.f)
	{
		Box->SetHeightOverride(Height);
	}
	Box->AddChild(Content);
	return Box;
}

UCanvasPanelSlot* UCowboyWidget::PlaceOnCanvas(UWidget* Widget, const FAnchors& Anchors, const FVector2D& Alignment,
	const FVector2D& Position, const FVector2D& Size)
{
	UCanvasPanelSlot* PanelSlot = RootCanvas->AddChildToCanvas(Widget);
	PanelSlot->SetAnchors(Anchors);
	PanelSlot->SetAlignment(Alignment);
	PanelSlot->SetPosition(Position);
	if (Size.IsZero())
	{
		PanelSlot->SetAutoSize(true);
	}
	else
	{
		PanelSlot->SetSize(Size);
	}
	return PanelSlot;
}
