#pragma once

#include "CoreMinimal.h"
#include "Core/CowboyFeature.h"
#include "Core/CowboyWidget.h"
#include "BowFeature.generated.h"

class ACowboyNPC;
class AArrowProjectile;
class UBorder;
class UCameraComponent;
class UInputAction;
class UInputMappingContext;
class UStaticMeshComponent;
class UTextBlock;

UCLASS()
class COWBOYCHAOS_API UBowHudWidget : public UCowboyWidget
{
	GENERATED_BODY()

public:
	void SetAmmo(int32 Loaded, int32 MagazineSize, int32 Reserve, bool bReloading, bool bAiming);

	void SetCrosshair(bool bVisible, bool bOnTarget);

protected:
	virtual void BuildWidgetTree() override;

private:
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> AmmoText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> StatusText;

	UPROPERTY(Transient)
	TObjectPtr<UWidget> Crosshair;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UBorder>> CrosshairParts;
};

UCLASS()
class COWBOYCHAOS_API UBowFeature : public UCowboyFeature
{
	GENERATED_BODY()

public:
	virtual int32 GetStartOrder() const override { return 40; }
	virtual void StartFeature() override;
	virtual void OnPlayerPawnReady(APawn* Pawn, APlayerController* Controller) override;
	virtual void AppendSelfTestReport(TArray<FString>& OutLines) const override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|Arc")
	int32 MagazineSize = 6;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|Arc")
	float ArrowSpeed = 3200.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|Arc")
	float FireCooldown = 0.6f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|Arc")
	float ReloadSeconds = 1.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|Arc")
	bool bToggleAim = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|Arc")
	float AimFieldOfView = 65.f;

	bool HasBow() const { return bHasBow; }

	bool IsAiming() const { return bAiming; }

	void GiveBow();

	void AddArrows(int32 Count);

	void Fire();
	void Reload();

	AArrowProjectile* FireArrowAt(const FVector& TargetPoint);

private:
	void OnAimPressed();
	void OnAimReleased();
	void SetAiming(bool bNewAiming);
	void UpdateAim();
	bool TraceFromCamera(FHitResult& OutHit, FVector& OutTarget) const;
	void FinishReload();
	void AttachBowToPlayer();
	void RefreshHud();
	void RunSelfTest();

	UPROPERTY()
	TObjectPtr<UBowHudWidget> Hud;

	UPROPERTY()
	TObjectPtr<UInputMappingContext> InputContext;

	UPROPERTY()
	TObjectPtr<UInputMappingContext> AimContext;

	UPROPERTY()
	TObjectPtr<UInputAction> AimAction;

	UPROPERTY()
	TObjectPtr<UInputAction> ShootAction;

	UPROPERTY()
	TObjectPtr<UInputAction> ReloadAction;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> BowMesh;

	TWeakObjectPtr<APlayerController> InputBoundTo;
	TWeakObjectPtr<APawn> AimPawn;
	TWeakObjectPtr<UCameraComponent> AimCamera;
	FTimerHandle ReloadTimer;
	FTimerHandle AimTimer;
	FTimerHandle SelfTestTimer;

	bool bHasBow = false;
	bool bReloading = false;
	bool bAiming = false;
	bool bSavedUseControllerYaw = false;
	bool bSavedOrientToMovement = true;
	float SavedFieldOfView = 90.f;
	int32 Loaded = 0;
	int32 Reserve = 0;
	float NextFireTime = 0.f;
	int32 ArrowsFired = 0;

	TWeakObjectPtr<ACowboyNPC> TestDummy;
	FString SelfTestNote;
};
