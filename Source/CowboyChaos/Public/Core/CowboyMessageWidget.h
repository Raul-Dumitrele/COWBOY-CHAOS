#pragma once

#include "CoreMinimal.h"
#include "Core/CowboyWidget.h"
#include "CowboyMessageWidget.generated.h"

class UVerticalBox;

UCLASS()
class COWBOYCHAOS_API UCowboyMessageWidget : public UCowboyWidget
{
	GENERATED_BODY()

public:
	void PushMessage(const FText& Message, float Duration, const FLinearColor& Color);

	void AddHint(const FText& Hint);

protected:
	virtual void BuildWidgetTree() override;

private:
	static constexpr int32 MaxLines = 4;

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> Lines;

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> Hints;
};
