// CowboyChaos - Boss (Raul)
// "Creierul" boss-ului: de 4 ori pe secunda decide daca loveste, sare, arunca sau se apropie.

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "BossAIController.generated.h"

UCLASS()
class COWBOYCHAOS_API ABossAIController : public AAIController
{
	GENERATED_BODY()

public:
	/** Boss-ul sta pe loc pana cand jucatorul intra in arena. */
	void SetFightActive(bool bActive) { bFightActive = bActive; }
	bool IsFightActive() const { return bFightActive; }

	/** Cat de des decide (secunde). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|Boss")
	float ThinkInterval = 0.25f;

protected:
	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;

private:
	void Think();

	FTimerHandle ThinkTimer;
	bool bFightActive = false;
	float NextMeleeTime = 0.f;
	float NextSlamTime = 0.f;
	float NextThrowTime = 0.f;
};
