using UnrealBuildTool;

public class KnightFlingTarget : TargetRules
{
	public KnightFlingTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("KnightFling");
	}
}
