// CowboyChaos - Crafting (Raul)

#include "Crafting/CraftingFeature.h"
#include "Core/CowboyFeatureSubsystem.h"
#include "Core/CowboyInput.h"
#include "Core/CowboyWorld.h"
#include "Crafting/RecipeBook.h"
#include "Inventory/InventoryComponent.h"
#include "Inventory/InventoryFeature.h"
#include "Items/CowboyItemTypes.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "EnhancedInputComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputMappingContext.h"

// ======================= Meniu =======================

void UCraftingMenuWidget::BuildWidgetTree()
{
	UVerticalBox* Frame = MakeMenuFrame(FText::FromString(TEXT("CRAFTING")), 720.f);
	AddToList(Frame, MakeText(FText::FromString(TEXT("Combina materialele gasite pe harta in iteme noi.")), 16,
		FLinearColor(0.9f, 0.85f, 0.75f)), 2.f);

	Rows = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("Rows"));
	AddToList(Frame, Rows, 6.f);

	UCowboyButton* Close = MakeButton(FText::FromString(TEXT("Inchide (C)")));
	Close->OnPressed.BindWeakLambda(this, [this]()
	{
		if (Feature.IsValid())
		{
			Feature->ToggleMenu();
		}
	});
	AddToList(Frame, Close, 6.f);
}

void UCraftingMenuWidget::Init(UCraftingFeature* InFeature)
{
	Feature = InFeature;
	if (UInventoryComponent* Inventory = InFeature ? InFeature->GetInventory() : nullptr)
	{
		Inventory->OnInventoryChanged.AddUniqueDynamic(this, &UCraftingMenuWidget::Refresh);
	}
	Refresh();
}

void UCraftingMenuWidget::NativeDestruct()
{
	if (UInventoryComponent* Inventory = Feature.IsValid() ? Feature->GetInventory() : nullptr)
	{
		Inventory->OnInventoryChanged.RemoveDynamic(this, &UCraftingMenuWidget::Refresh);
	}
	Super::NativeDestruct();
}

void UCraftingMenuWidget::Refresh()
{
	const UInventoryComponent* Inventory = Feature.IsValid() ? Feature->GetInventory() : nullptr;
	if (!Rows || !Inventory)
	{
		return;
	}
	Rows->ClearChildren();
	const TArray<FCowboyRecipe>& Recipes = FRecipeBook::GetAll();
	for (int32 Index = 0; Index < Recipes.Num(); ++Index)
	{
		AddRecipeRow(Index, Recipes[Index], *Inventory);
	}
}

void UCraftingMenuWidget::AddRecipeRow(int32 RecipeIndex, const FCowboyRecipe& Recipe, const UInventoryComponent& Inventory)
{
	const FCowboyItemDef* Result = FItemRegistry::Find(Recipe.Result);
	if (!Result)
	{
		return;
	}
	const bool bCanCraft = FRecipeBook::CanCraft(Inventory, Recipe);

	UBorder* Card = MakePanel(FLinearColor(0.f, 0.f, 0.f, 0.3f), FMargin(10.f, 6.f));
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());

	if (UHorizontalBoxSlot* SwatchSlot = Row->AddChildToHorizontalBox(WrapInSize(MakePanel(Result->Color, FMargin(0.f)), 26.f, 26.f)))
	{
		SwatchSlot->SetVerticalAlignment(VAlign_Center);
		SwatchSlot->SetPadding(FMargin(0.f, 0.f, 12.f, 0.f));
	}

	UVerticalBox* Texts = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Texts->AddChildToVerticalBox(MakeText(FText::FromString(FString::Printf(TEXT("%s  (ai %d)"), *Result->Name.ToString(),
		Inventory.GetCount(Recipe.Result))), 20, FLinearColor::White, true));
	Texts->AddChildToVerticalBox(MakeText(Result->Description, 14, FLinearColor(0.85f, 0.8f, 0.7f)));

	// Fiecare ingredient: verde daca il ai, rosu daca lipseste.
	UHorizontalBox* Needs = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	for (const FCowboyItemStack& Ingredient : Recipe.Ingredients)
	{
		const int32 Have = Inventory.GetCount(Ingredient.Id);
		const FLinearColor Color = Have >= Ingredient.Count ? FLinearColor(0.45f, 1.f, 0.45f) : FLinearColor(1.f, 0.4f, 0.35f);
		if (UHorizontalBoxSlot* NeedSlot = Needs->AddChildToHorizontalBox(MakeText(FText::FromString(FString::Printf(TEXT("%s %d/%d"),
			*FItemRegistry::GetName(Ingredient.Id).ToString(), Have, Ingredient.Count)), 15, Color, true)))
		{
			NeedSlot->SetPadding(FMargin(0.f, 0.f, 16.f, 0.f));
		}
	}
	Texts->AddChildToVerticalBox(Needs);
	if (UHorizontalBoxSlot* TextSlot = Row->AddChildToHorizontalBox(Texts))
	{
		TextSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}

	UCowboyButton* Craft = MakeButton(FText::FromString(TEXT("Crafteaza")), 16);
	Craft->SetIsEnabled(bCanCraft);
	Craft->OnPressed.BindWeakLambda(this, [this, RecipeIndex]()
	{
		if (Feature.IsValid())
		{
			Feature->CraftRecipe(RecipeIndex);
		}
	});
	if (UHorizontalBoxSlot* CraftSlot = Row->AddChildToHorizontalBox(WrapInSize(Craft, 140.f, 0.f)))
	{
		CraftSlot->SetVerticalAlignment(VAlign_Center);
	}

	Card->SetContent(Row);
	AddToList(Rows, Card, 4.f);
}

// ======================= Sistem =======================

void UCraftingFeature::StartFeature()
{
	GetFeatureSubsystem()->AddKeyHint(FText::FromString(TEXT("C - Crafting")));
}

void UCraftingFeature::OnPlayerPawnReady(APawn* Pawn, APlayerController* Controller)
{
	if (!InputContext)
	{
		InputContext = FCowboyInput::MakeContext(this, TEXT("IMC_Crafting"));
		ToggleAction = FCowboyInput::MakeAction(this, TEXT("IA_Crafting"), EInputActionValueType::Boolean, /*bTriggerWhenPaused*/ true);
		FCowboyInput::MapKey(InputContext, ToggleAction, EKeys::C);
	}
	FCowboyInput::AddContext(Controller, InputContext);

	if (InputBoundTo.Get() != Controller)
	{
		if (UEnhancedInputComponent* Input = FCowboyInput::GetInputComponent(Controller))
		{
			Input->BindAction(ToggleAction, ETriggerEvent::Started, this, &UCraftingFeature::ToggleMenu);
			InputBoundTo = Controller;
		}
	}
}

UInventoryComponent* UCraftingFeature::GetInventory() const
{
	const UInventoryFeature* InventoryFeature = GetFeatureSubsystem()->GetFeature<UInventoryFeature>();
	return InventoryFeature ? InventoryFeature->GetInventory() : nullptr;
}

void UCraftingFeature::ToggleMenu()
{
	UCowboyFeatureSubsystem* Subsystem = GetFeatureSubsystem();
	if (Subsystem->IsMenuOpenBy(this))
	{
		Subsystem->CloseMenu(this);
		return;
	}
	if (!GetPlayerPawn() || !GetInventory())
	{
		return;
	}
	if (!Menu)
	{
		Menu = CreateWidget<UCraftingMenuWidget>(GetPlayerController(), UCraftingMenuWidget::StaticClass());
		Menu->Init(this);
	}
	Subsystem->OpenMenu(this, Menu);
}

bool UCraftingFeature::CraftRecipe(int32 RecipeIndex)
{
	const TArray<FCowboyRecipe>& Recipes = FRecipeBook::GetAll();
	UInventoryComponent* Inventory = GetInventory();
	if (!Inventory || !Recipes.IsValidIndex(RecipeIndex))
	{
		return false;
	}
	const FCowboyRecipe& Recipe = Recipes[RecipeIndex];
	UCowboyFeatureSubsystem* Subsystem = GetFeatureSubsystem();
	if (!FRecipeBook::Craft(*Inventory, Recipe))
	{
		Subsystem->ShowMessage(FText::FromString(TEXT("Nu poti crafta: lipsesc ingrediente sau inventarul e plin.")), 2.5f, FLinearColor(1.f, 0.4f, 0.3f));
		return false;
	}
	++CraftedCount;
	Subsystem->ShowMessage(FText::FromString(FString::Printf(TEXT("Ai craftat: %s!"), *FItemRegistry::GetName(Recipe.Result).ToString())),
		2.5f, FLinearColor(0.5f, 1.f, 0.5f));
	if (APawn* Pawn = GetPlayerPawn())
	{
		FCowboyWorld::SpawnEffect(GetWorld(), CowboyAssets::FxSparks, Pawn->GetActorLocation(), 0.5f);
	}
	return true;
}

void UCraftingFeature::AppendSelfTestReport(TArray<FString>& OutLines) const
{
	OutLines.Add(FString::Printf(TEXT("Retete: %d, legat la inventar: %s"), FRecipeBook::GetAll().Num(), GetInventory() ? TEXT("da") : TEXT("NU")));

	// Test functional: craftam fiecare reteta pe un inventar temporar.
	int32 Passed = 0;
	for (const FCowboyRecipe& Recipe : FRecipeBook::GetAll())
	{
		UInventoryComponent* Test = NewObject<UInventoryComponent>(GetTransientPackage());
		const bool bEmptyFails = !FRecipeBook::Craft(*Test, Recipe);
		for (const FCowboyItemStack& Ingredient : Recipe.Ingredients)
		{
			Test->AddItem(Ingredient.Id, Ingredient.Count);
		}
		const bool bCrafted = FRecipeBook::Craft(*Test, Recipe);
		bool bIngredientsGone = true;
		for (const FCowboyItemStack& Ingredient : Recipe.Ingredients)
		{
			bIngredientsGone &= Test->GetCount(Ingredient.Id) == 0;
		}
		const bool bOk = bEmptyFails && bCrafted && bIngredientsGone && Test->GetCount(Recipe.Result) == Recipe.ResultCount;
		Passed += bOk ? 1 : 0;
		OutLines.Add(FString::Printf(TEXT("  %s = %s : %s"), *FItemRegistry::GetName(Recipe.Result).ToString(),
			*FItemRegistry::Describe(Recipe.Ingredients).ToString(), bOk ? TEXT("OK") : TEXT("ESUAT")));
	}
	OutLines.Add(FString::Printf(TEXT("Test crafting: %d/%d OK"), Passed, FRecipeBook::GetAll().Num()));
}
