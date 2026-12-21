using UnrealBuildTool;

public class PseudoHijack : ModuleRules
{
    public PseudoHijack(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateDependencyModuleNames.AddRange(new[]
        {
            "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput",
            "GameplayTags", "CommonUI", "UMG", "Inkpot", "InkPlusPlus",
            "LevelSequence", "MovieScene", "MovieSceneTracks"
        });
    }
}
