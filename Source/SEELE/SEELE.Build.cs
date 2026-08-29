// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class SEELE : ModuleRules
{
	public SEELE(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"AIModule",
			"StateTreeModule",
			"GameplayStateTreeModule",
            "GameplayTags",
            "UMG",
			"Slate",
            "NetCore"
        });

		PrivateDependencyModuleNames.AddRange(new string[] { });

		PublicIncludePaths.AddRange(new string[] {
			"SEELE",
			"SEELE/Variant_Horror",
			"SEELE/Variant_Horror/UI",
			"SEELE/Variant_Shooter",
			"SEELE/Variant_Shooter/AI",
			"SEELE/Variant_Shooter/UI",
			"SEELE/Variant_Shooter/Weapons"
		});

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
