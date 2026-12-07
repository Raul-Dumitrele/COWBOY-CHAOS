// CowboyChaos - Arma noua: arcul (Bobo)

#include "Weapons/BowFeature.h"
#include "Weapons/ArrowProjectile.h"
#include "Core/CowboyFeatureSubsystem.h"
#include "Core/CowboyInput.h"
#include "Core/CowboyNPC.h"
#include "Core/CowboyWorld.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "EnhancedInputComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Misc/CommandLine.h"
#include "TimerManager.h"

namespace
{
	/** Osul mainii stangi (arcul se tine in stanga). */
	const FName BowHandBone(TEXT("hand_l"));
	const FRotator BowInHandRotation(0.f, 0.f, 0.f);
	constexpr int32 StartingReserve = 12;
}

// ======================= HUD munitie =======================

void UBowHudWidget::BuildWidgetTree()
{
	SetVisibility(ESlateVisibility::HitTestInvisible);
	UBorder* Panel = MakePanel(FLinearColor(0.f, 0.f, 0.f, 0.5f), FMargin(14.f, 8.f));
	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	AmmoText = MakeText(FText::GetEmpty(), 24, FLinearColor(1.f, 0.9f, 0.6f), true);
	StatusText = MakeText(FText::GetEmpty(), 14, FLinearColor(0.85f, 0.8f, 0.7f));
	Column->AddChildToVerticalBox(AmmoText);
	Column->AddChildToVerticalBox(StatusText);
	Panel->SetContent(Column);
	PlaceOnCanvas(Panel, FAnchors(1.f, 1.f), FVector2D(1.f, 1.f), FVector2D(-24.f, -24.f));
}

void UBowHudWidget::SetAmmo(int32 Loaded, int32 MagazineSize, int32 Reserve, bool bReloading)
{
	AmmoText->SetText(FText::FromString(FString::Printf(TEXT("ARC  %d / %d   (+%d)"), Loaded, MagazineSize, Reserve)));
	const TCHAR* Status = bReloading ? TEXT("Se reincarca...")
		: Loaded == 0 && Reserve == 0 ? TEXT("Fara sageti - cumpara de la magazin")
		: Loaded == 0 ? TEXT("T - reincarca") : TEXT("Click dreapta - trage   T - reincarca");
	StatusText->SetText(FText::FromString(Status));
}

// ======================= Sistem =======================

void UBowFeature::StartFeature()
{
	GetFeatureSubsystem()->AddKeyHint(FText::FromString(TEXT("Click dreapta - Arc (dupa ce il cumperi)   T - Reincarca")));
	if (FParse::Param(FCommandLine::Get(), TEXT("CowboySelfTest")))
	{
		GetWorld()->GetTimerManager().SetTimer(SelfTestTimer, FTimerDelegate::CreateUObject(this, &UBowFeature::RunSelfTest), 2.5f, false);
	}
}

void UBowFeature::OnPlayerPawnReady(APawn* Pawn, APlayerController* Controller)
{
	if (!InputContext)
	{
		InputContext = FCowboyInput::MakeContext(this, TEXT("IMC_Bow"));
		FireAction = FCowboyInput::MakeAction(this, TEXT("IA_FireBow"));
		ReloadAction = FCowboyInput::MakeAction(this, TEXT("IA_ReloadBow"));
		FCowboyInput::MapKey(InputContext, FireAction, EKeys::RightMouseButton);
		FCowboyInput::MapKey(InputContext, ReloadAction, EKeys::T);
	}
	FCowboyInput::AddContext(Controller, InputContext);
	if (InputBoundTo.Get() != Controller)
	{
		if (UEnhancedInputComponent* Input = FCowboyInput::GetInputComponent(Controller))
		{
			Input->BindAction(FireAction, ETriggerEvent::Started, this, &UBowFeature::Fire);
			Input->BindAction(ReloadAction, ETriggerEvent::Started, this, &UBowFeature::Reload);
			InputBoundTo = Controller;
		}
	}
	if (!Hud)
	{
		Hud = CreateWidget<UBowHudWidget>(Controller, UBowHudWidget::StaticClass());
		Hud->AddToViewport(10);
	}
	BowMesh = nullptr; // personaj nou: arcul trebuie pus din nou in mana
	AttachBowToPlayer();
	RefreshHud();
}

void UBowFeature::GiveBow()
{
	if (!bHasBow)
	{
		bHasBow = true;
		Loaded = MagazineSize;
		Reserve += StartingReserve;
	}
	else
	{
		Reserve += MagazineSize;
	}
	AttachBowToPlayer();
	RefreshHud();
}

void UBowFeature::AddArrows(int32 Count)
{
	Reserve += FMath::Max(0, Count);
	RefreshHud();
}

void UBowFeature::AttachBowToPlayer()
{
	ACharacter* Character = Cast<ACharacter>(GetPlayerPawn());
	if (!bHasBow || !Character || BowMesh)
	{
		return;
	}
	BowMesh = NewObject<UStaticMeshComponent>(Character, TEXT("CowboyBow"));
	BowMesh->SetStaticMesh(FCowboyWorld::Load<UStaticMesh>(CowboyAssets::Bow));
	BowMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BowMesh->SetupAttachment(Character->GetMesh(), BowHandBone);
	BowMesh->SetRelativeRotation(BowInHandRotation);
	BowMesh->RegisterComponent();
}

void UBowFeature::RefreshHud()
{
	if (!Hud)
	{
		return;
	}
	Hud->SetVisibility(bHasBow ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	Hud->SetAmmo(Loaded, MagazineSize, Reserve, bReloading);
}

void UBowFeature::Fire()
{
	UCowboyFeatureSubsystem* Subsystem = GetFeatureSubsystem();
	APlayerController* Controller = GetPlayerController();
	APawn* Pawn = GetPlayerPawn();
	if (!Controller || !Pawn || Subsystem->IsMenuOpen())
	{
		return;
	}
	if (!bHasBow)
	{
		Subsystem->ShowMessage(FText::FromString(TEXT("Nu ai arc. Cumpara unul de la magazin (E langa negustor).")), 2.f);
		return;
	}
	if (bReloading || GetWorld()->GetTimeSeconds() < NextFireTime)
	{
		return;
	}
	if (Loaded <= 0)
	{
		Reload(); // gol: reincarca automat
		return;
	}

	// Tinta = ce se afla in centrul ecranului (raza din camera).
	FVector CameraLocation;
	FRotator CameraRotation;
	Controller->GetPlayerViewPoint(CameraLocation, CameraRotation);
	const FVector TraceEnd = CameraLocation + CameraRotation.Vector() * 8000.f;
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(CowboyBowAim), false, Pawn);
	const bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, CameraLocation, TraceEnd, ECC_Visibility, Params);
	FireArrowAt(bHit ? Hit.ImpactPoint : TraceEnd);
}

AArrowProjectile* UBowFeature::FireArrowAt(const FVector& TargetPoint)
{
	APawn* Pawn = GetPlayerPawn();
	if (!Pawn || Loaded <= 0)
	{
		return nullptr;
	}
	const FVector Start = Pawn->GetActorLocation() + Pawn->GetActorForwardVector() * 50.f + FVector(0.f, 0.f, 45.f);
	const FVector Direction = (TargetPoint - Start).GetSafeNormal();

	FActorSpawnParameters Params;
	Params.Owner = Pawn;
	Params.Instigator = Pawn;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AArrowProjectile* Arrow = GetWorld()->SpawnActor<AArrowProjectile>(Start, Direction.Rotation(), Params);
	if (!Arrow)
	{
		return nullptr;
	}
	Arrow->Launch(Pawn, Direction, ArrowSpeed);
	FCowboyWorld::PlaySound(GetWorld(), CowboyAssets::SoundWhoosh, Start, 0.8f);

	--Loaded;
	++ArrowsFired;
	NextFireTime = GetWorld()->GetTimeSeconds() + FireCooldown;
	RefreshHud();
	return Arrow;
}

void UBowFeature::Reload()
{
	if (!bHasBow || bReloading || Loaded >= MagazineSize)
	{
		return;
	}
	if (Reserve <= 0)
	{
		GetFeatureSubsystem()->ShowMessage(FText::FromString(TEXT("Nu mai ai sageti! Cumpara de la magazin.")), 2.f, FLinearColor(1.f, 0.6f, 0.4f));
		return;
	}
	bReloading = true;
	RefreshHud();
	GetWorld()->GetTimerManager().SetTimer(ReloadTimer, FTimerDelegate::CreateUObject(this, &UBowFeature::FinishReload), ReloadSeconds, false);
}

void UBowFeature::FinishReload()
{
	const int32 Moved = FMath::Min(MagazineSize - Loaded, Reserve);
	Loaded += Moved;
	Reserve -= Moved;
	bReloading = false;
	RefreshHud();
}

void UBowFeature::RunSelfTest()
{
	APawn* Pawn = GetPlayerPawn();
	if (!Pawn)
	{
		SelfTestNote = TEXT("fara jucator");
		return;
	}
	GiveBow();
	// O tinta de proba (NPC cu 1000 viata) la 5 m in fata jucatorului, apoi tragem in ea.
	FVector Ground;
	const FVector Ahead = Pawn->GetActorLocation() + Pawn->GetActorForwardVector() * 500.f;
	if (!FCowboyWorld::FindGround(GetWorld(), FVector2D(Ahead), Ground))
	{
		Ground = Ahead - FVector(0.f, 0.f, 90.f);
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	TestDummy = GetWorld()->SpawnActor<ACowboyNPC>(Ground + FVector(0.f, 0.f, 95.f), FRotator::ZeroRotator, Params);
	if (!TestDummy.IsValid())
	{
		SelfTestNote = TEXT("tinta nu a putut fi creata");
		return;
	}
	TestDummy->MaxHealth = 1000.f;
	TestDummy->Health = 1000.f;

	FTimerHandle ShotTimer;
	GetWorld()->GetTimerManager().SetTimer(ShotTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
	{
		if (TestDummy.IsValid())
		{
			FireArrowAt(TestDummy->GetActorLocation());
		}
	}), 1.f, false);

	if (const UStaticMesh* ArrowMesh = FCowboyWorld::Load<UStaticMesh>(CowboyAssets::Arrow))
	{
		SelfTestNote = FString::Printf(TEXT("marime model sageata %s"), *ArrowMesh->GetBounds().BoxExtent.ToCompactString());
	}
	if (const UStaticMesh* Bow = FCowboyWorld::Load<UStaticMesh>(CowboyAssets::Bow))
	{
		SelfTestNote += FString::Printf(TEXT(", arc %s"), *Bow->GetBounds().BoxExtent.ToCompactString());
	}
}

void UBowFeature::AppendSelfTestReport(TArray<FString>& OutLines) const
{
	const float DummyHealth = TestDummy.IsValid() ? TestDummy->Health : -1.f;
	const bool bOk = bHasBow && ArrowsFired >= 1 && Loaded == MagazineSize - ArrowsFired && DummyHealth >= 0.f && DummyHealth < 1000.f
		&& BowMesh && BowMesh->IsRegistered();
	OutLines.Add(FString::Printf(TEXT("Arc: in mana=%s, sageti trase %d, incarcate %d/%d (+%d), tinta %.0f / 1000 (%s) -> %s"),
		BowMesh ? TEXT("da") : TEXT("nu"), ArrowsFired, Loaded, MagazineSize, Reserve, DummyHealth, *SelfTestNote, bOk ? TEXT("OK") : TEXT("ESUAT")));
}
