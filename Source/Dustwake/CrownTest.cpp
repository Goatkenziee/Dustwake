#include "ChoirMix.h"
#include "Walk.h"
#include "WrenTrack.h"
#include "Airwave.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"
#include "AudioMixerBlueprintLibrary.h"
void ARelayPilot::CrownTest(ARunner* R,float D){
#if !UE_BUILD_SHIPPING
    const bool Run=FParse::Param(FCommandLine::Get(),TEXT("CrownMove")),Film=FParse::Param(FCommandLine::Get(),TEXT("CrownFilm"));
    static int32 Frame=0;
    static TArray<double> Times;
    static double Previous=0;
    if(!Film&&DemoElapsed>1.35f){
        const double T=FPlatformTime::Seconds();
        if(Previous>0)Times.Add(1000.*(T-Previous));
        Previous=T;
    }
    static double EndCapture=-1;
    const bool Record=Film&&FParse::Param(FCommandLine::Get(),TEXT("FieldFilm"));
    if(EndCapture>=0){
        if(DemoElapsed-EndCapture>1.2)FPlatformMisc::RequestExit(false);
        return;
    }
    static float DownAt=0;
    static bool Sparks=false,Jet=false,Flare=false,Star=false,Lock=false;
    auto Key=[this](FKey K,bool On){InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),K,On?IE_Pressed:IE_Released,On?1.f:0.f,false,FPlatformTime::Cycles64()));};
    auto View=[&](const TCHAR* Name){
        UE_LOG(LogTemp,Display,TEXT("CROWN %s time=%.2f pos=%s v=%.1f skid=%.2f roll=%.2f head=%s hip=%s hp=%d mag=%d"),Name,DemoElapsed,*R->GetActorLocation().ToCompactString(),R->GetVelocity().Size2D(),R->Skid,R->Tumble,*(R->GetMesh()->GetSocketLocation(TEXT("head"))-R->GetActorLocation()).ToCompactString(),*(R->GetMesh()->GetSocketLocation(TEXT("pelvis"))-R->GetActorLocation()).ToCompactString(),R->Hp,R->Magazine);
        if(!Film&&!FParse::Param(FCommandLine::Get(),TEXT("MeasureRaid")))FScreenshotRequest::RequestScreenshot(FString(Name),false,false);
    };
#include "DistrictLine.inl"
    if(DemoElapsed*10.f>=float(DemoStep+1)){
        ++DemoStep;
        if(DemoStep==1){
            Profile->First=false;
            if(Record){
                Profile->GunTone=1;Profile->BootTone=1;Profile->SignalTone=2;
                Profile->Music=0;if(Music)Music->Stop();
            }
        }
        if(DemoStep==4)View(TEXT("Dock7"));
        if(DemoStep==6){if(Run)Pick(0);else Key(EKeys::H,true);}
        if(DemoStep==7&&!Run)Key(EKeys::H,false);
        if(FParse::Param(FCommandLine::Get(),TEXT("SigTest"))){
            if(DemoStep==8||DemoStep==9)Key(EKeys::V,DemoStep==8);
            if(DemoStep==11||DemoStep==12)Key(EKeys::J,DemoStep==11);
            if(DemoStep==23)View(TEXT("Timmy9"));
            if(DemoStep==124)View(TEXT("Flame9"));
            if(DemoStep==90)View(TEXT("Animal9"));
        }
        if(Run)switch(DemoStep){
            case 10: Key(EKeys::LeftShift,true);Key(EKeys::W,true);break;
            case 20: View(TEXT("Sprint7"));break;
            case 22: Key(EKeys::C,true);break;
            case 26: View(TEXT("Slide7"));break;
            case 28: Key(EKeys::C,false);break;
            case 34: View(TEXT("After7"));break;
            case 37: Key(EKeys::Gamepad_FaceButton_Right,true);break;
            case 38: Key(EKeys::Gamepad_FaceButton_Right,false);break;
            case 39: View(TEXT("Dive7"));break;
            case 41: View(TEXT("Roll7"));break;
            case 43: View(TEXT("Land7"));break;
            case 45: View(TEXT("Rise7"));break;
            case 48: Key(EKeys::LeftShift,false);Key(EKeys::W,false);Key(EKeys::D,true);break;
            case 53: View(TEXT("Side7"));break;
            case 56: Key(EKeys::D,false);break;
            case 61: View(TEXT("End7"));break;
            default:break;
        }else{
            if(DemoStep==16)View(TEXT("Hunt7"));
            if(DemoStep==29)Key(EKeys::RightMouseButton,true);
            if(DemoStep==36){Key(EKeys::D,true);Key(EKeys::LeftAlt,true);}
            if(DemoStep==38)Key(EKeys::LeftAlt,false);
            if(DemoStep==48)Key(EKeys::D,false);
            if(DemoStep==77)Key(EKeys::A,true);
            if(DemoStep==105)Key(EKeys::A,false);
            if(DemoStep==117)Key(EKeys::D,true);
            if(DemoStep==141)Key(EKeys::D,false);
            if(DemoStep==64)View(TEXT("Burst7"));
            if(DemoStep==52)Key(EKeys::LeftMouseButton,true);
            if(DemoStep%10==0&&TestBoss.IsValid()){
                auto* B=TestBoss.Get();
                UE_LOG(LogTemp,Display,TEXT("CROWN boss %.1f hull=%.0f charge=%.2f flame=%.2f hp=%d kills=%d mag=%d"),DemoElapsed,B->Hull,B->Charge,B->Plume,R->Hp,R->Kills,R->Magazine);
            }
        }
    }
    if(!Run&&R->Active){
        if(!TestBoss.IsValid())for(TActorIterator<ASentry> It(GetWorld());It;++It)if(It->Grade==3){TestBoss=*It;break;}
        if(auto* B=TestBoss.Get()){
            SetControlRotation((B->Heart()-R->Feel.ShotEye).Rotation());
            if(B->Charge>.15&&!Lock){Lock=true;View(TEXT("Charge7"));}
            if(B->Plume>.2&&B->Plume<.96&&!Jet){Jet=true;View(TEXT("Fire7"));}
            if(B->Hull<1050&&!Sparks){Sparks=true;View(TEXT("Sparks7"));}
            if(DemoElapsed>5.4&&R->Magazine==0&&R->Reload<=0)R->Act(4);
        }
        for(TActorIterator<ADistrict> It(GetWorld());It;++It)for(auto& F:It->Flights)if(F.Royal){
            if(DownAt==0){DownAt=DemoElapsed;Key(EKeys::LeftMouseButton,false);Key(EKeys::RightMouseButton,false);View(TEXT("Kill7"));}
            float A=FMath::Clamp(F.Time/1.92f,0.f,1.f);
            SetControlRotation((F.Origin+FVector(0,0,3730*(2*A-A*A))-R->ViewOrigin()).Rotation());
            if(F.Time>.45f&&!Flare){Flare=true;View(TEXT("Green7"));}
            if(F.Time>2.18f&&!Star){Star=true;View(TEXT("Star7"));}
        }
    }
    if(Record&&DemoElapsed>.85f&&!Frame)UAudioMixerBlueprintLibrary::StartRecordingOutput(this,25.f);
    if(Film&&DemoElapsed>.85f)FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("%s_%06d"),Run?TEXT("Motion"):TEXT("Battle"),++Frame),false,false);
    if(DemoElapsed>(Run?6.3f:22.f)||(DownAt>0&&DemoElapsed>DownAt+2.94f)){
        if(Times.Num()){
            Times.Sort();
            double Total=0;for(double Msec:Times)Total+=Msec;
            UE_LOG(LogTemp,Display,TEXT("FIELD TEST samples=%d fps=%.2f p95ms=%.2f worst=%.2f"),Times.Num(),1000.*Times.Num()/Total,Times[Times.Num()*95/100],Times.Last());
        }
        UE_LOG(LogTemp,Display,TEXT("CROWN complete jet=%d hit=%d kill=%d green=%d star=%d hp=%d frames=%d"),Jet,Sparks,R->Kills,Flare,Star,R->Hp,Frame);
        if(Record){
            EndCapture=DemoElapsed;
            UAudioMixerBlueprintLibrary::StopRecordingOutput(this,EAudioRecordingExportType::WavFile,Run?TEXT("Motion8"):TEXT("Battle8"),TEXT(""));
        }else FPlatformMisc::RequestExit(false);
    }
#endif
}

