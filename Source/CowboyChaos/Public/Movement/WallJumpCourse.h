// CowboyChaos - Wall jump (Dimi)
// Traseul de wall jump: doua ziduri inalte fata in fata ("horn") si o platforma sus, cu monede ca recompensa.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WallJumpCourse.generated.h"

class UBoxComponent;
class UStaticMeshComponent;

UCLASS()
class COWBOYCHAOS_API AWallJumpCourse : public AActor
{
	GENERATED_BODY()

public:
	AWallJumpCourse();

	/** Distanta dintre ziduri (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|WallJump")
	float GapWidth = 380.f;

	/** Inaltimea platformei de sus (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|WallJump")
	float PlatformHeight = 800.f;

	/** Monede puse sus, ca recompensa. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|WallJump")
	int32 RewardCoins = 3;

	/** Punctul de pe platforma de sus (pentru test si pentru recompense). */
	FVector GetPlatformTop() const;

protected:
	virtual void BeginPlay() override;
	virtual void NotifyActorBeginOverlap(AActor* OtherActor) override;

	/** Zona in care jucatorul primeste explicatia traseului. */
	UPROPERTY(VisibleAnywhere, Category = "Cowboy|WallJump")
	TObjectPtr<UBoxComponent> HintZone;

	/** Zona de pe platforma: mesaj de felicitare. */
	UPROPERTY(VisibleAnywhere, Category = "Cowboy|WallJump")
	TObjectPtr<UBoxComponent> GoalZone;

private:
	UStaticMeshComponent* AddBlock(const FVector& Center, const FVector& SizeCm, const FLinearColor& Color);
	void SpawnRewards();

	bool bHintShown = false;
	bool bGoalReached = false;
};
