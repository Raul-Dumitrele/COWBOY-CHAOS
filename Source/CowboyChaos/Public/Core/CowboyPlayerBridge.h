#pragma once

#include "CoreMinimal.h"

class AActor;

struct COWBOYCHAOS_API FCowboyPlayerBridge
{
	static bool GetHealth(const AActor* Player, float& OutHealth);
	static bool SetHealth(AActor* Player, float NewHealth);

	static bool GetCoins(const AActor* Player, int32& OutCoins);
	static bool SetCoins(AActor* Player, int32 NewCoins);

	static bool SetCoinsText(const AActor* Player, const FText& Text);
};
