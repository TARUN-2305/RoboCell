using UnrealBuildTool;

public class RoboCell : ModuleRules
{
    public RoboCell(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        // Each .cpp keeps file-local helpers in anonymous namespaces (Cube, Turn, InY...). Unity builds paste files
        // together, and adaptive unity only does so once files are committed, so the clash showed after a commit.
        bUseUnity = false;
        PrivateDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "RoboCellCore", "EnhancedInput", "Niagara", "Json", "Slate", "SlateCore", "UMG", "RHI", "MeshDescription", "StaticMeshDescription", "MeshConversion", "InputCore", "NavigationSystem", "RenderCore", "ProceduralMeshComponent" });
    }
}
