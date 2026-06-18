using UnrealBuildTool;
using System.Collections.Generic;

public class UspsaShooterTarget : TargetRules
{
	public UspsaShooterTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("UspsaShooter");
	}
}
