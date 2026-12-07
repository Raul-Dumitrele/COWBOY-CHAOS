// CowboyChaos - Core (comun echipei)
// Mesaje scurte afisate jos, in centrul ecranului ("Ai luat 3x Lemn", "Nu ai destui bani"...).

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
	/** Adauga un mesaj; dispare dupa Duration secunde. Se pastreaza maxim MaxLines mesaje. */
	void PushMessage(const FText& Message, float Duration, const FLinearColor& Color);

	/** Linie permanenta in lista de taste (stanga-jos). */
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
