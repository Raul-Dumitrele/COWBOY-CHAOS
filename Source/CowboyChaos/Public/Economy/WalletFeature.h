// CowboyChaos - Economie (Bobo)
// Portofelul jucatorului: monedele culese (BD_Coin) intra aici si pot fi cheltuite la magazin.
// Inamicii invinsi lasa cate o moneda.

#pragma once

#include "CoreMinimal.h"
#include "Core/CowboyFeature.h"
#include "WalletFeature.generated.h"

DECLARE_MULTICAST_DELEGATE_OneParam(FOnWalletChanged, int32 /*NewCoins*/);

UCLASS()
class COWBOYCHAOS_API UWalletFeature : public UCowboyFeature
{
	GENERATED_BODY()

public:
	virtual int32 GetStartOrder() const override { return 15; }
	virtual void StartFeature() override;
	virtual void OnPlayerPawnReady(APawn* Pawn, APlayerController* Controller) override;
	virtual void AppendSelfTestReport(TArray<FString>& OutLines) const override;

	int32 GetCoins() const { return Coins; }
	void AddCoins(int32 Amount);

	/** Plateste daca ai destui bani. Returneaza false (si nu scade nimic) daca nu ai. */
	bool TrySpend(int32 Price);

	FOnWalletChanged OnWalletChanged;

private:
	/** Muta monedele din variabila Coins a Blueprint-ului in portofel (de 5 ori pe secunda). */
	void AbsorbBlueprintCoins();
	void UpdateCoinsText();

	void WatchEnemy(AActor* Actor);
	void HandleActorSpawned(AActor* Actor);

	UFUNCTION()
	void HandleEnemyDestroyed(AActor* DestroyedActor);

	int32 Coins = 0;
	int32 TotalCollected = 0;
	int32 CoinsDropped = 0;
	FTimerHandle AbsorbTimer;
	FDelegateHandle SpawnHandle;
	bool bSelfTestCoinsGiven = false;
};
