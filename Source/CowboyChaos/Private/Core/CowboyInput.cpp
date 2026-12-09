#include "Core/CowboyInput.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputMappingContext.h"

UInputAction* FCowboyInput::MakeAction(UObject* Outer, FName Name, EInputActionValueType ValueType, bool bTriggerWhenPaused)
{
	const FName UniqueName = MakeUniqueObjectName(Outer, UInputAction::StaticClass(), Name);
	UInputAction* Action = NewObject<UInputAction>(Outer, UniqueName);
	Action->ValueType = ValueType;
	Action->bTriggerWhenPaused = bTriggerWhenPaused;
	Action->bConsumeInput = false;
	return Action;
}

UInputMappingContext* FCowboyInput::MakeContext(UObject* Outer, FName Name)
{
	const FName UniqueName = MakeUniqueObjectName(Outer, UInputMappingContext::StaticClass(), Name);
	return NewObject<UInputMappingContext>(Outer, UniqueName);
}

void FCowboyInput::MapKey(UInputMappingContext* Context, const UInputAction* Action, const FKey& Key)
{
	if (Context && Action)
	{
		Context->MapKey(Action, Key);
	}
}

bool FCowboyInput::AddContext(const APlayerController* Controller, const UInputMappingContext* Context, int32 Priority)
{
	const ULocalPlayer* LocalPlayer = Controller ? Controller->GetLocalPlayer() : nullptr;
	UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayer);
	if (!Subsystem || !Context)
	{
		return false;
	}
	if (!Subsystem->HasMappingContext(Context))
	{
		Subsystem->AddMappingContext(Context, Priority);
	}
	return true;
}

void FCowboyInput::RemoveContext(const APlayerController* Controller, const UInputMappingContext* Context)
{
	const ULocalPlayer* LocalPlayer = Controller ? Controller->GetLocalPlayer() : nullptr;
	UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayer);
	if (Subsystem && Context && Subsystem->HasMappingContext(Context))
	{
		Subsystem->RemoveMappingContext(Context);
	}
}

UEnhancedInputComponent* FCowboyInput::GetInputComponent(const APlayerController* Controller)
{
	return Controller ? Cast<UEnhancedInputComponent>(Controller->InputComponent) : nullptr;
}
