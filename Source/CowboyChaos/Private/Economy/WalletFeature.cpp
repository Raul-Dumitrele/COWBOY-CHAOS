// CowboyChaos - Economie (Bobo)

#include "Economy/WalletFeature.h"
#include "Core/CowboyFeatureSubsystem.h"
#include "Core/CowboyPlayerBridge.h"
#include "Core/CowboyWorld.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Misc/CommandLine.h"
#include "TimerManager.h"

void UWalletFeature::StartFeature()
{
	UWorld* World = GetWorld();
	// Inamicii de pe harta + cei care apar mai tarziu (ex: ajutoarele boss-ului) lasa o moneda la moarte.
	for (TActorIterator<AActor> It(World); It; ++It)
	{
		WatchEnemy(*It);
	}
	SpawnHandle = World->AddOnActorSpawnedHandler(FOnActorSpawned::FDelegate::CreateUObject(this, &UWalletFeature::HandleActorSpawned));
	World->GetTimerManager().SetTimer(AbsorbTimer, FTimerDelegate::CreateUObject(this, &UWalletFeature::AbsorbBlueprintCoins), 0.2f, true);
}

void UWalletFeature::OnPlayerPawnReady(APawn* Pawn, APlayerController* Controller)
{
	UpdateCoinsText();
	if (!bSelfTestCoinsGiven && FParse::Param(FCommandLine::Get(), TEXT("CowboySelfTest")))
	{
		// Auto-test: punem 3 monede direct in variabila Blueprint-ului; portofelul trebuie sa le preia.
		bSelfTestCoinsGiven = true;
		FCowboyPlayerBridge::SetCoins(Pawn, 3);
	}
}

void UWalletFeature::WatchEnemy(AActor* Actor)
{
	if (Actor && Actor->GetClass()->GetName() == CowboyAssets::EnemyClassName)
	{
		Actor->OnDestroyed.AddUniqueDynamic(this, &UWalletFeature::HandleEnemyDestroyed);
	}
}

void UWalletFeature::HandleActorSpawned(AActor* Actor)
{
	WatchEnemy(Actor);
}

void UWalletFeature::HandleEnemyDestroyed(AActor* DestroyedActor)
{
	UWorld* World = GetWorld();
	if (!World || World->bIsTearingDown || !DestroyedActor)
	{
		return;
	}
	UClass* CoinClass = LoadClass<AActor>(nullptr, CowboyAssets::CoinClass);
	if (!CoinClass)
	{
		return;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	// Putin intr-o parte, ca sa nu se suprapuna cu materialele lasate de acelasi inamic.
	if (World->SpawnActor<AActor>(CoinClass, DestroyedActor->GetActorLocation() + FVector(60.f, 0.f, 0.f), FRotator::ZeroRotator, Params))
	{
		++CoinsDropped;
	}
}

void UWalletFeature::AbsorbBlueprintCoins()
{
	APawn* Pawn = GetPlayerPawn();
	int32 BlueprintCoins = 0;
	if (!Pawn || !FCowboyPlayerBridge::GetCoins(Pawn, BlueprintCoins) || BlueprintCoins <= 0)
	{
		return;
	}
	// Golim contorul Blueprint-ului (victoria vine acum de la boss, nu de la 10 monede).
	FCowboyPlayerBridge::SetCoins(Pawn, 0);
	TotalCollected += BlueprintCoins;
	AddCoins(BlueprintCoins);
}

void UWalletFeature::AddCoins(int32 Amount)
{
	Coins = FMath::Max(0, Coins + Amount);
	UpdateCoinsText();
	OnWalletChanged.Broadcast(Coins);
}

bool UWalletFeature::TrySpend(int32 Price)
{
	if (Price < 0 || Coins < Price)
	{
		return false;
	}
	AddCoins(-Price);
	return true;
}

void UWalletFeature::UpdateCoinsText()
{
	if (APawn* Pawn = GetPlayerPawn())
	{
		FCowboyPlayerBridge::SetCoinsText(Pawn, FText::FromString(FString::Printf(TEXT("%d Coins"), Coins)));
	}
}

void UWalletFeature::AppendSelfTestReport(TArray<FString>& OutLines) const
{
	int32 BlueprintCoins = -1;
	FCowboyPlayerBridge::GetCoins(GetPlayerPawn(), BlueprintCoins);
	OutLines.Add(FString::Printf(TEXT("Portofel: %d monede (preluate %d din Blueprint, contor BP=%d), monede lasate de inamici: %d -> %s"),
		Coins, TotalCollected, BlueprintCoins, CoinsDropped, TotalCollected >= 3 && BlueprintCoins == 0 ? TEXT("OK") : TEXT("ESUAT")));
}
