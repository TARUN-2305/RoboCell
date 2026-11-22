using UnrealBuildTool;

public class RoboCellCore : ModuleRules
{
    public RoboCellCore(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateDependencyModuleNames.AddRange(new string[] { "Core", "Json" });
    }
}

