#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DynamiteProjectile.generated.h"

class UProjectileMovementComponent;
class USphereComponent;
class UStaticMeshComponent;

UCLASS()
class COWBOYCHAOS_API ADynamiteProjectile : public AActor
{
	GENERATED_BODY()

public:
	ADynamiteProjectile();

	static constexpr float ThrowSpeed = 1300.f;
	static constexpr float CollisionRadius = 10.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|Dinamita")
	float Damage = 150.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|Dinamita")
	float Radius = 450.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|Dinamita")
	float FuseSeconds = 2.f;

	static ADynamiteProjectile* Throw(APawn* Thrower);

	static bool GetThrowLaunch(const APawn* Thrower, FVector& OutStart, FVector& OutVelocity);

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, Category = "Cowboy|Dinamita")
	TObjectPtr<USphereComponent> Collision;

	UPROPERTY(VisibleAnywhere, Category = "Cowboy|Dinamita")
	TObjectPtr<UStaticMeshComponent> Stick;

	UPROPERTY(VisibleAnywhere, Category = "Cowboy|Dinamita")
	TObjectPtr<UProjectileMovementComponent> Movement;

private:
	void Explode();
};
