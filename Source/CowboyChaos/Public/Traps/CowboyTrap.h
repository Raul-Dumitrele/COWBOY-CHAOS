// CowboyChaos - Capcane (Dimi)
// Clasa de baza pentru capcane: o zona care raneste personajele (jucator sau inamici) aflate in ea.
// Subclasele: tepi care ies din pamant, capcana de urs si gura de foc.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CowboyTrap.generated.h"

class UBoxComponent;
class UParticleSystemComponent;
class UStaticMeshComponent;

UCLASS(Abstract)
class COWBOYCHAOS_API ACowboyTrap : public AActor
{
	GENERATED_BODY()

public:
	ACowboyTrap();

	/** Damage pe lovitura. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|Capcana")
	float Damage = 20.f;

	/** Numarul total de lovituri date (pentru test). */
	int32 GetHitCount() const { return HitCount; }

protected:
	/** Zona de declansare / damage. */
	UPROPERTY(VisibleAnywhere, Category = "Cowboy|Capcana")
	TObjectPtr<UBoxComponent> Zone;

	/** Adauga o piesa vizuala (forma de baza colorata). */
	UStaticMeshComponent* AddPiece(const TCHAR* MeshPath, const FVector& Location, const FVector& Scale, const FLinearColor& Color,
		const FRotator& Rotation = FRotator::ZeroRotator);

	/** Raneste toate personajele din zona; returneaza cate au fost lovite. */
	int32 DamageActorsInZone(float Amount);

	/** Raneste un singur actor (prin sistemul standard de damage Unreal). */
	void HurtActor(AActor* Victim, float Amount);

	/** Caracterul e ceva ce poate fi ranit de capcana (jucator sau NPC). */
	static bool IsVictim(const AActor* Actor);

	UFUNCTION(BlueprintImplementableEvent, Category = "Cowboy|Capcana")
	void BP_OnTrapHit(AActor* Victim);

private:
	int32 HitCount = 0;
};

/** Tepi: ies din pamant periodic; cine sta deasupra atunci e ranit. */
UCLASS()
class COWBOYCHAOS_API ASpikeTrap : public ACowboyTrap
{
	GENERATED_BODY()

public:
	ASpikeTrap();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|Capcana")
	float CycleSeconds = 3.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|Capcana")
	float UpSeconds = 1.f;

protected:
	virtual void BeginPlay() override;

private:
	void RaiseSpikes();
	void LowerSpikes();
	void SetSpikesUp(bool bUp);

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Spikes;

	FTimerHandle CycleTimer;
};

/** Capcana de urs: se inchide cand calci pe ea, te raneste si te tine pe loc. */
UCLASS()
class COWBOYCHAOS_API ABearTrap : public ACowboyTrap
{
	GENERATED_BODY()

public:
	ABearTrap();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|Capcana")
	float HoldSeconds = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|Capcana")
	float RearmSeconds = 6.f;

protected:
	virtual void BeginPlay() override;
	virtual void NotifyActorBeginOverlap(AActor* OtherActor) override;

private:
	void Release(TWeakObjectPtr<AActor> Victim);
	void Rearm();
	void SetJawsClosed(bool bClosed);

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Jaws;

	bool bArmed = true;
};

/** Gura de foc: scoate flacari la intervale regulate si arde ce e deasupra. */
UCLASS()
class COWBOYCHAOS_API AFireTrap : public ACowboyTrap
{
	GENERATED_BODY()

public:
	AFireTrap();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|Capcana")
	float CycleSeconds = 4.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|Capcana")
	float BurnSeconds = 2.f;

	/** Cat de des arde in timpul flacarilor. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|Capcana")
	float BurnInterval = 0.5f;

protected:
	virtual void BeginPlay() override;

private:
	void StartBurning();
	void BurnTick();
	void StopBurning();

	UPROPERTY(VisibleAnywhere, Category = "Cowboy|Capcana")
	TObjectPtr<UParticleSystemComponent> Flames;

	FTimerHandle CycleTimer;
	FTimerHandle BurnTimer;
	float BurnEndTime = 0.f;
};
