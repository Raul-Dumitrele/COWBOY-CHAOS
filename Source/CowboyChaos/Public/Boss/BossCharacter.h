// CowboyChaos - Boss (Raul)
// Black Jack McGraw: seful banditilor. Are 3 faze, lovitura cu ciocanul, saritura cu unda de soc si sticle incendiare.

#pragma once

#include "CoreMinimal.h"
#include "Core/CowboyNPC.h"
#include "BossCharacter.generated.h"

DECLARE_MULTICAST_DELEGATE_OneParam(FOnBossPhaseChanged, int32 /*NewPhase*/);

UCLASS()
class COWBOYCHAOS_API ABossCharacter : public ACowboyNPC
{
	GENERATED_BODY()

public:
	ABossCharacter();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|Boss")
	FText BossName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|Boss")
	float MeleeDamage = 12.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|Boss")
	float MeleeRange = 280.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|Boss")
	float SlamDamage = 20.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|Boss")
	float SlamRadius = 600.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|Boss")
	float ThrowDamage = 12.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|Boss")
	float ThrowRadius = 280.f;

	/** Viteza de mers in fiecare faza (index 0 = faza 1). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|Boss")
	TArray<float> PhaseSpeeds = { 330.f, 430.f, 520.f };

	/** Faza 2 incepe sub 50% viata, faza 3 sub 20%. */
	int32 GetPhase() const { return Phase; }

	FOnBossPhaseChanged OnPhaseChanged;

	/** True cat timp executa un atac (AI-ul asteapta). */
	bool IsBusy() const;

	void StartMelee(AActor* Target);
	void StartSlam();
	void StartThrow(AActor* Target);

protected:
	virtual void BeginPlay() override;
	virtual void OnDamaged(float Amount, AActor* Causer) override;

	UFUNCTION(BlueprintImplementableEvent, Category = "Cowboy|Boss")
	void BP_OnPhaseChanged(int32 NewPhase);

private:
	void FinishMelee(TWeakObjectPtr<AActor> Target);
	void FinishSlam();
	void ReleaseThrow(TWeakObjectPtr<AActor> Target);
	void SetBusy(float Seconds);

	int32 Phase = 1;
	float BusyUntil = 0.f;
};
