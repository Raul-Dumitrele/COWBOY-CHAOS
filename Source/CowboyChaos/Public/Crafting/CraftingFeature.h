// CowboyChaos - Crafting (Raul)
// Tasta C deschide meniul de crafting: combini materiale culese in iteme noi.

#pragma once

#include "CoreMinimal.h"
#include "Core/CowboyFeature.h"
#include "Core/CowboyWidget.h"
#include "CraftingFeature.generated.h"

class UCraftingFeature;
class UInputAction;
class UInputMappingContext;
class UInventoryComponent;
class UVerticalBox;
struct FCowboyRecipe;

/** Meniul de crafting: o linie pentru fiecare reteta. */
UCLASS()
class COWBOYCHAOS_API UCraftingMenuWidget : public UCowboyWidget
{
	GENERATED_BODY()

public:
	void Init(UCraftingFeature* InFeature);

protected:
	virtual void BuildWidgetTree() override;
	virtual void NativeDestruct() override;

private:
	UFUNCTION()
	void Refresh();

	void AddRecipeRow(int32 RecipeIndex, const FCowboyRecipe& Recipe, const UInventoryComponent& Inventory);

	TWeakObjectPtr<UCraftingFeature> Feature;

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> Rows;
};

UCLASS()
class COWBOYCHAOS_API UCraftingFeature : public UCowboyFeature
{
	GENERATED_BODY()

public:
	virtual int32 GetStartOrder() const override { return 20; } // dupa inventar
	virtual void StartFeature() override;
	virtual void OnPlayerPawnReady(APawn* Pawn, APlayerController* Controller) override;
	virtual void AppendSelfTestReport(TArray<FString>& OutLines) const override;

	/** Inventarul jucatorului (de la sistemul de inventar). */
	UInventoryComponent* GetInventory() const;

	/** Craftează reteta cu indexul dat; afiseaza mesajul potrivit. */
	bool CraftRecipe(int32 RecipeIndex);

	void ToggleMenu();

private:
	UPROPERTY()
	TObjectPtr<UCraftingMenuWidget> Menu;

	UPROPERTY()
	TObjectPtr<UInputMappingContext> InputContext;

	UPROPERTY()
	TObjectPtr<UInputAction> ToggleAction;

	TWeakObjectPtr<APlayerController> InputBoundTo;
	int32 CraftedCount = 0;
};
