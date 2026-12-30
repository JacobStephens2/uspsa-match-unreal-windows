using UnrealBuildTool;

public class UspsaShooter : ModuleRules
{
	public UspsaShooter(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Sources are organized in subfolders (Player/, Weapons/, Targets/, ...)
		// directly under the module root with no Public/Private split, so add the
		// module directory to the include paths so folder-relative includes like
		// "Targets/PaperTarget.h" resolve under UE 5.8's BuildSettingsVersion.Latest.
		PublicIncludePaths.Add(ModuleDirectory);

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"AIModule",
			"NavigationSystem"
		});

		PrivateDependencyModuleNames.Add("SlateCore"); // fonts for the HUD
	}
}
