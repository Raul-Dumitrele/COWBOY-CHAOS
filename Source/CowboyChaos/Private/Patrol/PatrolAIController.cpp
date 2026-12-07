// CowboyChaos - AI care patruleaza (Dimi)

#include "Patrol/PatrolAIController.h"
#include "Patrol/PatrolGuard.h"
#include "Core/CowboyFeatureSubsystem.h"
#include "Core/CowboyWorld.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Navigation/PathFollowingComponent.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AISenseConfig_Sight.h"
#include "TimerManager.h"

APatrolAIController::APatrolAIController()
{
	// Vazul gardianului: 14 m in fata, con de 140 de grade; jucatorul nu are echipa, deci e "neutru".
	Perception = CreateDefaultSubobject<UAIPerceptionComponent>(TEXT("Perception"));
	SightConfig = CreateDefaultSubobject<UAISenseConfig_Sight>(TEXT("SightConfig"));
	SightConfig->SightRadius = 1400.f;
	SightConfig->LoseSightRadius = 1800.f;
	SightConfig->PeripheralVisionAngleDegrees = 70.f;
	SightConfig->SetMaxAge(4.f);
	SightConfig->DetectionByAffiliation.bDetectEnemies = true;
	SightConfig->DetectionByAffiliation.bDetectNeutrals = true;
	SightConfig->DetectionByAffiliation.bDetectFriendlies = true;
	Perception->ConfigureSense(*SightConfig);
	Perception->SetDominantSense(SightConfig->GetSenseImplementation());
	SetPerceptionComponent(*Perception);
}

void APatrolAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	Perception->OnTargetPerceptionUpdated.AddUniqueDynamic(this, &APatrolAIController::HandlePerception);
	GetWorldTimerManager().SetTimer(ThinkTimer, FTimerDelegate::CreateUObject(this, &APatrolAIController::Think), ThinkInterval, true,
		FMath::FRandRange(0.f, ThinkInterval));
}

void APatrolAIController::OnUnPossess()
{
	GetWorldTimerManager().ClearTimer(ThinkTimer);
	Super::OnUnPossess();
}

void APatrolAIController::HandlePerception(AActor* Actor, FAIStimulus Stimulus)
{
	if (!FCowboyWorld::IsPlayer(Actor))
	{
		return; // ignora ceilalti NPC
	}
	bCanSeeTarget = Stimulus.WasSuccessfullySensed();
	if (bCanSeeTarget)
	{
		Target = Actor;
		LastSeenTime = GetWorld()->GetTimeSeconds();
		if (State != EPatrolState::Chase)
		{
			SetState(EPatrolState::Chase);
		}
	}
}

void APatrolAIController::SetState(EPatrolState NewState)
{
	State = NewState;
	APatrolGuard* Guard = Cast<APatrolGuard>(GetPawn());
	if (!Guard)
	{
		return;
	}
	StopMovement();
	if (NewState == EPatrolState::Chase)
	{
		Guard->SetMoveSpeed(Guard->ChaseSpeed);
		Guard->NotifySpottedPlayer();
		if (UCowboyFeatureSubsystem* Subsystem = GetWorld()->GetSubsystem<UCowboyFeatureSubsystem>())
		{
			Subsystem->ShowMessage(FText::FromString(TEXT("Un gardian te-a vazut!")), 1.5f, FLinearColor(1.f, 0.55f, 0.3f));
		}
	}
	else
	{
		Guard->SetMoveSpeed(Guard->PatrolSpeed);
		Target.Reset();
	}
}

void APatrolAIController::Think()
{
	APatrolGuard* Guard = Cast<APatrolGuard>(GetPawn());
	if (!Guard || Guard->IsDead())
	{
		return;
	}
	const float Now = GetWorld()->GetTimeSeconds();
	APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);

	// Daca a fost lovit (ex: din spate), se intoarce dupa jucator chiar daca nu l-a vazut.
	if (Player && State != EPatrolState::Chase && Now - Guard->GetLastDamageTime() < 0.5f)
	{
		Target = Player;
		LastSeenTime = Now;
		SetState(EPatrolState::Chase);
	}

	if (State == EPatrolState::Chase)
	{
		if (bCanSeeTarget)
		{
			LastSeenTime = Now;
		}
		AActor* Chased = Target.Get();
		if (!Chased || !Player || Chased != Player || Now - LastSeenTime > Guard->ForgetSeconds)
		{
			// L-a pierdut (sau jucatorul a murit): se intoarce pe traseu.
			SetState(EPatrolState::Return);
			return;
		}
		ThinkChase(*Guard, *Chased);
		return;
	}
	ThinkPatrol(*Guard);
}

void APatrolAIController::ThinkChase(APatrolGuard& Guard, AActor& Player)
{
	const float Now = GetWorld()->GetTimeSeconds();
	if (Guard.DistanceTo2D(&Player) <= Guard.AttackRange)
	{
		StopMovement();
		if (Now >= NextAttackTime)
		{
			Guard.AttackTarget(&Player);
			NextAttackTime = Now + Guard.AttackCooldown;
		}
		else
		{
			Guard.FaceActor(&Player);
		}
		return;
	}
	MoveToActor(&Player, Guard.AttackRange * 0.6f);
}

void APatrolAIController::ThinkPatrol(APatrolGuard& Guard)
{
	if (Guard.PatrolPoints.Num() == 0)
	{
		return;
	}
	const float Now = GetWorld()->GetTimeSeconds();
	if (State == EPatrolState::Return)
	{
		// Se intoarce la cel mai apropiat punct al traseului, apoi patruleaza normal.
		float Best = TNumericLimits<float>::Max();
		for (int32 Index = 0; Index < Guard.PatrolPoints.Num(); ++Index)
		{
			const float Dist = FVector::DistSquared2D(Guard.PatrolPoints[Index], Guard.GetActorLocation());
			if (Dist < Best)
			{
				Best = Dist;
				PointIndex = Index;
			}
		}
		State = EPatrolState::Patrol;
		WaitUntil = 0.f;
	}

	const FVector Point = Guard.PatrolPoints[PointIndex % Guard.PatrolPoints.Num()];
	if (FVector::Dist2D(Point, Guard.GetActorLocation()) < 120.f)
	{
		// A ajuns: asteapta putin, apoi merge la urmatorul punct.
		if (WaitUntil <= 0.f)
		{
			WaitUntil = Now + WaitAtPoint;
		}
		else if (Now >= WaitUntil)
		{
			PointIndex = (PointIndex + 1) % Guard.PatrolPoints.Num();
			WaitUntil = 0.f;
		}
		return;
	}
	if (GetMoveStatus() != EPathFollowingStatus::Moving)
	{
		MoveToLocation(Point, 60.f);
	}
}
