#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "CowboyNPC.generated.h"

class ACowboyNPC;
class UStaticMeshComponent;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnCowboyNpcDied, ACowboyNPC*  );

UCLASS()
class COWBOYCHAOS_API ACowboyNPC : public ACharacter
{
	GENERATED_BODY()

public:
	ACowboyNPC();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|NPC")
	float MaxHealth = 100.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cowboy|NPC")
	float Health = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|NPC")
	bool bInvulnerable = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|NPC")
	float ModelScale = 1.f;

	FOnCowboyNpcDied OnDied;

	virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	UFUNCTION(BlueprintPure, Category = "Cowboy|NPC")
	bool IsDead() const { return bDead; }

	UFUNCTION(BlueprintPure, Category = "Cowboy|NPC")
	float GetHealthPercent() const { return MaxHealth > 0.f ? Health / MaxHealth : 0.f; }

	void PlayAttackAnimation(float PlayRate = 1.f);

	void FaceActor(const AActor* Target);

	UStaticMeshComponent* HoldProp(const TCHAR* MeshPath, const FVector& Scale = FVector::OneVector,
		const FRotator& Rotation = FRotator::ZeroRotator, const FVector& Offset = FVector::ZeroVector);

	float DistanceTo2D(const AActor* Other) const;

protected:
	virtual void BeginPlay() override;

	virtual void OnDamaged(float Amount, AActor* Causer) {}

	virtual void OnDeath() {}

	UFUNCTION(BlueprintImplementableEvent, Category = "Cowboy|NPC")
	void BP_OnDamaged(float Amount);

	UFUNCTION(BlueprintImplementableEvent, Category = "Cowboy|NPC")
	void BP_OnDied();

	float LastDamageTime = -100.f;

private:
	void Die();

	bool bDead = false;
};
