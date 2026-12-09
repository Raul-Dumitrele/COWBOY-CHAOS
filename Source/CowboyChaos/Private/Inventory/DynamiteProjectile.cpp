#include "Inventory/DynamiteProjectile.h"
#include "Core/CowboyWorld.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/DamageType.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

ADynamiteProjectile::ADynamiteProjectile()
{
	PrimaryActorTick.bCanEverTick = false;

	Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	Collision->InitSphereRadius(CollisionRadius);
	Collision->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	Collision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	SetRootComponent(Collision);

	Stick = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Stick"));
	Stick->SetupAttachment(Collision);
	Stick->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Stick->SetRelativeScale3D(FVector(0.12f, 0.12f, 0.35f));
	Stick->SetRelativeRotation(FRotator(90.f, 0.f, 0.f));

	Movement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("Movement"));
	Movement->InitialSpeed = ThrowSpeed;
	Movement->MaxSpeed = ThrowSpeed;
	Movement->bShouldBounce = true;
	Movement->Bounciness = 0.3f;
	Movement->Friction = 0.6f;
	Movement->bRotationFollowsVelocity = true;
}

bool ADynamiteProjectile::GetThrowLaunch(const APawn* Thrower, FVector& OutStart, FVector& OutVelocity)
{
	if (!Thrower)
	{
		return false;
	}
	FRotator Aim = Thrower->GetControlRotation();
	Aim.Pitch = FRotator::NormalizeAxis(Aim.Pitch);
	Aim.Pitch = FMath::Clamp(Aim.Pitch, -10.f, 45.f) + 15.f;
	OutStart = Thrower->GetActorLocation() + Thrower->GetActorForwardVector() * 60.f + FVector(0.f, 0.f, 60.f);
	OutVelocity = Aim.Vector() * ThrowSpeed;
	return true;
}

ADynamiteProjectile* ADynamiteProjectile::Throw(APawn* Thrower)
{
	UWorld* World = Thrower ? Thrower->GetWorld() : nullptr;
	FVector Start;
	FVector Velocity;
	if (!World || !GetThrowLaunch(Thrower, Start, Velocity))
	{
		return nullptr;
	}

	FActorSpawnParameters Params;
	Params.Instigator = Thrower;
	Params.Owner = Thrower;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	return World->SpawnActor<ADynamiteProjectile>(Start, Velocity.Rotation(), Params);
}

void ADynamiteProjectile::BeginPlay()
{
	Super::BeginPlay();

	Stick->SetStaticMesh(FCowboyWorld::Load<UStaticMesh>(CowboyAssets::Cylinder));
	FCowboyWorld::Tint(Stick, FLinearColor(0.85f, 0.12f, 0.08f));
	if (APawn* Thrower = GetInstigator())
	{
		Collision->IgnoreActorWhenMoving(Thrower, true);
	}

	FTimerHandle FuseTimer;
	GetWorldTimerManager().SetTimer(FuseTimer, FTimerDelegate::CreateUObject(this, &ADynamiteProjectile::Explode), FuseSeconds, false);
	FCowboyWorld::SpawnEffect(GetWorld(), CowboyAssets::FxSparks, GetActorLocation(), 0.5f);
}

void ADynamiteProjectile::Explode()
{
	const FVector Center = GetActorLocation();
	FCowboyWorld::SpawnEffect(GetWorld(), CowboyAssets::FxExplosion, Center, 1.2f);
	FCowboyWorld::PlaySound(GetWorld(), CowboyAssets::SoundHit, Center, 1.5f);

	TArray<AActor*> Ignore;
	if (APawn* Thrower = GetInstigator())
	{
		Ignore.Add(Thrower);
	}
	UGameplayStatics::ApplyRadialDamage(this, Damage, Center, Radius, UDamageType::StaticClass(), Ignore, this,
		GetInstigatorController(),   true);
	Destroy();
}
