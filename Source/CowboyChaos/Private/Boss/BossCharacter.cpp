// CowboyChaos - Boss (Raul)

#include "Boss/BossCharacter.h"
#include "Boss/BossAIController.h"
#include "Boss/BossProjectile.h"
#include "Core/CowboyWorld.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/DamageType.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

ABossCharacter::ABossCharacter()
{
	AIControllerClass = ABossAIController::StaticClass();
	MaxHealth = 600.f;
	ModelScale = 1.6f;
	BossName = FText::FromString(TEXT("Black Jack McGraw"));
}

void ABossCharacter::BeginPlay()
{
	Super::BeginPlay();
	GetCharacterMovement()->MaxWalkSpeed = PhaseSpeeds.IsValidIndex(0) ? PhaseSpeeds[0] : 330.f;
	HoldProp(CowboyAssets::Hammer, FVector(1.3f));
}

bool ABossCharacter::IsBusy() const
{
	return GetWorld()->GetTimeSeconds() < BusyUntil;
}

void ABossCharacter::SetBusy(float Seconds)
{
	BusyUntil = GetWorld()->GetTimeSeconds() + Seconds;
}

void ABossCharacter::OnDamaged(float Amount, AActor* Causer)
{
	const float Percent = GetHealthPercent();
	const int32 NewPhase = Percent <= 0.2f ? 3 : (Percent <= 0.5f ? 2 : 1);
	if (NewPhase > Phase && !IsDead() && Percent > 0.f)
	{
		Phase = NewPhase;
		if (PhaseSpeeds.IsValidIndex(Phase - 1))
		{
			GetCharacterMovement()->MaxWalkSpeed = PhaseSpeeds[Phase - 1];
		}
		FCowboyWorld::SpawnEffect(GetWorld(), CowboyAssets::FxSmoke, GetActorLocation(), 1.5f);
		OnPhaseChanged.Broadcast(Phase);
		BP_OnPhaseChanged(Phase);
	}
}

void ABossCharacter::StartMelee(AActor* Target)
{
	FaceActor(Target);
	PlayAttackAnimation(Phase >= 3 ? 1.3f : 1.f);
	SetBusy(Phase >= 3 ? 0.7f : 1.f);

	// Damage-ul vine la mijlocul animatiei, doar daca tinta mai e in raza (poti sa te feresti).
	FTimerHandle Timer;
	GetWorldTimerManager().SetTimer(Timer, FTimerDelegate::CreateUObject(this, &ABossCharacter::FinishMelee,
		TWeakObjectPtr<AActor>(Target)), Phase >= 3 ? 0.35f : 0.45f, false);
}

void ABossCharacter::FinishMelee(TWeakObjectPtr<AActor> Target)
{
	AActor* Victim = Target.Get();
	if (IsDead() || !Victim || DistanceTo2D(Victim) > MeleeRange * 1.25f)
	{
		return;
	}
	const float Damage = MeleeDamage * (Phase >= 3 ? 1.3f : 1.f);
	UGameplayStatics::ApplyDamage(Victim, Damage, GetController(), this, UDamageType::StaticClass());
	FCowboyWorld::PlaySound(GetWorld(), CowboyAssets::SoundHit, Victim->GetActorLocation());
	if (ACharacter* VictimCharacter = Cast<ACharacter>(Victim))
	{
		const FVector Push = (Victim->GetActorLocation() - GetActorLocation()).GetSafeNormal2D() * 600.f + FVector(0.f, 0.f, 250.f);
		VictimCharacter->LaunchCharacter(Push, true, true);
	}
}

void ABossCharacter::StartSlam()
{
	SetBusy(1.4f);
	LaunchCharacter(FVector(0.f, 0.f, 750.f), false, true);
	FCowboyWorld::PlaySound(GetWorld(), CowboyAssets::SoundDash, GetActorLocation());

	FTimerHandle Timer;
	GetWorldTimerManager().SetTimer(Timer, FTimerDelegate::CreateUObject(this, &ABossCharacter::FinishSlam), 0.85f, false);
}

void ABossCharacter::FinishSlam()
{
	if (IsDead())
	{
		return;
	}
	const FVector Feet = GetActorLocation() - FVector(0.f, 0.f, GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
	FCowboyWorld::SpawnEffect(GetWorld(), CowboyAssets::FxExplosion, Feet, 1.4f);
	FCowboyWorld::PlaySound(GetWorld(), CowboyAssets::SoundHit, Feet, 1.5f);

	APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	if (Player && DistanceTo2D(Player) <= SlamRadius)
	{
		UGameplayStatics::ApplyDamage(Player, SlamDamage, GetController(), this, UDamageType::StaticClass());
		if (ACharacter* PlayerCharacter = Cast<ACharacter>(Player))
		{
			const FVector Push = (Player->GetActorLocation() - GetActorLocation()).GetSafeNormal2D() * 900.f + FVector(0.f, 0.f, 450.f);
			PlayerCharacter->LaunchCharacter(Push, true, true);
		}
	}
}

void ABossCharacter::StartThrow(AActor* Target)
{
	FaceActor(Target);
	PlayAttackAnimation(1.1f);
	SetBusy(0.9f);

	FTimerHandle Timer;
	GetWorldTimerManager().SetTimer(Timer, FTimerDelegate::CreateUObject(this, &ABossCharacter::ReleaseThrow,
		TWeakObjectPtr<AActor>(Target)), 0.35f, false);
}

void ABossCharacter::ReleaseThrow(TWeakObjectPtr<AActor> Target)
{
	AActor* Victim = Target.Get();
	if (IsDead() || !Victim)
	{
		return;
	}
	const FVector Start = GetActorLocation() + GetActorForwardVector() * 90.f + FVector(0.f, 0.f, 120.f);
	ABossProjectile::Launch(this, Start, Victim->GetActorLocation(), ThrowDamage, ThrowRadius);
	// In faza 3 arunca inca doua sticle, putin in stanga si in dreapta.
	if (Phase >= 3)
	{
		const FVector Side = GetActorRightVector() * 300.f;
		ABossProjectile::Launch(this, Start, Victim->GetActorLocation() + Side, ThrowDamage, ThrowRadius);
		ABossProjectile::Launch(this, Start, Victim->GetActorLocation() - Side, ThrowDamage, ThrowRadius);
	}
}
