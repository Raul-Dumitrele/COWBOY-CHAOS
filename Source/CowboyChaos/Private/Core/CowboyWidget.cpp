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
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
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

UCowboyButton::UCowboyButton()
{
	OnClicked.AddDynamic(this, &UCowboyButton::HandleClicked);
}

void UCowboyButton::HandleClicked()
{
	OnPressed.ExecuteIfBound();
}

UVerticalBox* UCowboyWidget::MakeMenuFrame(const FText& Title, float Width)
{
	UBorder* Panel = MakePanel(FLinearColor(0.10f, 0.06f, 0.03f, 0.94f), FMargin(28.f, 20.f));
	UVerticalBox* List = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	UTextBlock* Header = MakeText(Title, 34, FLinearColor(1.f, 0.78f, 0.32f), true);
	Header->SetJustification(ETextJustify::Center);
	AddToList(List, Header, 8.f);
	Panel->SetContent(List);
	PlaceOnCanvas(WrapInSize(Panel, Width, 0.f), FAnchors(0.5f, 0.5f), FVector2D(0.5f, 0.5f), FVector2D::ZeroVector);
	return List;
}

void UCowboyWidget::AddToList(UVerticalBox* List, UWidget* Widget, float VerticalPadding)
{
	if (UVerticalBoxSlot* ListSlot = List ? List->AddChildToVerticalBox(Widget) : nullptr)
	{
		ListSlot->SetPadding(FMargin(0.f, VerticalPadding));
		ListSlot->SetHorizontalAlignment(HAlign_Fill);
	}
}

UCowboyButton* UCowboyWidget::MakeButton(const FText& Label, int32 FontSize)
{
	UCowboyButton* Button = WidgetTree->ConstructWidget<UCowboyButton>(UCowboyButton::StaticClass());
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
