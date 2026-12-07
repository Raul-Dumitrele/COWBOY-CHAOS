// CowboyChaos - Meniu de pauza (Dimi)
// P sau Escape pune jocul pe pauza si deschide meniul: Continua, Restart, Meniu principal, Iesire.

#pragma once

#include "CoreMinimal.h"
#include "Core/CowboyFeature.h"
#include "Core/CowboyWidget.h"
#include "PauseMenuFeature.generated.h"

class UInputAction;
class UInputMappingContext;
class UPauseMenuFeature;
class UTextBlock;
class UVerticalBox;

/** Meniul de pauza: butoane + lista cu tastele jocului. */
UCLASS()
class COWBOYCHAOS_API UPauseMenuWidget : public UCowboyWidget
{
	GENERATED_BODY()

public:
	void Init(UPauseMenuFeature* InFeature);

	/** Reface lista de controale (sistemele pot adauga taste oricand). */
	void RefreshControls();

protected:
	virtual void BuildWidgetTree() override;

private:
	void AddMenuButton(UVerticalBox* Frame, const TCHAR* Label, void (UPauseMenuFeature::*Action)());

	TWeakObjectPtr<UPauseMenuFeature> Feature;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> ControlsText;
};

UCLASS()
class COWBOYCHAOS_API UPauseMenuFeature : public UCowboyFeature
{
	GENERATED_BODY()

public:
	virtual int32 GetStartOrder() const override { return 90; }
	virtual void StartFeature() override;
	virtual void OnPlayerPawnReady(APawn* Pawn, APlayerController* Controller) override;
	virtual void AppendSelfTestReport(TArray<FString>& OutLines) const override;

	/** Deschide / inchide meniul de pauza. Nu face nimic daca e deschis alt meniu (inventar, magazin...). */
	UFUNCTION(BlueprintCallable, Category = "Cowboy|Pauza")
	void TogglePause();

	void Resume();
	void RestartLevel();
	void GoToMainMenu();
	void QuitGame();

	bool IsPauseMenuOpen() const;

private:
	void RunSelfTest();

	UPROPERTY()
	TObjectPtr<UPauseMenuWidget> Menu;

	UPROPERTY()
	TObjectPtr<UInputMappingContext> InputContext;

	UPROPERTY()
	TObjectPtr<UInputAction> PauseAction;

	TWeakObjectPtr<APlayerController> InputBoundTo;
	FTimerHandle SelfTestTimer;
	FString SelfTestResult = TEXT("nerulat");
};
