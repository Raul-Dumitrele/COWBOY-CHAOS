// CowboyChaos - Core (comun echipei)
// Creeaza actiuni si contexte Enhanced Input direct din cod, fara asset-uri IA_/IMC_.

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
	/**
	 * Actiune noua. Nu "consuma" tasta, deci nu blocheaza actiunile existente ale personajului
	 * (ex: Space ramane si saritura normala). bTriggerWhenPaused = functioneaza si cu jocul pe pauza.
	 */
	static UInputAction* MakeAction(UObject* Outer, FName Name,
		EInputActionValueType ValueType = EInputActionValueType::Boolean, bool bTriggerWhenPaused = false);

	/** Context gol (echivalentul unui IMC_). */
	static UInputMappingContext* MakeContext(UObject* Outer, FName Name);

	/** Leaga o tasta de o actiune in context. */
	static void MapKey(UInputMappingContext* Context, const UInputAction* Action, const FKey& Key);

	/** Activeaza contextul pentru jucatorul local. Sigur de apelat de mai multe ori. */
	static bool AddContext(const APlayerController* Controller, const UInputMappingContext* Context, int32 Priority = 1);

	/** Componenta de input a controller-ului (pe ea legam actiunile, ca sa supravietuiasca mortii personajului). */
	static UEnhancedInputComponent* GetInputComponent(const APlayerController* Controller);
};
