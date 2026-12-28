using UnrealBuildTool;
public class Dustwake : ModuleRules {
    public Dustwake(ReadOnlyTargetRules target) : base(target) {
        bUseUnity = false;
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "ApplicationCore", "RenderCore", "RHI", "Voice", "NetCore", "AudioMixer", "Niagara", "SlateCore", "GeometryCore", "GeometryFramework", "MeshDescription", "StaticMeshDescription" });  // the last two: Kitbag puts meshes together when the game starts
        if (target.bBuildEditor) PrivateDependencyModuleNames.AddRange(new string[] { "AssetRegistry", "UnrealEd" });  // WorldKit builds meshes in the editor
    }
}

