// CowboyChaos - Core (comun echipei)
// Clasa de baza pentru widget-urile construite integral din C++ (fara asset .uasset).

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

/**
 * Buton cu un callback C++ simplu (OnPressed), ca sa putem lega direct o functie
 * sau o lambda cu parametri (ex: ce item sa foloseasca), fara UFUNCTION pentru fiecare buton.
 */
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

/**
 * Widget al carui arbore este creat din cod.
 * Subclasele suprascriu BuildWidgetTree() si adauga elemente pe RootCanvas
 * folosind helper-ele de mai jos (text, bara, panou, buton).
 */
UCLASS(Abstract)
class COWBOYCHAOS_API UCowboyWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;
	virtual TSharedRef<SWidget> RebuildWidget() override;

	/** Aici se construieste continutul widget-ului (apelat o singura data). */
	virtual void BuildWidgetTree() {}

	// ---------- Helper-e de constructie ----------

	UTextBlock* MakeText(const FText& Text, int32 FontSize, const FLinearColor& Color = FLinearColor::White, bool bBold = false);
	UProgressBar* MakeBar(const FLinearColor& FillColor);
	UBorder* MakePanel(const FLinearColor& Background, const FMargin& InPadding = FMargin(16.f));
	UCowboyButton* MakeButton(const FText& Label, int32 FontSize = 22);
	USizeBox* WrapInSize(UWidget* Content, float Width, float Height);

	/**
	 * Cadru standard de meniu: panou maro in centrul ecranului, cu titlu.
	 * Returneaza lista verticala in care se adauga continutul.
	 */
	UVerticalBox* MakeMenuFrame(const FText& Title, float Width = 620.f);

	/** Adauga un element intr-o lista verticala, cu spatiu in jur. */
	void AddToList(UVerticalBox* List, UWidget* Widget, float VerticalPadding = 4.f);

	/**
	 * Pune un element pe panza principala.
	 * Anchors/Alignment: (0,0) stanga-sus ... (1,1) dreapta-jos. Size zero = dimensiune automata.
	 */
	UCanvasPanelSlot* PlaceOnCanvas(UWidget* Widget, const FAnchors& Anchors, const FVector2D& Alignment,
		const FVector2D& Position, const FVector2D& Size = FVector2D::ZeroVector);

	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> RootCanvas;

private:
	void EnsureWidgetTree();
};
