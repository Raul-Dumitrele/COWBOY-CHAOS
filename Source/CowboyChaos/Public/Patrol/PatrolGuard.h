#pragma once

#include "CoreMinimal.h"
#include "Core/CowboyNPC.h"
#include "PatrolGuard.generated.h"

UCLASS()
class COWBOYCHAOS_API APatrolGuard : public ACowboyNPC
{
	GENERATED_BODY()

public:
	APatrolGuard();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|Patrula")
	TArray<FVector> PatrolPoints;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|Patrula")
	float PatrolSpeed = 220.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|Patrula")
	float ChaseSpeed = 420.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|Patrula")
	float AttackRange = 170.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|Patrula")
	float AttackDamage = 8.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|Patrula")
	float AttackCooldown = 1.8f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|Patrula")
	float ForgetSeconds = 4.f;

	void AttackTarget(AActor* Target);

	void SetMoveSpeed(float Speed);

	FVector GetSpawnLocation() const { return SpawnLocation; }

	float GetLastDamageTime() const { return LastDamageTime; }

	void NotifySpottedPlayer() { BP_OnSpottedPlayer(); }

protected:
	virtual void BeginPlay() override;

	UFUNCTION(BlueprintImplementableEvent, Category = "Cowboy|Patrula")
	void BP_OnSpottedPlayer();

private:
	void ApplyHit(TWeakObjectPtr<AActor> Target);

	FVector SpawnLocation = FVector::ZeroVector;
};
