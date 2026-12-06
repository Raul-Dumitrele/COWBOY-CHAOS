// CowboyChaos - target pentru jocul impachetat (Game).

using UnrealBuildTool;
using System.Collections.Generic;

public class CowboyChaosTarget : TargetRules
{
	public CowboyChaosTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V6;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_7;
		ExtraModuleNames.Add("CowboyChaos");
	}
}
