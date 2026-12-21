using UnrealBuildTool;
public class AincradOptics : ModuleRules
{
    public AincradOptics(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.NoPCHs;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "Engine" });
        PrivateDependencyModuleNames.AddRange(new[] { "CoreUObject", "Renderer", "RHI", "RenderCore" });
    }
}
