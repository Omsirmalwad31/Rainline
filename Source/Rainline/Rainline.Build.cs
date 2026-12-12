using UnrealBuildTool;
public class Rainline : ModuleRules
{
    public Rainline(ReadOnlyTargetRules Target) : base(Target)
    {
        PrivateDependencyModuleNames.Add("PhysicsCore");
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new [] { "Core", "CoreUObject", "Engine", "InputCore", "ProceduralMeshComponent" });
    }
}
