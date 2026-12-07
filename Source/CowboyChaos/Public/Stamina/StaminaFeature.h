// CowboyChaos - Stamina (Bobo)
// Shift = sprint. Sprintul consuma stamina; cand nu alergi, stamina se reface. Bara e sub bara de viata.

#pragma once

#include "CoreMinimal.h"
#include "Core/CowboyFeature.h"
#include "Core/CowboyWidget.h"
#include "StaminaFeature.generated.h"

class UInputAction;
class UInputMappingContext;
class UProgressBar;
class UTextBlock;

/** Bara de stamina (stanga-sus, sub viata). */
UCLASS()
class COWBOYCHAOS_API UStaminaHudWidget : public UCowboyWidget
{
	GENERATED_BODY()

public:
	void SetStamina(float Current, float Max, bool bExhausted);

protected:
	virtual void BuildWidgetTree() override;

private:
	UPROPERTY(Transient)
	TObjectPtr<UProgressBar> Bar;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Value;
};

UCLASS()
class COWBOYCHAOS_API UStaminaFeature : public UCowboyFeature
{
	GENERATED_BODY()

public:
	virtual int32 GetStartOrder() const override { return 30; }
	virtual void StartFeature() override;
	virtual void OnPlayerPawnReady(APawn* Pawn, APlayerController* Controller) override;
	virtual void AppendSelfTestReport(TArray<FString>& OutLines) const override;

	/** Cat consuma sprintul si cat se reface (pe secunda). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|Stamina")
	float DrainPerSecond = 25.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|Stamina")
	float RegenPerSecond = 18.f;

	/** Pauza dupa sprint inainte sa inceapa refacerea. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|Stamina")
	float RegenDelay = 0.8f;

	/** Viteza la sprint = viteza normala x multiplicator. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|Stamina")
	float SprintMultiplier = 1.65f;

	float GetStamina() const { return Stamina; }
	float GetMaxStamina() const { return MaxStamina; }
	bool IsSprinting() const { return bSprinting; }

	/** Upgrade (din magazin): creste stamina maxima si o umple. */
	void AddMaxStamina(float Amount);

private:
	void StartSprint() { bWantsSprint = true; }
	void StopSprint() { bWantsSprint = false; }
	void UpdateStamina();
	void ApplySpeed(bool bSprint);
	void RunSelfTest();
	void FinishSelfTestSprint();

	UPROPERTY()
	TObjectPtr<UStaminaHudWidget> Widget;

	UPROPERTY()
	TObjectPtr<UInputMappingContext> InputContext;

	UPROPERTY()
	TObjectPtr<UInputAction> SprintAction;

	TWeakObjectPtr<APlayerController> InputBoundTo;
	TWeakObjectPtr<APawn> SpeedPawn;
	FTimerHandle UpdateTimer;
	FTimerHandle SelfTestTimer;

	float Stamina = 100.f;
	float MaxStamina = 100.f;
	float BaseWalkSpeed = 0.f;
	float LastSprintTime = -100.f;
	bool bWantsSprint = false;
	bool bSprinting = false;
	bool bExhausted = false;

	// Auto-test: simulam ca jucatorul alearga, fara sa-l miscam.
	bool bTestForceMoving = false;
	float TestSprintSpeed = 0.f;
	float TestLowestStamina = -1.f;
};
