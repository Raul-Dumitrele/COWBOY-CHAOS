// CowboyChaos - Inventar (Raul)
// Meniul de inventar (tasta I): lista itemelor, cu buton "Foloseste" pentru cele utilizabile.

#pragma once

#include "CoreMinimal.h"
#include "Core/CowboyWidget.h"
#include "InventoryMenuWidget.generated.h"

class UInventoryFeature;
class UVerticalBox;

UCLASS()
class COWBOYCHAOS_API UInventoryMenuWidget : public UCowboyWidget
{
	GENERATED_BODY()

public:
	/** Leaga meniul de inventarul jucatorului si il umple. */
	void Init(UInventoryFeature* InFeature);

protected:
	virtual void BuildWidgetTree() override;
	virtual void NativeDestruct() override;

private:
	UFUNCTION()
	void Refresh();

	void AddItemRow(FName ItemId, int32 Count);

	TWeakObjectPtr<UInventoryFeature> Feature;

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> Rows;
};
