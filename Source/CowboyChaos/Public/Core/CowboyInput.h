#pragma once

#include "CoreMinimal.h"
#include "InputActionValue.h"
#include "InputCoreTypes.h"

class APlayerController;
class UEnhancedInputComponent;
class UInputAction;
class UInputMappingContext;

struct COWBOYCHAOS_API FCowboyInput
{
	static UInputAction* MakeAction(UObject* Outer, FName Name,
		EInputActionValueType ValueType = EInputActionValueType::Boolean, bool bTriggerWhenPaused = false);

	static UInputMappingContext* MakeContext(UObject* Outer, FName Name);

	static void MapKey(UInputMappingContext* Context, const UInputAction* Action, const FKey& Key);

	static bool AddContext(const APlayerController* Controller, const UInputMappingContext* Context, int32 Priority = 1);

	static void RemoveContext(const APlayerController* Controller, const UInputMappingContext* Context);

	static UEnhancedInputComponent* GetInputComponent(const APlayerController* Controller);
};
