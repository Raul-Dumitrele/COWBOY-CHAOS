// CowboyChaos - Inventar (Raul)
// Inventarul jucatorului: sloturi cu stacking. Sta pe PlayerController, deci nu depinde de Blueprint-ul personajului.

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

	/** Numarul de sloturi. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cowboy|Inventar")
	int32 MaxSlots = 12;

	/** Continutul (fiecare element = un slot). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cowboy|Inventar")
	TArray<FCowboyItemStack> Slots;

	/** Anunta UI-ul ca s-a schimbat ceva. */
	UPROPERTY(BlueprintAssignable, Category = "Cowboy|Inventar")
	FOnCowboyInventoryChanged OnInventoryChanged;

	/** Adauga iteme; returneaza cate au incaput (restul raman pe jos). */
	UFUNCTION(BlueprintCallable, Category = "Cowboy|Inventar")
	int32 AddItem(FName ItemId, int32 Count = 1);

	/** Scoate iteme; nu scoate nimic daca nu sunt destule. */
	UFUNCTION(BlueprintCallable, Category = "Cowboy|Inventar")
	bool RemoveItem(FName ItemId, int32 Count = 1);

	UFUNCTION(BlueprintPure, Category = "Cowboy|Inventar")
	int32 GetCount(FName ItemId) const;

	/** True daca exista toate itemele cerute (ex: ingredientele unei retete). */
	bool HasAll(const TArray<FCowboyItemStack>& Required) const;

	/** Scoate toate itemele cerute, doar daca exista toate. */
	bool RemoveAll(const TArray<FCowboyItemStack>& Required);

	/** Totalul pe tipuri de item (pentru UI), in ordinea in care au fost luate. */
	TArray<FCowboyItemStack> GetTotals() const;

	/** Inventarul jucatorului care controleaza acest actor (personaj sau controller). */
	static UInventoryComponent* FindFor(const AActor* PlayerOrController);

private:
	void NotifyChanged();
};
