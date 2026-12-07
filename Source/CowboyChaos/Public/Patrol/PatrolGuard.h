// CowboyChaos - AI care patruleaza (Dimi)
// Gardian cu sabie: merge pe un traseu de puncte, iar cand vede jucatorul il urmareste si il ataca.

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

	/** Punctele traseului (in lume). Gardianul le parcurge in ordine, in bucla. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|Patrula")
	TArray<FVector> PatrolPoints;

	/** Viteza cand patruleaza si cand urmareste. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|Patrula")
	float PatrolSpeed = 220.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|Patrula")
	float ChaseSpeed = 420.f;

	/** Atac: distanta, damage si pauza dintre lovituri. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|Patrula")
	float AttackRange = 170.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|Patrula")
	float AttackDamage = 8.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|Patrula")
	float AttackCooldown = 1.8f;

	/** Cat timp il mai cauta pe jucator dupa ce l-a pierdut din vedere. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|Patrula")
	float ForgetSeconds = 4.f;

	/** Loveste tinta (animatie + damage prin sistemul standard Unreal). */
	void AttackTarget(AActor* Target);

	void SetMoveSpeed(float Speed);

	/** Locul unde a aparut (pentru auto-test). */
	FVector GetSpawnLocation() const { return SpawnLocation; }

	/** Ultima data cand a fost lovit (AI-ul il cauta atunci pe jucator). */
	float GetLastDamageTime() const { return LastDamageTime; }

	/** Apelat de AI cand il observa pe jucator. */
	void NotifySpottedPlayer() { BP_OnSpottedPlayer(); }

protected:
	virtual void BeginPlay() override;

	UFUNCTION(BlueprintImplementableEvent, Category = "Cowboy|Patrula")
	void BP_OnSpottedPlayer();

private:
	void ApplyHit(TWeakObjectPtr<AActor> Target);

	FVector SpawnLocation = FVector::ZeroVector;
};
