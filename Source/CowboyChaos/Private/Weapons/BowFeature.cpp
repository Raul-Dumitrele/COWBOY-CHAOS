#include "Weapons/BowFeature.h"
#include "Weapons/ArrowProjectile.h"
#include "Core/CowboyFeatureSubsystem.h"
#include "Core/CowboyInput.h"
#include "Core/CowboyNPC.h"
#include "Core/CowboyWorld.h"
#include "Blueprint/WidgetTree.h"
#include "Camera/CameraComponent.h"
#include "Components/Border.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "EnhancedInputComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "TimerManager.h"

namespace
{
	const FName BowHandBone(TEXT("hand_l"));
	const FRotator BowInHandRotation(0.f, 0.f, 0.f);
	constexpr int32 StartingReserve = 12;
	constexpr int32 AimContextPriority = 100;
	constexpr float AimUpdateInterval = 0.05f;
	constexpr float AimTraceDistance = 8000.f;
	const FLinearColor CrosshairColor(1.f, 1.f, 1.f, 0.9f);
	const FLinearColor CrosshairTargetColor(1.f, 0.25f, 0.2f, 1.f);
}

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

	UOverlay* Reticle = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
	auto AddPart = [this, Reticle](float Width, float Height, EHorizontalAlignment HAlign, EVerticalAlignment VAlign)
	{
		UBorder* Part = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Part->SetBrushColor(CrosshairColor);
		Part->SetPadding(FMargin(0.f));
		CrosshairParts.Add(Part);
		if (UOverlaySlot* PartSlot = Reticle->AddChildToOverlay(WrapInSize(Part, Width, Height)))
		{
			PartSlot->SetHorizontalAlignment(HAlign);
			PartSlot->SetVerticalAlignment(VAlign);
		}
	};
	AddPart(3.f, 12.f, HAlign_Center, VAlign_Top);
	AddPart(3.f, 12.f, HAlign_Center, VAlign_Bottom);
	AddPart(12.f, 3.f, HAlign_Left, VAlign_Center);
	AddPart(12.f, 3.f, HAlign_Right, VAlign_Center);
	AddPart(4.f, 4.f, HAlign_Center, VAlign_Center);

	Crosshair = WrapInSize(Reticle, 40.f, 40.f);
	PlaceOnCanvas(Crosshair, FAnchors(0.5f, 0.5f), FVector2D(0.5f, 0.5f), FVector2D::ZeroVector);
	Crosshair->SetVisibility(ESlateVisibility::Collapsed);
}

void UBowHudWidget::SetAmmo(int32 Loaded, int32 MagazineSize, int32 Reserve, bool bReloading, bool bAiming)
{
	AmmoText->SetText(FText::FromString(FString::Printf(TEXT("ARC  %d / %d   (+%d)"), Loaded, MagazineSize, Reserve)));
	const TCHAR* Status = bReloading ? TEXT("Se reincarca...")
		: Loaded == 0 && Reserve == 0 ? TEXT("Fara sageti - cumpara de la magazin")
		: bAiming && Loaded == 0 ? TEXT("T - reincarca   Click dreapta - renunta")
		: bAiming ? TEXT("Click stanga - trage   Click dreapta - renunta")
		: Loaded == 0 ? TEXT("T - reincarca")
		: TEXT("Click dreapta - tinteste   T - reincarca");
	StatusText->SetText(FText::FromString(Status));
}

void UBowHudWidget::SetCrosshair(bool bVisible, bool bOnTarget)
{
	if (!Crosshair)
	{
		return;
	}
	Crosshair->SetVisibility(bVisible ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	for (UBorder* Part : CrosshairParts)
	{
		Part->SetBrushColor(bOnTarget ? CrosshairTargetColor : CrosshairColor);
	}
}

void UBowFeature::StartFeature()
{
	GetFeatureSubsystem()->AddKeyHint(FText::FromString(TEXT("Arc: click dreapta - tinteste, click stanga - trage   T - Reincarca")));
	if (FParse::Param(FCommandLine::Get(), TEXT("CowboySelfTest")))
	{
		GetWorld()->GetTimerManager().SetTimer(SelfTestTimer, FTimerDelegate::CreateUObject(this, &UBowFeature::RunSelfTest), 2.5f, false);
	}
}

void UBowFeature::OnPlayerPawnReady(APawn* Pawn, APlayerController* Controller)
{
	SetAiming(false);
	if (!InputContext)
	{
		InputContext = FCowboyInput::MakeContext(this, TEXT("IMC_Bow"));
		AimAction = FCowboyInput::MakeAction(this, TEXT("IA_AimBow"));
		ReloadAction = FCowboyInput::MakeAction(this, TEXT("IA_ReloadBow"));
		FCowboyInput::MapKey(InputContext, AimAction, EKeys::RightMouseButton);
		FCowboyInput::MapKey(InputContext, ReloadAction, EKeys::T);

		AimContext = FCowboyInput::MakeContext(this, TEXT("IMC_BowAim"));
		ShootAction = FCowboyInput::MakeAction(this, TEXT("IA_ShootBow"));
		ShootAction->bConsumeInput = true;
		FCowboyInput::MapKey(AimContext, ShootAction, EKeys::LeftMouseButton);
	}
	FCowboyInput::AddContext(Controller, InputContext);
	if (InputBoundTo.Get() != Controller)
	{
		if (UEnhancedInputComponent* Input = FCowboyInput::GetInputComponent(Controller))
		{
			Input->BindAction(AimAction, ETriggerEvent::Started, this, &UBowFeature::OnAimPressed);
			Input->BindAction(AimAction, ETriggerEvent::Completed, this, &UBowFeature::OnAimReleased);
			Input->BindAction(ShootAction, ETriggerEvent::Started, this, &UBowFeature::Fire);
			Input->BindAction(ReloadAction, ETriggerEvent::Started, this, &UBowFeature::Reload);
			InputBoundTo = Controller;
		}
	}
	if (!Hud)
	{
		Hud = CreateWidget<UBowHudWidget>(Controller, UBowHudWidget::StaticClass());
		Hud->AddToViewport(10);
	}
	BowMesh = nullptr;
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
	Hud->SetAmmo(Loaded, MagazineSize, Reserve, bReloading, bAiming);
}

void UBowFeature::OnAimPressed()
{
	if (bAiming && bToggleAim)
	{
		SetAiming(false);
		return;
	}
	UCowboyFeatureSubsystem* Subsystem = GetFeatureSubsystem();
	if (Subsystem->IsMenuOpen() || !GetPlayerPawn())
	{
		return;
	}
	if (!bHasBow)
	{
		Subsystem->ShowMessage(FText::FromString(TEXT("Nu ai arc. Cumpara unul de la magazin (E langa negustor).")), 2.f);
		return;
	}
	SetAiming(true);
}

void UBowFeature::OnAimReleased()
{
	if (!bToggleAim)
	{
		SetAiming(false);
	}
}

void UBowFeature::SetAiming(bool bNewAiming)
{
	if (bNewAiming == bAiming)
	{
		return;
	}
	APlayerController* Controller = GetPlayerController();
	if (bNewAiming)
	{
		ACharacter* Character = Cast<ACharacter>(GetPlayerPawn());
		if (!Controller || !Character)
		{
			return;
		}
		bAiming = true;
		AimPawn = Character;
		bSavedUseControllerYaw = Character->bUseControllerRotationYaw;
		Character->bUseControllerRotationYaw = true;
		if (UCharacterMovementComponent* Movement = Character->GetCharacterMovement())
		{
			bSavedOrientToMovement = Movement->bOrientRotationToMovement;
			Movement->bOrientRotationToMovement = false;
		}
		if (UCameraComponent* Camera = Character->FindComponentByClass<UCameraComponent>())
		{
			AimCamera = Camera;
			SavedFieldOfView = Camera->FieldOfView;
			Camera->SetFieldOfView(AimFieldOfView);
		}
		FCowboyInput::AddContext(Controller, AimContext, AimContextPriority);
		GetWorld()->GetTimerManager().SetTimer(AimTimer, FTimerDelegate::CreateUObject(this, &UBowFeature::UpdateAim), AimUpdateInterval, true);
		UpdateAim();
	}
	else
	{
		bAiming = false;
		GetWorld()->GetTimerManager().ClearTimer(AimTimer);
		FCowboyInput::RemoveContext(Controller, AimContext);
		if (ACharacter* Character = Cast<ACharacter>(AimPawn.Get()))
		{
			Character->bUseControllerRotationYaw = bSavedUseControllerYaw;
			if (UCharacterMovementComponent* Movement = Character->GetCharacterMovement())
			{
				Movement->bOrientRotationToMovement = bSavedOrientToMovement;
			}
		}
		if (UCameraComponent* Camera = AimCamera.Get())
		{
			Camera->SetFieldOfView(SavedFieldOfView);
		}
		AimPawn = nullptr;
		AimCamera = nullptr;
		if (Hud)
		{
			Hud->SetCrosshair(false, false);
		}
	}
	RefreshHud();
}

void UBowFeature::UpdateAim()
{
	if (!bAiming)
	{
		return;
	}
	if (!bHasBow || !GetPlayerPawn() || GetPlayerPawn() != AimPawn.Get() || GetFeatureSubsystem()->IsMenuOpen())
	{
		SetAiming(false);
		return;
	}
	FHitResult Hit;
	FVector Target;
	const bool bHit = TraceFromCamera(Hit, Target);
	const bool bOnTarget = bHit && Hit.GetActor() && Hit.GetActor()->IsA<APawn>();
	if (Hud)
	{
		Hud->SetCrosshair(true, bOnTarget);
	}
}

bool UBowFeature::TraceFromCamera(FHitResult& OutHit, FVector& OutTarget) const
{
	APlayerController* Controller = GetPlayerController();
	APawn* Pawn = GetPlayerPawn();
	if (!Controller || !Pawn)
	{
		return false;
	}
	FVector CameraLocation;
	FRotator CameraRotation;
	Controller->GetPlayerViewPoint(CameraLocation, CameraRotation);
	const FVector TraceEnd = CameraLocation + CameraRotation.Vector() * AimTraceDistance;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(CowboyBowAim), false, Pawn);
	const bool bHit = GetWorld()->LineTraceSingleByChannel(OutHit, CameraLocation, TraceEnd, ECC_Visibility, Params);
	OutTarget = bHit ? OutHit.ImpactPoint : TraceEnd;
	return bHit;
}

void UBowFeature::Fire()
{
	UCowboyFeatureSubsystem* Subsystem = GetFeatureSubsystem();
	if (!GetPlayerController() || !GetPlayerPawn() || Subsystem->IsMenuOpen())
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
		Reload();
		return;
	}

	FHitResult Hit;
	FVector Target;
	TraceFromCamera(Hit, Target);
	FireArrowAt(Target);
}

AArrowProjectile* UBowFeature::FireArrowAt(const FVector& TargetPoint)
{
	APawn* Pawn = GetPlayerPawn();
	UWorld* World = GetWorld();
	if (!Pawn || !World || Loaded <= 0)
	{
		return nullptr;
	}
	const FVector Start = Pawn->GetActorLocation() + Pawn->GetActorForwardVector() * 50.f + FVector(0.f, 0.f, 45.f);
	UGameplayStatics::FSuggestProjectileVelocityParameters Aim(World, Start, TargetPoint, ArrowSpeed);
	Aim.OverrideGravityZ = World->GetGravityZ() * AArrowProjectile::GravityScale;
	Aim.TraceOption = ESuggestProjVelocityTraceOption::DoNotTrace;
	FVector LaunchVelocity;
	const bool bSolved = UGameplayStatics::SuggestProjectileVelocity(Aim, LaunchVelocity);
	const FVector Direction = bSolved ? LaunchVelocity.GetSafeNormal() : (TargetPoint - Start).GetSafeNormal();

	FActorSpawnParameters Params;
	Params.Owner = Pawn;
	Params.Instigator = Pawn;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AArrowProjectile* Arrow = World->SpawnActor<AArrowProjectile>(Start, Direction.Rotation(), Params);
	if (!Arrow)
	{
		return nullptr;
	}
	Arrow->Launch(Pawn, Direction, ArrowSpeed);
	FCowboyWorld::PlaySound(World, CowboyAssets::SoundWhoosh, Start, 0.8f);

	--Loaded;
	++ArrowsFired;
	NextFireTime = World->GetTimeSeconds() + FireCooldown;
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
