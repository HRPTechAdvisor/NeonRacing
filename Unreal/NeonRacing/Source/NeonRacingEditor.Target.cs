using UnrealBuildTool;
public class NeonRacingEditorTarget : TargetRules {
 public NeonRacingEditorTarget(TargetInfo Target) : base(Target) {
 Type = TargetType.Editor; DefaultBuildSettings = BuildSettingsVersion.Latest;
 ExtraModuleNames.Add("NeonRacing"); }
}