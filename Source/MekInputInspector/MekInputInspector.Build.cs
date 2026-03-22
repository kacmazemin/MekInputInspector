using UnrealBuildTool;

public class MekInputInspector : ModuleRules
{
	public MekInputInspector(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(
			new string[]
			{
				"Core",
				"DeveloperSettings",
				"SlateIM",
				"Engine",
				"InputCore",
				"EnhancedInput",
			}
		);

		PrivateDependencyModuleNames.AddRange(
			new string[]
			{
				"CoreUObject",
				"Engine",
				"Slate",
				"SlateCore",
			}
		);

		if (Target.bBuildEditor)
		{
			PublicDependencyModuleNames.Add("ToolMenus");
			PublicDependencyModuleNames.Add("UnrealEd");
		}

		bool bEnableDebugger =
			Target.bCompileAgainstEngine &&
			Target.Configuration != UnrealTargetConfiguration.Shipping;

		PublicDefinitions.Add("WITH_MEK_INPUTINSPECTOR=" + (bEnableDebugger ? "1" : "0"));
	}
}
