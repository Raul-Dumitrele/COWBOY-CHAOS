// CowboyChaos - regulile de build ale modulului principal.
//
// Structura folderelor (fiecare sistem in subfolderul lui):
//   Public/<Sistem>/  -> headere (.h)
//   Private/<Sistem>/ -> implementari (.cpp)
//   Core/ este comun intregii echipe; restul folderelor apartin cate unui membru.
// UnrealBuildTool adauga automat Public/ si Private/ la include paths,
// deci includem cu cale relativa, de exemplu "Core/CowboyFeature.h".

using UnrealBuildTool;

public class CowboyChaos : ModuleRules
{
	public CowboyChaos(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",    // input creat din cod (actiuni + contexte)
			"AIModule",         // AI controllere (patrule, boss)
			"NavigationSystem", // MoveTo pe NavMesh
			"GameplayTasks",    // task-urile AI de miscare
			"UMG",              // widget-uri construite din C++
			"Slate",
			"SlateCore"
		});
	}
}
