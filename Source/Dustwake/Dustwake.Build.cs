using UnrealBuildTool;
public class Dustwake : ModuleRules {
    public Dustwake(ReadOnlyTargetRules target) : base(target) {
        bUseUnity = false;
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "RenderCore", "RHI", "Voice", "NetCore", "AudioMixer", "Niagara", "SlateCore", "GeometryCore", "GeometryFramework" });
        if (target.bBuildEditor) PrivateDependencyModuleNames.AddRange(new string[] { "MeshDescription", "StaticMeshDescription", "AssetRegistry", "UnrealEd" });  // WorldKit builds meshes in the editor
    }
}

