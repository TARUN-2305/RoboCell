using UnrealBuildTool;

public class RoboCellEditorTarget : TargetRules
{
    public RoboCellEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V7;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
        ExtraModuleNames.Add("RoboCell");
    }
}
