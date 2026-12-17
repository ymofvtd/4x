using UnrealBuildTool;

public class SteppeImport : ModuleRules
{
    public SteppeImport(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateDependencyModuleNames.AddRange(new[] {
            "Core", "CoreUObject", "Engine", "UnrealEd", "MeshDescription",
            "StaticMeshDescription", "AssetRegistry", "RenderCore", "RHI", "Nanosvg", "ImageCore"
        });
    }
}
