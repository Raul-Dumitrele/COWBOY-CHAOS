// CowboyChaos - Core (comun echipei)
// Utilitare pentru a pune lucruri in harta din cod: gasirea solului, incarcarea asset-urilor
// existente (mesh-uri, particule, sunete) si crearea de decor simplu.

#pragma once

#include "CoreMinimal.h"

class AActor;
class AStaticMeshActor;
class UMaterialInstanceDynamic;
class UPrimitiveComponent;
class UWorld;

struct COWBOYCHAOS_API FCowboyWorld
{
	/** Incarca un asset dupa cale (ex: "/Game/LP_RPGWeapons_JC/Models/SM_Bow_01.SM_Bow_01"). */
	template <class T>
	static T* Load(const TCHAR* Path)
	{
		return LoadObject<T>(nullptr, Path);
	}

	/** Gaseste solul (teren/cladiri statice) sub punctul XY. OutLocation = punctul de pe sol. */
	static bool FindGround(const UWorld* World, const FVector2D& XY, FVector& OutLocation);

	/** Pune un obiect de decor (mesh existent) pe sol. Yaw in grade, Scale uniform sau nu. */
	static AStaticMeshActor* SpawnProp(UWorld* World, const TCHAR* MeshPath, const FVector2D& XY,
		float Yaw = 0.f, const FVector& Scale = FVector::OneVector, float ExtraZ = 0.f);

	/** Material simplu colorat (pentru forme de baza: cub, cilindru...). */
	static UMaterialInstanceDynamic* MakeColorMaterial(UObject* Outer, const FLinearColor& Color);

	/** Aplica un material colorat pe un mesh. */
	static void Tint(UPrimitiveComponent* Component, const FLinearColor& Color);

	/** Efect de particule (Cascade) din pachetul VFX al proiectului. */
	static void SpawnEffect(UWorld* World, const TCHAR* ParticlePath, const FVector& Location, float Scale = 1.f);

	/** Sunet existent din proiect, redat in lume. */
	static void PlaySound(UWorld* World, const TCHAR* SoundPath, const FVector& Location, float Volume = 1.f);

	/** True daca actorul este personajul jucatorului local. */
	static bool IsPlayer(const AActor* Actor);
};

/** Cai catre asset-urile existente folosite de sistemele echipei (toate exista deja in proiect). */
namespace CowboyAssets
{
	// Forme de baza din engine
	inline constexpr const TCHAR* Cube = TEXT("/Engine/BasicShapes/Cube.Cube");
	inline constexpr const TCHAR* Cylinder = TEXT("/Engine/BasicShapes/Cylinder.Cylinder");
	inline constexpr const TCHAR* Sphere = TEXT("/Engine/BasicShapes/Sphere.Sphere");
	inline constexpr const TCHAR* Cone = TEXT("/Engine/BasicShapes/Cone.Cone");

	// Personaj NPC (acelasi model ca inamicii existenti)
	inline constexpr const TCHAR* VillagerMesh = TEXT("/Game/Characters/Villager/SKM_Villager.SKM_Villager");
	inline constexpr const TCHAR* VillagerAnim = TEXT("/Game/Characters/Villager/Animations/ABP_Villager.ABP_Villager_C");
	inline constexpr const TCHAR* VillagerAttack = TEXT("/Game/Characters/Villager/Animations/Attack/A_Attack_Montage.A_Attack_Montage");

	// Arme
	inline constexpr const TCHAR* Bow = TEXT("/Game/LP_RPGWeapons_JC/Models/SM_Bow_01.SM_Bow_01");
	inline constexpr const TCHAR* Arrow = TEXT("/Game/LP_RPGWeapons_JC/Models/SM_Arrow_01.SM_Arrow_01");
	inline constexpr const TCHAR* Axe = TEXT("/Game/LP_RPGWeapons_JC/Models/SM_Ax_01.SM_Ax_01");
	inline constexpr const TCHAR* Hammer = TEXT("/Game/LP_RPGWeapons_JC/Models/SM_Hammer_01.SM_Hammer_01");
	inline constexpr const TCHAR* Shield = TEXT("/Game/LP_RPGWeapons_JC/Models/SM_Shield_01.SM_Shield_01");
	inline constexpr const TCHAR* Dagger = TEXT("/Game/LP_RPGWeapons_JC/Models/SM_Dagger_01.SM_Dagger_01");

	// Decor western
	inline constexpr const TCHAR* Barrel = TEXT("/Game/Nimikko_WesternTown/Assets/Furniture/SM_Barrel_01.SM_Barrel_01");
	inline constexpr const TCHAR* Table = TEXT("/Game/Nimikko_WesternTown/Assets/Furniture/SM_Bartable_Round_Small.SM_Bartable_Round_Small");
	inline constexpr const TCHAR* Desk = TEXT("/Game/Nimikko_WesternTown/Assets/Furniture/SM_Desk_01.SM_Desk_01");
	inline constexpr const TCHAR* Crate = TEXT("/Game/Nimikko_WesternTown/Assets/Props/SM_Crate_01.SM_Crate_01");
	inline constexpr const TCHAR* Crate2 = TEXT("/Game/Nimikko_WesternTown/Assets/Props/SM_Crate_02.SM_Crate_02");
	inline constexpr const TCHAR* Box = TEXT("/Game/Nimikko_WesternTown/Assets/Props/SM_Box_01.SM_Box_01");
	inline constexpr const TCHAR* Bag = TEXT("/Game/Nimikko_WesternTown/Assets/Props/SM_Bag_01.SM_Bag_01");
	inline constexpr const TCHAR* Bottle = TEXT("/Game/Nimikko_WesternTown/Assets/Props/SM_Bottle_02.SM_Bottle_02");
	inline constexpr const TCHAR* MedicineBottle = TEXT("/Game/Nimikko_WesternTown/Assets/Props/SM_MedicineBottle_01.SM_MedicineBottle_01");
	inline constexpr const TCHAR* Can = TEXT("/Game/Nimikko_WesternTown/Assets/Props/SM_Can_01.SM_Can_01");
	inline constexpr const TCHAR* Lantern = TEXT("/Game/Nimikko_WesternTown/Assets/Props/SM_Lantern_01.SM_Lantern_01");
	inline constexpr const TCHAR* CashRegister = TEXT("/Game/Nimikko_WesternTown/Assets/Props/SM_CashRegister_01.SM_CashRegister_01");
	inline constexpr const TCHAR* WagonWheel = TEXT("/Game/Nimikko_WesternTown/Assets/Props/SM_WagonWheel_01.SM_WagonWheel_01");

	// Particule (Cascade)
	inline constexpr const TCHAR* FxExplosion = TEXT("/Game/Realistic_Starter_VFX_Pack_Vol2/Particles/Explosion/P_Explosion_Big_A.P_Explosion_Big_A");
	inline constexpr const TCHAR* FxMolotov = TEXT("/Game/Realistic_Starter_VFX_Pack_Vol2/Particles/Explosion/P_Molotov.P_Molotov");
	inline constexpr const TCHAR* FxFireSmall = TEXT("/Game/Realistic_Starter_VFX_Pack_Vol2/Particles/Fire/P_Fire_Small.P_Fire_Small");
	inline constexpr const TCHAR* FxFireWall = TEXT("/Game/Realistic_Starter_VFX_Pack_Vol2/Particles/Fire/P_Fire_Wall.P_Fire_Wall");
	inline constexpr const TCHAR* FxHitWood = TEXT("/Game/Realistic_Starter_VFX_Pack_Vol2/Particles/Hit/P_Wood.P_Wood");
	inline constexpr const TCHAR* FxHitDefault = TEXT("/Game/Realistic_Starter_VFX_Pack_Vol2/Particles/Hit/P_Default.P_Default");
	inline constexpr const TCHAR* FxBlood = TEXT("/Game/Realistic_Starter_VFX_Pack_Vol2/Particles/Blood/P_Blood_Splat_Cone.P_Blood_Splat_Cone");
	inline constexpr const TCHAR* FxSmoke = TEXT("/Game/Realistic_Starter_VFX_Pack_Vol2/Particles/Smoke/P_Smoke_A.P_Smoke_A");
	inline constexpr const TCHAR* FxSparks = TEXT("/Game/Realistic_Starter_VFX_Pack_Vol2/Particles/Sparks/P_Sparks_A.P_Sparks_A");

	// Sunete (folderul "Àudio" are diacritica, scrisa aici ca À)
	inline constexpr const TCHAR* SoundHit = TEXT("/Game/Àudio/MS_AxeHit.MS_AxeHit");
	inline constexpr const TCHAR* SoundWhoosh = TEXT("/Game/Àudio/MS_AxeWhoosh.MS_AxeWhoosh");
	inline constexpr const TCHAR* SoundDash = TEXT("/Game/Àudio/MS_Dash.MS_Dash");

	// Blueprint-uri existente
	inline constexpr const TCHAR* CoinClass = TEXT("/Game/Blueprints/BD_Coin.BD_Coin_C");
	inline constexpr const TCHAR* EnemyClassName = TEXT("BP_EnemyAI_C");
	inline constexpr const TCHAR* VictoryWidget = TEXT("/Game/UI/WB_Victory.WB_Victory_C");
	inline constexpr const TCHAR* MainMenuMap = TEXT("/Game/Meniu/Main_Menu_Level");
}
