#pragma once

#include "CoreMinimal.h"
#include "Core/CowboyNPC.h"
#include "BossCharacter.generated.h"

DECLARE_MULTICAST_DELEGATE_OneParam(FOnBossPhaseChanged, int32  );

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

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|Boss")
	TArray<float> PhaseSpeeds = { 330.f, 430.f, 520.f };

	int32 GetPhase() const { return Phase; }

	FOnBossPhaseChanged OnPhaseChanged;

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
