using UnrealBuildTool;

public class KnightFling : ModuleRules
{
	public KnightFling(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Lets every file include by folder, e.g. "Knight/FlingKnight.h".
		PublicIncludePaths.Add(ModuleDirectory);

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"DeveloperSettings",
			"PhysicsCore",
			"UMG",
			"Slate",
			"SlateCore"
		});
	}
}
