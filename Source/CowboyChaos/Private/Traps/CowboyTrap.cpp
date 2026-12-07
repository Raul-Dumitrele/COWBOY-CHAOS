// CowboyChaos - Capcane (Dimi)

#include "Traps/CowboyTrap.h"
#include "Core/CowboyFeatureSubsystem.h"
#include "Core/CowboyWorld.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/DamageType.h"
#include "Kismet/GameplayStatics.h"
#include "Particles/ParticleSystem.h"
#include "Particles/ParticleSystemComponent.h"
#include "TimerManager.h"

namespace
{
	const FLinearColor MetalColor(0.32f, 0.32f, 0.34f);
	const FLinearColor RustColor(0.45f, 0.22f, 0.12f);
	const FLinearColor WarningColor(0.85f, 0.65f, 0.1f);
}

// ======================= Baza =======================

ACowboyTrap::ACowboyTrap()
{
	PrimaryActorTick.bCanEverTick = false; // capcanele merg pe timere
	Zone = CreateDefaultSubobject<UBoxComponent>(TEXT("Zone"));
	Zone->SetBoxExtent(FVector(90.f, 90.f, 60.f));
	Zone->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	SetRootComponent(Zone);
}

UStaticMeshComponent* ACowboyTrap::AddPiece(const TCHAR* MeshPath, const FVector& Location, const FVector& Scale, const FLinearColor& Color,
	const FRotator& Rotation)
{
	UStaticMeshComponent* Piece = NewObject<UStaticMeshComponent>(this);
	Piece->SetStaticMesh(FCowboyWorld::Load<UStaticMesh>(MeshPath));
	Piece->SetupAttachment(Zone);
	Piece->SetRelativeLocationAndRotation(Location, Rotation);
	Piece->SetRelativeScale3D(Scale);
	Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Piece->RegisterComponent();
	FCowboyWorld::Tint(Piece, Color);
	return Piece;
}

bool ACowboyTrap::IsVictim(const AActor* Actor)
{
	return Actor && Actor->IsA<APawn>();
}

void ACowboyTrap::HurtActor(AActor* Victim, float Amount)
{
	if (!IsVictim(Victim))
	{
		return;
	}
	// Prin ApplyDamage: jucatorul (Blueprint) il primeste pe "AnyDamage", NPC-urile pe TakeDamage.
	UGameplayStatics::ApplyDamage(Victim, Amount, nullptr, this, UDamageType::StaticClass());
	FCowboyWorld::SpawnEffect(GetWorld(), CowboyAssets::FxBlood, Victim->GetActorLocation(), 0.5f);
	++HitCount;
	BP_OnTrapHit(Victim);
}

int32 ACowboyTrap::DamageActorsInZone(float Amount)
{
	TArray<AActor*> Inside;
	Zone->GetOverlappingActors(Inside, APawn::StaticClass());
	for (AActor* Victim : Inside)
	{
		HurtActor(Victim, Amount);
	}
	return Inside.Num();
}

// ======================= Tepi =======================
// Actorul sta cu originea in centrul zonei (60 cm deasupra solului), deci solul e la Z = -60.

ASpikeTrap::ASpikeTrap()
{
	Damage = 20.f;
}

void ASpikeTrap::BeginPlay()
{
	Super::BeginPlay();
	// Placa de baza + 9 tepi (conuri) in grila.
	AddPiece(CowboyAssets::Cube, FVector(0.f, 0.f, -58.f), FVector(1.8f, 1.8f, 0.06f), RustColor);
	for (int32 X = -1; X <= 1; ++X)
	{
		for (int32 Y = -1; Y <= 1; ++Y)
		{
			Spikes.Add(AddPiece(CowboyAssets::Cone, FVector(X * 55.f, Y * 55.f, 0.f), FVector(0.25f, 0.25f, 0.6f), MetalColor));
		}
	}
	SetSpikesUp(false);
	GetWorldTimerManager().SetTimer(CycleTimer, FTimerDelegate::CreateUObject(this, &ASpikeTrap::RaiseSpikes), CycleSeconds, true,
		FMath::FRandRange(0.5f, CycleSeconds));
}

void ASpikeTrap::SetSpikesUp(bool bUp)
{
	for (UStaticMeshComponent* Spike : Spikes)
	{
		FVector Location = Spike->GetRelativeLocation();
		Location.Z = bUp ? -30.f : -78.f; // jos = doar varfurile ies din placa
		Spike->SetRelativeLocation(Location);
	}
}

void ASpikeTrap::RaiseSpikes()
{
	SetSpikesUp(true);
	FCowboyWorld::PlaySound(GetWorld(), CowboyAssets::SoundWhoosh, GetActorLocation(), 0.6f);
	DamageActorsInZone(Damage);
	FTimerHandle DownTimer;
	GetWorldTimerManager().SetTimer(DownTimer, FTimerDelegate::CreateUObject(this, &ASpikeTrap::LowerSpikes), UpSeconds, false);
}

void ASpikeTrap::LowerSpikes()
{
	SetSpikesUp(false);
}

// ======================= Capcana de urs =======================

ABearTrap::ABearTrap()
{
	Damage = 30.f;
	Zone->SetBoxExtent(FVector(55.f, 55.f, 60.f));
}

void ABearTrap::BeginPlay()
{
	Super::BeginPlay();
	AddPiece(CowboyAssets::Cylinder, FVector(0.f, 0.f, -58.f), FVector(1.f, 1.f, 0.04f), MetalColor);
	AddPiece(CowboyAssets::Cylinder, FVector(0.f, 0.f, -55.f), FVector(0.25f, 0.25f, 0.05f), WarningColor); // placa de declansare
	// Doua "falci" care se ridica si se inchid.
	for (const float Side : { -1.f, 1.f })
	{
		Jaws.Add(AddPiece(CowboyAssets::Cube, FVector(0.f, Side * 45.f, -55.f), FVector(1.f, 0.06f, 0.18f), RustColor));
	}
	SetJawsClosed(false);
}

void ABearTrap::SetJawsClosed(bool bClosed)
{
	for (int32 Index = 0; Index < Jaws.Num(); ++Index)
	{
		const float Side = Index == 0 ? -1.f : 1.f;
		// Deschis: falcile stau intinse pe jos. Inchis: se ridica si se ating la mijloc.
		Jaws[Index]->SetRelativeLocation(FVector(0.f, Side * (bClosed ? 8.f : 45.f), bClosed ? -35.f : -55.f));
		Jaws[Index]->SetRelativeRotation(FRotator(0.f, 0.f, bClosed ? Side * -70.f : 0.f));
	}
}

void ABearTrap::NotifyActorBeginOverlap(AActor* OtherActor)
{
	Super::NotifyActorBeginOverlap(OtherActor);
	if (!bArmed || !IsVictim(OtherActor))
	{
		return;
	}
	bArmed = false;
	SetJawsClosed(true);
	FCowboyWorld::PlaySound(GetWorld(), CowboyAssets::SoundHit, GetActorLocation(), 1.2f);
	HurtActor(OtherActor, Damage);

	// Victima nu se mai poate misca un timp.
	if (ACharacter* Character = Cast<ACharacter>(OtherActor))
	{
		Character->GetCharacterMovement()->DisableMovement();
		if (FCowboyWorld::IsPlayer(Character))
		{
			if (UCowboyFeatureSubsystem* Subsystem = GetWorld()->GetSubsystem<UCowboyFeatureSubsystem>())
			{
				Subsystem->ShowMessage(FText::FromString(TEXT("Ai calcat intr-o capcana de urs!")), 2.f, FLinearColor(1.f, 0.4f, 0.3f));
			}
		}
	}
	FTimerHandle ReleaseTimer;
	GetWorldTimerManager().SetTimer(ReleaseTimer, FTimerDelegate::CreateUObject(this, &ABearTrap::Release,
		TWeakObjectPtr<AActor>(OtherActor)), HoldSeconds, false);
}

void ABearTrap::Release(TWeakObjectPtr<AActor> Victim)
{
	if (ACharacter* Character = Cast<ACharacter>(Victim.Get()))
	{
		Character->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	}
	FTimerHandle RearmTimer;
	GetWorldTimerManager().SetTimer(RearmTimer, FTimerDelegate::CreateUObject(this, &ABearTrap::Rearm), RearmSeconds, false);
}

void ABearTrap::Rearm()
{
	SetJawsClosed(false);
	bArmed = true;
}

// ======================= Gura de foc =======================
// Zona e mai inalta (120 cm in sus si in jos), deci solul e la Z = -120.

AFireTrap::AFireTrap()
{
	Damage = 8.f;
	Zone->SetBoxExtent(FVector(80.f, 80.f, 120.f));

	Flames = CreateDefaultSubobject<UParticleSystemComponent>(TEXT("Flames"));
	Flames->SetupAttachment(Zone);
	Flames->SetRelativeLocation(FVector(0.f, 0.f, -115.f));
	Flames->bAutoActivate = false;
}

void AFireTrap::BeginPlay()
{
	Super::BeginPlay();
	AddPiece(CowboyAssets::Cylinder, FVector(0.f, 0.f, -118.f), FVector(1.2f, 1.2f, 0.06f), FLinearColor(0.12f, 0.1f, 0.1f));
	AddPiece(CowboyAssets::Cylinder, FVector(0.f, 0.f, -114.f), FVector(0.6f, 0.6f, 0.04f), FLinearColor(0.9f, 0.3f, 0.05f));
	Flames->SetTemplate(FCowboyWorld::Load<UParticleSystem>(CowboyAssets::FxFireSmall));
	Flames->SetRelativeScale3D(FVector(1.3f));
	GetWorldTimerManager().SetTimer(CycleTimer, FTimerDelegate::CreateUObject(this, &AFireTrap::StartBurning), CycleSeconds, true,
		FMath::FRandRange(0.5f, CycleSeconds));
}

void AFireTrap::StartBurning()
{
	Flames->Activate(true);
	BurnEndTime = GetWorld()->GetTimeSeconds() + BurnSeconds;
	GetWorldTimerManager().SetTimer(BurnTimer, FTimerDelegate::CreateUObject(this, &AFireTrap::BurnTick), BurnInterval, true, 0.f);
}

void AFireTrap::BurnTick()
{
	if (GetWorld()->GetTimeSeconds() >= BurnEndTime)
	{
		StopBurning();
		return;
	}
	DamageActorsInZone(Damage);
}

void AFireTrap::StopBurning()
{
	GetWorldTimerManager().ClearTimer(BurnTimer);
	Flames->Deactivate();
}
