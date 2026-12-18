using UnrealBuildTool;

public class MultiplayerBaseTarget : TargetRules
{
	public MultiplayerBaseTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V8;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
		ExtraModuleNames.Add("MultiplayerBase");
	}
}
