// CowboyChaos - AI care patruleaza (Dimi)
// Pune 3 gardieni pe harta, fiecare cu traseul lui.

#pragma once

#include "CoreMinimal.h"
#include "Core/CowboyFeature.h"
#include "PatrolFeature.generated.h"

class APatrolGuard;

UCLASS()
class COWBOYCHAOS_API UPatrolFeature : public UCowboyFeature
{
	GENERATED_BODY()

public:
	virtual int32 GetStartOrder() const override { return 60; }
	virtual void StartFeature() override;
	virtual void AppendSelfTestReport(TArray<FString>& OutLines) const override;

	const TArray<TWeakObjectPtr<APatrolGuard>>& GetGuards() const { return Guards; }

private:
	/** Creeaza un gardian care merge in bucla prin punctele date (coordonate XY pe harta). */
	APatrolGuard* SpawnGuard(const TArray<FVector2D>& Route);

	TArray<TWeakObjectPtr<APatrolGuard>> Guards;
};
