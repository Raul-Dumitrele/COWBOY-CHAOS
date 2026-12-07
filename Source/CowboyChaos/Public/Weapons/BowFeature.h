// CowboyChaos - Arma noua: arcul (Bobo)
// Arcul se cumpara de la magazin. Click dreapta = trage o sageata spre centrul ecranului, T = reincarca.

#pragma once

#include "CoreMinimal.h"
#include "Core/CowboyFeature.h"
#include "Core/CowboyWidget.h"
#include "BowFeature.generated.h"

class ACowboyNPC;
class AArrowProjectile;
class UInputAction;
class UInputMappingContext;
class UStaticMeshComponent;
class UTextBlock;

/** Munitia (dreapta-jos). */
UCLASS()
class COWBOYCHAOS_API UBowHudWidget : public UCowboyWidget
{
	GENERATED_BODY()

public:
	void SetAmmo(int32 Loaded, int32 MagazineSize, int32 Reserve, bool bReloading);

protected:
	virtual void BuildWidgetTree() override;

private:
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> AmmoText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> StatusText;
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

	bool HasBow() const { return bHasBow; }

	/** Primesti arcul (de la magazin): incarcat + cateva sageti de rezerva. */
	void GiveBow();

	/** Sageti in plus (rezerva). */
	void AddArrows(int32 Count);

	void Fire();
	void Reload();

	/** Trage o sageata spre un punct din lume (folosit de Fire si de auto-test). */
	AArrowProjectile* FireArrowAt(const FVector& TargetPoint);

private:
	void FinishReload();
	void AttachBowToPlayer();
	void RefreshHud();
	void RunSelfTest();

	UPROPERTY()
	TObjectPtr<UBowHudWidget> Hud;

	UPROPERTY()
	TObjectPtr<UInputMappingContext> InputContext;

	UPROPERTY()
	TObjectPtr<UInputAction> FireAction;

	UPROPERTY()
	TObjectPtr<UInputAction> ReloadAction;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> BowMesh;

	TWeakObjectPtr<APlayerController> InputBoundTo;
	FTimerHandle ReloadTimer;
	FTimerHandle SelfTestTimer;

	bool bHasBow = false;
	bool bReloading = false;
	int32 Loaded = 0;
	int32 Reserve = 0;
	float NextFireTime = 0.f;
	int32 ArrowsFired = 0;

	// Auto-test
	TWeakObjectPtr<ACowboyNPC> TestDummy;
	FString SelfTestNote;
};
