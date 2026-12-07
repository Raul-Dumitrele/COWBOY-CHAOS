// CowboyChaos - Inventar (Raul)

#include "Inventory/InventoryComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"

UInventoryComponent::UInventoryComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

int32 UInventoryComponent::AddItem(FName ItemId, int32 Count)
{
	const FCowboyItemDef* Def = FItemRegistry::Find(ItemId);
	if (!Def || Count <= 0)
	{
		return 0;
	}

	int32 Remaining = Count;
	// 1) Completam sloturile existente cu acelasi item.
	for (FCowboyItemStack& Slot : Slots)
	{
		if (Slot.Id == ItemId && Slot.Count < Def->MaxStack)
		{
			const int32 Moved = FMath::Min(Remaining, Def->MaxStack - Slot.Count);
			Slot.Count += Moved;
			Remaining -= Moved;
			if (Remaining == 0)
			{
				break;
			}
		}
	}
	// 2) Deschidem sloturi noi cat timp mai e loc.
	while (Remaining > 0 && Slots.Num() < MaxSlots)
	{
		const int32 Moved = FMath::Min(Remaining, Def->MaxStack);
		Slots.Emplace(ItemId, Moved);
		Remaining -= Moved;
	}

	const int32 Added = Count - Remaining;
	if (Added > 0)
	{
		NotifyChanged();
	}
	return Added;
}

bool UInventoryComponent::RemoveItem(FName ItemId, int32 Count)
{
	if (Count <= 0 || GetCount(ItemId) < Count)
	{
		return false;
	}
	int32 Remaining = Count;
	// Scoatem din ultimele sloturi, ca primele sa ramana pline.
	for (int32 Index = Slots.Num() - 1; Index >= 0 && Remaining > 0; --Index)
	{
		FCowboyItemStack& Slot = Slots[Index];
		if (Slot.Id != ItemId)
		{
			continue;
		}
		const int32 Taken = FMath::Min(Remaining, Slot.Count);
		Slot.Count -= Taken;
		Remaining -= Taken;
		if (Slot.Count == 0)
		{
			Slots.RemoveAt(Index);
		}
	}
	NotifyChanged();
	return true;
}

int32 UInventoryComponent::GetCount(FName ItemId) const
{
	int32 Total = 0;
	for (const FCowboyItemStack& Slot : Slots)
	{
		if (Slot.Id == ItemId)
		{
			Total += Slot.Count;
		}
	}
	return Total;
}

bool UInventoryComponent::HasAll(const TArray<FCowboyItemStack>& Required) const
{
	for (const FCowboyItemStack& Need : Required)
	{
		if (GetCount(Need.Id) < Need.Count)
		{
			return false;
		}
	}
	return true;
}

bool UInventoryComponent::RemoveAll(const TArray<FCowboyItemStack>& Required)
{
	if (!HasAll(Required))
	{
		return false;
	}
	for (const FCowboyItemStack& Need : Required)
	{
		RemoveItem(Need.Id, Need.Count);
	}
	return true;
}

TArray<FCowboyItemStack> UInventoryComponent::GetTotals() const
{
	TArray<FCowboyItemStack> Totals;
	for (const FCowboyItemStack& Slot : Slots)
	{
		if (FCowboyItemStack* Existing = Totals.FindByPredicate([&Slot](const FCowboyItemStack& S) { return S.Id == Slot.Id; }))
		{
			Existing->Count += Slot.Count;
		}
		else
		{
			Totals.Add(Slot);
		}
	}
	return Totals;
}

UInventoryComponent* UInventoryComponent::FindFor(const AActor* PlayerOrController)
{
	const AActor* Owner = PlayerOrController;
	if (const APawn* Pawn = Cast<APawn>(PlayerOrController))
	{
		Owner = Pawn->GetController();
	}
	return Owner ? Owner->FindComponentByClass<UInventoryComponent>() : nullptr;
}

void UInventoryComponent::NotifyChanged()
{
	OnInventoryChanged.Broadcast();
}
