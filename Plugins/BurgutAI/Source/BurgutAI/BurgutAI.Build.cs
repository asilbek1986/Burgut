using UnrealBuildTool;

public class BurgutAI : ModuleRules
{
	public BurgutAI(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicIncludePaths.AddRange(new string[] {
			ModuleDirectory,
			ModuleDirectory + "/Core",
			ModuleDirectory + "/Agent",
			ModuleDirectory + "/Brain",
			ModuleDirectory + "/Movement",
			ModuleDirectory + "/Combat",
			ModuleDirectory + "/Perception",
			ModuleDirectory + "/Animation",
			ModuleDirectory + "/Dialogue",
			ModuleDirectory + "/Memory",
			ModuleDirectory + "/Emotion",
			ModuleDirectory + "/Learning",
			ModuleDirectory + "/Teamwork"
		});

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core", "CoreUObject", "Engine",
			"AIModule", "GameplayTasks", "NavigationSystem"
		});
	}
}
