using UnrealBuildTool;
public class NeonRacingTarget : TargetRules {
 public NeonRacingTarget(TargetInfo Target) : base(Target) {
 Type = TargetType.Game; DefaultBuildSettings = BuildSettingsVersion.Latest;
 ExtraModuleNames.Add("NeonRacing"); }
}