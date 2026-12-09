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
