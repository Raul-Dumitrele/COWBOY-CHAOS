// CowboyChaos - Core (comun echipei)

#include "Core/CowboyFeatureSubsystem.h"
#include "Core/CowboyFeature.h"
#include "Core/CowboyMessageWidget.h"
#include "Core/CowboyPlayerBridge.h"
#include "CowboyChaos.h"
#include "Blueprint/UserWidget.h"
#include "Engine/World.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "TimerManager.h"
#include "UObject/UObjectHash.h"

bool UCowboyFeatureSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	// Doar lumi de joc (Play in Editor sau jocul pornit normal), nu editorul.
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

bool UCowboyFeatureSubsystem::IsGameplayMap(const UWorld* World)
{
	// In PIE numele are prefix (ex: UEDPIE_0_WildWestVillage), deci cautam subsirul.
	return World && World->GetMapName().Contains(GameplayMapName);
}

void UCowboyFeatureSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	if (!IsGameplayMap(&InWorld))
	{
		return; // meniul principal si alte harti raman neatinse
	}

	CreateFeatures();

	// Jucatorul exista de obicei deja; daca nu, il prindem la login.
	if (APlayerController* Controller = InWorld.GetFirstPlayerController())
	{
		BindToController(Controller);
	}
	PostLoginHandle = FGameModeEvents::GameModePostLoginEvent.AddUObject(this, &UCowboyFeatureSubsystem::HandlePostLogin);

	if (FParse::Param(FCommandLine::Get(), TEXT("CowboySelfTest")))
	{
		InWorld.GetTimerManager().SetTimer(SelfTestTimer,
			FTimerDelegate::CreateUObject(this, &UCowboyFeatureSubsystem::FinishSelfTest), 8.f, false);
	}
}

void UCowboyFeatureSubsystem::CreateFeatures()
{
	TArray<UClass*> Classes;
	GetDerivedClasses(UCowboyFeature::StaticClass(), Classes, /*bRecursive*/ true);

	Classes.RemoveAll([](const UClass* Class)
	{
		return Class->HasAnyClassFlags(CLASS_Abstract | CLASS_Deprecated | CLASS_NewerVersionExists)
			|| Class->GetName().StartsWith(TEXT("SKEL_"))
			|| Class->GetName().StartsWith(TEXT("REINST_"));
	});

	// Ordine stabila: intai dupa GetStartOrder, apoi alfabetic.
	Classes.Sort([](const UClass& A, const UClass& B)
	{
		const int32 OrderA = A.GetDefaultObject<UCowboyFeature>()->GetStartOrder();
		const int32 OrderB = B.GetDefaultObject<UCowboyFeature>()->GetStartOrder();
		return OrderA != OrderB ? OrderA < OrderB : A.GetName() < B.GetName();
	});

	for (UClass* Class : Classes)
	{
		Features.Add(NewObject<UCowboyFeature>(this, Class));
	}

	for (UCowboyFeature* Feature : Features)
	{
		UE_LOG(LogCowboyChaos, Log, TEXT("Pornesc sistemul %s"), *Feature->GetClass()->GetName());
		Feature->StartFeature();
	}
}

void UCowboyFeatureSubsystem::BindToController(APlayerController* Controller)
{
	if (!Controller || !Controller->IsLocalController() || BoundController.Get() == Controller)
	{
		return;
	}
	BoundController = Controller;
	Controller->GetOnNewPawnNotifier().AddUObject(this, &UCowboyFeatureSubsystem::HandleNewPawn);

	if (APawn* Pawn = Controller->GetPawn())
	{
		HandleNewPawn(Pawn);
	}
}

void UCowboyFeatureSubsystem::HandlePostLogin(AGameModeBase* /*GameMode*/, APlayerController* NewPlayer)
{
	BindToController(NewPlayer);
}

void UCowboyFeatureSubsystem::HandleNewPawn(APawn* Pawn)
{
	APlayerController* Controller = BoundController.Get();
	if (!Pawn || !Controller)
	{
		return; // pawn-ul a fost distrus (moarte) - nu avem ce initializa
	}
	float StartHealth = 0.f;
	if (FCowboyPlayerBridge::GetHealth(Pawn, StartHealth) && StartHealth > 0.f)
	{
		PlayerMaxHealth = StartHealth; // viata de start din Blueprint = viata maxima
	}
	for (UCowboyFeature* Feature : Features)
	{
		Feature->OnPlayerPawnReady(Pawn, Controller);
	}
}

bool UCowboyFeatureSubsystem::OpenMenu(UObject* Owner, UUserWidget* Widget, bool bPauseGame)
{
	UWorld* World = GetWorld();
	APlayerController* Controller = World ? World->GetFirstPlayerController() : nullptr;
	if (!Widget || !Controller || IsMenuOpen())
	{
		return false;
	}

	Widget->AddToViewport(50);
	MenuWidget = Widget;
	MenuOwner = Owner;

	Controller->SetShowMouseCursor(true);
	FInputModeGameAndUI InputMode;
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	InputMode.SetHideCursorDuringCapture(false);
	Controller->SetInputMode(InputMode);

	bMenuPausedGame = false;
	if (bPauseGame && !UGameplayStatics::IsGamePaused(World))
	{
		UGameplayStatics::SetGamePaused(World, true);
		bMenuPausedGame = true;
	}
	return true;
}

void UCowboyFeatureSubsystem::CloseMenu(UObject* Owner)
{
	if (!IsMenuOpenBy(Owner))
	{
		return;
	}

	MenuWidget->RemoveFromParent();
	MenuWidget.Reset();
	MenuOwner.Reset();

	UWorld* World = GetWorld();
	if (APlayerController* Controller = World ? World->GetFirstPlayerController() : nullptr)
	{
		Controller->SetShowMouseCursor(false);
		Controller->SetInputMode(FInputModeGameOnly());
	}
	if (bMenuPausedGame && World)
	{
		UGameplayStatics::SetGamePaused(World, false);
	}
	bMenuPausedGame = false;
}

UCowboyMessageWidget* UCowboyFeatureSubsystem::GetMessageWidget()
{
	UWorld* World = GetWorld();
	APlayerController* Controller = World ? World->GetFirstPlayerController() : nullptr;
	if (!MessageWidget && Controller)
	{
		MessageWidget = CreateWidget<UCowboyMessageWidget>(Controller, UCowboyMessageWidget::StaticClass());
		MessageWidget->AddToViewport(40);
		for (const FText& Hint : PendingHints)
		{
			MessageWidget->AddHint(Hint);
		}
		PendingHints.Reset();
	}
	return MessageWidget;
}

void UCowboyFeatureSubsystem::ShowMessage(const FText& Message, float Duration, FLinearColor Color)
{
	UE_LOG(LogCowboyChaos, Log, TEXT("[Mesaj] %s"), *Message.ToString());
	if (UCowboyMessageWidget* Widget = GetMessageWidget())
	{
		Widget->PushMessage(Message, Duration, Color);
	}
}

void UCowboyFeatureSubsystem::AddKeyHint(const FText& Hint)
{
	KeyHints.Add(Hint);
	// Sistemele pot cere asta inainte sa existe controller-ul; pastram textul pana atunci.
	if (UCowboyMessageWidget* Widget = GetMessageWidget())
	{
		Widget->AddHint(Hint);
	}
	else
	{
		PendingHints.Add(Hint);
	}
}

float UCowboyFeatureSubsystem::HealPlayer(float Amount)
{
	UWorld* World = GetWorld();
	APlayerController* Controller = World ? World->GetFirstPlayerController() : nullptr;
	APawn* Pawn = Controller ? Controller->GetPawn() : nullptr;
	float Health = 0.f;
	if (!Pawn || !FCowboyPlayerBridge::GetHealth(Pawn, Health) || Health <= 0.f)
	{
		return 0.f; // fara personaj sau deja mort
	}
	const float NewHealth = FMath::Min(PlayerMaxHealth, Health + Amount);
	FCowboyPlayerBridge::SetHealth(Pawn, NewHealth);
	return NewHealth - Health;
}

void UCowboyFeatureSubsystem::FinishSelfTest()
{
	// Mod de verificare automata: UnrealEditor.exe <proiect> WildWestVillage -game -CowboySelfTest
	TArray<FString> Lines;
	for (const UCowboyFeature* Feature : Features)
	{
		Lines.Add(FString::Printf(TEXT("== %s"), *Feature->GetClass()->GetName()));
		Feature->AppendSelfTestReport(Lines);
	}
	for (const FString& Line : Lines)
	{
		UE_LOG(LogCowboyChaos, Display, TEXT("[SelfTest] %s"), *Line);
	}
	UE_LOG(LogCowboyChaos, Display, TEXT("[SelfTest] GATA: %d sisteme"), Features.Num());
	FGenericPlatformMisc::RequestExit(false);
}

void UCowboyFeatureSubsystem::Deinitialize()
{
	FGameModeEvents::GameModePostLoginEvent.Remove(PostLoginHandle);
	if (APlayerController* Controller = BoundController.Get())
	{
		Controller->GetOnNewPawnNotifier().RemoveAll(this);
	}
	Features.Reset();
	Super::Deinitialize();
}
