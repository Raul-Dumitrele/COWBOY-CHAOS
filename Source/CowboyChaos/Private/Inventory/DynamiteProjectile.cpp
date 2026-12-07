// CowboyChaos - Inventar (Raul)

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
	Collision->InitSphereRadius(10.f);
	Collision->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	Collision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore); // trece pe langa personaje, explozia ii prinde
	SetRootComponent(Collision);

	Stick = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Stick"));
	Stick->SetupAttachment(Collision);
	Stick->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Stick->SetRelativeScale3D(FVector(0.12f, 0.12f, 0.35f));
	Stick->SetRelativeRotation(FRotator(90.f, 0.f, 0.f));

	Movement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("Movement"));
	Movement->InitialSpeed = 1300.f;
	Movement->MaxSpeed = 1300.f;
	Movement->bShouldBounce = true;
	Movement->Bounciness = 0.3f;
	Movement->Friction = 0.6f;
	Movement->bRotationFollowsVelocity = true;
}

ADynamiteProjectile* ADynamiteProjectile::Throw(APawn* Thrower)
{
	UWorld* World = Thrower ? Thrower->GetWorld() : nullptr;
	if (!World)
	{
		return nullptr;
	}
	// Directia camerei, putin in sus, ca sa zboare in arc.
	FRotator Aim = Thrower->GetControlRotation();
	Aim.Pitch = FMath::Clamp(Aim.Pitch, -10.f, 45.f) + 15.f;
	const FVector Start = Thrower->GetActorLocation() + Thrower->GetActorForwardVector() * 60.f + FVector(0.f, 0.f, 60.f);

	FActorSpawnParameters Params;
	Params.Instigator = Thrower;
	Params.Owner = Thrower;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	return World->SpawnActor<ADynamiteProjectile>(Start, Aim, Params);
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

	// Damage prin sistemul standard Unreal: inamicii din Blueprint il primesc pe "AnyDamage".
	TArray<AActor*> Ignore;
	if (APawn* Thrower = GetInstigator())
	{
		Ignore.Add(Thrower); // nu te ranesti singur
	}
	UGameplayStatics::ApplyRadialDamage(this, Damage, Center, Radius, UDamageType::StaticClass(), Ignore, this,
		GetInstigatorController(), /*bDoFullDamage*/ true);
	Destroy();
}
