// CowboyChaos - Inventar (Raul)

#include "Inventory/InventoryMenuWidget.h"
#include "Inventory/InventoryComponent.h"
#include "Inventory/InventoryFeature.h"
#include "Items/CowboyItemTypes.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"

void UInventoryMenuWidget::BuildWidgetTree()
{
	UVerticalBox* Frame = MakeMenuFrame(FText::FromString(TEXT("INVENTAR")), 640.f);

	Rows = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("Rows"));
	AddToList(Frame, Rows, 6.f);

	AddToList(Frame, MakeText(FText::FromString(TEXT("Q = vindecare rapida   G = arunca dinamita   C = crafting")), 15,
		FLinearColor(0.85f, 0.8f, 0.7f)), 6.f);

	UCowboyButton* Close = MakeButton(FText::FromString(TEXT("Inchide (I)")));
	Close->OnPressed.BindWeakLambda(this, [this]()
	{
		if (Feature.IsValid())
		{
			Feature->ToggleMenu();
		}
	});
	AddToList(Frame, Close, 6.f);
}

void UInventoryMenuWidget::Init(UInventoryFeature* InFeature)
{
	Feature = InFeature;
	if (UInventoryComponent* Inventory = InFeature ? InFeature->GetInventory() : nullptr)
	{
		Inventory->OnInventoryChanged.AddUniqueDynamic(this, &UInventoryMenuWidget::Refresh);
	}
	Refresh();
}

void UInventoryMenuWidget::NativeDestruct()
{
	if (UInventoryComponent* Inventory = Feature.IsValid() ? Feature->GetInventory() : nullptr)
	{
		Inventory->OnInventoryChanged.RemoveDynamic(this, &UInventoryMenuWidget::Refresh);
	}
	Super::NativeDestruct();
}

void UInventoryMenuWidget::Refresh()
{
	UInventoryComponent* Inventory = Feature.IsValid() ? Feature->GetInventory() : nullptr;
	if (!Rows || !Inventory)
	{
		return;
	}
	Rows->ClearChildren();

	const TArray<FCowboyItemStack> Totals = Inventory->GetTotals();
	if (Totals.IsEmpty())
	{
		AddToList(Rows, MakeText(FText::FromString(TEXT("Inventarul e gol. Cauta obiectele care stralucesc pe harta!")), 18,
			FLinearColor(0.9f, 0.85f, 0.75f)));
		return;
	}
	for (const FCowboyItemStack& Stack : Totals)
	{
		AddItemRow(Stack.Id, Stack.Count);
	}
	AddToList(Rows, MakeText(FText::FromString(FString::Printf(TEXT("Sloturi folosite: %d / %d"), Inventory->Slots.Num(), Inventory->MaxSlots)),
		14, FLinearColor(0.7f, 0.65f, 0.55f)));
}

void UInventoryMenuWidget::AddItemRow(FName ItemId, int32 Count)
{
	const FCowboyItemDef* Def = FItemRegistry::Find(ItemId);
	if (!Def)
	{
		return;
	}
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());

	// Patrat colorat = "iconita" itemului.
	UBorder* Swatch = MakePanel(Def->Color, FMargin(0.f));
	if (UHorizontalBoxSlot* SwatchSlot = Row->AddChildToHorizontalBox(WrapInSize(Swatch, 22.f, 22.f)))
	{
		SwatchSlot->SetVerticalAlignment(VAlign_Center);
		SwatchSlot->SetPadding(FMargin(0.f, 0.f, 12.f, 0.f));
	}

	UVerticalBox* Texts = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Texts->AddChildToVerticalBox(MakeText(FText::FromString(FString::Printf(TEXT("%s  x%d"), *Def->Name.ToString(), Count)), 20, FLinearColor::White, true));
	Texts->AddChildToVerticalBox(MakeText(Def->Description, 14, FLinearColor(0.85f, 0.8f, 0.7f)));
	if (UHorizontalBoxSlot* TextSlot = Row->AddChildToHorizontalBox(Texts))
	{
		TextSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		TextSlot->SetVerticalAlignment(VAlign_Center);
	}

	if (Def->IsUsable())
	{
		UCowboyButton* Use = MakeButton(FText::FromString(Def->Kind == ECowboyItemKind::Throwable ? TEXT("Arunca") : TEXT("Foloseste")), 16);
		Use->OnPressed.BindWeakLambda(this, [this, ItemId]()
		{
			if (Feature.IsValid())
			{
				Feature->UseItem(ItemId);
			}
		});
		if (UHorizontalBoxSlot* UseSlot = Row->AddChildToHorizontalBox(WrapInSize(Use, 130.f, 0.f)))
		{
			UseSlot->SetVerticalAlignment(VAlign_Center);
		}
	}
	AddToList(Rows, Row, 5.f);
}
