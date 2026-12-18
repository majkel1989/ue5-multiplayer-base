using UnrealBuildTool;

public class MultiplayerBaseEditorTarget : TargetRules
{
	public MultiplayerBaseEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V8;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
		ExtraModuleNames.Add("MultiplayerBase");
	}
}
