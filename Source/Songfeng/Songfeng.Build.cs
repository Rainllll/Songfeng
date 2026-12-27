using UnrealBuildTool;
public class Songfeng : ModuleRules
{
    public Songfeng(ReadOnlyTargetRules Target) : base(Target)
    {
        bUseUnity = false;
        PrivateIncludePaths.Add(ModuleDirectory);
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new [] {"Core", "CoreUObject", "Engine", "InputCore", "ProceduralMeshComponent", "SlateCore", "Slate", "RenderCore", "RHI", "Json", "AudioExtensions"});
    }
}
