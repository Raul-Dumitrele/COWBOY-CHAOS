// CowboyChaos - Core (comun echipei)

#include "Core/CowboyPlayerBridge.h"
#include "Blueprint/UserWidget.h"
#include "Components/TextBlock.h"
#include "GameFramework/Actor.h"
#include "UObject/UnrealType.h"

namespace CowboyBridge
{
	static FNumericProperty* FindNumber(const AActor* Player, const TCHAR* Name)
	{
		return Player ? FindFProperty<FNumericProperty>(Player->GetClass(), Name) : nullptr;
	}
}

bool FCowboyPlayerBridge::GetHealth(const AActor* Player, float& OutHealth)
{
	const FNumericProperty* Prop = CowboyBridge::FindNumber(Player, TEXT("Health"));
	if (!Prop)
	{
		return false;
	}
	const void* Value = Prop->ContainerPtrToValuePtr<void>(Player);
	OutHealth = Prop->IsFloatingPoint()
		? static_cast<float>(Prop->GetFloatingPointPropertyValue(Value))
		: static_cast<float>(Prop->GetSignedIntPropertyValue(Value));
	return true;
}

bool FCowboyPlayerBridge::SetHealth(AActor* Player, float NewHealth)
{
	const FNumericProperty* Prop = CowboyBridge::FindNumber(Player, TEXT("Health"));
	if (!Prop)
	{
		return false;
	}
	void* Value = Prop->ContainerPtrToValuePtr<void>(Player);
	if (Prop->IsFloatingPoint())
	{
		Prop->SetFloatingPointPropertyValue(Value, static_cast<double>(NewHealth));
	}
	else
	{
		Prop->SetIntPropertyValue(Value, static_cast<int64>(NewHealth));
	}
	return true;
}

bool FCowboyPlayerBridge::GetCoins(const AActor* Player, int32& OutCoins)
{
	const FNumericProperty* Prop = CowboyBridge::FindNumber(Player, TEXT("Coins"));
	if (!Prop || !Prop->IsInteger())
	{
		return false;
	}
	OutCoins = static_cast<int32>(Prop->GetSignedIntPropertyValue(Prop->ContainerPtrToValuePtr<void>(Player)));
	return true;
}

bool FCowboyPlayerBridge::SetCoins(AActor* Player, int32 NewCoins)
{
	const FNumericProperty* Prop = CowboyBridge::FindNumber(Player, TEXT("Coins"));
	if (!Prop || !Prop->IsInteger())
	{
		return false;
	}
	Prop->SetIntPropertyValue(Prop->ContainerPtrToValuePtr<void>(Player), static_cast<int64>(NewCoins));
	return true;
}

bool FCowboyPlayerBridge::SetCoinsText(const AActor* Player, const FText& Text)
{
	if (!Player)
	{
		return false;
	}
	const FObjectProperty* Prop = FindFProperty<FObjectProperty>(Player->GetClass(), TEXT("Coins Widget"));
	if (!Prop)
	{
		Prop = FindFProperty<FObjectProperty>(Player->GetClass(), TEXT("CoinsWidget"));
	}
	const UUserWidget* Widget = Prop ? Cast<UUserWidget>(Prop->GetObjectPropertyValue_InContainer(Player)) : nullptr;
	UTextBlock* TextBlock = Widget ? Cast<UTextBlock>(Widget->GetWidgetFromName(TEXT("CoinsText"))) : nullptr;
	if (!TextBlock)
	{
		return false;
	}
	TextBlock->SetText(Text);
	return true;
}
