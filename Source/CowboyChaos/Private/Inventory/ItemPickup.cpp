// CowboyChaos - Inventar (Raul)

#include "Inventory/ItemPickup.h"
#include "Core/CowboyFeatureSubsystem.h"
#include "Core/CowboyWorld.h"
#include "Inventory/InventoryComponent.h"
#include "Items/CowboyItemTypes.h"
#include "Components/PointLightComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/RotatingMovementComponent.h"

AItemPickup::AItemPickup()
{
	PrimaryActorTick.bCanEverTick = false;

	Trigger = CreateDefaultSubobject<USphereComponent>(TEXT("Trigger"));
	Trigger->InitSphereRadius(75.f);
	Trigger->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	SetRootComponent(Trigger);

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Trigger);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glow"));
	Glow->SetupAttachment(Trigger);
	Glow->SetIntensity(1500.f);
	Glow->SetAttenuationRadius(220.f);
	Glow->SetCastShadows(false);

	Spin = CreateDefaultSubobject<URotatingMovementComponent>(TEXT("Spin"));
	Spin->RotationRate = FRotator(0.f, 90.f, 0.f);
}

AItemPickup* AItemPickup::Spawn(UWorld* World, FName ItemId, int32 Count, const FVector& Location, bool bSnapToGround)
{
	if (!World || !FItemRegistry::Find(ItemId))
	{
		return nullptr;
	}
	FVector SpawnLocation = Location;
	FVector Ground;
	if (bSnapToGround && FCowboyWorld::FindGround(World, FVector2D(Location), Ground))
	{
		SpawnLocation = Ground + FVector(0.f, 0.f, 55.f);
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AItemPickup* Pickup = World->SpawnActorDeferred<AItemPickup>(AItemPickup::StaticClass(), FTransform(SpawnLocation),
		nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (Pickup)
	{
		Pickup->ItemId = ItemId;
		Pickup->Count = Count;
		Pickup->FinishSpawning(FTransform(SpawnLocation));
	}
	return Pickup;
}

void AItemPickup::BeginPlay()
{
	Super::BeginPlay();
	ApplyItemLook();
}

void AItemPickup::ApplyItemLook()
{
	const FCowboyItemDef* Def = FItemRegistry::Find(ItemId);
	UStaticMesh* ItemMesh = Def && Def->MeshPath ? FCowboyWorld::Load<UStaticMesh>(Def->MeshPath) : nullptr;
	if (!Def || !ItemMesh)
	{
		return;
	}
	Mesh->SetStaticMesh(ItemMesh);

	// Scalam mesh-ul ca sa aiba marimea dorita si il centram pe trigger.
	const FBoxSphereBounds Bounds = ItemMesh->GetBounds();
	const float Largest = FMath::Max(1.f, Bounds.BoxExtent.GetMax() * 2.f);
	const float Scale = Def->WorldSize / Largest;
	Mesh->SetRelativeScale3D(FVector(Scale));
	Mesh->SetRelativeLocation(-Bounds.Origin * Scale);

	if (Def->bTintMesh)
	{
		FCowboyWorld::Tint(Mesh, Def->Color);
	}
	Glow->SetLightColor(Def->Color);
}

void AItemPickup::NotifyActorBeginOverlap(AActor* OtherActor)
{
	Super::NotifyActorBeginOverlap(OtherActor);
	if (!FCowboyWorld::IsPlayer(OtherActor))
	{
		return;
	}
	UInventoryComponent* Inventory = UInventoryComponent::FindFor(OtherActor);
	UCowboyFeatureSubsystem* Subsystem = GetWorld()->GetSubsystem<UCowboyFeatureSubsystem>();
	if (!Inventory || !Subsystem)
	{
		return;
	}

	const int32 Added = Inventory->AddItem(ItemId, Count);
	if (Added <= 0)
	{
		Subsystem->ShowMessage(FText::FromString(TEXT("Inventarul este plin!")), 2.f, FLinearColor(1.f, 0.4f, 0.3f));
		return;
	}
	const FCowboyItemDef* Def = FItemRegistry::Find(ItemId);
	Subsystem->ShowMessage(FText::FromString(FString::Printf(TEXT("+%d %s"), Added, *FItemRegistry::GetName(ItemId).ToString())),
		2.f, Def ? Def->Color : FLinearColor::White);

	Count -= Added;
	if (Count <= 0)
	{
		Destroy();
	}
}
