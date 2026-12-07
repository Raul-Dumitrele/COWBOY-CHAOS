// CowboyChaos - HUD viata (Raul)
// Bara de viata a jucatorului (stanga-sus), citita din variabila Health a Blueprint-ului.

#pragma once

#include "CoreMinimal.h"
#include "Core/CowboyFeature.h"
#include "Core/CowboyWidget.h"
#include "HealthHudFeature.generated.h"

class UProgressBar;
class UTextBlock;

/** Widget-ul barei de viata. */
UCLASS()
class COWBOYCHAOS_API UHealthHudWidget : public UCowboyWidget
{
	GENERATED_BODY()

public:
	void SetHealth(float Current, float Max);

protected:
	virtual void BuildWidgetTree() override;

private:
	UPROPERTY(Transient)
	TObjectPtr<UProgressBar> Bar;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Value;
};

UCLASS()
class COWBOYCHAOS_API UHealthHudFeature : public UCowboyFeature
{
	GENERATED_BODY()

public:
	virtual int32 GetStartOrder() const override { return 5; }
	virtual void OnPlayerPawnReady(APawn* Pawn, APlayerController* Controller) override;
	virtual void AppendSelfTestReport(TArray<FString>& OutLines) const override;

private:
	/** Actualizare de 10 ori pe secunda (mai ieftin decat Tick, suficient pentru o bara). */
	void Refresh();

	UPROPERTY()
	TObjectPtr<UHealthHudWidget> Widget;

	FTimerHandle RefreshTimer;
	float LastHealth = -1.f;
	float LastMax = -1.f;
};
