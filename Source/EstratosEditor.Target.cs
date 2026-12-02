using UnrealBuildTool;

public class EstratosEditorTarget : TargetRules
{
    public EstratosEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        ExtraModuleNames.Add("Estratos");
    }
}
