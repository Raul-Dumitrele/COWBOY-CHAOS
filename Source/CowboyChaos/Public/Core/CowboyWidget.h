#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/Button.h"
#include "Components/SizeBox.h"
#include "CowboyWidget.generated.h"

class UBorder;
class UCanvasPanel;
class UCanvasPanelSlot;
class UProgressBar;
class UTextBlock;
class UVerticalBox;
class UWidget;

UCLASS()
class COWBOYCHAOS_API UCowboyButton : public UButton
{
	GENERATED_BODY()

public:
	UCowboyButton();

	FSimpleDelegate OnPressed;

private:
	UFUNCTION()
	void HandleClicked();
};

UCLASS(Abstract)
class COWBOYCHAOS_API UCowboyWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;
	virtual TSharedRef<SWidget> RebuildWidget() override;

	virtual void BuildWidgetTree() {}

	UTextBlock* MakeText(const FText& Text, int32 FontSize, const FLinearColor& Color = FLinearColor::White, bool bBold = false);
	UProgressBar* MakeBar(const FLinearColor& FillColor);
	UBorder* MakePanel(const FLinearColor& Background, const FMargin& InPadding = FMargin(16.f));
	UCowboyButton* MakeButton(const FText& Label, int32 FontSize = 22);
	USizeBox* WrapInSize(UWidget* Content, float Width, float Height);

	UVerticalBox* MakeMenuFrame(const FText& Title, float Width = 620.f);

	void AddToList(UVerticalBox* List, UWidget* Widget, float VerticalPadding = 4.f);

	UCanvasPanelSlot* PlaceOnCanvas(UWidget* Widget, const FAnchors& Anchors, const FVector2D& Alignment,
		const FVector2D& Position, const FVector2D& Size = FVector2D::ZeroVector);

	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> RootCanvas;

private:
	void EnsureWidgetTree();
};
