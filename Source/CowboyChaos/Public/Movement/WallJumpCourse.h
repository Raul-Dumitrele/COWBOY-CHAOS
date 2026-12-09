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

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|WallJump")
	float GapWidth = 380.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|WallJump")
	float PlatformHeight = 800.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|WallJump")
	int32 RewardCoins = 3;

	FVector GetPlatformTop() const;

protected:
	virtual void BeginPlay() override;
	virtual void NotifyActorBeginOverlap(AActor* OtherActor) override;

	UPROPERTY(VisibleAnywhere, Category = "Cowboy|WallJump")
	TObjectPtr<UBoxComponent> HintZone;

	UPROPERTY(VisibleAnywhere, Category = "Cowboy|WallJump")
	TObjectPtr<UBoxComponent> GoalZone;

private:
	UStaticMeshComponent* AddBlock(const FVector& Center, const FVector& SizeCm, const FLinearColor& Color);
	void SpawnRewards();

	bool bHintShown = false;
	bool bGoalReached = false;
};
