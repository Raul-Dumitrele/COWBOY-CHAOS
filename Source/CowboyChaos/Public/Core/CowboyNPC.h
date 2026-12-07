// CowboyChaos - Core (comun echipei)
// Personaj NPC de baza (acelasi model ca inamicii existenti), folosit de boss, gardieni si negustor.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "CowboyNPC.generated.h"

class ACowboyNPC;
class UStaticMeshComponent;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnCowboyNpcDied, ACowboyNPC* /*Npc*/);

UCLASS()
class COWBOYCHAOS_API ACowboyNPC : public ACharacter
{
	GENERATED_BODY()

public:
	ACowboyNPC();

	/** Viata maxima (se poate schimba din Blueprint sau din sistemul care creeaza NPC-ul). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|NPC")
	float MaxHealth = 100.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cowboy|NPC")
	float Health = 100.f;

	/** Negustorul, de exemplu, nu poate fi ranit. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|NPC")
	bool bInvulnerable = false;

	/** Marimea modelului (1 = normal). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|NPC")
	float ModelScale = 1.f;

	/** Se declanseaza o singura data, la moarte. */
	FOnCowboyNpcDied OnDied;

	virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	UFUNCTION(BlueprintPure, Category = "Cowboy|NPC")
	bool IsDead() const { return bDead; }

	UFUNCTION(BlueprintPure, Category = "Cowboy|NPC")
	float GetHealthPercent() const { return MaxHealth > 0.f ? Health / MaxHealth : 0.f; }

	/** Animatia de atac (aceeasi ca a inamicilor existenti). */
	void PlayAttackAnimation(float PlayRate = 1.f);

	/** Se intoarce spre un actor (doar pe orizontala). */
	void FaceActor(const AActor* Target);

	/** Pune un obiect in mana (socket-ul "Weapon" al modelului): arma, unealta. */
	UStaticMeshComponent* HoldProp(const TCHAR* MeshPath, const FVector& Scale = FVector::OneVector,
		const FRotator& Rotation = FRotator::ZeroRotator, const FVector& Offset = FVector::ZeroVector);

	/** Distanta pe orizontala pana la un actor. */
	float DistanceTo2D(const AActor* Other) const;

protected:
	virtual void BeginPlay() override;

	/** Apelat la fiecare lovitura primita (dupa scaderea vietii). */
	virtual void OnDamaged(float Amount, AActor* Causer) {}

	/** Apelat o singura data la moarte, inainte de ragdoll. */
	virtual void OnDeath() {}

	/** Evenimente pentru Blueprint (efecte vizuale/sonore suplimentare). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Cowboy|NPC")
	void BP_OnDamaged(float Amount);

	UFUNCTION(BlueprintImplementableEvent, Category = "Cowboy|NPC")
	void BP_OnDied();

	/** Momentul ultimei lovituri primite (pentru efecte / AI). */
	float LastDamageTime = -100.f;

private:
	void Die();

	bool bDead = false;
};
