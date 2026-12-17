using System.IO;
using EpicGames.Core;
using Microsoft.Extensions.Logging;
using UnrealBuildTool;

public class Steppe : ModuleRules
{
    public Steppe(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore" });
        PrivateDependencyModuleNames.AddRange(new[] { "SlateCore", "RenderCore", "RHI", "MeshDescription", "StaticMeshDescription" });

        // Generate per target so editor, packaged and Shipping builds all use the same data.
        // Tracking the inputs also invalidates cached UBT makefiles on a balance-only edit.
        string project = Path.GetFullPath(Path.Combine(ModuleDirectory, "../.."));
        string generator = Path.Combine(project, "Tools/GenerateBalance.py");
        ExternalDependencies.Add(generator);
        ExternalDependencies.Add(Path.GetFullPath(Path.Combine(project, "../Steppe.json")));
        ExternalDependencies.Add(Path.Combine(ModuleDirectory, "Buildings.inl"));
        GenerateHeaderFuncs.Add(("SteppeBalance", GenerateBalance));
        void GenerateBalance(ILogger logger, DirectoryReference directory)
        {
            string python = Path.Combine(Python3Versions.Select(target).BinaryDir, "python.exe");
            string output = Path.Combine(directory.FullName, "SteppeBalance.inl");
            string result = Utils.RunLocalProcessAndReturnStdOut(python,
                $"-I \"{generator}\" \"{output}\"", logger, out int status);
            if (status != 0) throw new BuildException("Steppe balance generation failed. {0}", result);
        }
    }
}
