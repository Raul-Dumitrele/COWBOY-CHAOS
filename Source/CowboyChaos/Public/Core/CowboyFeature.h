// CowboyChaos - Core (comun echipei)
// Clasa de baza pentru toate sistemele de gameplay adaugate in C++.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "CowboyFeature.generated.h"

class APawn;
class APlayerController;
class UCowboyFeatureSubsystem;

/**
 * Un "feature" = un sistem de gameplay (inventar, stamina, capcane...).
 *
 * Orice clasa C++ care mosteneste UCowboyFeature si nu este abstracta este gasita
 * automat de UCowboyFeatureSubsystem si pornita cand incepe jocul pe harta de gameplay.
 * Astfel fiecare membru al echipei adauga sisteme noi doar creand fisiere noi,
 * fara sa modifice Blueprint-uri, harta sau fisierele colegilor.
 */
UCLASS(Abstract)
class COWBOYCHAOS_API UCowboyFeature : public UObject
{
	GENERATED_BODY()

public:
	/** Apelat o singura data, la inceputul jocului pe harta de gameplay (spawn de actori, configurare). */
	virtual void StartFeature() {}

	/** Apelat cand jucatorul local primeste un personaj (la start si dupa orice schimbare de pawn). */
	virtual void OnPlayerPawnReady(APawn* Pawn, APlayerController* Controller) {}

	/** Ordinea de pornire: valorile mici pornesc primele. */
	virtual int32 GetStartOrder() const { return 100; }

	/** Linii de stare pentru modul de auto-test (-CowboySelfTest). */
	virtual void AppendSelfTestReport(TArray<FString>& OutLines) const {}

	virtual UWorld* GetWorld() const override;

	/** Subsistemul care a creat acest feature. */
	UCowboyFeatureSubsystem* GetFeatureSubsystem() const;

	/** Controller-ul jucatorului local (poate fi nullptr foarte devreme). */
	APlayerController* GetPlayerController() const;

	/** Personajul jucatorului local (nullptr dupa moarte). */
	APawn* GetPlayerPawn() const;
};
