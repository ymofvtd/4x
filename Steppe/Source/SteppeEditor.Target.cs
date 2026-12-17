using UnrealBuildTool;

public class SteppeEditorTarget : TargetRules
{
    public SteppeEditorTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V8;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
        ExtraModuleNames.Add("Steppe");
        ExtraModuleNames.Add("SteppeImport");
    }
}
