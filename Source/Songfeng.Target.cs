using UnrealBuildTool;
public class SongfengTarget : TargetRules
{
    public SongfengTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("Songfeng");
    }
}
