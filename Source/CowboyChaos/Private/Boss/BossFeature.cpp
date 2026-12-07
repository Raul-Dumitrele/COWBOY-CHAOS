// CowboyChaos - Boss (Raul)

#include "Boss/BossFeature.h"
#include "Boss/BossAIController.h"
#include "Boss/BossCharacter.h"
#include "Core/CowboyFeatureSubsystem.h"
#include "Core/CowboyWorld.h"
#include "Inventory/ItemPickup.h"
#include "Items/CowboyItemTypes.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/World.h"
#include "GameFramework/DamageType.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

namespace
{
	const TCHAR* EnemyBlueprintPath = TEXT("/Game/Blueprints/BP_EnemyAI.BP_EnemyAI_C");
	const FLinearColor BossRed(1.f, 0.35f, 0.25f);
}

// ======================= Bara boss =======================

void UBossHealthWidget::BuildWidgetTree()
{
	SetVisibility(ESlateVisibility::HitTestInvisible);
	UVerticalBox* Box = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Title = MakeText(FText::GetEmpty(), 24, FLinearColor(1.f, 0.82f, 0.4f), true);
	Title->SetJustification(ETextJustify::Center);
	if (UVerticalBoxSlot* TitleSlot = Box->AddChildToVerticalBox(Title))
	{
		TitleSlot->SetHorizontalAlignment(HAlign_Center);
	}
	Bar = MakeBar(FLinearColor(0.75f, 0.08f, 0.06f));
	Box->AddChildToVerticalBox(WrapInSize(Bar, 640.f, 22.f));
	PlaceOnCanvas(Box, FAnchors(0.5f, 0.f), FVector2D(0.5f, 0.f), FVector2D(0.f, 24.f));
}

void UBossHealthWidget::SetBoss(const FText& Name, float Percent, int32 Phase)
{
	Title->SetText(FText::FromString(FString::Printf(TEXT("%s  -  faza %d"), *Name.ToString(), Phase)));
	Bar->SetPercent(Percent);
}

// ======================= Sistem =======================

void UBossFeature::StartFeature()
{
	BuildArena();
	SpawnBoss();
	GetWorld()->GetTimerManager().SetTimer(FightTimer, FTimerDelegate::CreateUObject(this, &UBossFeature::UpdateFight), 0.2f, true);
}

void UBossFeature::OnPlayerPawnReady(APawn* Pawn, APlayerController* Controller)
{
	if (!bIntroShown)
	{
		bIntroShown = true;
		GetFeatureSubsystem()->ShowMessage(FText::FromString(TEXT("Seful banditilor, Black Jack McGraw, te asteapta in arena din sud-vest (urmeaza fumul)!")),
			7.f, FLinearColor(1.f, 0.8f, 0.4f));
	}
}

void UBossFeature::BuildArena()
{
	UWorld* World = GetWorld();
	// Cerc de butoaie, cu o intrare spre sat (nord-est).
	const float EntranceAngle = 34.f;
	for (float Angle = 0.f; Angle < 360.f; Angle += 15.f)
	{
		if (FMath::Abs(FMath::FindDeltaAngleDegrees(Angle, EntranceAngle)) < 22.f)
		{
			continue;
		}
		const float Radians = FMath::DegreesToRadians(Angle);
		const FVector2D Spot(ArenaX + ArenaRadius * FMath::Cos(Radians), ArenaY + ArenaRadius * FMath::Sin(Radians));
		FCowboyWorld::SpawnProp(World, CowboyAssets::Barrel, Spot, Angle, FVector(1.4f));
	}
	// Torte pe stalpii intrarii si fum in mijloc, ca sa se vada de departe.
	for (const float Side : { -26.f, 26.f })
	{
		const float Radians = FMath::DegreesToRadians(EntranceAngle + Side);
		const FVector2D Spot(ArenaX + ArenaRadius * FMath::Cos(Radians), ArenaY + ArenaRadius * FMath::Sin(Radians));
		FCowboyWorld::SpawnProp(World, CowboyAssets::Barrel, Spot, 0.f, FVector(1.6f, 1.6f, 2.2f));
		FVector Ground;
		if (FCowboyWorld::FindGround(World, Spot, Ground))
		{
			FCowboyWorld::SpawnEffect(World, CowboyAssets::FxFireSmall, Ground + FVector(0.f, 0.f, 230.f), 1.2f);
		}
	}
	FVector Center;
	if (FCowboyWorld::FindGround(World, FVector2D(ArenaX, ArenaY), Center))
	{
		FCowboyWorld::SpawnEffect(World, CowboyAssets::FxSmoke, Center + FVector(-400.f, -400.f, 0.f), 4.f);
	}
	// Decor: roti de caruta si lazi.
	FCowboyWorld::SpawnProp(World, CowboyAssets::WagonWheel, FVector2D(ArenaX - 700.f, ArenaY + 300.f), 20.f, FVector(1.f), 60.f);
	FCowboyWorld::SpawnProp(World, CowboyAssets::Crate, FVector2D(ArenaX + 500.f, ArenaY - 650.f), 10.f, FVector(3.f));
	FCowboyWorld::SpawnProp(World, CowboyAssets::Crate2, FVector2D(ArenaX - 400.f, ArenaY - 800.f), 50.f, FVector(3.f));
}

void UBossFeature::SpawnBoss()
{
	UWorld* World = GetWorld();
	FVector Ground;
	if (!FCowboyWorld::FindGround(World, FVector2D(ArenaX, ArenaY), Ground))
	{
		return;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	// Boss-ul priveste spre intrarea arenei.
	Boss = World->SpawnActor<ABossCharacter>(Ground + FVector(0.f, 0.f, 160.f), FRotator(0.f, 34.f, 0.f), Params);
	if (Boss.IsValid())
	{
		Boss->OnDied.AddUObject(this, &UBossFeature::HandleBossDied);
		Boss->OnPhaseChanged.AddUObject(this, &UBossFeature::HandlePhaseChanged);
	}
}

void UBossFeature::UpdateFight()
{
	ABossCharacter* BossActor = Boss.Get();
	APawn* Player = GetPlayerPawn();
	if (!BossActor || bBossDefeated)
	{
		return;
	}
	if (!bFightStarted && Player && FVector::Dist2D(Player->GetActorLocation(), FVector(ArenaX, ArenaY, 0.f)) < ArenaRadius + 200.f)
	{
		StartFight();
	}
	// Boss-ul raneste orice: cand e lovit prima data, incepe lupta chiar daca jucatorul e afara.
	if (!bFightStarted && BossActor->Health < BossActor->MaxHealth)
	{
		StartFight();
	}
	if (Bar)
	{
		Bar->SetBoss(BossActor->BossName, BossActor->GetHealthPercent(), BossActor->GetPhase());
		Bar->SetVisibility(Player ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}

void UBossFeature::StartFight()
{
	bFightStarted = true;
	if (ABossAIController* AI = Boss.IsValid() ? Cast<ABossAIController>(Boss->GetController()) : nullptr)
	{
		AI->SetFightActive(true);
	}
	if (!Bar && GetPlayerController())
	{
		Bar = CreateWidget<UBossHealthWidget>(GetPlayerController(), UBossHealthWidget::StaticClass());
		Bar->AddToViewport(15);
	}
	GetFeatureSubsystem()->ShowMessage(FText::FromString(TEXT("BLACK JACK: Orasul asta e prea mic pentru amandoi, cowboy!")), 4.f, BossRed);
}

void UBossFeature::HandlePhaseChanged(int32 NewPhase)
{
	UCowboyFeatureSubsystem* Subsystem = GetFeatureSubsystem();
	if (NewPhase == 2)
	{
		Subsystem->ShowMessage(FText::FromString(TEXT("Black Jack se infurie! Atentie la saritura lui (fugi cand sare)!")), 4.f, BossRed);
	}
	else if (NewPhase == 3)
	{
		Subsystem->ShowMessage(FText::FromString(TEXT("Black Jack isi cheama banditii! Ultima faza!")), 4.f, BossRed);
		SpawnMinions();
	}
}

void UBossFeature::SpawnMinions()
{
	UClass* EnemyClass = LoadClass<APawn>(nullptr, EnemyBlueprintPath);
	ABossCharacter* BossActor = Boss.Get();
	if (!EnemyClass || !BossActor)
	{
		return;
	}
	for (const float Side : { -350.f, 350.f })
	{
		FVector Ground;
		const FVector2D Spot(FVector2D(BossActor->GetActorLocation()) + FVector2D(BossActor->GetActorRightVector()) * Side);
		if (!FCowboyWorld::FindGround(GetWorld(), Spot, Ground))
		{
			continue;
		}
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
		APawn* Minion = GetWorld()->SpawnActor<APawn>(EnemyClass, Ground + FVector(0.f, 0.f, 100.f), BossActor->GetActorRotation(), Params);
		if (Minion && !Minion->GetController())
		{
			Minion->SpawnDefaultController(); // inamicii pusi din cod au nevoie de AI explicit
		}
		FCowboyWorld::SpawnEffect(GetWorld(), CowboyAssets::FxSmoke, Ground, 1.f);
	}
}

void UBossFeature::HandleBossDied(ACowboyNPC* Npc)
{
	bBossDefeated = true;
	if (Bar)
	{
		Bar->RemoveFromParent();
	}
	const FVector Location = Npc->GetActorLocation();
	FCowboyWorld::SpawnEffect(GetWorld(), CowboyAssets::FxExplosion, Location, 1.5f);
	// Prada boss-ului.
	AItemPickup::Spawn(GetWorld(), CowboyItems::Horseshoe, 1, Location + FVector(150.f, 0.f, 0.f));
	AItemPickup::Spawn(GetWorld(), CowboyItems::Tonic, 2, Location + FVector(-150.f, 0.f, 0.f));

	GetFeatureSubsystem()->ShowMessage(FText::FromString(TEXT("L-ai invins pe Black Jack McGraw! Orasul e liber!")), 5.f, FLinearColor(1.f, 0.85f, 0.3f));
	FTimerHandle VictoryTimer;
	GetWorld()->GetTimerManager().SetTimer(VictoryTimer, FTimerDelegate::CreateUObject(this, &UBossFeature::ShowVictory), 3.f, false);
}

void UBossFeature::ShowVictory()
{
	// Folosim ecranul de victorie existent al jocului (WB_Victory).
	APlayerController* Controller = GetPlayerController();
	UClass* VictoryClass = LoadClass<UUserWidget>(nullptr, CowboyAssets::VictoryWidget);
	if (!Controller || !VictoryClass)
	{
		return;
	}
	if (UUserWidget* Victory = CreateWidget<UUserWidget>(Controller, VictoryClass))
	{
		Victory->AddToViewport(100);
		Controller->SetShowMouseCursor(true);
		FInputModeGameAndUI InputMode;
		InputMode.SetHideCursorDuringCapture(false);
		Controller->SetInputMode(InputMode);
	}
}

void UBossFeature::AppendSelfTestReport(TArray<FString>& OutLines) const
{
	ABossCharacter* BossActor = Boss.Get();
	if (!BossActor)
	{
		OutLines.Add(TEXT("Boss: LIPSA"));
		return;
	}
	const ABossAIController* AI = Cast<ABossAIController>(BossActor->GetController());
	OutLines.Add(FString::Printf(TEXT("Boss: %s la %s, viata %.0f/%.0f, AI=%s"), *BossActor->BossName.ToString(),
		*BossActor->GetActorLocation().ToCompactString(), BossActor->Health, BossActor->MaxHealth, AI ? TEXT("da") : TEXT("NU")));

	// Test: damage standard Unreal -> viata scade, iar la 49% trece in faza 2.
	const float Before = BossActor->Health;
	UGameplayStatics::ApplyDamage(BossActor, 10.f, nullptr, nullptr, UDamageType::StaticClass());
	const bool bDamageOk = FMath::IsNearlyEqual(BossActor->Health, Before - 10.f);
	UGameplayStatics::ApplyDamage(BossActor, BossActor->Health - BossActor->MaxHealth * 0.49f, nullptr, nullptr, UDamageType::StaticClass());
	OutLines.Add(FString::Printf(TEXT("Test damage: %s, faza dupa 51%% damage: %d (asteptat 2), lupta pornita: %s"),
		bDamageOk ? TEXT("OK") : TEXT("ESUAT"), BossActor->GetPhase(), bFightStarted ? TEXT("da") : TEXT("nu inca")));
	OutLines.Add(FString::Printf(TEXT("Ecran victorie gasit: %s"), LoadClass<UUserWidget>(nullptr, CowboyAssets::VictoryWidget) ? TEXT("da") : TEXT("NU")));
}
