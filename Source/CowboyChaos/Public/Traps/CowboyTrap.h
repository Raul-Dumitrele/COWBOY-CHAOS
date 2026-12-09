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

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|Capcana")
	float Damage = 20.f;

	int32 GetHitCount() const { return HitCount; }

protected:
	UPROPERTY(VisibleAnywhere, Category = "Cowboy|Capcana")
	TObjectPtr<UBoxComponent> Zone;

	UStaticMeshComponent* AddPiece(const TCHAR* MeshPath, const FVector& Location, const FVector& Scale, const FLinearColor& Color,
		const FRotator& Rotation = FRotator::ZeroRotator);

	int32 DamageActorsInZone(float Amount);

	void HurtActor(AActor* Victim, float Amount);

	static bool IsVictim(const AActor* Actor);

	UFUNCTION(BlueprintImplementableEvent, Category = "Cowboy|Capcana")
	void BP_OnTrapHit(AActor* Victim);

private:
	int32 HitCount = 0;
};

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
