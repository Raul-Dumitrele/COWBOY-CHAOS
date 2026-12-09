#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "CowboyFeature.generated.h"

class APawn;
class APlayerController;
class UCowboyFeatureSubsystem;

UCLASS(Abstract)
class COWBOYCHAOS_API UCowboyFeature : public UObject
{
	GENERATED_BODY()

public:
	virtual void StartFeature() {}

	virtual void OnPlayerPawnReady(APawn* Pawn, APlayerController* Controller) {}

	virtual int32 GetStartOrder() const { return 100; }

	virtual void AppendSelfTestReport(TArray<FString>& OutLines) const {}

	virtual UWorld* GetWorld() const override;

	UCowboyFeatureSubsystem* GetFeatureSubsystem() const;

	APlayerController* GetPlayerController() const;

	APawn* GetPlayerPawn() const;
};
