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
	static constexpr const TCHAR* GameplayMapName = TEXT("WildWestVillage");

	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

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

	static bool IsGameplayMap(const UWorld* World);

	bool OpenMenu(UObject* Owner, UUserWidget* Widget, bool bPauseGame = true);

	void CloseMenu(UObject* Owner);

	bool IsMenuOpen() const { return MenuWidget.IsValid(); }
	bool IsMenuOpenBy(const UObject* Owner) const { return IsMenuOpen() && MenuOwner.Get() == Owner; }

	void ShowMessage(const FText& Message, float Duration = 2.5f, FLinearColor Color = FLinearColor::White);

	void AddKeyHint(const FText& Hint);

	const TArray<FText>& GetKeyHints() const { return KeyHints; }

	float GetPlayerMaxHealth() const { return PlayerMaxHealth; }
	void SetPlayerMaxHealth(float NewMax) { PlayerMaxHealth = FMath::Max(1.f, NewMax); }

	float HealPlayer(float Amount);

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
	float PlayerMaxHealth = 100.f;
	TArray<FText> PendingHints;
	TArray<FText> KeyHints;

	UCowboyMessageWidget* GetMessageWidget();

	FDelegateHandle PostLoginHandle;
	FTimerHandle SelfTestTimer;
};
