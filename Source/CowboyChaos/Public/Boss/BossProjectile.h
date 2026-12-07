// CowboyChaos - Boss (Raul)
// Sticla incendiara aruncata de boss: zboara in arc si explodeaza in flacari la impact.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BossProjectile.generated.h"

class UProjectileMovementComponent;
class USphereComponent;
class UStaticMeshComponent;

UCLASS()
class COWBOYCHAOS_API ABossProjectile : public AActor
{
	GENERATED_BODY()

public:
	ABossProjectile();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|Boss")
	float Damage = 15.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|Boss")
	float Radius = 280.f;

	/** Arunca o sticla de la Start spre Target, pe o traiectorie in arc. */
	static ABossProjectile* Launch(AActor* Thrower, const FVector& Start, const FVector& Target, float Damage, float Radius);

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, Category = "Cowboy|Boss")
	TObjectPtr<USphereComponent> Collision;

	UPROPERTY(VisibleAnywhere, Category = "Cowboy|Boss")
	TObjectPtr<UStaticMeshComponent> Bottle;

	UPROPERTY(VisibleAnywhere, Category = "Cowboy|Boss")
	TObjectPtr<UProjectileMovementComponent> Movement;

private:
	UFUNCTION()
	void HandleStop(const FHitResult& Hit);

	void Explode();

	bool bExploded = false;
};
