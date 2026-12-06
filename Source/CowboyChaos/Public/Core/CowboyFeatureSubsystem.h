// CowboyChaos - Core (comun echipei)
// Porneste automat toate sistemele (UCowboyFeature) pe harta de joc si ofera servicii comune:
// meniuri modale, mesaje pe ecran si un mod de auto-test.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "CowboyFeatureSubsystem.generated.h"

class UCowboyFeature;
class UCowboyMessageWidget;
class UUserWidget;
class APawn;
class APlayerController;
class AGameModeBase;

UCLASS()
class COWBOYCHAOS_API UCowboyFeatureSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	/** Harta pe care pornesc sistemele echipei. */
	static constexpr const TCHAR* GameplayMapName = TEXT("WildWestVillage");

	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	/** Sistemul de tipul cerut, daca exista in build (altfel nullptr). */
	template <class T>
	T* GetFeature() const
	{
		for (UCowboyFeature* Feature : Features)
		{
			if (T* Typed = Cast<T>(Feature))
			{
				return Typed;
			}
		}
		return nullptr;
	}

	/** True daca lumea este harta de joc a echipei. */
	static bool IsGameplayMap(const UWorld* World);

	// ---------- Meniuri modale (inventar, crafting, magazin, pauza) ----------

	/**
	 * Afiseaza un meniu: il pune pe ecran, arata cursorul si (optional) pune jocul pe pauza.
	 * Un singur meniu poate fi deschis odata; returneaza false daca altul e deja deschis.
	 */
	bool OpenMenu(UObject* Owner, UUserWidget* Widget, bool bPauseGame = true);

	/** Inchide meniul deschis de Owner si reda controlul jocului. */
	void CloseMenu(UObject* Owner);

	bool IsMenuOpen() const { return MenuWidget.IsValid(); }
	bool IsMenuOpenBy(const UObject* Owner) const { return IsMenuOpen() && MenuOwner.Get() == Owner; }

	// ---------- Mesaje pe ecran ----------

	/** Afiseaza un mesaj scurt in partea de jos a ecranului. */
	void ShowMessage(const FText& Message, float Duration = 2.5f, FLinearColor Color = FLinearColor::White);

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void CreateFeatures();
	void BindToController(APlayerController* Controller);
	void HandleNewPawn(APawn* Pawn);
	void HandlePostLogin(AGameModeBase* GameMode, APlayerController* NewPlayer);
	void FinishSelfTest();

	UPROPERTY()
	TArray<TObjectPtr<UCowboyFeature>> Features;

	UPROPERTY()
	TObjectPtr<UCowboyMessageWidget> MessageWidget;

	TWeakObjectPtr<APlayerController> BoundController;
	TWeakObjectPtr<UUserWidget> MenuWidget;
	TWeakObjectPtr<UObject> MenuOwner;
	bool bMenuPausedGame = false;

	FDelegateHandle PostLoginHandle;
	FTimerHandle SelfTestTimer;
};
