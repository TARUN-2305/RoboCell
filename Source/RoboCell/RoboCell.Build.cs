using UnrealBuildTool;

public class RoboCell : ModuleRules
{
    public RoboCell(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "RoboCellCore", "EnhancedInput", "InputCore", "ProceduralMeshComponent" });
    }
}
