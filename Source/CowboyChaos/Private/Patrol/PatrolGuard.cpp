#include "Patrol/PatrolGuard.h"
#include "Patrol/PatrolAIController.h"
#include "Core/CowboyWorld.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/DamageType.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

namespace
{
	const TCHAR* SwordMesh = TEXT("/Game/LP_RPGWeapons_JC/Models/SM_Sword_01.SM_Sword_01");
}

APatrolGuard::APatrolGuard()
{
	AIControllerClass = APatrolAIController::StaticClass();
	MaxHealth = 120.f;
	Health = 120.f;
}

void APatrolGuard::BeginPlay()
{
	Super::BeginPlay();
	Health = MaxHealth;
	SpawnLocation = GetActorLocation();
	SetMoveSpeed(PatrolSpeed);
	HoldProp(SwordMesh, FVector(1.f));
}

void APatrolGuard::SetMoveSpeed(float Speed)
{
	GetCharacterMovement()->MaxWalkSpeed = Speed;
}

void APatrolGuard::AttackTarget(AActor* Target)
{
	if (!Target || IsDead())
	{
		return;
	}
	FaceActor(Target);
	PlayAttackAnimation(1.2f);
	FCowboyWorld::PlaySound(GetWorld(), CowboyAssets::SoundWhoosh, GetActorLocation(), 0.7f);
	FTimerHandle HitTimer;
	GetWorldTimerManager().SetTimer(HitTimer, FTimerDelegate::CreateUObject(this, &APatrolGuard::ApplyHit, TWeakObjectPtr<AActor>(Target)),
		0.35f, false);
}

void APatrolGuard::ApplyHit(TWeakObjectPtr<AActor> Target)
{
	if (!Target.IsValid() || IsDead() || DistanceTo2D(Target.Get()) > AttackRange + 60.f)
	{
		return;
	}
	UGameplayStatics::ApplyDamage(Target.Get(), AttackDamage, GetController(), this, UDamageType::StaticClass());
	FCowboyWorld::PlaySound(GetWorld(), CowboyAssets::SoundHit, Target->GetActorLocation(), 0.8f);
}
