// CowboyChaos - HUD viata (Raul)

#include "PlayerHud/HealthHudFeature.h"
#include "Core/CowboyFeatureSubsystem.h"
#include "Core/CowboyPlayerBridge.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"

void UHealthHudWidget::BuildWidgetTree()
{
	SetVisibility(ESlateVisibility::HitTestInvisible);

	UBorder* Panel = MakePanel(FLinearColor(0.f, 0.f, 0.f, 0.45f), FMargin(10.f, 6.f));
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());

	if (UHorizontalBoxSlot* LabelSlot = Row->AddChildToHorizontalBox(WrapInSize(MakeText(FText::FromString(TEXT("VIATA")), 16, FLinearColor(1.f, 0.85f, 0.6f), true), 80.f, 0.f)))
	{
		LabelSlot->SetVerticalAlignment(VAlign_Center);
	}
	Bar = MakeBar(FLinearColor(0.2f, 0.85f, 0.25f));
	if (UHorizontalBoxSlot* BarSlot = Row->AddChildToHorizontalBox(WrapInSize(Bar, 260.f, 20.f)))
	{
		BarSlot->SetVerticalAlignment(VAlign_Center);
	}
	Value = MakeText(FText::GetEmpty(), 16, FLinearColor::White, true);
	if (UHorizontalBoxSlot* ValueSlot = Row->AddChildToHorizontalBox(WrapInSize(Value, 90.f, 0.f)))
	{
		ValueSlot->SetVerticalAlignment(VAlign_Center);
		ValueSlot->SetPadding(FMargin(10.f, 0.f, 0.f, 0.f));
	}
	Panel->SetContent(Row);
	PlaceOnCanvas(Panel, FAnchors(0.f, 0.f), FVector2D(0.f, 0.f), FVector2D(24.f, 20.f));
}

void UHealthHudWidget::SetHealth(float Current, float Max)
{
	const float Percent = Max > 0.f ? FMath::Clamp(Current / Max, 0.f, 1.f) : 0.f;
	Bar->SetPercent(Percent);
	// Verde -> galben -> rosu, dupa cat de ranit esti.
	const FLinearColor Color = Percent > 0.6f ? FLinearColor(0.2f, 0.85f, 0.25f)
		: Percent > 0.3f ? FLinearColor(0.95f, 0.75f, 0.15f) : FLinearColor(0.9f, 0.15f, 0.12f);
	Bar->SetFillColorAndOpacity(Color);
	Value->SetText(FText::FromString(FString::Printf(TEXT("%.0f / %.0f"), FMath::Max(0.f, Current), Max)));
}

void UHealthHudFeature::OnPlayerPawnReady(APawn* Pawn, APlayerController* Controller)
{
	if (!Widget)
	{
		Widget = CreateWidget<UHealthHudWidget>(Controller, UHealthHudWidget::StaticClass());
		Widget->AddToViewport(10);
		GetWorld()->GetTimerManager().SetTimer(RefreshTimer, FTimerDelegate::CreateUObject(this, &UHealthHudFeature::Refresh), 0.1f, true);
	}
	Refresh();
}

void UHealthHudFeature::Refresh()
{
	APawn* Pawn = GetPlayerPawn();
	float Health = 0.f;
	const bool bAlive = Pawn && FCowboyPlayerBridge::GetHealth(Pawn, Health);
	Widget->SetVisibility(bAlive ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	const float Max = GetFeatureSubsystem()->GetPlayerMaxHealth();
	if (bAlive && (Health != LastHealth || Max != LastMax))
	{
		LastHealth = Health;
		LastMax = Max;
		Widget->SetHealth(Health, Max);
	}
}

void UHealthHudFeature::AppendSelfTestReport(TArray<FString>& OutLines) const
{
	float Health = -1.f;
	FCowboyPlayerBridge::GetHealth(GetPlayerPawn(), Health);
	OutLines.Add(FString::Printf(TEXT("Bara de viata: %s, viata %.0f / %.0f"), Widget && Widget->IsInViewport() ? TEXT("pe ecran") : TEXT("LIPSA"),
		Health, GetFeatureSubsystem()->GetPlayerMaxHealth()));
}
