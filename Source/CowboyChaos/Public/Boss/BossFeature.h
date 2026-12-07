// CowboyChaos - Boss (Raul)
// Construieste arena din sud-vest, creeaza boss-ul, afiseaza bara lui si da victoria cand moare.

#pragma once

#include "CoreMinimal.h"
#include "Core/CowboyFeature.h"
#include "Core/CowboyWidget.h"
#include "BossFeature.generated.h"

class ABossCharacter;
class ACowboyNPC;
class UProgressBar;
class UTextBlock;

/** Bara de viata a boss-ului (sus, la mijloc). */
UCLASS()
class COWBOYCHAOS_API UBossHealthWidget : public UCowboyWidget
{
	GENERATED_BODY()

public:
	void SetBoss(const FText& Name, float Percent, int32 Phase);

protected:
	virtual void BuildWidgetTree() override;

private:
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Title;

	UPROPERTY(Transient)
	TObjectPtr<UProgressBar> Bar;
};

UCLASS()
class COWBOYCHAOS_API UBossFeature : public UCowboyFeature
{
	GENERATED_BODY()

public:
	/** Centrul arenei (camp liber la sud-vest de sat) si raza ei. */
	static constexpr float ArenaX = -1200.f;
	static constexpr float ArenaY = -2300.f;
	static constexpr float ArenaRadius = 1250.f;

	virtual int32 GetStartOrder() const override { return 50; }
	virtual void StartFeature() override;
	virtual void OnPlayerPawnReady(APawn* Pawn, APlayerController* Controller) override;
	virtual void AppendSelfTestReport(TArray<FString>& OutLines) const override;

	ABossCharacter* GetBoss() const { return Boss.Get(); }

private:
	void BuildArena();
	void SpawnBoss();
	void UpdateFight();
	void StartFight();
	void SpawnMinions();
	void ShowVictory();
	void HandleBossDied(ACowboyNPC* Npc);
	void HandlePhaseChanged(int32 NewPhase);

	TWeakObjectPtr<ABossCharacter> Boss;

	UPROPERTY()
	TObjectPtr<UBossHealthWidget> Bar;

	FTimerHandle FightTimer;
	bool bFightStarted = false;
	bool bBossDefeated = false;
	bool bIntroShown = false;
};
