// CowboyChaos - Iteme (Raul)
// Definitiile tuturor itemelor din joc: materiale culese si obiecte craftate.

#pragma once

#include "CoreMinimal.h"
#include "CowboyItemTypes.generated.h"

/** Ce fel de item este - decide ce se intampla cand il "folosesti". */
UENUM(BlueprintType)
enum class ECowboyItemKind : uint8
{
	Material,   // doar pentru crafting
	Consumable, // vindeca (Power = viata redata)
	Throwable,  // se arunca (Power = damage)
	Trinket     // bonus permanent (Power = viata maxima in plus)
};

/** Descrierea unui tip de item. */
USTRUCT(BlueprintType)
struct COWBOYCHAOS_API FCowboyItemDef
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	FName Id;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	FText Name;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	FText Description;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	ECowboyItemKind Kind = ECowboyItemKind::Material;

	/** Cate bucati incap intr-un slot de inventar. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	int32 MaxStack = 20;

	/** Efectul itemului (vezi ECowboyItemKind). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	float Power = 0.f;

	/** Culoarea folosita in UI (si pe forma de baza, daca bTintMesh). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	FLinearColor Color = FLinearColor::White;

	/** Mesh-ul afisat cand itemul sta pe jos (asset existent din proiect). */
	const TCHAR* MeshPath = nullptr;

	/** Marimea (in cm) la care este scalat mesh-ul pe jos. */
	float WorldSize = 40.f;

	/** Coloreaza mesh-ul (doar pentru formele de baza: sfera, cub, cilindru). */
	bool bTintMesh = false;

	bool IsUsable() const { return Kind != ECowboyItemKind::Material; }
};

/** O gramada de iteme de acelasi tip (un slot de inventar sau un ingredient). */
USTRUCT(BlueprintType)
struct COWBOYCHAOS_API FCowboyItemStack
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	FName Id;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	int32 Count = 0;

	FCowboyItemStack() = default;
	FCowboyItemStack(FName InId, int32 InCount) : Id(InId), Count(InCount) {}
};

/** Id-urile itemelor (folosite in cod in loc de text scris de mana). */
namespace CowboyItems
{
	// Materiale (se gasesc pe harta sau cad din inamici)
	inline const FName Wood(TEXT("Wood"));
	inline const FName Iron(TEXT("Iron"));
	inline const FName Gunpowder(TEXT("Gunpowder"));
	inline const FName Leather(TEXT("Leather"));
	inline const FName Herbs(TEXT("Herbs"));
	inline const FName Glass(TEXT("Glass"));

	// Iteme noi, obtinute prin crafting
	inline const FName Bandage(TEXT("Bandage"));
	inline const FName Tonic(TEXT("Tonic"));
	inline const FName Dynamite(TEXT("Dynamite"));
	inline const FName Horseshoe(TEXT("Horseshoe"));
}

/** Catalogul tuturor itemelor (definit in cod, deci identic pe orice calculator). */
struct COWBOYCHAOS_API FItemRegistry
{
	static const TArray<FCowboyItemDef>& GetAll();
	static const FCowboyItemDef* Find(FName Id);

	/** Numele afisat, sau Id-ul daca itemul nu exista. */
	static FText GetName(FName Id);

	/** Text de forma "2x Piele + 1x Ierburi". */
	static FText Describe(const TArray<FCowboyItemStack>& Stacks);
};
