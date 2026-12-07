// CowboyChaos - Magazin (Bobo)
// Un negustor pe strada principala. Langa el, E deschide magazinul: arc, sageti, stamina, vindecare.

#pragma once

#include "CoreMinimal.h"
#include "Core/CowboyFeature.h"
#include "Core/CowboyNPC.h"
#include "Core/CowboyWidget.h"
#include "ShopFeature.generated.h"

class UInputAction;
class UInputMappingContext;
class UShopFeature;
class UTextBlock;
class UVerticalBox;

/** Ce se poate cumpara. */
UENUM(BlueprintType)
enum class EShopOffer : uint8
{
	Bow,
	Arrows,
	StaminaUpgrade,
	Healing
};

/** Negustorul: NPC care nu poate fi ranit, cu taraba lui. */
UCLASS()
class COWBOYCHAOS_API AShopKeeper : public ACowboyNPC
{
	GENERATED_BODY()

public:
	AShopKeeper();

	/** Cat de aproape trebuie sa fii ca sa poti cumpara. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|Magazin")
	float InteractRadius = 320.f;

protected:
	virtual void BeginPlay() override;
};

/** Meniul magazinului. */
UCLASS()
class COWBOYCHAOS_API UShopMenuWidget : public UCowboyWidget
{
	GENERATED_BODY()

public:
	void Init(UShopFeature* InFeature);

	void Refresh();

protected:
	virtual void BuildWidgetTree() override;

private:
	void AddOfferRow(EShopOffer Offer);

	TWeakObjectPtr<UShopFeature> Feature;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> CoinsText;

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> Rows;
};

UCLASS()
class COWBOYCHAOS_API UShopFeature : public UCowboyFeature
{
	GENERATED_BODY()

public:
	virtual int32 GetStartOrder() const override { return 50; } // dupa portofel, stamina si arc
	virtual void StartFeature() override;
	virtual void OnPlayerPawnReady(APawn* Pawn, APlayerController* Controller) override;
	virtual void AppendSelfTestReport(TArray<FString>& OutLines) const override;

	/** Pretul (in monede) si textele unei oferte. */
	static int32 GetPrice(EShopOffer Offer);
	static FText GetOfferName(EShopOffer Offer);
	static FText GetOfferDescription(EShopOffer Offer);

	/** Motivul pentru care oferta nu se poate cumpara acum (gol = se poate). */
	FText GetBlockReason(EShopOffer Offer) const;

	bool Buy(EShopOffer Offer);
	int32 GetCoins() const;

	void ToggleMenu();

private:
	bool IsPlayerNearKeeper() const;
	void CheckProximity();
	void RunSelfTest();

	UPROPERTY()
	TObjectPtr<UShopMenuWidget> Menu;

	UPROPERTY()
	TObjectPtr<UInputMappingContext> InputContext;

	UPROPERTY()
	TObjectPtr<UInputAction> InteractAction;

	TWeakObjectPtr<AShopKeeper> Keeper;
	TWeakObjectPtr<APlayerController> InputBoundTo;
	FTimerHandle ProximityTimer;
	FTimerHandle SelfTestTimer;
	bool bWasNear = false;
	int32 Purchases = 0;
	FString SelfTestResult = TEXT("nerulat");
};
