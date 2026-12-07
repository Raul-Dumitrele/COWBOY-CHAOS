// CowboyChaos - Meniu de pauza (Dimi)

#include "PauseMenu/PauseMenuFeature.h"
#include "Core/CowboyFeatureSubsystem.h"
#include "Core/CowboyInput.h"
#include "Core/CowboyWorld.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "EnhancedInputComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/CommandLine.h"
#include "TimerManager.h"

// ======================= Meniu =======================

void UPauseMenuWidget::BuildWidgetTree()
{
	UVerticalBox* Frame = MakeMenuFrame(FText::FromString(TEXT("PAUZA")), 520.f);
	AddMenuButton(Frame, TEXT("Continua"), &UPauseMenuFeature::Resume);
	AddMenuButton(Frame, TEXT("Restart nivel"), &UPauseMenuFeature::RestartLevel);
	AddMenuButton(Frame, TEXT("Meniu principal"), &UPauseMenuFeature::GoToMainMenu);
	AddMenuButton(Frame, TEXT("Iesire din joc"), &UPauseMenuFeature::QuitGame);

	AddToList(Frame, MakeText(FText::FromString(TEXT("CONTROALE")), 18, FLinearColor(1.f, 0.8f, 0.35f), true), 10.f);
	ControlsText = MakeText(FText::GetEmpty(), 15, FLinearColor(0.9f, 0.85f, 0.75f));
	ControlsText->SetAutoWrapText(true);
	AddToList(Frame, ControlsText, 2.f);
}

void UPauseMenuWidget::AddMenuButton(UVerticalBox* Frame, const TCHAR* Label, void (UPauseMenuFeature::*Action)())
{
	UCowboyButton* Button = MakeButton(FText::FromString(Label), 22);
	Button->OnPressed.BindWeakLambda(this, [this, Action]()
	{
		if (Feature.IsValid())
		{
			(Feature.Get()->*Action)();
		}
	});
	AddToList(Frame, Button, 5.f);
}

void UPauseMenuWidget::Init(UPauseMenuFeature* InFeature)
{
	Feature = InFeature;
	RefreshControls();
}

void UPauseMenuWidget::RefreshControls()
{
	if (!ControlsText || !Feature.IsValid())
	{
		return;
	}
	// Tastele de baza ale personajului + tot ce au anuntat sistemele echipei (AddKeyHint).
	FString Lines = TEXT("WASD - Miscare     Mouse - Camera     Space - Saritura     Click stanga - Atac");
	for (const FText& Hint : Feature->GetFeatureSubsystem()->GetKeyHints())
	{
		Lines += TEXT("\n") + Hint.ToString();
	}
	ControlsText->SetText(FText::FromString(Lines));
}

// ======================= Sistem =======================

void UPauseMenuFeature::StartFeature()
{
	GetFeatureSubsystem()->AddKeyHint(FText::FromString(TEXT("P / Esc - Pauza")));
	if (FParse::Param(FCommandLine::Get(), TEXT("CowboySelfTest")))
	{
		GetWorld()->GetTimerManager().SetTimer(SelfTestTimer, FTimerDelegate::CreateUObject(this, &UPauseMenuFeature::RunSelfTest), 3.f, false);
	}
}

void UPauseMenuFeature::OnPlayerPawnReady(APawn* Pawn, APlayerController* Controller)
{
	if (!InputContext)
	{
		InputContext = FCowboyInput::MakeContext(this, TEXT("IMC_Pause"));
		PauseAction = FCowboyInput::MakeAction(this, TEXT("IA_Pause"), EInputActionValueType::Boolean, /*bTriggerWhenPaused*/ true);
		FCowboyInput::MapKey(InputContext, PauseAction, EKeys::P);
		FCowboyInput::MapKey(InputContext, PauseAction, EKeys::Escape);
	}
	FCowboyInput::AddContext(Controller, InputContext);

	if (InputBoundTo.Get() != Controller)
	{
		if (UEnhancedInputComponent* Input = FCowboyInput::GetInputComponent(Controller))
		{
			Input->BindAction(PauseAction, ETriggerEvent::Started, this, &UPauseMenuFeature::TogglePause);
			InputBoundTo = Controller;
		}
	}
}

bool UPauseMenuFeature::IsPauseMenuOpen() const
{
	return GetFeatureSubsystem()->IsMenuOpenBy(this);
}

void UPauseMenuFeature::TogglePause()
{
	UCowboyFeatureSubsystem* Subsystem = GetFeatureSubsystem();
	if (Subsystem->IsMenuOpenBy(this))
	{
		Resume();
		return;
	}
	if (Subsystem->IsMenuOpen() || !GetPlayerController())
	{
		return; // alt meniu e deschis; se inchide cu tasta lui
	}
	if (!Menu)
	{
		Menu = CreateWidget<UPauseMenuWidget>(GetPlayerController(), UPauseMenuWidget::StaticClass());
		Menu->Init(this);
	}
	Menu->RefreshControls();
	Subsystem->OpenMenu(this, Menu, /*bPauseGame*/ true);
}

void UPauseMenuFeature::Resume()
{
	GetFeatureSubsystem()->CloseMenu(this);
}

void UPauseMenuFeature::RestartLevel()
{
	Resume();
	UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this)));
}

void UPauseMenuFeature::GoToMainMenu()
{
	Resume();
	UGameplayStatics::OpenLevel(this, FName(CowboyAssets::MainMenuMap));
}

void UPauseMenuFeature::QuitGame()
{
	Resume();
	UKismetSystemLibrary::QuitGame(this, GetPlayerController(), EQuitPreference::Quit, false);
}

void UPauseMenuFeature::RunSelfTest()
{
	// Deschide si inchide meniul din cod si verifica starea de pauza (totul in acelasi cadru).
	TogglePause();
	const bool bOpened = IsPauseMenuOpen() && UGameplayStatics::IsGamePaused(this);
	TogglePause();
	const bool bClosed = !IsPauseMenuOpen() && !UGameplayStatics::IsGamePaused(this);
	SelfTestResult = FString::Printf(TEXT("deschis+pauza=%s, inchis+reluat=%s -> %s"),
		bOpened ? TEXT("da") : TEXT("nu"), bClosed ? TEXT("da") : TEXT("nu"), bOpened && bClosed ? TEXT("OK") : TEXT("ESUAT"));
}

void UPauseMenuFeature::AppendSelfTestReport(TArray<FString>& OutLines) const
{
	OutLines.Add(FString::Printf(TEXT("Meniu pauza: %s"), *SelfTestResult));
}
