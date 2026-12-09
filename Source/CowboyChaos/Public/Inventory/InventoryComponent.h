#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Items/CowboyItemTypes.h"
#include "InventoryComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnCowboyInventoryChanged);

UCLASS(ClassGroup = (Cowboy), meta = (BlueprintSpawnableComponent))
class COWBOYCHAOS_API UInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UInventoryComponent();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cowboy|Inventar")
	int32 MaxSlots = 12;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cowboy|Inventar")
	TArray<FCowboyItemStack> Slots;

	UPROPERTY(BlueprintAssignable, Category = "Cowboy|Inventar")
	FOnCowboyInventoryChanged OnInventoryChanged;

	UFUNCTION(BlueprintCallable, Category = "Cowboy|Inventar")
	int32 AddItem(FName ItemId, int32 Count = 1);

	UFUNCTION(BlueprintCallable, Category = "Cowboy|Inventar")
	bool RemoveItem(FName ItemId, int32 Count = 1);

	UFUNCTION(BlueprintPure, Category = "Cowboy|Inventar")
	int32 GetCount(FName ItemId) const;

	bool HasAll(const TArray<FCowboyItemStack>& Required) const;

	bool RemoveAll(const TArray<FCowboyItemStack>& Required);

	TArray<FCowboyItemStack> GetTotals() const;

	static UInventoryComponent* FindFor(const AActor* PlayerOrController);

private:
	void NotifyChanged();
};
