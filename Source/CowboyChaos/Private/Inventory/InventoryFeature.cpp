// CowboyChaos - Inventar (Raul)

#include "Inventory/InventoryFeature.h"
#include "Core/CowboyFeatureSubsystem.h"
#include "Core/CowboyInput.h"
#include "Core/CowboyWorld.h"
#include "Inventory/DynamiteProjectile.h"
#include "Inventory/InventoryComponent.h"
#include "Inventory/InventoryMenuWidget.h"
#include "Inventory/ItemPickup.h"
#include "Items/CowboyItemTypes.h"
#include "EngineUtils.h"
#include "EnhancedInputComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputMappingContext.h"

namespace
{
	/** Itemele puse pe harta la inceput: pozitie (X, Y) pe sol, item, cantitate. */
	struct FPickupSpot
	{
		float X;
		float Y;
		FName Item;
		int32 Count;
	};

	const FPickupSpot WorldPickupSpots[] = {
		// Langa start
		{ 6200.f, -600.f, CowboyItems::Wood, 2 },
		{ 7500.f, -1000.f, CowboyItems::Herbs, 3 },
		{ 8000.f, 800.f, CowboyItems::Leather, 2 },
		{ 8500.f, -2000.f, CowboyItems::Glass, 1 },
		// Strada principala
		{ 5500.f, 600.f, CowboyItems::Gunpowder, 1 },
		{ 4500.f, 700.f, CowboyItems::Glass, 1 },
		{ 3500.f, 900.f, CowboyItems::Iron, 2 },
		{ 2500.f, 600.f, CowboyItems::Leather, 1 },
		{ 1500.f, 800.f, CowboyItems::Herbs, 2 },
		{ 500.f, 700.f, CowboyItems::Wood, 2 },
		// Campul din sud (spre arena boss-ului)
		{ 5000.f, -2200.f, CowboyItems::Gunpowder, 2 },
		{ 3000.f, -1800.f, CowboyItems::Iron, 2 },
		{ 1000.f, -1800.f, CowboyItems::Glass, 1 },
		{ -500.f, -1600.f, CowboyItems::Herbs, 2 },
		// Marginile satului
		{ -1800.f, 1200.f, CowboyItems::Wood, 2 },
		{ 2000.f, 3000.f, CowboyItems::Leather, 1 },
		{ 4500.f, 3000.f, CowboyItems::Iron, 1 },
		{ 6800.f, 2600.f, CowboyItems::Gunpowder, 1 },
	};
}

void UInventoryFeature::StartFeature()
{
	SpawnWorldPickups();
	BindEnemyDrops();

	UCowboyFeatureSubsystem* Subsystem = GetFeatureSubsystem();
	Subsystem->AddKeyHint(FText::FromString(TEXT("I - Inventar")));
	Subsystem->AddKeyHint(FText::FromString(TEXT("Q - Vindecare rapida")));
	Subsystem->AddKeyHint(FText::FromString(TEXT("G - Arunca dinamita")));
}

void UInventoryFeature::SpawnWorldPickups()
{
	for (const FPickupSpot& Spot : WorldPickupSpots)
	{
		if (AItemPickup::Spawn(GetWorld(), Spot.Item, Spot.Count, FVector(Spot.X, Spot.Y, 0.f)))
		{
			++WorldPickups;
		}
	}
}

void UInventoryFeature::BindEnemyDrops()
{
	// Inamicii existenti (BP_EnemyAI) lasa materiale cand mor.
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		if (It->GetClass()->GetName() == CowboyAssets::EnemyClassName)
		{
			It->OnDestroyed.AddDynamic(this, &UInventoryFeature::HandleEnemyDestroyed);
		}
	}
}

void UInventoryFeature::HandleEnemyDestroyed(AActor* DestroyedActor)
{
	UWorld* World = GetWorld();
	if (!World || World->bIsTearingDown || !DestroyedActor)
	{
		return;
	}
	const FName Drop = FMath::RandBool() ? CowboyItems::Gunpowder : CowboyItems::Leather;
	if (AItemPickup::Spawn(World, Drop, 1, DestroyedActor->GetActorLocation()))
	{
		++EnemyDrops;
	}
}

void UInventoryFeature::OnPlayerPawnReady(APawn* Pawn, APlayerController* Controller)
{
	// Inventarul sta pe controller, deci supravietuieste schimbarii de personaj.
	if (!Inventory)
	{
		Inventory = NewObject<UInventoryComponent>(Controller, TEXT("CowboyInventory"));
		Inventory->RegisterComponent();
	}

	if (!InputContext)
	{
		InputContext = FCowboyInput::MakeContext(this, TEXT("IMC_Inventory"));
		ToggleAction = FCowboyInput::MakeAction(this, TEXT("IA_Inventory"), EInputActionValueType::Boolean, /*bTriggerWhenPaused*/ true);
		QuickHealAction = FCowboyInput::MakeAction(this, TEXT("IA_QuickHeal"));
		DynamiteAction = FCowboyInput::MakeAction(this, TEXT("IA_Dynamite"));
		FCowboyInput::MapKey(InputContext, ToggleAction, EKeys::I);
		FCowboyInput::MapKey(InputContext, QuickHealAction, EKeys::Q);
		FCowboyInput::MapKey(InputContext, DynamiteAction, EKeys::G);
	}
	FCowboyInput::AddContext(Controller, InputContext);

	if (InputBoundTo.Get() != Controller)
	{
		if (UEnhancedInputComponent* Input = FCowboyInput::GetInputComponent(Controller))
		{
			Input->BindAction(ToggleAction, ETriggerEvent::Started, this, &UInventoryFeature::ToggleMenu);
			Input->BindAction(QuickHealAction, ETriggerEvent::Started, this, &UInventoryFeature::QuickHeal);
			Input->BindAction(DynamiteAction, ETriggerEvent::Started, this, &UInventoryFeature::ThrowDynamite);
			InputBoundTo = Controller;
		}
	}
}

void UInventoryFeature::ToggleMenu()
{
	UCowboyFeatureSubsystem* Subsystem = GetFeatureSubsystem();
	if (Subsystem->IsMenuOpenBy(this))
	{
		Subsystem->CloseMenu(this);
		return;
	}
	if (!GetPlayerPawn() || !Inventory)
	{
		return;
	}
	if (!Menu)
	{
		Menu = CreateWidget<UInventoryMenuWidget>(GetPlayerController(), UInventoryMenuWidget::StaticClass());
		Menu->Init(this);
	}
	Subsystem->OpenMenu(this, Menu);
}

bool UInventoryFeature::UseItem(FName ItemId)
{
	const FCowboyItemDef* Def = FItemRegistry::Find(ItemId);
	APawn* Pawn = GetPlayerPawn();
	UCowboyFeatureSubsystem* Subsystem = GetFeatureSubsystem();
	if (!Def || !Pawn || !Inventory || Inventory->GetCount(ItemId) <= 0)
	{
		return false;
	}

	switch (Def->Kind)
	{
	case ECowboyItemKind::Consumable:
	{
		const float Healed = Subsystem->HealPlayer(Def->Power);
		if (Healed <= 0.f)
		{
			Subsystem->ShowMessage(FText::FromString(TEXT("Ai deja viata plina.")), 2.f);
			return false;
		}
		Subsystem->ShowMessage(FText::FromString(FString::Printf(TEXT("+%.0f viata"), Healed)), 2.f, FLinearColor(0.4f, 1.f, 0.4f));
		break;
	}
	case ECowboyItemKind::Trinket:
		Subsystem->SetPlayerMaxHealth(Subsystem->GetPlayerMaxHealth() + Def->Power);
		Subsystem->HealPlayer(Subsystem->GetPlayerMaxHealth());
		Subsystem->ShowMessage(FText::FromString(FString::Printf(TEXT("Noroc! Viata maxima: %.0f"), Subsystem->GetPlayerMaxHealth())),
			3.f, FLinearColor(1.f, 0.85f, 0.3f));
		break;
	case ECowboyItemKind::Throwable:
		if (Subsystem->IsMenuOpenBy(this))
		{
			Subsystem->CloseMenu(this); // aruncam doar cu jocul pornit
		}
		if (!ADynamiteProjectile::Throw(Pawn))
		{
			return false;
		}
		Subsystem->ShowMessage(FText::FromString(TEXT("Dinamita aruncata!")), 1.5f, FLinearColor(1.f, 0.5f, 0.2f));
		break;
	default:
		return false; // materialele nu se folosesc direct
	}

	Inventory->RemoveItem(ItemId, 1);
	return true;
}

void UInventoryFeature::QuickHeal()
{
	if (!Inventory || GetFeatureSubsystem()->IsMenuOpen())
	{
		return;
	}
	// Folosim intai itemul mai slab, ca tonicul sa ramana pentru situatii grele.
	for (const FName ItemId : { CowboyItems::Bandage, CowboyItems::Tonic })
	{
		if (Inventory->GetCount(ItemId) > 0)
		{
			UseItem(ItemId);
			return;
		}
	}
	GetFeatureSubsystem()->ShowMessage(FText::FromString(TEXT("Nu ai bandaje sau tonic. Craftează-le cu C!")), 2.5f, FLinearColor(1.f, 0.6f, 0.4f));
}

void UInventoryFeature::ThrowDynamite()
{
	if (!Inventory || GetFeatureSubsystem()->IsMenuOpen())
	{
		return;
	}
	if (Inventory->GetCount(CowboyItems::Dynamite) <= 0)
	{
		GetFeatureSubsystem()->ShowMessage(FText::FromString(TEXT("Nu ai dinamita. Craftează: 2x Praf de pusca + 1x Lemn")), 2.5f, FLinearColor(1.f, 0.6f, 0.4f));
		return;
	}
	UseItem(CowboyItems::Dynamite);
}

void UInventoryFeature::AppendSelfTestReport(TArray<FString>& OutLines) const
{
	OutLines.Add(FString::Printf(TEXT("Iteme in catalog: %d, pickup-uri puse pe harta: %d, drop-uri din inamici: %d"),
		FItemRegistry::GetAll().Num(), WorldPickups, EnemyDrops));
	OutLines.Add(FString::Printf(TEXT("Inventar pe controller: %s"), Inventory ? TEXT("da") : TEXT("NU")));

	// Test functional pe un inventar temporar (nu atinge jocul).
	UInventoryComponent* Test = NewObject<UInventoryComponent>(GetTransientPackage());
	Test->MaxSlots = 2;
	const int32 AddedWood = Test->AddItem(CowboyItems::Wood, 25);        // 20 + 5 -> 2 sloturi
	const int32 AddedIron = Test->AddItem(CowboyItems::Iron, 1);         // nu mai e loc
	const bool bRemoved = Test->RemoveItem(CowboyItems::Wood, 6);         // ramane 19, un slot
	const int32 AddedIronAfter = Test->AddItem(CowboyItems::Iron, 1);    // acum incape
	const bool bTooMany = Test->RemoveItem(CowboyItems::Iron, 5);         // refuzat
	const bool bPass = AddedWood == 25 && AddedIron == 0 && bRemoved && Test->GetCount(CowboyItems::Wood) == 19
		&& AddedIronAfter == 1 && !bTooMany && Test->Slots.Num() == 2;
	OutLines.Add(FString::Printf(TEXT("Test stacking/sloturi: %s (lemn=%d, fier=%d, sloturi=%d)"),
		bPass ? TEXT("OK") : TEXT("ESUAT"), Test->GetCount(CowboyItems::Wood), Test->GetCount(CowboyItems::Iron), Test->Slots.Num()));
}
