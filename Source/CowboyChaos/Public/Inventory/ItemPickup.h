// CowboyChaos - Inventar (Raul)
// Item care sta pe jos, se roteste si lumineaza; il iei trecand prin el.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ItemPickup.generated.h"

class UPointLightComponent;
class URotatingMovementComponent;
class USphereComponent;
class UStaticMeshComponent;

UCLASS()
class COWBOYCHAOS_API AItemPickup : public AActor
{
	GENERATED_BODY()

public:
	AItemPickup();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|Pickup")
	FName ItemId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cowboy|Pickup")
	int32 Count = 1;

	/** Creeaza un pickup pe sol, in punctul XY (sau exact la Location daca bSnapToGround = false). */
	static AItemPickup* Spawn(UWorld* World, FName ItemId, int32 Count, const FVector& Location, bool bSnapToGround = true);

protected:
	virtual void BeginPlay() override;
	virtual void NotifyActorBeginOverlap(AActor* OtherActor) override;

	UPROPERTY(VisibleAnywhere, Category = "Cowboy|Pickup")
	TObjectPtr<USphereComponent> Trigger;

	UPROPERTY(VisibleAnywhere, Category = "Cowboy|Pickup")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, Category = "Cowboy|Pickup")
	TObjectPtr<UPointLightComponent> Glow;

	UPROPERTY(VisibleAnywhere, Category = "Cowboy|Pickup")
	TObjectPtr<URotatingMovementComponent> Spin;

private:
	void ApplyItemLook();
};
