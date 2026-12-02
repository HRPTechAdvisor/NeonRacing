using UnrealBuildTool;
public class NeonRacing : ModuleRules {
 public NeonRacing(ReadOnlyTargetRules Target) : base(Target) {
 PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
 PublicDependencyModuleNames.AddRange(new string[] {"Core","CoreUObject","Engine","InputCore"}); }
}