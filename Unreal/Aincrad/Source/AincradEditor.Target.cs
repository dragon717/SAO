using UnrealBuildTool;

public class AincradEditorTarget : TargetRules
{
    public AincradEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        ExtraModuleNames.Add("Aincrad");
    }
}
