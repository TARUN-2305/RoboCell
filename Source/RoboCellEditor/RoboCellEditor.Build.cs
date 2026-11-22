using UnrealBuildTool;

public class RoboCellEditor : ModuleRules
{
    public RoboCellEditor(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "UnrealEd", "RoboCell" });
    }
}
