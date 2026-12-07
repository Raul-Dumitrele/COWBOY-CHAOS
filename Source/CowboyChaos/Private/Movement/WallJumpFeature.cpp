// CowboyChaos - Wall jump (Dimi)

#include "Movement/WallJumpFeature.h"
#include "Movement/WallJumpCourse.h"
#include "Core/CowboyFeatureSubsystem.h"
#include "Core/CowboyInput.h"
#include "Core/CowboyWorld.h"
#include "Components/CapsuleComponent.h"
#include "EnhancedInputComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputMappingContext.h"

namespace
{
	/** Traseul sta in campul liber din sud. */
	const FVector2D CourseLocation(3000.f, -2300.f);
}

void UWallJumpFeature::StartFeature()
{
	FVector Ground;
	if (FCowboyWorld::FindGround(GetWorld(), CourseLocation, Ground))
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Course = GetWorld()->SpawnActor<AWallJumpCourse>(Ground, FRotator::ZeroRotator, Params);
	}
	GetFeatureSubsystem()->AddKeyHint(FText::FromString(TEXT("SPACE langa perete (in aer) - Wall jump")));
}

void UWallJumpFeature::OnPlayerPawnReady(APawn* Pawn, APlayerController* Controller)
{
	if (!InputContext)
	{
		// O actiune separata pe Space: saritura normala din Blueprint ramane neschimbata.
		InputContext = FCowboyInput::MakeContext(this, TEXT("IMC_WallJump"));
		JumpAction = FCowboyInput::MakeAction(this, TEXT("IA_WallJump"));
		FCowboyInput::MapKey(InputContext, JumpAction, EKeys::SpaceBar);
	}
	FCowboyInput::AddContext(Controller, InputContext);

	if (InputBoundTo.Get() != Controller)
	{
		if (UEnhancedInputComponent* Input = FCowboyInput::GetInputComponent(Controller))
		{
			Input->BindAction(JumpAction, ETriggerEvent::Started, this, &UWallJumpFeature::TryWallJump);
			InputBoundTo = Controller;
		}
	}
	if (ACharacter* Character = Cast<ACharacter>(Pawn))
	{
		Character->LandedDelegate.AddUniqueDynamic(this, &UWallJumpFeature::HandleLanded);
	}
}

FVector UWallJumpFeature::FindWallNormal(const ACharacter* Character, AActor*& OutWall) const
{
	OutWall = nullptr;
	if (!Character)
	{
		return FVector::ZeroVector;
	}
	const UCapsuleComponent* Capsule = Character->GetCapsuleComponent();
	const FVector Start = Character->GetActorLocation();
	const float Distance = Capsule->GetScaledCapsuleRadius() + WallReach;

	FCollisionQueryParams Params(SCENE_QUERY_STAT(CowboyWallJump), false, Character);
	const FVector Forward = Character->GetActorForwardVector();
	const FVector Right = Character->GetActorRightVector();
	for (const FVector& Direction : { Forward, Right, -Right, -Forward })
	{
		FHitResult Hit;
		if (Character->GetWorld()->LineTraceSingleByChannel(Hit, Start, Start + Direction * Distance, ECC_Visibility, Params)
			&& FMath::Abs(Hit.ImpactNormal.Z) < 0.3f // perete aproape vertical
			&& !Cast<APawn>(Hit.GetActor())) // NPC-urile nu sunt pereti
		{
			OutWall = Hit.GetActor();
			return Hit.ImpactNormal.GetSafeNormal2D();
		}
	}
	return FVector::ZeroVector;
}

void UWallJumpFeature::TryWallJump()
{
	ACharacter* Character = Cast<ACharacter>(GetPlayerPawn());
	UWorld* World = GetWorld();
	if (!Character || !Character->GetCharacterMovement()->IsFalling() || GetFeatureSubsystem()->IsMenuOpen())
	{
		return; // pe sol, Space e saritura normala din Blueprint
	}
	if (World->GetTimeSeconds() - LastJumpTime < 0.25f)
	{
		return;
	}
	AActor* Wall = nullptr;
	const FVector Normal = FindWallNormal(Character, Wall);
	if (Normal.IsZero())
	{
		return;
	}
	// Nu poti sari de doua ori de pe acelasi perete, in aceeasi directie (trebuie sa alternezi).
	if (LastWall.Get() == Wall && FVector::DotProduct(Normal, LastWallNormal) > 0.9f)
	{
		return;
	}

	Character->LaunchCharacter(Normal * PushAway + FVector(0.f, 0.f, PushUp), true, true);
	Character->SetActorRotation(Normal.Rotation()); // personajul se intoarce cu spatele la perete
	LastWall = Wall;
	LastWallNormal = Normal;
	LastJumpTime = World->GetTimeSeconds();
	++WallJumpCount;

	const FVector Contact = Character->GetActorLocation() - Normal * Character->GetCapsuleComponent()->GetScaledCapsuleRadius();
	FCowboyWorld::SpawnEffect(World, CowboyAssets::FxHitWood, Contact, 0.6f);
	FCowboyWorld::PlaySound(World, CowboyAssets::SoundDash, Contact, 0.7f);
}

void UWallJumpFeature::HandleLanded(const FHitResult& Hit)
{
	LastWall.Reset(); // pe sol, poti incepe din nou de pe orice perete
}

void UWallJumpFeature::AppendSelfTestReport(TArray<FString>& OutLines) const
{
	const AWallJumpCourse* CourseActor = Course.Get();
	OutLines.Add(FString::Printf(TEXT("Traseu: %s, wall jump-uri facute: %d"),
		CourseActor ? *CourseActor->GetActorLocation().ToCompactString() : TEXT("LIPSA"), WallJumpCount));

	// Test: un personaj pus in horn, langa zidul din fata, trebuie sa "vada" peretele cu normala spre +Y.
	ACharacter* Character = Cast<ACharacter>(GetPlayerPawn());
	if (CourseActor && Character)
	{
		const FVector Saved = Character->GetActorLocation();
		const FRotator SavedRotation = Character->GetActorRotation();
		const FVector TestSpot = CourseActor->GetActorLocation() + FVector(0.f, -CourseActor->GapWidth * 0.5f + 60.f, 400.f);
		Character->SetActorLocationAndRotation(TestSpot, FRotator(0.f, -90.f, 0.f), false, nullptr, ETeleportType::TeleportPhysics);
		AActor* Wall = nullptr;
		const FVector Normal = FindWallNormal(Character, Wall);
		Character->SetActorLocationAndRotation(Saved, SavedRotation, false, nullptr, ETeleportType::TeleportPhysics);
		OutLines.Add(FString::Printf(TEXT("Test detectie perete: %s (normala %s, perete=%s)"),
			Normal.Y > 0.9f && Wall == CourseActor ? TEXT("OK") : TEXT("ESUAT"), *Normal.ToCompactString(), Wall ? *Wall->GetName() : TEXT("-")));
	}
}
