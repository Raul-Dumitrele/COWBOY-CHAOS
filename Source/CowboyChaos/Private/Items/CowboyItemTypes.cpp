// CowboyChaos - Iteme (Raul)

#include "Items/CowboyItemTypes.h"
#include "Core/CowboyWorld.h"

namespace
{
	FCowboyItemDef MakeItem(FName Id, const TCHAR* Name, const TCHAR* Description, ECowboyItemKind Kind, float Power,
		const FLinearColor& Color, const TCHAR* MeshPath, float WorldSize, bool bTint = false, int32 MaxStack = 20)
	{
		FCowboyItemDef Def;
		Def.Id = Id;
		Def.Name = FText::FromString(Name);
		Def.Description = FText::FromString(Description);
		Def.Kind = Kind;
		Def.Power = Power;
		Def.Color = Color;
		Def.MeshPath = MeshPath;
		Def.WorldSize = WorldSize;
		Def.bTintMesh = bTint;
		Def.MaxStack = MaxStack;
		return Def;
	}

	TArray<FCowboyItemDef> BuildCatalog()
	{
		using namespace CowboyItems;
		const ECowboyItemKind Material = ECowboyItemKind::Material;
		TArray<FCowboyItemDef> Items;

		// ---- Materiale ----
		Items.Add(MakeItem(Wood, TEXT("Lemn"), TEXT("Scanduri vechi. Material de crafting."), Material, 0.f,
			FLinearColor(0.55f, 0.34f, 0.16f), CowboyAssets::Crate2, 45.f));
		Items.Add(MakeItem(Iron, TEXT("Fier"), TEXT("Bucati de metal ruginit. Material de crafting."), Material, 0.f,
			FLinearColor(0.62f, 0.64f, 0.68f), CowboyAssets::Can, 35.f));
		Items.Add(MakeItem(Gunpowder, TEXT("Praf de pusca"), TEXT("Un saculet de praf negru. Atentie la foc!"), Material, 0.f,
			FLinearColor(0.35f, 0.35f, 0.38f), CowboyAssets::Bag, 40.f));
		Items.Add(MakeItem(Leather, TEXT("Piele"), TEXT("Piele tabacita. Material de crafting."), Material, 0.f,
			FLinearColor(0.72f, 0.42f, 0.22f), CowboyAssets::Box, 40.f));
		Items.Add(MakeItem(Herbs, TEXT("Ierburi"), TEXT("Plante de leac din desert."), Material, 0.f,
			FLinearColor(0.25f, 0.75f, 0.22f), CowboyAssets::Sphere, 30.f, true));
		Items.Add(MakeItem(Glass, TEXT("Sticla goala"), TEXT("O sticla goala de whiskey."), Material, 0.f,
			FLinearColor(0.6f, 0.85f, 1.f), CowboyAssets::Bottle, 40.f));

		// ---- Iteme noi, craftate ----
		Items.Add(MakeItem(Bandage, TEXT("Bandaj"), TEXT("Reda 30 viata."), ECowboyItemKind::Consumable, 30.f,
			FLinearColor(0.95f, 0.95f, 0.9f), CowboyAssets::Cube, 25.f, true, 10));
		Items.Add(MakeItem(Tonic, TEXT("Tonic de viata"), TEXT("Reda 75 viata."), ECowboyItemKind::Consumable, 75.f,
			FLinearColor(0.9f, 0.15f, 0.15f), CowboyAssets::MedicineBottle, 35.f, false, 5));
		Items.Add(MakeItem(Dynamite, TEXT("Dinamita"), TEXT("Arunc-o cu G: explodeaza dupa 2 secunde (150 damage)."), ECowboyItemKind::Throwable, 150.f,
			FLinearColor(0.85f, 0.2f, 0.1f), CowboyAssets::Cylinder, 35.f, true, 5));
		Items.Add(MakeItem(Horseshoe, TEXT("Potcoava norocoasa"), TEXT("+25 viata maxima si vindecare completa."), ECowboyItemKind::Trinket, 25.f,
			FLinearColor(1.f, 0.8f, 0.25f), CowboyAssets::WagonWheel, 45.f, false, 3));

		return Items;
	}
}

const TArray<FCowboyItemDef>& FItemRegistry::GetAll()
{
	static const TArray<FCowboyItemDef> Catalog = BuildCatalog();
	return Catalog;
}

const FCowboyItemDef* FItemRegistry::Find(FName Id)
{
	return GetAll().FindByPredicate([Id](const FCowboyItemDef& Def) { return Def.Id == Id; });
}

FText FItemRegistry::GetName(FName Id)
{
	const FCowboyItemDef* Def = Find(Id);
	return Def ? Def->Name : FText::FromName(Id);
}

FText FItemRegistry::Describe(const TArray<FCowboyItemStack>& Stacks)
{
	TArray<FString> Parts;
	for (const FCowboyItemStack& Stack : Stacks)
	{
		Parts.Add(FString::Printf(TEXT("%dx %s"), Stack.Count, *GetName(Stack.Id).ToString()));
	}
	return FText::FromString(FString::Join(Parts, TEXT(" + ")));
}
