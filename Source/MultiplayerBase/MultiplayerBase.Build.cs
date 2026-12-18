using UnrealBuildTool;

public class MultiplayerBase : ModuleRules
{
	public MultiplayerBase(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// One flat module without Public/Private folders: includes are written from its root.
		PrivateIncludePaths.Add(ModuleDirectory);

		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput" });

		// The start screen (Slate), the host's own address (Sockets), and the start map setting read by a test.
		PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore", "Sockets", "EngineSettings" });

		// The two-player network test runs inside the editor, on the engine's test helpers.
		if (Target.bBuildEditor)
		{
			PrivateDependencyModuleNames.AddRange(new string[] { "CQTest", "NetCore", "UnrealEd" });
		}
	}
}
