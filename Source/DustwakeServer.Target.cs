using UnrealBuildTool;
// The server without a screen. Only an engine built from source can compile it: the one from the launcher says "Server targets are not currently supported".
public class DustwakeServerTarget : TargetRules {
    public DustwakeServerTarget(TargetInfo target) : base(target) {
        Type = TargetType.Server;
        DefaultBuildSettings = BuildSettingsVersion.V7;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
        ExtraModuleNames.Add("Dustwake");
    }
}
