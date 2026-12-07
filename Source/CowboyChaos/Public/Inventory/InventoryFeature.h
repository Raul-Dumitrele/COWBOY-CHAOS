// CowboyChaos - Inventar (Raul)
// Porneste inventarul: pune itemele pe harta, adauga inventarul jucatorului si tastele I / Q / G.

#pragma once

#include "CoreMinimal.h"
#include "Core/CowboyFeature.h"
#include "InventoryFeature.generated.h"

class UInputAction;
class UInputMappingContext;
class UInventoryComponent;
class UInventoryMenuWidget;

UCLASS()
class COWBOYCHAOS_API UInventoryFeature : public UCowboyFeature
{
	GENERATED_BODY()

public:
	virtual int32 GetStartOrder() const override { return 10; }
	virtual void StartFeature() override;
	virtual void OnPlayerPawnReady(APawn* Pawn, APlayerController* Controller) override;
	virtual void AppendSelfTestReport(TArray<FString>& OutLines) const override;

	UInventoryComponent* GetInventory() const { return Inventory; }

	/** Foloseste un item din inventar (vindecare, dinamita, potcoava). True daca s-a consumat. */
	bool UseItem(FName ItemId);

	/** Deschide / inchide meniul de inventar. */
	void ToggleMenu();

private:
	void QuickHeal();
	void ThrowDynamite();
	void SpawnWorldPickups();
	void BindEnemyDrops();

	UFUNCTION()
	void HandleEnemyDestroyed(AActor* DestroyedActor);

	UPROPERTY()
	TObjectPtr<UInventoryComponent> Inventory;

	UPROPERTY()
	TObjectPtr<UInventoryMenuWidget> Menu;

	UPROPERTY()
	TObjectPtr<UInputMappingContext> InputContext;

	UPROPERTY()
	TObjectPtr<UInputAction> ToggleAction;

	UPROPERTY()
	TObjectPtr<UInputAction> QuickHealAction;

	UPROPERTY()
	TObjectPtr<UInputAction> DynamiteAction;

	TWeakObjectPtr<APlayerController> InputBoundTo;
	int32 WorldPickups = 0;
	int32 EnemyDrops = 0;
};
