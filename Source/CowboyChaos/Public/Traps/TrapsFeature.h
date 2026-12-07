// CowboyChaos - Capcane (Dimi)
// Pune capcanele pe drumul dintre start si campul din sud.

#pragma once

#include "CoreMinimal.h"
#include "Core/CowboyFeature.h"
#include "TrapsFeature.generated.h"

class ACowboyNPC;
class ACowboyTrap;

UCLASS()
class COWBOYCHAOS_API UTrapsFeature : public UCowboyFeature
{
	GENERATED_BODY()

public:
	virtual void StartFeature() override;
	virtual void AppendSelfTestReport(TArray<FString>& OutLines) const override;

private:
	template <class TTrap>
	TTrap* PlaceTrap(float X, float Y);

	TArray<TWeakObjectPtr<ACowboyTrap>> Traps;

	/** Doar in auto-test: un NPC pus pe tepi, ca sa verificam ca primeste damage. */
	TWeakObjectPtr<ACowboyNPC> TestDummy;
};
