#pragma once

#include "Core/CowboyFeature.h"
#include "Core/CowboyFeatureSubsystem.h"
#include "Core/CowboyInput.h"
#include "Core/CowboyPlayerBridge.h"
#include "Core/CowboyWorld.h"
#include "EnhancedInputComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Misc/CommandLine.h"
#include "DevCheatFeature.generated.h"

DECLARE_DELEGATE(FDevCheatHook);

UCLASS()
class UDevCheatFeature : public UCowboyFeature
{
	GENERATED_BODY()
public:
	static FDevCheatHook GiveHook;

	virtual void OnPlayerPawnReady(APawn* Pawn, APlayerController* Controller) override
	{
		if (!Context)
		{
			Context = FCowboyInput::MakeContext(this, TEXT("IMC_Dev"));
			Boss = FCowboyInput::MakeAction(this, TEXT("IA_DevBoss"));
			Give = FCowboyInput::MakeAction(this, TEXT("IA_DevGive"));
			Cycle = FCowboyInput::MakeAction(this, TEXT("IA_DevCycle"));
			FCowboyInput::MapKey(Context, Boss, EKeys::Zero);
			FCowboyInput::MapKey(Context, Give, EKeys::Nine);
			FCowboyInput::MapKey(Context, Cycle, EKeys::Eight);
		}
		FCowboyInput::AddContext(Controller, Context);
		if (!bBound)
		{
			UEnhancedInputComponent* Input = FCowboyInput::GetInputComponent(Controller);
			Input->BindAction(Boss, ETriggerEvent::Started, this, &UDevCheatFeature::TeleportBoss);
			Input->BindAction(Give, ETriggerEvent::Started, this, &UDevCheatFeature::DoGive);
			Input->BindAction(Cycle, ETriggerEvent::Started, this, &UDevCheatFeature::DoCycle);
			bBound = true;
		}
	}

	void TeleportTo(float X, float Y, float Yaw)
	{
		FVector Ground;
		APawn* Pawn = GetPlayerPawn();
		if (Pawn && FCowboyWorld::FindGround(GetWorld(), FVector2D(X, Y), Ground))
		{
			Pawn->SetActorLocation(Ground + FVector(0, 0, 100), false, nullptr, ETeleportType::TeleportPhysics);
			GetPlayerController()->SetControlRotation(FRotator(-10.f, Yaw, 0.f));
		}
	}

	void TeleportBoss() { TeleportTo(-1200.f + 1700.f * 0.83f, -2300.f + 1700.f * 0.56f, 214.f); }

	void DoGive()
	{
		GiveHook.ExecuteIfBound();
		GetFeatureSubsystem()->HealPlayer(10000.f);
		int32 Coins = 0;
		if (FCowboyPlayerBridge::GetCoins(GetPlayerPawn(), Coins))
		{
			FCowboyPlayerBridge::SetCoins(GetPlayerPawn(), Coins + 20);
		}
		GetFeatureSubsystem()->ShowMessage(FText::FromString(TEXT("[DEV] iteme + viata + 20 monede")));
	}

	void DoCycle()
	{
		static const FVector Spots[] = { { 6950.f, -24.f, 180.f }, { 5000.f, -2000.f, 180.f }, { 3000.f, -2300.f, 180.f }, { 6500.f, 700.f, 90.f }, { 8000.f, -1500.f, 0.f } };
		const FVector& Spot = Spots[CycleIndex++ % UE_ARRAY_COUNT(Spots)];
		TeleportTo(Spot.X, Spot.Y, Spot.Z);
	}

private:
	UPROPERTY() TObjectPtr<UInputMappingContext> Context;
	UPROPERTY() TObjectPtr<UInputAction> Boss;
	UPROPERTY() TObjectPtr<UInputAction> Give;
	UPROPERTY() TObjectPtr<UInputAction> Cycle;
	bool bBound = false;
	int32 CycleIndex = 0;
};
