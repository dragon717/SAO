using UnrealBuildTool;

public class Aincrad : ModuleRules
{
    public Aincrad(ReadOnlyTargetRules Target) : base(Target)
    {
        // Spatial sources use independent anonymous namespaces and plain C++.
        bUseUnity = false;
        PCHUsage = PCHUsageMode.NoPCHs;
        PublicDefinitions.Add("AINCRAD_VISIONOS=" + (Target.Platform.ToString() == "VisionOS" ? "1" : "0"));
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine" });
        PrivateDependencyModuleNames.AddRange(new[] { "InputCore", "XRBase", "HeadMountedDisplay", "ProceduralMeshComponent" });
    }
}
