using UnrealBuildTool;

public class PseudoHijackTarget : TargetRules
{
    public PseudoHijackTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("PseudoHijack");
    }
}
