// CowboyChaos - Core (comun echipei)

#include "Core/CowboyNPC.h"
#include "Core/CowboyWorld.h"
#include "CowboyChaos.h"
#include "AIController.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "BrainComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"

ACowboyNPC::ACowboyNPC()
{
	PrimaryActorTick.bCanEverTick = false; // logica NPC-urilor merge pe timere, nu pe Tick

	AIControllerClass = AAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.f, 540.f, 0.f);
	GetCharacterMovement()->MaxWalkSpeed = 300.f;

	// Atacul cu toporul al jucatorului (Blueprint) e un SphereTrace pe canalul Visibility.
	// Profilul Pawn ignora Visibility, asa ca il blocam ca NPC-urile sa poata fi lovite.
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

	// Modelul Villager are originea la talpi si priveste pe axa Y.
	GetMesh()->SetRelativeLocationAndRotation(FVector(0.f, 0.f, -90.f), FRotator(0.f, -90.f, 0.f));
}

void ACowboyNPC::BeginPlay()
{
	Super::BeginPlay();

	GetMesh()->SetSkeletalMesh(FCowboyWorld::Load<USkeletalMesh>(CowboyAssets::VillagerMesh));
	if (UClass* AnimClass = LoadClass<UAnimInstance>(nullptr, CowboyAssets::VillagerAnim))
	{
		GetMesh()->SetAnimInstanceClass(AnimClass);
	}
	if (!FMath::IsNearlyEqual(ModelScale, 1.f))
	{
		SetActorScale3D(FVector(ModelScale));
	}
	Health = MaxHealth;
}

float ACowboyNPC::TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (bDead || bInvulnerable || DamageAmount <= 0.f)
	{
		return 0.f;
	}
	const float Applied = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	Health = FMath::Max(0.f, Health - Applied);
	LastDamageTime = GetWorld()->GetTimeSeconds();
	UE_LOG(LogCowboyChaos, Log, TEXT("%s a primit %.0f damage de la %s (viata %.0f/%.0f)"), *GetName(), Applied, *GetNameSafe(DamageCauser), Health, MaxHealth);

	FCowboyWorld::SpawnEffect(GetWorld(), CowboyAssets::FxBlood, GetActorLocation() + FVector(0.f, 0.f, 40.f), 0.6f);
	OnDamaged(Applied, DamageCauser);
	BP_OnDamaged(Applied);

	if (Health <= 0.f)
	{
		Die();
	}
	return Applied;
}

void ACowboyNPC::Die()
{
	bDead = true;
	OnDeath();
	BP_OnDied();
	OnDied.Broadcast(this);

	if (AAIController* AI = Cast<AAIController>(GetController()))
	{
		AI->StopMovement();
		if (UBrainComponent* Brain = AI->GetBrainComponent())
		{
			Brain->StopLogic(TEXT("Dead"));
		}
	}
	DetachFromControllerPendingDestroy();

	// Ragdoll: corpul cade, capsula nu mai blocheaza.
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetCharacterMovement()->DisableMovement();
	GetMesh()->SetCollisionProfileName(TEXT("Ragdoll"));
	GetMesh()->SetSimulatePhysics(true);
	SetLifeSpan(8.f);
}

void ACowboyNPC::PlayAttackAnimation(float PlayRate)
{
	if (UAnimMontage* Montage = FCowboyWorld::Load<UAnimMontage>(CowboyAssets::VillagerAttack))
	{
		PlayAnimMontage(Montage, PlayRate);
	}
	FCowboyWorld::PlaySound(GetWorld(), CowboyAssets::SoundWhoosh, GetActorLocation(), 0.8f);
}

void ACowboyNPC::FaceActor(const AActor* Target)
{
	if (Target)
	{
		FVector Direction = Target->GetActorLocation() - GetActorLocation();
		Direction.Z = 0.f;
		if (!Direction.IsNearlyZero())
		{
			SetActorRotation(Direction.Rotation());
		}
	}
}

UStaticMeshComponent* ACowboyNPC::HoldProp(const TCHAR* MeshPath, const FVector& Scale, const FRotator& Rotation, const FVector& Offset)
{
	UStaticMesh* PropMesh = FCowboyWorld::Load<UStaticMesh>(MeshPath);
	if (!PropMesh)
	{
		return nullptr;
	}
	UStaticMeshComponent* Prop = NewObject<UStaticMeshComponent>(this);
	Prop->SetStaticMesh(PropMesh);
	Prop->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Prop->SetupAttachment(GetMesh(), TEXT("Weapon")); // socket-ul de arma al modelului Villager
	Prop->SetRelativeLocationAndRotation(Offset, Rotation);
	Prop->SetRelativeScale3D(Scale);
	Prop->RegisterComponent();
	return Prop;
}

float ACowboyNPC::DistanceTo2D(const AActor* Other) const
{
	return Other ? FVector::Dist2D(GetActorLocation(), Other->GetActorLocation()) : TNumericLimits<float>::Max();
}
