#include "Dev/DevCheatFeature.h"
#include "Inventory/InventoryComponent.h"
#include "Inventory/InventoryFeature.h"
#include "Items/CowboyItemTypes.h"
#include "Kismet/GameplayStatics.h"

FDevCheatHook UDevCheatFeature::GiveHook;

namespace
{
	struct FDevGiveRegistrar
	{
		FDevGiveRegistrar()
		{
			UDevCheatFeature::GiveHook.BindLambda([]()
			{
				for (TObjectIterator<UInventoryComponent> It; It; ++It)
				{
					if (It->GetWorld() && It->GetWorld()->IsGameWorld())
					{
						for (const FName Id : { CowboyItems::Wood, CowboyItems::Iron, CowboyItems::Gunpowder, CowboyItems::Leather, CowboyItems::Herbs, CowboyItems::Glass })
						{
							It->AddItem(Id, 4);
						}
					}
				}
			});
		}
	} GDevGiveRegistrar;
}
