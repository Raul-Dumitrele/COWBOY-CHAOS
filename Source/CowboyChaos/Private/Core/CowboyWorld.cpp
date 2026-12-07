// CowboyChaos - Core (comun echipei)

#include "Core/CowboyWorld.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Particles/ParticleSystem.h"
#include "Sound/SoundBase.h"

bool FCowboyWorld::FindGround(const UWorld* World, const FVector2D& XY, FVector& OutLocation)
{
	if (!World)
	{
		return false;
	}
	// Doar geometrie statica: ignoram personaje, monede, proiectile.
	FHitResult Hit;
	const FCollisionObjectQueryParams ObjectParams(ECC_WorldStatic);
	if (World->LineTraceSingleByObjectType(Hit, FVector(XY, 4000.f), FVector(XY, -3000.f), ObjectParams))
	{
		OutLocation = Hit.ImpactPoint;
		return true;
	}
	return false;
}

AStaticMeshActor* FCowboyWorld::SpawnProp(UWorld* World, const TCHAR* MeshPath, const FVector2D& XY,
	float Yaw, const FVector& Scale, float ExtraZ)
{
	UStaticMesh* Mesh = Load<UStaticMesh>(MeshPath);
	FVector Ground;
	if (!World || !Mesh || !FindGround(World, XY, Ground))
	{
		return nullptr;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AStaticMeshActor* Prop = World->SpawnActor<AStaticMeshActor>(Ground + FVector(0.f, 0.f, ExtraZ), FRotator(0.f, Yaw, 0.f), Params);
	if (Prop)
	{
		UStaticMeshComponent* MeshComponent = Prop->GetStaticMeshComponent();
		MeshComponent->SetMobility(EComponentMobility::Movable);
		MeshComponent->SetStaticMesh(Mesh);
		Prop->SetActorScale3D(Scale);
	}
	return Prop;
}

UMaterialInstanceDynamic* FCowboyWorld::MakeColorMaterial(UObject* Outer, const FLinearColor& Color)
{
	UMaterialInterface* Base = Load<UMaterialInterface>(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (!Base)
	{
		return nullptr;
	}
	UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(Base, Outer);
	Material->SetVectorParameterValue(TEXT("Color"), Color);
	return Material;
}

void FCowboyWorld::Tint(UPrimitiveComponent* Component, const FLinearColor& Color)
{
	if (!Component)
	{
		return;
	}
	if (UMaterialInstanceDynamic* Material = MakeColorMaterial(Component, Color))
	{
		for (int32 Index = 0; Index < FMath::Max(1, Component->GetNumMaterials()); ++Index)
		{
			Component->SetMaterial(Index, Material);
		}
	}
}

void FCowboyWorld::SpawnEffect(UWorld* World, const TCHAR* ParticlePath, const FVector& Location, float Scale)
{
	if (UParticleSystem* Effect = Load<UParticleSystem>(ParticlePath))
	{
		UGameplayStatics::SpawnEmitterAtLocation(World, Effect, Location, FRotator::ZeroRotator, FVector(Scale));
	}
}

void FCowboyWorld::PlaySound(UWorld* World, const TCHAR* SoundPath, const FVector& Location, float Volume)
{
	if (USoundBase* Sound = Load<USoundBase>(SoundPath))
	{
		UGameplayStatics::PlaySoundAtLocation(World, Sound, Location, Volume);
	}
}

bool FCowboyWorld::IsPlayer(const AActor* Actor)
{
	const APawn* Pawn = Cast<APawn>(Actor);
	return Pawn && Pawn->IsPlayerControlled();
}
