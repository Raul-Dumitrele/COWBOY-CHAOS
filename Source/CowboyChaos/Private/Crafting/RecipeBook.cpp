// CowboyChaos - Crafting (Raul)

#include "Crafting/RecipeBook.h"
#include "Inventory/InventoryComponent.h"

namespace
{
	FCowboyRecipe MakeRecipe(FName Result, std::initializer_list<FCowboyItemStack> Ingredients, int32 ResultCount = 1)
	{
		FCowboyRecipe Recipe;
		Recipe.Result = Result;
		Recipe.ResultCount = ResultCount;
		Recipe.Ingredients = Ingredients;
		return Recipe;
	}
}

const TArray<FCowboyRecipe>& FRecipeBook::GetAll()
{
	using namespace CowboyItems;
	static const TArray<FCowboyRecipe> Recipes = {
		MakeRecipe(Bandage, { { Leather, 1 }, { Herbs, 1 } }),
		MakeRecipe(Tonic, { { Glass, 1 }, { Herbs, 2 } }),
		MakeRecipe(Dynamite, { { Gunpowder, 2 }, { Wood, 1 } }),
		MakeRecipe(Horseshoe, { { Iron, 2 }, { Leather, 1 } }),
	};
	return Recipes;
}

bool FRecipeBook::CanCraft(const UInventoryComponent& Inventory, const FCowboyRecipe& Recipe)
{
	return Inventory.HasAll(Recipe.Ingredients);
}

bool FRecipeBook::Craft(UInventoryComponent& Inventory, const FCowboyRecipe& Recipe)
{
	if (!Inventory.RemoveAll(Recipe.Ingredients))
	{
		return false;
	}
	const int32 Added = Inventory.AddItem(Recipe.Result, Recipe.ResultCount);
	if (Added < Recipe.ResultCount)
	{
		// Nu a incaput tot: dam inapoi ce s-a pus si ingredientele.
		if (Added > 0)
		{
			Inventory.RemoveItem(Recipe.Result, Added);
		}
		for (const FCowboyItemStack& Ingredient : Recipe.Ingredients)
		{
			Inventory.AddItem(Ingredient.Id, Ingredient.Count);
		}
		return false;
	}
	return true;
}
