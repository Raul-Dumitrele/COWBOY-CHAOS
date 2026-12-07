// CowboyChaos - Crafting (Raul)
// Retetele de crafting: ce ingrediente dai si ce item primesti.

#pragma once

#include "CoreMinimal.h"
#include "Items/CowboyItemTypes.h"
#include "RecipeBook.generated.h"

class UInventoryComponent;

USTRUCT(BlueprintType)
struct COWBOYCHAOS_API FCowboyRecipe
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crafting")
	FName Result;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crafting")
	int32 ResultCount = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crafting")
	TArray<FCowboyItemStack> Ingredients;
};

struct COWBOYCHAOS_API FRecipeBook
{
	static const TArray<FCowboyRecipe>& GetAll();

	/** Ai ingredientele? */
	static bool CanCraft(const UInventoryComponent& Inventory, const FCowboyRecipe& Recipe);

	/**
	 * Consuma ingredientele si adauga rezultatul. Daca rezultatul nu incape,
	 * ingredientele sunt puse inapoi si se returneaza false.
	 */
	static bool Craft(UInventoryComponent& Inventory, const FCowboyRecipe& Recipe);
};
