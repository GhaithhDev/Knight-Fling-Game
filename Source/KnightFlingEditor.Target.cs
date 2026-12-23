using UnrealBuildTool;

public class KnightFlingEditorTarget : TargetRules
{
	public KnightFlingEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("KnightFling");
	}
}
