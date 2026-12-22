#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"
#if PLATFORM_WINDOWS && !WITH_EDITOR
#include "Misc/DelayedAutoRegister.h"
#include "Misc/ConfigCacheIni.h"
#include "HAL/PlatformOutputDevices.h"
#include "HAL/IConsoleManager.h"
// UE 5.8's CSV profiler can report a failed preference write before the normal log sink exists.
// Supply the engine's standard console feedback object early so a read-only profile can start.
static FDelayedAutoRegisterHelper DustwakeEarlyFeedback(EDelayedRegisterRunPhase::StartOfEnginePreInit,[](){
    if(!GWarn)GWarn=FPlatformOutputDevices::GetFeedbackContext();
});
// Older cooked profiles had only one callback queued. Use at least five blocks to absorb brief load spikes.
static FDelayedAutoRegisterHelper DustwakeAudioQueue(EDelayedRegisterRunPhase::IniSystemReady,[](){
    // The Wren submix handles most game voices in one generator. Avoid waiting
    // for general task workers on every render block while streaming the district.
    if (auto* Parallel = IConsoleManager::Get().FindConsoleVariable(TEXT("au.DisableParallelSourceProcessing")))
        Parallel->Set(1, ECVF_SetByProjectSetting);
    constexpr auto Windows=TEXT("/Script/WindowsTargetPlatform.WindowsTargetSettings");
    if(GConfig&&!GEngineIni.IsEmpty()){
        int32 Count=0;
        if(!GConfig->GetInt(Windows,TEXT("AudioNumBuffersToEnqueue"),Count,GEngineIni)||Count<5)
            GConfig->SetInt(Windows,TEXT("AudioNumBuffersToEnqueue"),5,GEngineIni);
    }
});
#endif
IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl, Dustwake, "Dustwake");
