// CowboyChaos - Boss (Raul)

#include "Boss/BossProjectile.h"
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

ABossProjectile::ABossProjectile()
{
	PrimaryActorTick.bCanEverTick = false;

	Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	Collision->InitSphereRadius(14.f);
	Collision->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	SetRootComponent(Collision);

	Bottle = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Bottle"));
	Bottle->SetupAttachment(Collision);
	Bottle->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Bottle->SetRelativeScale3D(FVector(1.6f));
	Bottle->SetRelativeLocation(FVector(0.f, 0.f, -20.f));

	Movement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("Movement"));
	Movement->InitialSpeed = 0.f;            // viteza o calculam noi (arc catre tinta)
	Movement->MaxSpeed = 0.f;                // fara limita
	Movement->bInitialVelocityInLocalSpace = false;
	Movement->bShouldBounce = false;
	Movement->bRotationFollowsVelocity = true;
}

ABossProjectile* ABossProjectile::Launch(AActor* Thrower, const FVector& Start, const FVector& Target, float Damage, float Radius)
{
	UWorld* World = Thrower ? Thrower->GetWorld() : nullptr;
	if (!World)
	{
		return nullptr;
	}
	FVector Velocity;
	if (!UGameplayStatics::SuggestProjectileVelocity_CustomArc(Thrower, Velocity, Start, Target, 0.f, 0.45f))
	{
		Velocity = (Target - Start).GetSafeNormal() * 1500.f;
	}

	FActorSpawnParameters Params;
	Params.Owner = Thrower;
	Params.Instigator = Cast<APawn>(Thrower);
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ABossProjectile* Projectile = World->SpawnActor<ABossProjectile>(Start, Velocity.Rotation(), Params);
	if (Projectile)
	{
		Projectile->Damage = Damage;
		Projectile->Radius = Radius;
		Projectile->Collision->IgnoreActorWhenMoving(Thrower, true);
		Projectile->Movement->Velocity = Velocity;
	}
	return Projectile;
}

void ABossProjectile::BeginPlay()
{
	Super::BeginPlay();
	Bottle->SetStaticMesh(FCowboyWorld::Load<UStaticMesh>(CowboyAssets::Bottle));
	Movement->OnProjectileStop.AddDynamic(this, &ABossProjectile::HandleStop);

	// Siguranta: daca nu loveste nimic, explodeaza oricum.
	FTimerHandle Timer;
	GetWorldTimerManager().SetTimer(Timer, FTimerDelegate::CreateUObject(this, &ABossProjectile::Explode), 6.f, false);
}

void ABossProjectile::HandleStop(const FHitResult& Hit)
{
	Explode();
}

void ABossProjectile::Explode()
{
	if (bExploded)
	{
		return;
	}
	bExploded = true;
	const FVector Center = GetActorLocation();
	FCowboyWorld::SpawnEffect(GetWorld(), CowboyAssets::FxMolotov, Center, 1.f);
	FCowboyWorld::PlaySound(GetWorld(), CowboyAssets::SoundHit, Center);

	TArray<AActor*> Ignore;
	if (GetOwner())
	{
		Ignore.Add(GetOwner()); // boss-ul nu se arde singur
	}
	UGameplayStatics::ApplyRadialDamage(this, Damage, Center, Radius, UDamageType::StaticClass(), Ignore, this,
		GetInstigatorController(), /*bDoFullDamage*/ true);
	Destroy();
}
