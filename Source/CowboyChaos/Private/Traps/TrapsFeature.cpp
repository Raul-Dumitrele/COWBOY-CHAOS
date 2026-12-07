// CowboyChaos - Capcane (Dimi)

#include "Traps/TrapsFeature.h"
#include "Traps/CowboyTrap.h"
#include "Core/CowboyFeatureSubsystem.h"
#include "Core/CowboyNPC.h"
#include "Core/CowboyWorld.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"

template <class TTrap>
TTrap* UTrapsFeature::PlaceTrap(float X, float Y)
{
	FVector Ground;
	if (!FCowboyWorld::FindGround(GetWorld(), FVector2D(X, Y), Ground))
	{
		return nullptr;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	TTrap* Trap = GetWorld()->SpawnActor<TTrap>(Ground, FRotator(0.f, FMath::FRandRange(0.f, 90.f), 0.f), Params);
	if (Trap)
	{
		Traps.Add(Trap);
	}
	return Trap;
}

void UTrapsFeature::StartFeature()
{
	// "Aleea capcanelor": de la start spre campul din sud (unde sunt traseul si arena).
	ASpikeTrap* FirstSpikes = PlaceTrap<ASpikeTrap>(6400.f, -900.f);
	PlaceTrap<ABearTrap>(6100.f, -1250.f);
	PlaceTrap<AFireTrap>(5750.f, -1500.f);
	PlaceTrap<ASpikeTrap>(5400.f, -1750.f);
	PlaceTrap<ASpikeTrap>(5150.f, -1550.f);
	PlaceTrap<AFireTrap>(4700.f, -2000.f);
	PlaceTrap<ABearTrap>(4300.f, -1800.f);
	// Langa traseul de wall jump si pe drumul spre arena.
	PlaceTrap<AFireTrap>(2300.f, -2000.f);
	PlaceTrap<ASpikeTrap>(1600.f, -2200.f);
	PlaceTrap<ABearTrap>(800.f, -2000.f);
	PlaceTrap<AFireTrap>(200.f, -2400.f);

	if (FParse::Param(FCommandLine::Get(), TEXT("CowboySelfTest")) && FirstSpikes)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		TestDummy = GetWorld()->SpawnActor<ACowboyNPC>(FirstSpikes->GetActorLocation() + FVector(0.f, 0.f, 95.f), FRotator::ZeroRotator, Params);
		if (TestDummy.IsValid())
		{
			TestDummy->MaxHealth = 1000.f;
			TestDummy->Health = 1000.f;
		}
	}
	GetFeatureSubsystem()->AddKeyHint(FText::FromString(TEXT("Atentie la capcane: tepi, capcane de urs, foc!")));
}

void UTrapsFeature::AppendSelfTestReport(TArray<FString>& OutLines) const
{
	int32 Spikes = 0, Bears = 0, Fires = 0, Hits = 0;
	for (const TWeakObjectPtr<ACowboyTrap>& Trap : Traps)
	{
		if (!Trap.IsValid())
		{
			continue;
		}
		Spikes += Trap->IsA<ASpikeTrap>();
		Bears += Trap->IsA<ABearTrap>();
		Fires += Trap->IsA<AFireTrap>();
		Hits += Trap->GetHitCount();
	}
	OutLines.Add(FString::Printf(TEXT("Capcane: %d tepi, %d de urs, %d de foc; lovituri date: %d"), Spikes, Bears, Fires, Hits));
	if (TestDummy.IsValid())
	{
		OutLines.Add(FString::Printf(TEXT("Test NPC pe tepi: viata %.0f / 1000 -> %s"), TestDummy->Health,
			TestDummy->Health < 1000.f ? TEXT("OK (a primit damage)") : TEXT("ESUAT")));
	}
}
