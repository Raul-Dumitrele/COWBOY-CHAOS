#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ArrowProjectile.generated.h"

class UProjectileMovementComponent;
class USphereComponent;
class UStaticMeshComponent;

UCLASS()
class COWBOYCHAOS_API AArrowProjectile : public AActor
{
	GENERATED_BODY()

public:
	AArrowProjectile();

	static constexpr float GravityScale = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|Arc")
	float Damage = 40.f;

	void Launch(APawn* Shooter, const FVector& Direction, float Speed);

	bool HasHitCharacter() const { return bHitCharacter; }

protected:
	UFUNCTION()
	void HandleHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse,
		const FHitResult& Hit);

	UPROPERTY(VisibleAnywhere, Category = "Cowboy|Arc")
	TObjectPtr<USphereComponent> Collision;

	UPROPERTY(VisibleAnywhere, Category = "Cowboy|Arc")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, Category = "Cowboy|Arc")
	TObjectPtr<UProjectileMovementComponent> Movement;

private:
	bool bHitCharacter = false;
	bool bStuck = false;
};
