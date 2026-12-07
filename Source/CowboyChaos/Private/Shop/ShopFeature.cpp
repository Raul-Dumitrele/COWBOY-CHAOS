// CowboyChaos - Magazin (Bobo)

#include "Shop/ShopFeature.h"
#include "Economy/WalletFeature.h"
#include "Stamina/StaminaFeature.h"
#include "Weapons/BowFeature.h"
#include "Core/CowboyFeatureSubsystem.h"
#include "Core/CowboyInput.h"
#include "Core/CowboyPlayerBridge.h"
#include "Core/CowboyWorld.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "EnhancedInputComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Misc/CommandLine.h"
#include "TimerManager.h"

namespace
{
	/** Taraba negustorului, pe strada principala, aproape de locul de start. */
	const FVector2D ShopLocation(6500.f, 700.f);
	constexpr float ShopYaw = -90.f; // negustorul se uita spre start
	const EShopOffer AllOffers[] = { EShopOffer::Bow, EShopOffer::Arrows, EShopOffer::StaminaUpgrade, EShopOffer::Healing };
	constexpr float HealAmount = 50.f;
	constexpr float StaminaUpgradeAmount = 50.f;
	constexpr int32 ArrowsPerPack = 10;
}

// ======================= Negustor =======================

AShopKeeper::AShopKeeper()
{
	bInvulnerable = true;
	ModelScale = 1.05f;
}

void AShopKeeper::BeginPlay()
{
	Super::BeginPlay();
	// Taraba: o masa in fata lui, casa de marcat pe masa, un butoi si cateva lazi.
	UWorld* World = GetWorld();
	const FVector Forward = GetActorForwardVector();
	const FVector Right = GetActorRightVector();
	const FVector2D Base(GetActorLocation());
	const float Yaw = GetActorRotation().Yaw;
	FCowboyWorld::SpawnProp(World, CowboyAssets::Desk, Base + FVector2D(Forward * 110.f), Yaw + 90.f);
	FCowboyWorld::SpawnProp(World, CowboyAssets::CashRegister, Base + FVector2D(Forward * 110.f + Right * 40.f), Yaw + 180.f, FVector::OneVector, 80.f);
	FCowboyWorld::SpawnProp(World, CowboyAssets::Barrel, Base + FVector2D(Forward * 40.f - Right * 160.f), Yaw);
	FCowboyWorld::SpawnProp(World, CowboyAssets::Crate, Base + FVector2D(-Forward * 80.f + Right * 150.f), Yaw + 20.f);
	FCowboyWorld::SpawnProp(World, CowboyAssets::Crate2, Base + FVector2D(-Forward * 60.f - Right * 150.f), Yaw - 15.f);
	FCowboyWorld::SpawnProp(World, CowboyAssets::Lantern, Base + FVector2D(Forward * 110.f - Right * 50.f), Yaw, FVector::OneVector, 80.f);
}

// ======================= Meniu =======================

void UShopMenuWidget::BuildWidgetTree()
{
	UVerticalBox* Frame = MakeMenuFrame(FText::FromString(TEXT("MAGAZIN")), 720.f);
	CoinsText = MakeText(FText::GetEmpty(), 20, FLinearColor(1.f, 0.85f, 0.3f), true);
	AddToList(Frame, CoinsText, 2.f);
	Rows = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("Rows"));
	AddToList(Frame, Rows, 6.f);

	UCowboyButton* Close = MakeButton(FText::FromString(TEXT("Inchide (E)")));
	Close->OnPressed.BindWeakLambda(this, [this]()
	{
		if (Feature.IsValid())
		{
			Feature->ToggleMenu();
		}
	});
	AddToList(Frame, Close, 6.f);
}

void UShopMenuWidget::Init(UShopFeature* InFeature)
{
	Feature = InFeature;
	Refresh();
}

void UShopMenuWidget::Refresh()
{
	if (!Rows || !Feature.IsValid())
	{
		return;
	}
	CoinsText->SetText(FText::FromString(FString::Printf(TEXT("Ai %d monede"), Feature->GetCoins())));
	Rows->ClearChildren();
	for (const EShopOffer Offer : AllOffers)
	{
		AddOfferRow(Offer);
	}
}

void UShopMenuWidget::AddOfferRow(EShopOffer Offer)
{
	const FText Blocked = Feature->GetBlockReason(Offer);
	UBorder* Card = MakePanel(FLinearColor(0.f, 0.f, 0.f, 0.3f), FMargin(10.f, 6.f));
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());

	UVerticalBox* Texts = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Texts->AddChildToVerticalBox(MakeText(UShopFeature::GetOfferName(Offer), 20, FLinearColor::White, true));
	UTextBlock* Description = MakeText(UShopFeature::GetOfferDescription(Offer), 14, FLinearColor(0.85f, 0.8f, 0.7f));
	Description->SetAutoWrapText(true); // descrierile lungi trec pe randul urmator, nu peste pret
	Texts->AddChildToVerticalBox(Description);
	if (!Blocked.IsEmpty())
	{
		Texts->AddChildToVerticalBox(MakeText(Blocked, 14, FLinearColor(1.f, 0.45f, 0.35f), true));
	}
	if (UHorizontalBoxSlot* TextSlot = Row->AddChildToHorizontalBox(Texts))
	{
		TextSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}

	if (UHorizontalBoxSlot* PriceSlot = Row->AddChildToHorizontalBox(WrapInSize(MakeText(FText::FromString(FString::Printf(TEXT("%d $"),
		UShopFeature::GetPrice(Offer))), 20, FLinearColor(1.f, 0.85f, 0.3f), true), 70.f, 0.f)))
	{
		PriceSlot->SetVerticalAlignment(VAlign_Center);
	}

	UCowboyButton* BuyButton = MakeButton(FText::FromString(TEXT("Cumpara")), 16);
	BuyButton->SetIsEnabled(Blocked.IsEmpty());
	BuyButton->OnPressed.BindWeakLambda(this, [this, Offer]()
	{
		if (Feature.IsValid())
		{
			Feature->Buy(Offer);
			Refresh();
		}
	});
	if (UHorizontalBoxSlot* BuySlot = Row->AddChildToHorizontalBox(WrapInSize(BuyButton, 130.f, 0.f)))
	{
		BuySlot->SetVerticalAlignment(VAlign_Center);
	}
	Card->SetContent(Row);
	AddToList(Rows, Card, 4.f);
}

// ======================= Oferte =======================

int32 UShopFeature::GetPrice(EShopOffer Offer)
{
	switch (Offer)
	{
	case EShopOffer::Bow:            return 6;
	case EShopOffer::Arrows:         return 2;
	case EShopOffer::StaminaUpgrade: return 5;
	case EShopOffer::Healing:        return 3;
	}
	return 0;
}

FText UShopFeature::GetOfferName(EShopOffer Offer)
{
	switch (Offer)
	{
	case EShopOffer::Bow:            return FText::FromString(TEXT("Arc de vanatoare"));
	case EShopOffer::Arrows:         return FText::FromString(FString::Printf(TEXT("Tolba cu %d sageti"), ArrowsPerPack));
	case EShopOffer::StaminaUpgrade: return FText::FromString(TEXT("Cizme de alergare (+50 stamina)"));
	case EShopOffer::Healing:        return FText::FromString(TEXT("Leac de la doctor (+50 viata)"));
	}
	return FText::GetEmpty();
}

FText UShopFeature::GetOfferDescription(EShopOffer Offer)
{
	switch (Offer)
	{
	case EShopOffer::Bow:            return FText::FromString(TEXT("Arma noua: click dreapta trage sageti (40 damage). Vine cu 18 sageti."));
	case EShopOffer::Arrows:         return FText::FromString(TEXT("Sageti de rezerva pentru arc. T reincarca."));
	case EShopOffer::StaminaUpgrade: return FText::FromString(TEXT("Alergi mai mult cu Shift inainte sa obosesti."));
	case EShopOffer::Healing:        return FText::FromString(TEXT("Te vindeca pe loc."));
	}
	return FText::GetEmpty();
}

int32 UShopFeature::GetCoins() const
{
	const UWalletFeature* Wallet = GetFeatureSubsystem()->GetFeature<UWalletFeature>();
	return Wallet ? Wallet->GetCoins() : 0;
}

FText UShopFeature::GetBlockReason(EShopOffer Offer) const
{
	const UCowboyFeatureSubsystem* Subsystem = GetFeatureSubsystem();
	const UBowFeature* Bow = Subsystem->GetFeature<UBowFeature>();
	if (Offer == EShopOffer::Bow && Bow && Bow->HasBow())
	{
		return FText::FromString(TEXT("Il ai deja."));
	}
	if (Offer == EShopOffer::Arrows && (!Bow || !Bow->HasBow()))
	{
		return FText::FromString(TEXT("Ai nevoie intai de arc."));
	}
	if (Offer == EShopOffer::Healing)
	{
		float Health = 0.f;
		if (FCowboyPlayerBridge::GetHealth(GetPlayerPawn(), Health) && Health >= Subsystem->GetPlayerMaxHealth())
		{
			return FText::FromString(TEXT("Ai viata plina."));
		}
	}
	if (GetCoins() < GetPrice(Offer))
	{
		return FText::FromString(FString::Printf(TEXT("Iti mai trebuie %d monede."), GetPrice(Offer) - GetCoins()));
	}
	return FText::GetEmpty();
}

bool UShopFeature::Buy(EShopOffer Offer)
{
	UCowboyFeatureSubsystem* Subsystem = GetFeatureSubsystem();
	UWalletFeature* Wallet = Subsystem->GetFeature<UWalletFeature>();
	const FText Blocked = GetBlockReason(Offer);
	if (!Wallet || !Blocked.IsEmpty())
	{
		Subsystem->ShowMessage(Blocked.IsEmpty() ? FText::FromString(TEXT("Magazinul e inchis.")) : Blocked, 2.f, FLinearColor(1.f, 0.5f, 0.4f));
		return false;
	}
	if (!Wallet->TrySpend(GetPrice(Offer)))
	{
		return false;
	}
	switch (Offer)
	{
	case EShopOffer::Bow:
		if (UBowFeature* Bow = Subsystem->GetFeature<UBowFeature>())
		{
			Bow->GiveBow();
		}
		break;
	case EShopOffer::Arrows:
		if (UBowFeature* Bow = Subsystem->GetFeature<UBowFeature>())
		{
			Bow->AddArrows(ArrowsPerPack);
		}
		break;
	case EShopOffer::StaminaUpgrade:
		if (UStaminaFeature* Stamina = Subsystem->GetFeature<UStaminaFeature>())
		{
			Stamina->AddMaxStamina(StaminaUpgradeAmount);
		}
		break;
	case EShopOffer::Healing:
		Subsystem->HealPlayer(HealAmount);
		break;
	}
	++Purchases;
	FCowboyWorld::PlaySound(GetWorld(), CowboyAssets::SoundHit, Keeper.IsValid() ? Keeper->GetActorLocation() : FVector::ZeroVector, 0.5f);
	Subsystem->ShowMessage(FText::Format(FText::FromString(TEXT("Ai cumparat: {0}")), GetOfferName(Offer)), 2.f, FLinearColor(0.5f, 1.f, 0.5f));
	return true;
}

// ======================= Sistem =======================

void UShopFeature::StartFeature()
{
	FVector Ground;
	if (FCowboyWorld::FindGround(GetWorld(), ShopLocation, Ground))
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
		Keeper = GetWorld()->SpawnActor<AShopKeeper>(Ground + FVector(0.f, 0.f, 100.f), FRotator(0.f, ShopYaw, 0.f), Params);
	}
	GetWorld()->GetTimerManager().SetTimer(ProximityTimer, FTimerDelegate::CreateUObject(this, &UShopFeature::CheckProximity), 0.25f, true);
	GetFeatureSubsystem()->AddKeyHint(FText::FromString(TEXT("E - Magazin (langa negustor)")));
	if (FParse::Param(FCommandLine::Get(), TEXT("CowboySelfTest")))
	{
		GetWorld()->GetTimerManager().SetTimer(SelfTestTimer, FTimerDelegate::CreateUObject(this, &UShopFeature::RunSelfTest), 5.f, false);
	}
}

void UShopFeature::OnPlayerPawnReady(APawn* Pawn, APlayerController* Controller)
{
	if (!InputContext)
	{
		InputContext = FCowboyInput::MakeContext(this, TEXT("IMC_Shop"));
		InteractAction = FCowboyInput::MakeAction(this, TEXT("IA_Shop"), EInputActionValueType::Boolean, /*bTriggerWhenPaused*/ true);
		FCowboyInput::MapKey(InputContext, InteractAction, EKeys::E);
	}
	FCowboyInput::AddContext(Controller, InputContext);
	if (InputBoundTo.Get() != Controller)
	{
		if (UEnhancedInputComponent* Input = FCowboyInput::GetInputComponent(Controller))
		{
			Input->BindAction(InteractAction, ETriggerEvent::Started, this, &UShopFeature::ToggleMenu);
			InputBoundTo = Controller;
		}
	}
}

bool UShopFeature::IsPlayerNearKeeper() const
{
	const APawn* Pawn = GetPlayerPawn();
	return Pawn && Keeper.IsValid() && Keeper->DistanceTo2D(Pawn) <= Keeper->InteractRadius;
}

void UShopFeature::CheckProximity()
{
	const bool bNear = IsPlayerNearKeeper();
	if (bNear && !bWasNear)
	{
		Keeper->FaceActor(GetPlayerPawn());
		GetFeatureSubsystem()->ShowMessage(FText::FromString(TEXT("Negustorul: \"Salut, strainule! Apasa E ca sa vezi marfa.\"")), 3.f,
			FLinearColor(1.f, 0.85f, 0.4f));
	}
	bWasNear = bNear;
}

void UShopFeature::ToggleMenu()
{
	UCowboyFeatureSubsystem* Subsystem = GetFeatureSubsystem();
	if (Subsystem->IsMenuOpenBy(this))
	{
		Subsystem->CloseMenu(this);
		return;
	}
	if (Subsystem->IsMenuOpen() || !IsPlayerNearKeeper())
	{
		return; // E face ceva doar langa negustor
	}
	if (!Menu)
	{
		Menu = CreateWidget<UShopMenuWidget>(GetPlayerController(), UShopMenuWidget::StaticClass());
		Menu->Init(this);
	}
	Menu->Refresh();
	Subsystem->OpenMenu(this, Menu);
}

void UShopFeature::RunSelfTest()
{
	UCowboyFeatureSubsystem* Subsystem = GetFeatureSubsystem();
	UWalletFeature* Wallet = Subsystem->GetFeature<UWalletFeature>();
	UStaminaFeature* Stamina = Subsystem->GetFeature<UStaminaFeature>();
	UBowFeature* Bow = Subsystem->GetFeature<UBowFeature>();
	if (!Wallet || !Stamina || !Bow || !Keeper.IsValid())
	{
		SelfTestResult = TEXT("ESUAT (lipseste portofel/stamina/arc/negustor)");
		return;
	}
	// Bani de test, apoi cumparam: stamina, arcul (daca nu e deja luat) si sageti.
	Wallet->AddCoins(20);
	const int32 CoinsBefore = Wallet->GetCoins();
	const float StaminaBefore = Stamina->GetMaxStamina();
	const bool bBoughtStamina = Buy(EShopOffer::StaminaUpgrade);
	const bool bBoughtBow = Bow->HasBow() || Buy(EShopOffer::Bow);
	const bool bBoughtArrows = Buy(EShopOffer::Arrows);
	const int32 Expected = GetPrice(EShopOffer::StaminaUpgrade) + GetPrice(EShopOffer::Arrows);
	const int32 Spent = CoinsBefore - Wallet->GetCoins();
	const bool bOk = bBoughtStamina && bBoughtBow && bBoughtArrows && Stamina->GetMaxStamina() == StaminaBefore + StaminaUpgradeAmount
		&& Spent >= Expected;
	SelfTestResult = FString::Printf(TEXT("negustor la %s, cheltuit %d monede, stamina max %.0f -> %.0f -> %s"),
		*Keeper->GetActorLocation().ToCompactString(), Spent, StaminaBefore, Stamina->GetMaxStamina(), bOk ? TEXT("OK") : TEXT("ESUAT"));
}

void UShopFeature::AppendSelfTestReport(TArray<FString>& OutLines) const
{
	OutLines.Add(FString::Printf(TEXT("Magazin: %s"), *SelfTestResult));
}
