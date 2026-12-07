// CowboyChaos - Boss (Raul)

#include "Boss/BossAIController.h"
#include "Boss/BossCharacter.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

void ABossAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	GetWorldTimerManager().SetTimer(ThinkTimer, FTimerDelegate::CreateUObject(this, &ABossAIController::Think), ThinkInterval, true);
}

void ABossAIController::OnUnPossess()
{
	GetWorldTimerManager().ClearTimer(ThinkTimer);
	Super::OnUnPossess();
}

void ABossAIController::Think()
{
	ABossCharacter* Boss = Cast<ABossCharacter>(GetPawn());
	if (!Boss || Boss->IsDead() || !bFightActive)
	{
		return;
	}
	APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Player)
	{
		StopMovement(); // jucatorul a murit
		return;
	}
	if (Boss->IsBusy())
	{
		return;
	}

	const float Now = GetWorld()->GetTimeSeconds();
	const float Distance = Boss->DistanceTo2D(Player);
	const int32 Phase = Boss->GetPhase();
	// Cu cat faza e mai mare, cu atat atacurile vin mai des.
	const float Cooldown = Phase >= 3 ? 0.6f : (Phase == 2 ? 0.8f : 1.f);

	if (Phase >= 2 && Now >= NextSlamTime && Distance < Boss->SlamRadius)
	{
		StopMovement();
		Boss->StartSlam();
		NextSlamTime = Now + 7.f * Cooldown;
		return;
	}
	if (Distance <= Boss->MeleeRange && Now >= NextMeleeTime)
	{
		StopMovement();
		Boss->StartMelee(Player);
		NextMeleeTime = Now + 2.2f * Cooldown;
		return;
	}
	if (Distance > 800.f && Now >= NextThrowTime)
	{
		StopMovement();
		Boss->StartThrow(Player);
		NextThrowTime = Now + 4.f * Cooldown;
		return;
	}
	MoveToActor(Player, Boss->MeleeRange * 0.5f);
}
