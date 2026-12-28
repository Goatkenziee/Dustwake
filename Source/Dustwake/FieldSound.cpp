#include "Yard.h"
#include "Weight.h"
#include "ChoirMix.h"
#include "Earshot.h"
#include "WrenTrack.h"
#include "TimerManager.h"

namespace {
struct FFieldEar{
    UWrenTrack* Track=nullptr;
    URelayProfile* Profile=nullptr;
    FDWDesk* Deck=nullptr;
    float Level=1.f,Pan=0.f,Delay=0.f;
    bool Dull=false;
    FFieldEar(AActor* Source,FVector Place,float Scale){
        auto* PC=Cast<ARelayPilot>(UGameplayStatics::GetPlayerController(Source,0));
        if(!PC||!PC->PlayerCameraManager||!PC->Profile||!PC->CloseTrack||!PC->CloseTrack->HasField())return;
        Track=PC->CloseTrack;Profile=PC->Profile;Deck=Track->HasStudio()?&PC->Deck:nullptr;
        if(PC->GetPawn()==Source&&Scale<3000)return;
        const FVector Ear=PC->PlayerCameraManager->GetCameraLocation();
        const FVector Path=Place-Ear;
        Delay=FMath::Min(float(Path.Size()/34400.),.82f);
        Level=1.f/(1.f+Path.SizeSquared()/(Scale*Scale));
        const auto Right=PC->PlayerCameraManager->GetCameraRotation().RotateVector(FVector::RightVector);
        Pan=.84f*FVector::DotProduct(Right,Path.GetSafeNormal());
        if(Path.Size()>460&&Level>.01f){
            FCollisionQueryParams Test(NAME_None,false,Source);
            if(PC->GetPawn())Test.AddIgnoredActor(PC->GetPawn());
            Dull=PC->GetWorld()->LineTraceTestByChannel(Ear,Place-Path.GetSafeNormal()*20.,ECC_Visibility,Test);
            if(Dull)Level*=.42f;
        }
    }
    void Play(int Slot,float Gain,float Offset=0,float Balance=0){
        if(Track&&Level>.008f)Track->Clip(Slot,Level*Gain,Pan+Balance,Delay+Offset,Dull);
    }
};
// Locations correspond to the steel threshold grates, hall interiors and gravel verges in Street.cpp.
int FloorVoice(FVector P){
    for(double X:Yard::Grates)if(FMath::Abs(P.X-X)<Yard::HalfDepth&&FMath::Abs(P.Y)<Yard::HalfWidth)return 5;
    for(const auto& Hall:Yard::Workshops)if(Hall.HasFloor(P))return 6;
    if(FVector::Dist2D(DW::Exit(1),P)<518||FVector::Dist2D(DW::Exit(2),P)<518)return 5;
    return FMath::Abs(P.Y)>615&&FMath::Abs(P.X)>1930?4:-1;
}
int BootIndex(int Kit,int Floor,int Serial,bool Sprint){
    // Interleaved left and right contacts. Rotate pairs every six steps.
    const int N=(Serial+(Serial/6)*2)%6;
    return 145+6*(Floor>=0?Floor:Sprint?3:Kit)+N;
}
float ShoeLevel(int Kit){return Kit==0?.247f:Kit==1?.326f:.414f;}
}
namespace ChoirMix{
bool FieldCue(AActor* Source,FVector At,int Slot,float Range,float Gain){
    if(::Ear::Of(Source))return true;                            // whatever is left of the old mix keeps quiet next to the new one
    FFieldEar Ear(Source,At,Range);
    if(!Ear.Track)return false;
    if(Ear.Level<.009f)return true;
    if(Ear.Deck){
        if((Slot==194||Slot==195)&&Ear.Deck->Track[5]==0){
            Ear.Play(440+(Slot==194?3:2),Gain*.53f);
            return true;
        }else if(Slot==194||Slot==195)Gain*=.63f;
        if(Slot==194||Slot==195)Slot=236+Ear.Deck->Track[5];
        if(Slot>=202&&Slot<=205){
            const int Impact=Ear.Deck->Track[8],Variant=Slot-202;
            Slot=Variant==0?254+Impact:344+3*Impact+Variant-1;
        }
        if(Slot==199||Slot==198){
            Ear.Play(Slot==199?441:443,Gain*.21f);
            return true;
        }
        if(Slot==218)Slot+=Ear.Deck->Track[2];
        if(Slot==242)Slot+=Ear.Deck->Track[6];
    }else if(Slot>=206)return false;
    return Ear.Track->Clip(Slot,Gain*Ear.Level,Ear.Pan,Ear.Delay,Ear.Dull);
}
void Step(ARunner* R,int32 Beat,bool Quiet){
    if(!R||R->IsRolling()||R->Skid>0||R->GetNetMode()==NM_DedicatedServer)return;
    if(R->Swings&&R->Mine())R->Swings->Step(Beat%2==0,R->RunBlend,R->bIsCrouched);
    if(::Ear::Step(R,Beat,Quiet)){R->FootCycle++;return;}
    const FVector Mid=R->GetActorLocation();
    const FName Joint=Beat%2?FName(TEXT("foot_r")):FName(TEXT("foot_l"));
    const FVector P=R->GetMesh()->DoesSocketExist(Joint)?R->GetMesh()->GetSocketLocation(Joint):Mid;
    FFieldEar Ear(R,P,1250.f);
    const float Load=FMath::Clamp(float(R->Cargo)/FMath::Max(R->Capacity,1),0.f,1.f);
    const int N=R->FootCycle++%18;
    const int Kit=Ear.Profile?FMath::Clamp(Ear.Profile->BootTone,0,2):1;
    const float Pace=FMath::SmoothStep(62.f,590.f,float(R->GetVelocity().Size2D()));
    const float Force=ShoeLevel(Kit)*(Quiet?.57f:1.22f+.51f*Pace)*(1.f+.05f*FMath::Sin(R->FootCycle*4.59f));
    const float Pan=R->Mine()?(N%2?.09f:-.09f):0.f;
    const int Zone=FloorVoice(P);
    const int Slot=BootIndex(Kit,Zone,N,R->FastRun);
    const FString Id=FString::FromInt(Beat%4);
    if(Ear.Deck){
        int Shoe=Ear.Deck->Track[1];
        // Use different strides on hard and loose terrain. Avoid adjacent repeats.
        int V=(N*3+(N/4)+(Beat%2?0:1))%4;
        if(V==R->Feel.Variant)V=(V+1)%4;
        R->Feel.Variant=V;
        const int Sole=V?326+3*Shoe+V-1:212+Shoe;
        Ear.Play(Sole,Force*(Zone<0?.84f:.53f),0,Pan);
        Ear.Play(Zone>=0?Slot:BootIndex(Kit,-1,N+1,R->FastRun),Force*(Zone>=0?.87f:.47f),.005f,Pan);
        if(R->FastRun&&!Quiet)Ear.Play(380+(N+N/3)%4,Force*.37f,.003f,Pan*.62f);
        if(Quiet||N%3==0)Ear.Play(376+(N+2)%4,Force*(Quiet?.27f:.153f),.04f,-Pan);
        Ear.Play(372+(N+N/4)%4,Force*(Quiet?.32f:.19f+.115f*Pace),.042f+.006f*(N%4),-Pan);
        if(!Quiet&&(N%2||Load>.58f))Ear.Play(242+Ear.Deck->Track[6],Force*(.19f+.32f*Load),.074f,-Pan);
        if(FParse::Param(FCommandLine::Get(),TEXT("DistrictLine")))UE_LOG(LogTemp,Display,TEXT("CONTACT at=%.3f step=%d mode=%d material=%d take=%d"),R->GetWorld()->GetTimeSeconds(),Beat,Quiet?2:R->FastRun?1:0,Zone,Sole);
    }else if(Ear.Track){
        Ear.Play(Slot,Force,0,Pan);
        if(Zone>=0||R->FastRun)Ear.Play(BootIndex(Kit,-1,N+2,false),Force*(Kit==2?.46f:.27f),.016f,Pan);
    }else DW::At(R,TEXT("Tread")+Id,P,Force,1.f);
    if(!Ear.Deck&&(!Quiet||Beat%2==0)){
        if(Kit||R->Cargo)DW::At(R,TEXT("Canvas")+Id,P+FVector(0,0,28),Force*(.16f+.26f*Load),.96f-.15f*Load);
        if(R->Cargo>0&&(Beat%2||Load>.61f))DW::At(R,TEXT("Cargo")+Id,P,Force*(.12f+.30f*Load),1.03f-.25f*Load);
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("FieldQA")))UE_LOG(LogTemp,Display,TEXT("FIELD stride preset=%d slot=%d floor=%d"),Kit,Slot,Zone);
}
void Landing(ARunner* R,float Speed){
    if(!R->Active||R->GetNetMode()==NM_DedicatedServer||::Ear::Land(R,Speed))return;
    FFieldEar Ear(R,R->GetActorLocation(),1420);
    if(!Ear.Track)return;
    const int K=FMath::Clamp(Ear.Profile->BootTone,0,2),Floor=FloorVoice(R->GetActorLocation());
    float G=FMath::Clamp(Speed*.0023f,.8f,1.67f)*ShoeLevel(K);
    if(FParse::Param(FCommandLine::Get(),TEXT("DistrictLine")))UE_LOG(LogTemp,Display,TEXT("CONTACT land speed=%.2f floor=%d"),Speed,Floor);
    Ear.Play(380+R->FootCycle%4,G*1.12f,0,-.08f);
    Ear.Play(372+R->FootCycle%4,G*.45f,.034f,.15f);
    if(Ear.Deck)Ear.Play(242+Ear.Deck->Track[6],G*.38f,.09f,-.07f);
    Ear.Play(BootIndex(K,Floor,1,false),G,0,-.12f);
    Ear.Play(BootIndex(K,Floor,4,false),G*.77f,.048f,.12f);
}
void Signal(AActor* Origin,FVector Where,bool Sky,bool Distress,bool Boss){
    if(::Ear::Flare(Origin,Where,Sky,Distress,Boss))return;
    FFieldEar Ear(Origin,Where,Sky?7390:5130);
    if(!Ear.Track){if(!Sky)DW::At(Origin,Distress?TEXT("Redline"):TEXT("Green"),Where,1.f);return;}
    const int Kit=FMath::Clamp(Ear.Profile->SignalTone,0,2);
    const int Slot=Ear.Deck?(Sky?230:224)+Ear.Deck->Track[Sky?4:3]:187+2*Kit+int(Sky);
    const float Gain=Sky?.74f:.86f;
    const int Take=495+(Sky?4:0)+(FMath::Abs(FMath::RoundToInt(Where.X+Where.Y*3.+Where.Z)+int(Origin->GetWorld()->GetTimeSeconds()*11.f))%4);
    const bool Live=!Distress&&Ear.Track->Clip(Take,Ear.Level*(Sky?1.12f:.87f)*(Boss?1.12f:1.f),Ear.Pan,Ear.Delay,Ear.Dull);
    Ear.Play(Slot,Gain*(Boss?1.13f:1.f)*(Live?.21f:1.f));
    if(Live&&FParse::Param(FCommandLine::Get(),TEXT("DustwakeTest")))UE_LOG(LogTemp,Display,TEXT("RECLAIM flare sample=%d sky=%d"),Take,Sky);
    if(Distress)Ear.Play(193,.36f,Sky?.13f:.31f);
    if(FParse::Param(FCommandLine::Get(),TEXT("DustwakeTest")))UE_LOG(LogTemp,Display,TEXT("FIELD flare sky=%d distress=%d slot=%d delay=%.3f"),Sky,Distress,Slot,Ear.Delay);
}
}

void ARelayPilot::PreviewField(int32 Group){
    if(!Profile||Screen!=3)return;
    FieldGroup=Group;
    if(Group==0){Audition(SelectedVoice);return;}
    ++ListenSerial;
    if(!CloseTrack||!CloseTrack->HasField())return;
    CloseTrack->ResetTrack();
    if(Group==1){
        const int Kit=FMath::Clamp(Profile->BootTone,0,2);
        for(int j=0;j<8;j++){
            int Floor=j<2?-1:j<4?4:j<6?5:6;
            float At=.015f+j*.351f;
            CloseTrack->Clip(BootIndex(Kit,Floor,j,false),ShoeLevel(Kit),j%2?.09f:-.09f,At);
            if(Floor>=0)CloseTrack->Clip(BootIndex(Kit,-1,j+2,false),ShoeLevel(Kit)*(Kit==2?.46f:.27f),0,At+.016f);
        }
        PreviewLength=DemoVoice=2.86f;
    }else{
        int Base=187+2*FMath::Clamp(Profile->SignalTone,0,2);
        CloseTrack->Clip(Base,.81f,0,.012f);
        CloseTrack->Clip(Base+1,.63f,.11f,2.01f);
        PreviewLength=DemoVoice=3.51f;
    }
}
