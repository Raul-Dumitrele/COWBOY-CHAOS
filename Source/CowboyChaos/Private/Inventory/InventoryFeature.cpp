#include "Inventory/InventoryFeature.h"
#include "Core/CowboyFeatureSubsystem.h"
#include "Core/CowboyInput.h"
#include "Core/CowboyWorld.h"
#include "Inventory/DynamiteProjectile.h"
#include "Inventory/InventoryComponent.h"
#include "Inventory/InventoryMenuWidget.h"
#include "Inventory/ItemPickup.h"
#include "Items/CowboyItemTypes.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "EngineUtils.h"
#include "EnhancedInputComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/GameplayStaticsTypes.h"
#include "TimerManager.h"

namespace
{
	constexpr float TrajectoryUpdateInterval = 0.03f;
	constexpr float TrajectoryMaxSimTime = 3.f;
	constexpr float TrajectorySimFrequency = 15.f;
	constexpr float TrajectoryDotScale = 0.07f;
	constexpr int32 BlastRingDotCount = 28;
	constexpr float BlastRingDotScale = 0.12f;
	constexpr float LandingMarkerScale = 0.25f;
	const FLinearColor TrajectoryColor(1.f, 0.6f, 0.1f);
	const FLinearColor BlastRingColor(1.f, 0.15f, 0.1f);

	struct FPickupSpot
	{
		float X;
		float Y;
		FName Item;
		int32 Count;
	};

	const FPickupSpot WorldPickupSpots[] = {
		{ 6200.f, -600.f, CowboyItems::Wood, 2 },
		{ 7500.f, -1000.f, CowboyItems::Herbs, 3 },
		{ 8000.f, 800.f, CowboyItems::Leather, 2 },
		{ 8500.f, -2000.f, CowboyItems::Glass, 1 },
		{ 5500.f, 600.f, CowboyItems::Gunpowder, 1 },
		{ 4500.f, 700.f, CowboyItems::Glass, 1 },
		{ 3500.f, 900.f, CowboyItems::Iron, 2 },
		{ 2500.f, 600.f, CowboyItems::Leather, 1 },
		{ 1500.f, 800.f, CowboyItems::Herbs, 2 },
		{ 500.f, 700.f, CowboyItems::Wood, 2 },
		{ 5000.f, -2200.f, CowboyItems::Gunpowder, 2 },
		{ 3000.f, -1800.f, CowboyItems::Iron, 2 },
		{ 1000.f, -1800.f, CowboyItems::Glass, 1 },
		{ -500.f, -1600.f, CowboyItems::Herbs, 2 },
		{ -1800.f, 1200.f, CowboyItems::Wood, 2 },
		{ 2000.f, 3000.f, CowboyItems::Leather, 1 },
		{ 4500.f, 3000.f, CowboyItems::Iron, 1 },
		{ 6800.f, 2600.f, CowboyItems::Gunpowder, 1 },
	};
}

void UInventoryFeature::StartFeature()
{
	SpawnWorldPickups();
	BindEnemyDrops();

	UCowboyFeatureSubsystem* Subsystem = GetFeatureSubsystem();
	Subsystem->AddKeyHint(FText::FromString(TEXT("I - Inventar")));
	Subsystem->AddKeyHint(FText::FromString(TEXT("Q - Vindecare rapida")));
	Subsystem->AddKeyHint(FText::FromString(TEXT("G (tine apasat) - vezi traiectoria dinamitei, elibereaza - arunca")));
}

void UInventoryFeature::SpawnWorldPickups()
{
	for (const FPickupSpot& Spot : WorldPickupSpots)
	{
		if (AItemPickup::Spawn(GetWorld(), Spot.Item, Spot.Count, FVector(Spot.X, Spot.Y, 0.f)))
		{
			++WorldPickups;
		}
	}
}

void UInventoryFeature::BindEnemyDrops()
{
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		if (It->GetClass()->GetName() == CowboyAssets::EnemyClassName)
		{
			It->OnDestroyed.AddDynamic(this, &UInventoryFeature::HandleEnemyDestroyed);
		}
	}
}

void UInventoryFeature::HandleEnemyDestroyed(AActor* DestroyedActor)
{
	UWorld* World = GetWorld();
	if (!World || World->bIsTearingDown || !DestroyedActor)
	{
		return;
	}
	const FName Drop = FMath::RandBool() ? CowboyItems::Gunpowder : CowboyItems::Leather;
	if (AItemPickup::Spawn(World, Drop, 1, DestroyedActor->GetActorLocation()))
	{
		++EnemyDrops;
	}
}

void UInventoryFeature::OnPlayerPawnReady(APawn* Pawn, APlayerController* Controller)
{
	StopDynamiteAim();
	if (!Inventory)
	{
		Inventory = NewObject<UInventoryComponent>(Controller, TEXT("CowboyInventory"));
		Inventory->RegisterComponent();
	}

	if (!InputContext)
	{
		InputContext = FCowboyInput::MakeContext(this, TEXT("IMC_Inventory"));
		ToggleAction = FCowboyInput::MakeAction(this, TEXT("IA_Inventory"), EInputActionValueType::Boolean,   true);
		QuickHealAction = FCowboyInput::MakeAction(this, TEXT("IA_QuickHeal"));
		DynamiteAction = FCowboyInput::MakeAction(this, TEXT("IA_Dynamite"));
		FCowboyInput::MapKey(InputContext, ToggleAction, EKeys::I);
		FCowboyInput::MapKey(InputContext, QuickHealAction, EKeys::Q);
		FCowboyInput::MapKey(InputContext, DynamiteAction, EKeys::G);
	}
	FCowboyInput::AddContext(Controller, InputContext);

	if (InputBoundTo.Get() != Controller)
	{
		if (UEnhancedInputComponent* Input = FCowboyInput::GetInputComponent(Controller))
		{
			Input->BindAction(ToggleAction, ETriggerEvent::Started, this, &UInventoryFeature::ToggleMenu);
			Input->BindAction(QuickHealAction, ETriggerEvent::Started, this, &UInventoryFeature::QuickHeal);
			Input->BindAction(DynamiteAction, ETriggerEvent::Started, this, &UInventoryFeature::BeginDynamiteAim);
			Input->BindAction(DynamiteAction, ETriggerEvent::Completed, this, &UInventoryFeature::ReleaseDynamite);
			InputBoundTo = Controller;
		}
	}
}

void UInventoryFeature::ToggleMenu()
{
	UCowboyFeatureSubsystem* Subsystem = GetFeatureSubsystem();
	if (Subsystem->IsMenuOpenBy(this))
	{
		Subsystem->CloseMenu(this);
		return;
	}
	if (!GetPlayerPawn() || !Inventory)
	{
		return;
	}
	if (!Menu)
	{
		Menu = CreateWidget<UInventoryMenuWidget>(GetPlayerController(), UInventoryMenuWidget::StaticClass());
		Menu->Init(this);
	}
	Subsystem->OpenMenu(this, Menu);
}

bool UInventoryFeature::UseItem(FName ItemId)
{
	const FCowboyItemDef* Def = FItemRegistry::Find(ItemId);
	APawn* Pawn = GetPlayerPawn();
	UCowboyFeatureSubsystem* Subsystem = GetFeatureSubsystem();
	if (!Def || !Pawn || !Inventory || Inventory->GetCount(ItemId) <= 0)
	{
		return false;
	}

	switch (Def->Kind)
	{
	case ECowboyItemKind::Consumable:
	{
		const float Healed = Subsystem->HealPlayer(Def->Power);
		if (Healed <= 0.f)
		{
			Subsystem->ShowMessage(FText::FromString(TEXT("Ai deja viata plina.")), 2.f);
			return false;
		}
		Subsystem->ShowMessage(FText::FromString(FString::Printf(TEXT("+%.0f viata"), Healed)), 2.f, FLinearColor(0.4f, 1.f, 0.4f));
		break;
	}
	case ECowboyItemKind::Trinket:
		Subsystem->SetPlayerMaxHealth(Subsystem->GetPlayerMaxHealth() + Def->Power);
		Subsystem->HealPlayer(Subsystem->GetPlayerMaxHealth());
		Subsystem->ShowMessage(FText::FromString(FString::Printf(TEXT("Noroc! Viata maxima: %.0f"), Subsystem->GetPlayerMaxHealth())),
			3.f, FLinearColor(1.f, 0.85f, 0.3f));
		break;
	case ECowboyItemKind::Throwable:
		if (Subsystem->IsMenuOpenBy(this))
		{
			Subsystem->CloseMenu(this);
		}
		if (!ADynamiteProjectile::Throw(Pawn))
		{
			return false;
		}
		Subsystem->ShowMessage(FText::FromString(TEXT("Dinamita aruncata!")), 1.5f, FLinearColor(1.f, 0.5f, 0.2f));
		break;
	default:
		return false;
	}

	Inventory->RemoveItem(ItemId, 1);
	return true;
}

void UInventoryFeature::QuickHeal()
{
	if (!Inventory || GetFeatureSubsystem()->IsMenuOpen())
	{
		return;
	}
	for (const FName ItemId : { CowboyItems::Bandage, CowboyItems::Tonic })
	{
		if (Inventory->GetCount(ItemId) > 0)
		{
			UseItem(ItemId);
			return;
		}
	}
	GetFeatureSubsystem()->ShowMessage(FText::FromString(TEXT("Nu ai bandaje sau tonic. Craftează-le cu C!")), 2.5f, FLinearColor(1.f, 0.6f, 0.4f));
}

bool UInventoryFeature::CanThrowDynamite(bool bShowMessage)
{
	if (!Inventory || !GetPlayerPawn() || GetFeatureSubsystem()->IsMenuOpen())
	{
		return false;
	}
	if (Inventory->GetCount(CowboyItems::Dynamite) <= 0)
	{
		if (bShowMessage)
		{
			GetFeatureSubsystem()->ShowMessage(FText::FromString(TEXT("Nu ai dinamita. Craftează: 2x Praf de pusca + 1x Lemn")), 2.5f, FLinearColor(1.f, 0.6f, 0.4f));
		}
		return false;
	}
	return true;
}

void UInventoryFeature::BeginDynamiteAim()
{
	if (bAimingDynamite || !CanThrowDynamite(true))
	{
		return;
	}
	EnsureTrajectoryPreview();
	if (!TrajectoryPreview)
	{
		UseItem(CowboyItems::Dynamite);
		return;
	}
	bAimingDynamite = true;
	TrajectoryPreview->SetActorHiddenInGame(false);
	GetWorld()->GetTimerManager().SetTimer(TrajectoryTimer, FTimerDelegate::CreateUObject(this, &UInventoryFeature::UpdateDynamiteTrajectory),
		TrajectoryUpdateInterval, true);
	UpdateDynamiteTrajectory();
}

void UInventoryFeature::ReleaseDynamite()
{
	if (!bAimingDynamite)
	{
		return;
	}
	StopDynamiteAim();
	if (CanThrowDynamite(false))
	{
		UseItem(CowboyItems::Dynamite);
	}
}

void UInventoryFeature::StopDynamiteAim()
{
	bAimingDynamite = false;
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(TrajectoryTimer);
	}
	if (IsValid(TrajectoryPreview))
	{
		TrajectoryPreview->SetActorHiddenInGame(true);
	}
}

void UInventoryFeature::EnsureTrajectoryPreview()
{
	UWorld* World = GetWorld();
	if (!World || (IsValid(TrajectoryPreview) && TrajectoryPreview->GetWorld() == World))
	{
		return;
	}
	TrajectoryPreview = nullptr;
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AActor* Preview = World->SpawnActor<AActor>(AActor::StaticClass(), FTransform::Identity, Params);
	if (!Preview)
	{
		return;
	}
	USceneComponent* Root = NewObject<USceneComponent>(Preview, TEXT("Root"));
	Root->SetMobility(EComponentMobility::Movable);
	Preview->SetRootComponent(Root);
	Root->RegisterComponent();

	UStaticMesh* SphereMesh = FCowboyWorld::Load<UStaticMesh>(CowboyAssets::Sphere);
	auto MakeDots = [Preview, Root, SphereMesh](const TCHAR* Name, const FLinearColor& Color)
	{
		UInstancedStaticMeshComponent* Dots = NewObject<UInstancedStaticMeshComponent>(Preview, Name);
		Dots->SetMobility(EComponentMobility::Movable);
		Dots->SetupAttachment(Root);
		Dots->SetStaticMesh(SphereMesh);
		Dots->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Dots->SetCastShadow(false);
		Dots->RegisterComponent();
		FCowboyWorld::Tint(Dots, Color);
		return Dots;
	};
	TrajectoryDots = MakeDots(TEXT("TrajectoryDots"), TrajectoryColor);
	BlastRingDots = MakeDots(TEXT("BlastRingDots"), BlastRingColor);
	Preview->SetActorHiddenInGame(true);
	TrajectoryPreview = Preview;
}

void UInventoryFeature::UpdateDynamiteTrajectory()
{
	APawn* Pawn = GetPlayerPawn();
	FVector Start;
	FVector Velocity;
	if (!bAimingDynamite || !IsValid(TrajectoryPreview) || !TrajectoryDots || !BlastRingDots || !CanThrowDynamite(false)
		|| !ADynamiteProjectile::GetThrowLaunch(Pawn, Start, Velocity))
	{
		StopDynamiteAim();
		return;
	}

	FPredictProjectilePathParams Params(ADynamiteProjectile::CollisionRadius, Start, Velocity, TrajectoryMaxSimTime);
	Params.bTraceWithCollision = true;
	Params.bTraceWithChannel = false;
	Params.ObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECC_WorldStatic));
	Params.ObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECC_WorldDynamic));
	Params.ActorsToIgnore.Add(Pawn);
	Params.ActorsToIgnore.Add(TrajectoryPreview);
	Params.SimFrequency = TrajectorySimFrequency;
	FPredictProjectilePathResult Result;
	const bool bHit = UGameplayStatics::PredictProjectilePath(GetWorld(), Params, Result);

	TrajectoryDots->ClearInstances();
	for (const FPredictProjectilePathPointData& Point : Result.PathData)
	{
		TrajectoryDots->AddInstance(FTransform(FRotator::ZeroRotator, Point.Location, FVector(TrajectoryDotScale)), true);
	}

	BlastRingDots->ClearInstances();
	if (bHit)
	{
		const float BlastRadius = GetDefault<ADynamiteProjectile>()->Radius;
		const FVector Center = Result.HitResult.ImpactPoint + FVector(0.f, 0.f, 5.f);
		for (int32 Index = 0; Index < BlastRingDotCount; ++Index)
		{
			const float Angle = 2.f * PI * Index / BlastRingDotCount;
			const FVector Offset(FMath::Cos(Angle) * BlastRadius, FMath::Sin(Angle) * BlastRadius, 0.f);
			BlastRingDots->AddInstance(FTransform(FRotator::ZeroRotator, Center + Offset, FVector(BlastRingDotScale)), true);
		}
		BlastRingDots->AddInstance(FTransform(FRotator::ZeroRotator, Center, FVector(LandingMarkerScale)), true);
	}
}

void UInventoryFeature::AppendSelfTestReport(TArray<FString>& OutLines) const
{
	OutLines.Add(FString::Printf(TEXT("Iteme in catalog: %d, pickup-uri puse pe harta: %d, drop-uri din inamici: %d"),
		FItemRegistry::GetAll().Num(), WorldPickups, EnemyDrops));
	OutLines.Add(FString::Printf(TEXT("Inventar pe controller: %s"), Inventory ? TEXT("da") : TEXT("NU")));

	UInventoryComponent* Test = NewObject<UInventoryComponent>(GetTransientPackage());
	Test->MaxSlots = 2;
	const int32 AddedWood = Test->AddItem(CowboyItems::Wood, 25);
	const int32 AddedIron = Test->AddItem(CowboyItems::Iron, 1);
	const bool bRemoved = Test->RemoveItem(CowboyItems::Wood, 6);
	const int32 AddedIronAfter = Test->AddItem(CowboyItems::Iron, 1);
	const bool bTooMany = Test->RemoveItem(CowboyItems::Iron, 5);
	const bool bPass = AddedWood == 25 && AddedIron == 0 && bRemoved && Test->GetCount(CowboyItems::Wood) == 19
		&& AddedIronAfter == 1 && !bTooMany && Test->Slots.Num() == 2;
	OutLines.Add(FString::Printf(TEXT("Test stacking/sloturi: %s (lemn=%d, fier=%d, sloturi=%d)"),
		bPass ? TEXT("OK") : TEXT("ESUAT"), Test->GetCount(CowboyItems::Wood), Test->GetCount(CowboyItems::Iron), Test->Slots.Num()));
}
