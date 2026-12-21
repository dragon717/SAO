using UnrealBuildTool;

public class Aincrad : ModuleRules
{
    public Aincrad(ReadOnlyTargetRules Target) : base(Target)
    {
        // Spatial sources use independent anonymous namespaces and plain C++.
        bUseUnity = false;
        PCHUsage = PCHUsageMode.NoPCHs;
        PublicDefinitions.Add("AINCRAD_VISIONOS=" + (Target.Platform.ToString() == "VisionOS" ? "1" : "0"));
        bEnableObjCAutomaticReferenceCounting = true;
        PrivateIncludePaths.Add(ModuleDirectory);
        if (Target.Platform.ToString() == "VisionOS" || Target.Platform == UnrealTargetPlatform.Mac)
            PrivateDependencyModuleNames.Add("AincradOptics");
        PrivateDependencyModuleNames.AddRange(new[] { "ApplicationCore", "RenderCore", "RHI" });
        PublicFrameworks.AddRange(new[] { "Foundation", "CoreText", "CoreGraphics" });
        if (Target.Platform.ToString() == "VisionOS")
        {
            string Native = System.IO.Path.GetFullPath(System.IO.Path.Combine(ModuleDirectory, "../../Native/SpatialInput"));
            PrivateIncludePaths.Add(Native);

            PublicAdditionalLibraries.Add(System.IO.Path.Combine(Native, "libXRInput.a"));
            PublicFrameworks.AddRange(new[] { "ARKit", "CompositorServices", "GameController", "SwiftUI", "Speech", "AVFoundation", "AVFAudio" });
        }
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine" });
        PrivateDependencyModuleNames.AddRange(new[] { "InputCore", "XRBase", "HeadMountedDisplay", "ProceduralMeshComponent" });
    }
}
