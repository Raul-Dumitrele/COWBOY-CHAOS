// CowboyChaos - Wall jump (Dimi)

#include "Movement/WallJumpCourse.h"
#include "Core/CowboyFeatureSubsystem.h"
#include "Core/CowboyWorld.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"

namespace
{
	const FLinearColor WallColor(0.42f, 0.27f, 0.14f);   // lemn inchis
	const FLinearColor PlatformColor(0.75f, 0.55f, 0.3f); // lemn deschis
	constexpr float WallLength = 600.f;
	constexpr float WallThickness = 40.f;
}

AWallJumpCourse::AWallJumpCourse()
{
	PrimaryActorTick.bCanEverTick = false;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	HintZone = CreateDefaultSubobject<UBoxComponent>(TEXT("HintZone"));
	HintZone->SetupAttachment(GetRootComponent());
	HintZone->SetBoxExtent(FVector(700.f, 700.f, 200.f));
	HintZone->SetRelativeLocation(FVector(0.f, 0.f, 200.f));
	HintZone->SetCollisionProfileName(TEXT("OverlapAllDynamic"));

	GoalZone = CreateDefaultSubobject<UBoxComponent>(TEXT("GoalZone"));
	GoalZone->SetupAttachment(GetRootComponent());
	GoalZone->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
}

FVector AWallJumpCourse::GetPlatformTop() const
{
	// Platforma sta pe zidul din spate (Y pozitiv), spre exterior, ca sa nu acopere hornul.
	return GetActorTransform().TransformPosition(FVector(0.f, GapWidth * 0.5f + 220.f, PlatformHeight + 20.f));
}

void AWallJumpCourse::BeginPlay()
{
	Super::BeginPlay();

	const float HalfGap = GapWidth * 0.5f + WallThickness * 0.5f;
	// Zidul din fata e mai inalt: de pe el te impingi ultima data spre platforma.
	AddBlock(FVector(0.f, -HalfGap, (PlatformHeight + 300.f) * 0.5f), FVector(WallLength, WallThickness, PlatformHeight + 300.f), WallColor);
	AddBlock(FVector(0.f, HalfGap, PlatformHeight * 0.5f), FVector(WallLength, WallThickness, PlatformHeight), WallColor);
	// Platforma de sus (pe zidul din spate, iese spre exterior).
	AddBlock(FVector(0.f, HalfGap + 200.f, PlatformHeight), FVector(WallLength, 440.f, 40.f), PlatformColor);
	// Treapta de start, ca sa fie clar unde incepi.
	AddBlock(FVector(-WallLength * 0.5f - 120.f, 0.f, 15.f), FVector(200.f, GapWidth, 30.f), PlatformColor);

	GoalZone->SetRelativeLocation(FVector(0.f, HalfGap + 200.f, PlatformHeight + 120.f));
	GoalZone->SetBoxExtent(FVector(WallLength * 0.5f, 220.f, 100.f));

	SpawnRewards();
}

UStaticMeshComponent* AWallJumpCourse::AddBlock(const FVector& Center, const FVector& SizeCm, const FLinearColor& Color)
{
	UStaticMeshComponent* Block = NewObject<UStaticMeshComponent>(this);
	Block->SetStaticMesh(FCowboyWorld::Load<UStaticMesh>(CowboyAssets::Cube));
	Block->SetupAttachment(GetRootComponent());
	Block->SetRelativeLocation(Center);
	Block->SetRelativeScale3D(SizeCm / 100.f); // cubul din engine are 100 cm
	Block->SetCollisionProfileName(TEXT("BlockAll"));
	Block->RegisterComponent();
	FCowboyWorld::Tint(Block, Color);
	return Block;
}

void AWallJumpCourse::SpawnRewards()
{
	// Monedele existente ale jocului (BD_Coin), puse pe platforma.
	UClass* CoinClass = LoadClass<AActor>(nullptr, CowboyAssets::CoinClass);
	if (!CoinClass)
	{
		return;
	}
	const FVector Top = GetPlatformTop();
	for (int32 Index = 0; Index < RewardCoins; ++Index)
	{
		const float Offset = (Index - (RewardCoins - 1) * 0.5f) * 150.f;
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		GetWorld()->SpawnActor<AActor>(CoinClass, Top + GetActorForwardVector() * Offset + FVector(0.f, 0.f, 80.f), FRotator::ZeroRotator, Params);
	}
}

void AWallJumpCourse::NotifyActorBeginOverlap(AActor* OtherActor)
{
	Super::NotifyActorBeginOverlap(OtherActor);
	if (!FCowboyWorld::IsPlayer(OtherActor))
	{
		return;
	}
	UCowboyFeatureSubsystem* Subsystem = GetWorld()->GetSubsystem<UCowboyFeatureSubsystem>();
	if (!Subsystem)
	{
		return;
	}
	const bool bOnGoal = GoalZone->IsOverlappingActor(OtherActor);
	if (bOnGoal && !bGoalReached)
	{
		bGoalReached = true;
		Subsystem->ShowMessage(FText::FromString(TEXT("Bravo! Ai terminat traseul de wall jump. Ia monedele!")), 4.f, FLinearColor(0.5f, 1.f, 0.5f));
	}
	else if (!bOnGoal && !bHintShown)
	{
		bHintShown = true;
		Subsystem->ShowMessage(FText::FromString(TEXT("Traseu wall jump: sari intre ziduri si apasa SPACE cand atingi peretele!")), 5.f,
			FLinearColor(1.f, 0.85f, 0.4f));
	}
}
