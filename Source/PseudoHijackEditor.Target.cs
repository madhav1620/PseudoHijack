using UnrealBuildTool;

public class PseudoHijackEditorTarget : TargetRules
{
    public PseudoHijackEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("PseudoHijack");
    }
}
