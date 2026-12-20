using UnrealBuildTool;

public class AincradTarget : TargetRules
{
    public AincradTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        ExtraModuleNames.Add("Aincrad");
    }
}
