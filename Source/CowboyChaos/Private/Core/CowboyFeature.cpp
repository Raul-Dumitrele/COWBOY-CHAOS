#include "Core/CowboyFeature.h"
#include "Core/CowboyFeatureSubsystem.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

UWorld* UCowboyFeature::GetWorld() const
{
	if (const UCowboyFeatureSubsystem* Subsystem = GetFeatureSubsystem())
	{
		return Subsystem->GetWorld();
	}
	return nullptr;
}

UCowboyFeatureSubsystem* UCowboyFeature::GetFeatureSubsystem() const
{
	return Cast<UCowboyFeatureSubsystem>(GetOuter());
}

APlayerController* UCowboyFeature::GetPlayerController() const
{
	const UWorld* World = GetWorld();
	return World ? World->GetFirstPlayerController() : nullptr;
}

APawn* UCowboyFeature::GetPlayerPawn() const
{
	const APlayerController* Controller = GetPlayerController();
	return Controller ? Controller->GetPawn() : nullptr;
}
