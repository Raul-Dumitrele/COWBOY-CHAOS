#pragma once

#include "CoreMinimal.h"
#include "CowboyItemTypes.generated.h"

UENUM(BlueprintType)
enum class ECowboyItemKind : uint8
{
	Material,
	Consumable,
	Throwable,
	Trinket
};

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

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	int32 MaxStack = 20;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	float Power = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	FLinearColor Color = FLinearColor::White;

	const TCHAR* MeshPath = nullptr;

	float WorldSize = 40.f;

	bool bTintMesh = false;

	bool IsUsable() const { return Kind != ECowboyItemKind::Material; }
};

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

namespace CowboyItems
{
	inline const FName Wood(TEXT("Wood"));
	inline const FName Iron(TEXT("Iron"));
	inline const FName Gunpowder(TEXT("Gunpowder"));
	inline const FName Leather(TEXT("Leather"));
	inline const FName Herbs(TEXT("Herbs"));
	inline const FName Glass(TEXT("Glass"));

	inline const FName Bandage(TEXT("Bandage"));
	inline const FName Tonic(TEXT("Tonic"));
	inline const FName Dynamite(TEXT("Dynamite"));
	inline const FName Horseshoe(TEXT("Horseshoe"));
}

struct COWBOYCHAOS_API FItemRegistry
{
	static const TArray<FCowboyItemDef>& GetAll();
	static const FCowboyItemDef* Find(FName Id);

	static FText GetName(FName Id);

	static FText Describe(const TArray<FCowboyItemStack>& Stacks);
};
