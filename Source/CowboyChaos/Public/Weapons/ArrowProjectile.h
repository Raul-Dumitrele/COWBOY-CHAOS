// CowboyChaos - Arma noua: arcul (Bobo)
// Sageata trasa cu arcul: zboara in arc de cerc, raneste primul personaj lovit, se infige in rest.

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

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|Arc")
	float Damage = 40.f;

	/** Lanseaza sageata spre Direction. Shooter = cine trage (nu se poate rani singur). */
	void Launch(APawn* Shooter, const FVector& Direction, float Speed);

	/** True dupa ce a lovit un personaj (pentru auto-test). */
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
