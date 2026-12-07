// CowboyChaos - AI care patruleaza (Dimi)

#include "Patrol/PatrolFeature.h"
#include "Patrol/PatrolAIController.h"
#include "Patrol/PatrolGuard.h"
#include "Core/CowboyFeatureSubsystem.h"
#include "Core/CowboyWorld.h"
#include "Engine/World.h"
#include "NavigationSystem.h"

APatrolGuard* UPatrolFeature::SpawnGuard(const TArray<FVector2D>& Route)
{
	UWorld* World = GetWorld();
	UNavigationSystemV1* NavSystem = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);

	// Fiecare punct: pe sol, apoi "lipit" de NavMesh ca AI-ul sa poata ajunge la el.
	TArray<FVector> Points;
	for (const FVector2D& XY : Route)
	{
		FVector Ground;
		if (!FCowboyWorld::FindGround(World, XY, Ground))
		{
			continue;
		}
		FNavLocation OnNav;
		if (NavSystem && NavSystem->ProjectPointToNavigation(Ground, OnNav, FVector(200.f, 200.f, 300.f)))
		{
			Ground = OnNav.Location;
		}
		Points.Add(Ground);
	}
	if (Points.Num() < 2)
	{
		return nullptr;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	APatrolGuard* Guard = World->SpawnActorDeferred<APatrolGuard>(APatrolGuard::StaticClass(),
		FTransform(FRotator::ZeroRotator, Points[0] + FVector(0.f, 0.f, 100.f)), nullptr, nullptr, Params.SpawnCollisionHandlingOverride);
	if (!Guard)
	{
		return nullptr;
	}
	Guard->PatrolPoints = Points;
	Guard->FinishSpawning(FTransform(FRotator::ZeroRotator, Points[0] + FVector(0.f, 0.f, 100.f)));
	Guards.Add(Guard);
	return Guard;
}

void UPatrolFeature::StartFeature()
{
	// Traseul 1: in jurul traseului de wall jump (sud).
	SpawnGuard({ { 2500.f, -1600.f }, { 3600.f, -1600.f }, { 3600.f, -2900.f }, { 2500.f, -2900.f } });
	// Traseul 2: campul din sud-est, langa drumul de la start.
	SpawnGuard({ { 7500.f, -1500.f }, { 8500.f, -1500.f }, { 8500.f, -2500.f }, { 7500.f, -2500.f } });
	// Traseul 3: in spatele caselor din nord.
	SpawnGuard({ { 1000.f, 3300.f }, { 3000.f, 3300.f }, { 3000.f, 4200.f }, { 1000.f, 4200.f } });

	GetFeatureSubsystem()->AddKeyHint(FText::FromString(TEXT("Gardieni cu sabie patruleaza - ocoleste-i sau infrunta-i!")));
}

void UPatrolFeature::AppendSelfTestReport(TArray<FString>& OutLines) const
{
	int32 Alive = 0;
	int32 Moved = 0;
	for (const TWeakObjectPtr<APatrolGuard>& Guard : Guards)
	{
		if (!Guard.IsValid())
		{
			continue;
		}
		++Alive;
		const float Distance = FVector::Dist2D(Guard->GetActorLocation(), Guard->GetSpawnLocation());
		Moved += Distance > 100.f;
		const APatrolAIController* AI = Cast<APatrolAIController>(Guard->GetController());
		OutLines.Add(FString::Printf(TEXT("Gardian %s: %.0f cm de la start, AI=%s, stare=%d"), *Guard->GetName(), Distance,
			AI ? TEXT("da") : TEXT("nu"), AI ? static_cast<int32>(AI->GetPatrolState()) : -1));
	}
	OutLines.Add(FString::Printf(TEXT("Patrula: %d gardieni, %d s-au miscat pe traseu -> %s"), Alive, Moved,
		Alive == 3 && Moved == 3 ? TEXT("OK") : TEXT("ESUAT")));
}
