// CowboyChaos - Stamina (Bobo)

#include "Stamina/StaminaFeature.h"
#include "Core/CowboyFeatureSubsystem.h"
#include "Core/CowboyInput.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "EnhancedInputComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Misc/CommandLine.h"
#include "TimerManager.h"

namespace
{
	constexpr float UpdateInterval = 0.05f; // 20 actualizari pe secunda: bara se misca lin, fara Tick
	const FLinearColor StaminaColor(0.95f, 0.8f, 0.15f);
	const FLinearColor ExhaustedColor(0.5f, 0.45f, 0.4f);
}

// ======================= Bara =======================

void UStaminaHudWidget::BuildWidgetTree()
{
	SetVisibility(ESlateVisibility::HitTestInvisible);

	UBorder* Panel = MakePanel(FLinearColor(0.f, 0.f, 0.f, 0.45f), FMargin(10.f, 4.f));
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (UHorizontalBoxSlot* LabelSlot = Row->AddChildToHorizontalBox(WrapInSize(MakeText(FText::FromString(TEXT("STAMINA")), 14,
		FLinearColor(1.f, 0.9f, 0.6f), true), 80.f, 0.f)))
	{
		LabelSlot->SetVerticalAlignment(VAlign_Center);
	}
	Bar = MakeBar(StaminaColor);
	if (UHorizontalBoxSlot* BarSlot = Row->AddChildToHorizontalBox(WrapInSize(Bar, 260.f, 12.f)))
	{
		BarSlot->SetVerticalAlignment(VAlign_Center);
	}
	Value = MakeText(FText::GetEmpty(), 14, FLinearColor::White, true);
	if (UHorizontalBoxSlot* ValueSlot = Row->AddChildToHorizontalBox(WrapInSize(Value, 90.f, 0.f)))
	{
		ValueSlot->SetVerticalAlignment(VAlign_Center);
		ValueSlot->SetPadding(FMargin(10.f, 0.f, 0.f, 0.f));
	}
	Panel->SetContent(Row);
	// Imediat sub bara de viata (care sta la Y = 20).
	PlaceOnCanvas(Panel, FAnchors(0.f, 0.f), FVector2D(0.f, 0.f), FVector2D(24.f, 62.f));
}

void UStaminaHudWidget::SetStamina(float Current, float Max, bool bExhausted)
{
	Bar->SetPercent(Max > 0.f ? FMath::Clamp(Current / Max, 0.f, 1.f) : 0.f);
	Bar->SetFillColorAndOpacity(bExhausted ? ExhaustedColor : StaminaColor);
	Value->SetText(FText::FromString(FString::Printf(TEXT("%.0f / %.0f"), Current, Max)));
}

// ======================= Sistem =======================

void UStaminaFeature::StartFeature()
{
	GetFeatureSubsystem()->AddKeyHint(FText::FromString(TEXT("Shift - Sprint (consuma stamina)")));
	if (FParse::Param(FCommandLine::Get(), TEXT("CowboySelfTest")))
	{
		GetWorld()->GetTimerManager().SetTimer(SelfTestTimer, FTimerDelegate::CreateUObject(this, &UStaminaFeature::RunSelfTest), 2.f, false);
	}
}

void UStaminaFeature::OnPlayerPawnReady(APawn* Pawn, APlayerController* Controller)
{
	if (!InputContext)
	{
		InputContext = FCowboyInput::MakeContext(this, TEXT("IMC_Stamina"));
		SprintAction = FCowboyInput::MakeAction(this, TEXT("IA_Sprint"));
		FCowboyInput::MapKey(InputContext, SprintAction, EKeys::LeftShift);
	}
	FCowboyInput::AddContext(Controller, InputContext);
	if (InputBoundTo.Get() != Controller)
	{
		if (UEnhancedInputComponent* Input = FCowboyInput::GetInputComponent(Controller))
		{
			Input->BindAction(SprintAction, ETriggerEvent::Started, this, &UStaminaFeature::StartSprint);
			Input->BindAction(SprintAction, ETriggerEvent::Completed, this, &UStaminaFeature::StopSprint);
			InputBoundTo = Controller;
		}
	}

	// Viteza normala a personajului nou (o pastram ca sa revenim la ea dupa sprint).
	if (const ACharacter* Character = Cast<ACharacter>(Pawn))
	{
		BaseWalkSpeed = Character->GetCharacterMovement()->MaxWalkSpeed;
	}
	SpeedPawn = Pawn;
	bSprinting = false;
	Stamina = MaxStamina;

	if (!Widget)
	{
		Widget = CreateWidget<UStaminaHudWidget>(Controller, UStaminaHudWidget::StaticClass());
		Widget->AddToViewport(10);
		GetWorld()->GetTimerManager().SetTimer(UpdateTimer, FTimerDelegate::CreateUObject(this, &UStaminaFeature::UpdateStamina), UpdateInterval, true);
	}
	Widget->SetStamina(Stamina, MaxStamina, bExhausted);
}

void UStaminaFeature::ApplySpeed(bool bSprint)
{
	ACharacter* Character = Cast<ACharacter>(SpeedPawn.Get());
	if (!Character || BaseWalkSpeed <= 0.f)
	{
		return;
	}
	bSprinting = bSprint;
	Character->GetCharacterMovement()->MaxWalkSpeed = bSprint ? BaseWalkSpeed * SprintMultiplier : BaseWalkSpeed;
}

void UStaminaFeature::UpdateStamina()
{
	APawn* Pawn = GetPlayerPawn();
	if (!Pawn)
	{
		Widget->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}
	Widget->SetVisibility(ESlateVisibility::HitTestInvisible);
	const float Now = GetWorld()->GetTimeSeconds();
	const bool bMoving = bTestForceMoving || Pawn->GetVelocity().Size2D() > 10.f;
	const bool bCanSprint = bWantsSprint && bMoving && !bExhausted && Stamina > 0.f;

	if (bCanSprint)
	{
		Stamina = FMath::Max(0.f, Stamina - DrainPerSecond * UpdateInterval);
		LastSprintTime = Now;
		if (Stamina <= 0.f)
		{
			// Epuizat: nu mai poti alerga pana nu se reface un sfert din bara.
			bExhausted = true;
			GetFeatureSubsystem()->ShowMessage(FText::FromString(TEXT("Esti obosit! Asteapta sa-ti revii.")), 1.5f, FLinearColor(1.f, 0.8f, 0.4f));
		}
	}
	else if (Now - LastSprintTime >= RegenDelay)
	{
		Stamina = FMath::Min(MaxStamina, Stamina + RegenPerSecond * UpdateInterval);
		if (bExhausted && Stamina >= MaxStamina * 0.25f)
		{
			bExhausted = false;
		}
	}
	const bool bShouldSprint = bCanSprint && Stamina > 0.f;
	if (bShouldSprint != bSprinting)
	{
		ApplySpeed(bShouldSprint); // schimbam viteza doar cand se schimba starea
	}
	Widget->SetStamina(Stamina, MaxStamina, bExhausted);
}

void UStaminaFeature::AddMaxStamina(float Amount)
{
	MaxStamina += Amount;
	Stamina = MaxStamina;
	bExhausted = false;
	if (Widget)
	{
		Widget->SetStamina(Stamina, MaxStamina, bExhausted);
	}
}

void UStaminaFeature::RunSelfTest()
{
	// Simuleaza Shift tinut apasat 1.5 secunde, cu personajul "in miscare".
	bWantsSprint = true;
	bTestForceMoving = true;
	FTimerHandle EndTimer;
	GetWorld()->GetTimerManager().SetTimer(EndTimer, FTimerDelegate::CreateUObject(this, &UStaminaFeature::FinishSelfTestSprint), 1.5f, false);
}

void UStaminaFeature::FinishSelfTestSprint()
{
	if (const ACharacter* Character = Cast<ACharacter>(GetPlayerPawn()))
	{
		TestSprintSpeed = Character->GetCharacterMovement()->MaxWalkSpeed;
	}
	TestLowestStamina = Stamina;
	bWantsSprint = false;
	bTestForceMoving = false;
}

void UStaminaFeature::AppendSelfTestReport(TArray<FString>& OutLines) const
{
	const bool bSpeedOk = TestSprintSpeed > BaseWalkSpeed * 1.2f;
	const bool bDrainOk = TestLowestStamina >= 0.f && TestLowestStamina < MaxStamina - 20.f;
	const bool bRegenOk = Stamina > TestLowestStamina;
	OutLines.Add(FString::Printf(TEXT("Stamina: viteza %.0f -> sprint %.0f, scazuta la %.0f, refacuta la %.0f / %.0f -> %s"),
		BaseWalkSpeed, TestSprintSpeed, TestLowestStamina, Stamina, MaxStamina, bSpeedOk && bDrainOk && bRegenOk ? TEXT("OK") : TEXT("ESUAT")));
}
