#pragma once

#include "CoreMinimal.h"
#include "Core/CowboyFeature.h"
#include "InventoryFeature.generated.h"

class UInputAction;
class UInputMappingContext;
class UInstancedStaticMeshComponent;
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

	bool UseItem(FName ItemId);

	void ToggleMenu();

private:
	void QuickHeal();
	bool CanThrowDynamite(bool bShowMessage);
	void BeginDynamiteAim();
	void ReleaseDynamite();
	void StopDynamiteAim();
	void UpdateDynamiteTrajectory();
	void EnsureTrajectoryPreview();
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

	UPROPERTY()
	TObjectPtr<AActor> TrajectoryPreview;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> TrajectoryDots;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> BlastRingDots;

	TWeakObjectPtr<APlayerController> InputBoundTo;
	FTimerHandle TrajectoryTimer;
	bool bAimingDynamite = false;
	int32 WorldPickups = 0;
	int32 EnemyDrops = 0;
};
