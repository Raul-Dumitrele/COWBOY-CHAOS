// CowboyChaos - AI care patruleaza (Dimi)
// "Creierul" gardianului: vede cu AI Perception (vaz) si trece prin 3 stari: Patrulare -> Urmarire -> Intoarcere.

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "Perception/AIPerceptionTypes.h"
#include "PatrolAIController.generated.h"

class UAIPerceptionComponent;
class UAISenseConfig_Sight;

UENUM(BlueprintType)
enum class EPatrolState : uint8
{
	Patrol,
	Chase,
	Return
};

UCLASS()
class COWBOYCHAOS_API APatrolAIController : public AAIController
{
	GENERATED_BODY()

public:
	APatrolAIController();

	UFUNCTION(BlueprintPure, Category = "Cowboy|Patrula")
	EPatrolState GetPatrolState() const { return State; }

	/** Cat de des decide (secunde). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|Patrula")
	float ThinkInterval = 0.25f;

	/** Cat sta la fiecare punct al traseului. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|Patrula")
	float WaitAtPoint = 1.f;

protected:
	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;

private:
	void Think();
	void ThinkPatrol(class APatrolGuard& Guard);
	void ThinkChase(class APatrolGuard& Guard, AActor& Player);
	void SetState(EPatrolState NewState);

	UFUNCTION()
	void HandlePerception(AActor* Actor, FAIStimulus Stimulus);

	UPROPERTY(VisibleAnywhere, Category = "Cowboy|Patrula")
	TObjectPtr<UAIPerceptionComponent> Perception;

	UPROPERTY()
	TObjectPtr<UAISenseConfig_Sight> SightConfig;

	EPatrolState State = EPatrolState::Patrol;
	TWeakObjectPtr<AActor> Target;
	FTimerHandle ThinkTimer;
	int32 PointIndex = 0;
	float WaitUntil = 0.f;
	float LastSeenTime = -100.f;
	float NextAttackTime = 0.f;
	bool bCanSeeTarget = false;
};
