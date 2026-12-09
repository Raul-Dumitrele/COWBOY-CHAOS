#pragma once

#include "CoreMinimal.h"
#include "Core/CowboyFeature.h"
#include "WallJumpFeature.generated.h"

class ACharacter;
class AWallJumpCourse;
class UInputAction;
class UInputMappingContext;

UCLASS()
class COWBOYCHAOS_API UWallJumpFeature : public UCowboyFeature
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category = "Cowboy|WallJump")
	float WallReach = 60.f;

	UPROPERTY(EditAnywhere, Category = "Cowboy|WallJump")
	float PushAway = 700.f;

	UPROPERTY(EditAnywhere, Category = "Cowboy|WallJump")
	float PushUp = 980.f;

	virtual void StartFeature() override;
	virtual void OnPlayerPawnReady(APawn* Pawn, APlayerController* Controller) override;
	virtual void AppendSelfTestReport(TArray<FString>& OutLines) const override;

	FVector FindWallNormal(const ACharacter* Character, AActor*& OutWall) const;

private:
	void TryWallJump();

	UFUNCTION()
	void HandleLanded(const FHitResult& Hit);

	UPROPERTY()
	TObjectPtr<UInputMappingContext> InputContext;

	UPROPERTY()
	TObjectPtr<UInputAction> JumpAction;

	TWeakObjectPtr<APlayerController> InputBoundTo;
	TWeakObjectPtr<AWallJumpCourse> Course;
	TWeakObjectPtr<AActor> LastWall;
	FVector LastWallNormal = FVector::ZeroVector;
	float LastJumpTime = -10.f;
	int32 WallJumpCount = 0;
};
