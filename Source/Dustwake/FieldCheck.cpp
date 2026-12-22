#include "ChoirMix.h"
#include "WrenTrack.h"
#include "AudioMixerBlueprintLibrary.h"
#include "UnrealClient.h"
#include "InputKeyEventArgs.h"
void ARelayPilot::AudioCheck(ARunner* R){
#if !UE_BUILD_SHIPPING
    if(DemoElapsed*10.f<float(DemoStep+1))return;
    ++DemoStep;
    auto Key=[this](FKey K,bool On){InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),K,On?IE_Pressed:IE_Released,On?1.f:0.f,false,FPlatformTime::Cycles64()));};
    auto Frame=[](const TCHAR* N){FScreenshotRequest::RequestScreenshot(FString(N),false,false);};
    if(DemoStep==1){Profile->Music=0;Profile->First=false;}
    if(FParse::Param(FCommandLine::Get(),TEXT("BenchTest"))){
        if(DemoStep==2){Profile->Mix=0;if(Music)Music->Stop();}
        if(DemoStep==6||DemoStep==7)Key(EKeys::L,DemoStep==6);
        if(DemoStep==10)UAudioMixerBlueprintLibrary::StartRecordingOutput(this,20.f);
        if(DemoStep==12||DemoStep==47||DemoStep==82)Pick(40+(DemoStep-12)/35);
        if(DemoStep==117||DemoStep==118){Profile->GunTone=1;Key(EKeys::J,DemoStep==117);}
        if(DemoStep==124)Frame(TEXT("TryAnimal"));
        if(DemoStep==153){
            UE_LOG(LogTemp,Display,TEXT("SHIFT auditions page=%d bench=%d queued=%d played=%d"),Screen,Bench,CloseTrack?CloseTrack->QueuedCount():0,CloseTrack?CloseTrack->PlayedCount():0);
            UAudioMixerBlueprintLibrary::StopRecordingOutput(this,EAudioRecordingExportType::WavFile,TEXT("Studio9"),TEXT(""));
        }
        if(DemoStep==169)FPlatformMisc::RequestExit(false);
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("CheckSwap"))){
        if(DemoStep==5){Profile->First=true;Pick(0);}
        if(DemoStep==14||DemoStep==15)Key(EKeys::Five,DemoStep==14);
        if(DemoStep==24){Frame(TEXT("Backup9"));UE_LOG(LogTemp,Display,TEXT("SHIFT wren=%d"),!R->Signature&&R->Tool==3);}
        if(DemoStep==26||DemoStep==27)Key(EKeys::One,DemoStep==26);
        if(DemoStep==36||DemoStep==37)Key(EKeys::J,DemoStep==36);
        if(DemoStep==41||DemoStep==55)Key(EKeys::I,DemoStep==41);
        if(DemoStep==52)Frame(TEXT("Inspect9"));
        if(DemoStep==64){Frame(TEXT("Back9"));UE_LOG(LogTemp,Display,TEXT("SHIFT swapped=%d flux=%d"),R->Timmy(),R->RelayDrive);}
        if(DemoStep==71)FPlatformMisc::RequestExit(false);
        return;
    }
    const bool Street=FParse::Param(FCommandLine::Get(),TEXT("FieldMove"));
    if(FParse::Param(FCommandLine::Get(),TEXT("FieldWalk"))){
        auto Place=[&](FVector XYZ){
            R->GetCharacterMovement()->StopMovementImmediately();
            R->SetActorLocation(XYZ,false,nullptr,ETeleportType::TeleportPhysics);
            SetControlRotation(FRotator(-6,0,0));
        };
        switch(DemoStep){
        case 5: Pick(0); break;
        case 10: Key(EKeys::W,true);Key(EKeys::LeftShift,true);Key(EKeys::C,true);break;
        case 11: Key(EKeys::C,false);break;
        case 15: UE_LOG(LogTemp,Display,TEXT("FIELD early skid=%.2f"),R->Skid);break;
        case 20: Key(EKeys::W,false);Key(EKeys::LeftShift,false);break;
        case 21: Key(EKeys::F5,true);Key(EKeys::F6,true);Key(EKeys::F7,true);break;
        case 22: Key(EKeys::F5,false);Key(EKeys::F6,false);Key(EKeys::F7,false);break;
        case 24: Place({-8210,0,102}); Key(EKeys::W,true);break;
        case 26: Frame(TEXT("Crossing8"));Key(EKeys::LeftMouseButton,true);break;
        case 28: Key(EKeys::LeftMouseButton,false);break;
        case 30: Key(EKeys::R,true);break;
        case 31: Key(EKeys::R,false);break;
        case 36: Frame(TEXT("Metal8"));break;
        case 39: UE_LOG(LogTemp,Display,TEXT("FIELD runreload %.2f speed=%.2f clip=%d kit=%d/%d/%d"),R->Reload,R->GetVelocity().Size2D(),R->Playing,Profile->GunTone,Profile->BootTone,Profile->SignalTone);break;
        case 50: Place({-8380,-2530,98});break;
        case 69: Frame(TEXT("Hall8"));break;
        case 77: Place({-3200,9300,98});break;
        case 85: Frame(TEXT("Lift8"));break;
        case 105: Key(EKeys::W,false);break;
        case 112: FPlatformMisc::RequestExit(false);break;
        default:break;
        }
        return;
    }
    if(Street){
        if(DemoStep==5)Pick(0);
        if(DemoStep==9)UAudioMixerBlueprintLibrary::StartRecordingOutput(this,16.f);
        if(DemoStep==13)Frame(TEXT("Road8"));
        if(DemoStep==14){Key(EKeys::W,true);Key(EKeys::Z,true);}
        if(DemoStep==15)Key(EKeys::Z,false);
        if(DemoStep==25)Key(EKeys::LeftShift,true);
        if(DemoStep==29)Frame(TEXT("Run8"));
        if(DemoStep==35)Key(EKeys::C,true);
        if(DemoStep==39)Frame(TEXT("Skid8"));
        if(DemoStep==41)Key(EKeys::C,false);
        if(DemoStep==51)Key(EKeys::LeftAlt,true);
        if(DemoStep==52)Key(EKeys::LeftAlt,false);
        if(DemoStep==55)Frame(TEXT("Roll8"));
        if(DemoStep==63){Key(EKeys::W,false);Key(EKeys::LeftShift,false);}
        if(DemoStep==65)Key(EKeys::RightMouseButton,true);
        if(DemoStep==70)Key(EKeys::LeftMouseButton,true);
        if(DemoStep==77)Key(EKeys::LeftMouseButton,false);
        if(DemoStep==83)Key(EKeys::RightMouseButton,false);
        if(DemoStep==89)R->RelayCue(1,R->GetActorLocation());
        if(DemoStep==121)UAudioMixerBlueprintLibrary::StopRecordingOutput(this,EAudioRecordingExportType::WavFile,TEXT("Road8"),TEXT(""));
        if(DemoStep==135)FPlatformMisc::RequestExit(false);
        return;
    }
    if(DemoStep==6)Key(EKeys::L,true);
    if(DemoStep==7)Key(EKeys::L,false);
    if(DemoStep==10)UAudioMixerBlueprintLibrary::StartRecordingOutput(this,36.f);
    const int Cue=DemoStep-15;
    if(Cue>=0&&Cue<315&&Cue%35==0){
        const int Slot=Cue/35;
        Pick(40+Slot);
        UE_LOG(LogTemp,Display,TEXT("FIELD listen item=%d page=%d ready=%d preset=%d/%d/%d"),40+Slot,Screen,CloseTrack&&CloseTrack->HasField(),Profile->GunTone,Profile->BootTone,Profile->SignalTone);
    }
    if(DemoStep==22)Frame(TEXT("Listening8"));
    if(DemoStep==165)Frame(TEXT("Feet8"));
    if(DemoStep==315)Frame(TEXT("Signal8"));
    if(DemoStep==333){
        UAudioMixerBlueprintLibrary::StopRecordingOutput(this,EAudioRecordingExportType::WavFile,TEXT("Auditions"),TEXT(""));
        UE_LOG(LogTemp,Display,TEXT("FIELD end played=%d queued=%d"),CloseTrack?CloseTrack->PlayedCount():-1,CloseTrack?CloseTrack->QueuedCount():-1);
    }
    if(DemoStep==340)Pick(15);
    if(DemoStep==350)Pick(16);
    if(DemoStep==360)Pick(14);
    if(DemoStep==375)FPlatformMisc::RequestExit(false);
#endif
}

