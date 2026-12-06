// CowboyChaos - Core (comun echipei)
// Punte catre variabilele din Blueprint-ul personajului (BP_ThirdPersonCharacter),
// citite/scrise prin reflexie, ca sa nu modificam Blueprint-ul existent.
//
//   Health        (Float)    - viata; la <= 0 Blueprint-ul distruge personajul (ecran WB_Lose)
//   Coins         (Integer)  - monedele adunate
//   Coins Widget  (WB_Coins) - widget-ul din coltul dreapta-sus, cu textul "CoinsText"

#pragma once

#include "CoreMinimal.h"

class AActor;

struct COWBOYCHAOS_API FCowboyPlayerBridge
{
	static bool GetHealth(const AActor* Player, float& OutHealth);
	static bool SetHealth(AActor* Player, float NewHealth);

	static bool GetCoins(const AActor* Player, int32& OutCoins);
	static bool SetCoins(AActor* Player, int32 NewCoins);

	/** Schimba textul din widget-ul de monede (dreapta-sus). */
	static bool SetCoinsText(const AActor* Player, const FText& Text);
};
