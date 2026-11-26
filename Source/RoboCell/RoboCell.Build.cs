using UnrealBuildTool;

public class RoboCell : ModuleRules
{
    public RoboCell(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "RoboCellCore", "EnhancedInput", "Niagara", "Json", "Slate", "SlateCore", "UMG", "RHI", "MeshDescription", "StaticMeshDescription", "MeshConversion", "InputCore", "NavigationSystem", "RenderCore", "ProceduralMeshComponent" });
    }
}
