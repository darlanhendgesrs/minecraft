using UnrealBuildTool;

public class EstratosTarget : TargetRules
{
    public EstratosTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        ExtraModuleNames.Add("Estratos");
    }
}
