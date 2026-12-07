// CowboyChaos - Inventar (Raul)
// Dinamita aruncata de jucator: sare pe jos si explodeaza dupa cateva secunde.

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

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|Dinamita")
	float Damage = 150.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|Dinamita")
	float Radius = 450.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|Dinamita")
	float FuseSeconds = 2.f;

	/** Arunca o dinamita din pozitia jucatorului, in directia in care se uita camera. */
	static ADynamiteProjectile* Throw(APawn* Thrower);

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
