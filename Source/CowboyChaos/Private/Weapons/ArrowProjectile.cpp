// CowboyChaos - Arma noua: arcul (Bobo)

#include "Weapons/ArrowProjectile.h"
#include "Core/CowboyWorld.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/DamageType.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Kismet/GameplayStatics.h"

namespace
{
	/** Modelul sagetii din pachet e culcat pe alta axa; il rotim ca varful sa fie spre directia de zbor (X). */
	const FRotator ArrowMeshRotation(-90.f, 0.f, 0.f); // modelul e lung pe Z: il culcam pe X
}

AArrowProjectile::AArrowProjectile()
{
	PrimaryActorTick.bCanEverTick = false;

	Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	Collision->InitSphereRadius(6.f);
	Collision->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	Collision->SetNotifyRigidBodyCollision(true); // ca sa primim evenimentul de lovire
	SetRootComponent(Collision);

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Collision);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetRelativeRotation(ArrowMeshRotation);

	Movement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("Movement"));
	Movement->bAutoActivate = false; // pornim abia in Launch, cu directia corecta
	Movement->ProjectileGravityScale = 0.25f;
	Movement->bRotationFollowsVelocity = true;
	Movement->bShouldBounce = false;

	InitialLifeSpan = 8.f;
}

void AArrowProjectile::Launch(APawn* Shooter, const FVector& Direction, float Speed)
{
	Mesh->SetStaticMesh(FCowboyWorld::Load<UStaticMesh>(CowboyAssets::Arrow));
	if (Shooter)
	{
		Collision->IgnoreActorWhenMoving(Shooter, true);
		SetInstigator(Shooter);
	}
	Collision->OnComponentHit.AddUniqueDynamic(this, &AArrowProjectile::HandleHit);
	SetActorRotation(Direction.Rotation());
	Movement->InitialSpeed = Speed;
	Movement->MaxSpeed = Speed;
	Movement->Velocity = Direction.GetSafeNormal() * Speed;
	Movement->Activate(true);
}

void AArrowProjectile::HandleHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse,
	const FHitResult& Hit)
{
	if (bStuck || !OtherActor || OtherActor == GetInstigator())
	{
		return;
	}
	bStuck = true;
	Movement->StopMovementImmediately();
	Movement->Deactivate();
	Collision->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	if (OtherActor->IsA<APawn>())
	{
		// Personaj: damage prin sistemul standard (inamicii BP il primesc pe AnyDamage), apoi sageata dispare.
		bHitCharacter = true;
		AController* InstigatorController = GetInstigator() ? GetInstigator()->GetController() : nullptr;
		UGameplayStatics::ApplyDamage(OtherActor, Damage, InstigatorController, this, UDamageType::StaticClass());
		FCowboyWorld::SpawnEffect(GetWorld(), CowboyAssets::FxBlood, Hit.ImpactPoint, 0.6f);
		FCowboyWorld::PlaySound(GetWorld(), CowboyAssets::SoundHit, Hit.ImpactPoint, 0.9f);
		Destroy();
		return;
	}
	// Perete / sol: se infige si mai sta cateva secunde.
	FCowboyWorld::SpawnEffect(GetWorld(), CowboyAssets::FxHitWood, Hit.ImpactPoint, 0.4f);
	AttachToComponent(OtherComp, FAttachmentTransformRules::KeepWorldTransform);
	SetLifeSpan(4.f);
}
