using UnrealBuildTool;
public class Forge : ModuleRules {
 public Forge(ReadOnlyTargetRules Target) : base(Target) {
 PCHUsage=PCHUsageMode.UseExplicitOrSharedPCHs;
 PublicDependencyModuleNames.AddRange(new[]{"Core","CoreUObject","Engine","RenderCore","RHI"});
 }}
