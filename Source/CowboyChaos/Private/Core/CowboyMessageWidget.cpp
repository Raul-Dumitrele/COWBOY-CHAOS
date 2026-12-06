// CowboyChaos - Core (comun echipei)

#include "Core/CowboyMessageWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/World.h"
#include "TimerManager.h"

void UCowboyMessageWidget::BuildWidgetTree()
{
	SetVisibility(ESlateVisibility::HitTestInvisible); // nu blocheaza click-urile

	Lines = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("Lines"));
	PlaceOnCanvas(Lines, FAnchors(0.5f, 1.f), FVector2D(0.5f, 1.f), FVector2D(0.f, -150.f));
}

void UCowboyMessageWidget::PushMessage(const FText& Message, float Duration, const FLinearColor& Color)
{
	if (!Lines)
	{
		return;
	}

	UTextBlock* Line = MakeText(Message, 24, Color, true);
	Line->SetJustification(ETextJustify::Center);
	if (UVerticalBoxSlot* LineSlot = Lines->AddChildToVerticalBox(Line))
	{
		LineSlot->SetHorizontalAlignment(HAlign_Center);
		LineSlot->SetPadding(FMargin(0.f, 2.f));
	}

	while (Lines->GetChildrenCount() > MaxLines)
	{
		Lines->RemoveChildAt(0); // cel mai vechi mesaj
	}

	UWorld* World = GetWorld();
	if (World && Duration > 0.f)
	{
		FTimerHandle Handle;
		const TWeakObjectPtr<UTextBlock> WeakLine(Line);
		World->GetTimerManager().SetTimer(Handle, FTimerDelegate::CreateWeakLambda(this, [WeakLine]()
		{
			if (UTextBlock* Expired = WeakLine.Get())
			{
				Expired->RemoveFromParent();
			}
		}), Duration, false);
	}
}
