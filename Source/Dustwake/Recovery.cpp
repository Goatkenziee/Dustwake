#include "Foundry.h"
#include "ChoirMix.h"
#include "Earshot.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"

ARunner* ARunner::CanReach() const{
    if(!Active||!CrewId||Fading>0||Heal>0||Reload>0)return nullptr;
    ARunner* Nearest=nullptr;double Best=273.;
    for(TActorIterator<ARunner> I(GetWorld());I;++I){
        if(*I==this||!I->Active||I->Fading<=0||I->CrewId!=CrewId||I->Towed)continue;
        double D=FVector::Dist(GetActorLocation(),I->GetActorLocation());
        if(D>Best)continue;
        FCollisionQueryParams Test(NAME_None,false,this);Test.AddIgnoredActor(*I);
        if(GetWorld()->LineTraceTestByChannel(GetActorLocation(),I->GetActorLocation(),ECC_Visibility,Test))continue;
        Nearest=*I;Best=D;
    }
    return Nearest;
}
void ARunner::BreakLink(){
    if(auto* Other=Helping.Get();Other&&Other->Helper.Get()==this){Other->Helper.Reset();Other->Recovery=0;}
    if(auto* Other=Helper.Get();Other&&Other->Helping.Get()==this){Other->Helping.Reset();Other->Recovery=0;}
    Helping.Reset();Helper.Reset();Recovery=0;
}
void ARunner::Assist_Implementation(bool HeldDown){
    if(!HeldDown){if(Helping.IsValid())BreakLink();return;}
    if(!Active||Helping.IsValid())return;
    auto* Patient=Fading>0?(Packs>0?this:nullptr):CanReach();
    if(!Patient||Patient->Helper.IsValid())return;
    Helping=Patient;Patient->Helper=this;Recovery=Patient->Recovery=0;
    FastRun=false;Aiming=false;
}
bool ARunner::RescueTick(float Dt){
    Invulnerable=FMath::Max(0.f,Invulnerable-Dt);
    if(Fading<=0){
        if(Recovery>0&&!Helping.IsValid())BreakLink();
        return false;
    }
    Fading=FMath::Max(0.f,Fading-Dt);
    if(Fading<=0){
        // Out of sight the computer's couriers only die as often as the run allows.
        if(auto* Mode=GetWorld()->GetAuthGameMode<ARelayMode>();Mode&&Alias&&!Mode->Plans[FMath::Clamp(CrewId-1,0,ARaidState::Crews-1)].Stage&&!Mode->Raw&&Mode->Fallen>=Mode->MayLose()){BreakLink();Spent=true;Hp=35;Invulnerable=2.f;UnCrouch();ForceNetUpdate();return false;}
        Finish(false);return true;
    }
    auto* Ally=Helper.Get();
    if(!Ally){Recovery=0;return true;}
    const bool Self=Ally==this;
    if(!Ally->Active||Ally->Helping.Get()!=this||(!Self&&Ally->CanReach()!=this)||
        (Self&&Packs<=0)||GetVelocity().Size2D()>24||Ally->GetVelocity().Size2D()>42){
        BreakLink();return true;
    }
    Recovery+=Dt/(Self?4.5f:2.55f);
    Ally->Recovery=Recovery;
    if(Recovery>=1){
        if(Self)Packs--;
        Spent=true;Hp=Self?35:58;Invulnerable=2.f;Fading=0.f;
        BreakLink();UnCrouch();ForceNetUpdate();
        RelayCue(2,GetActorLocation());
        UE_LOG(LogTemp,Display,TEXT("CHOIR recovery self=%d hp=%d packs=%d"),int(Self),Hp,Packs);
    }
    return true;
}
void ARunner::Shatter(FVector Point,float Size){
    if(GetNetMode()==NM_DedicatedServer||!FApp::CanEverRender())return;
    static TWeakObjectPtr<UNiagaraSystem> Effect;
    if(!Effect.IsValid())Effect=LoadObject<UNiagaraSystem>(nullptr,TEXT("/Game/Variant_Combat/VFX/NS_Damage.NS_Damage"));
    if(Effect.IsValid()){
        auto* Fx=UNiagaraFunctionLibrary::SpawnSystemAtLocation(this,Effect.Get(),Point,FRotator(55,0,0),FVector(Size),true,true,ENCPoolMethod::AutoRelease);
        if(FParse::Param(FCommandLine::Get(),TEXT("DustwakeTest")))UE_LOG(LogTemp,Display,TEXT("CHOIR Niagara burst %d"),int(Fx!=nullptr));
    }
}
void ARunner::RelayCue_Implementation(int32 Event,FVector Point){
    if(GetNetMode()==NM_DedicatedServer)return;
    const bool Local=Mine();
    const bool Heard=Ear::Relay(this,Event,Point);if(Heard&&Local)if(auto* PC=Cast<ARelayPilot>(GetController()))PC->MixDip=.47f;
    const bool StudioBreak=!Heard&&Event==0&&ChoirMix::FieldCue(this,Point,218,1950,.71f);
    const FString Name=Event==0?FString(TEXT("Fracture"))+FString::FromInt(FMath::RandRange(0,2)):Event==1?TEXT("Redline"):TEXT("Restart");
    if(!Heard&&Local){
        if(auto* PC=Cast<ARelayPilot>(GetController())){if(!StudioBreak)PC->PlayLocal(Name,Event==1?.19f:.43f);PC->MixDip=.47f;}
    }else if(!Heard&&!StudioBreak)DW::At(this,Name,Point,Event==1?.45f:1.15f);
    if(FParse::Param(FCommandLine::Get(),TEXT("DustwakeTest")))UE_LOG(LogTemp,Display,TEXT("CHOIR cue %s local=%d"),*Name,int(Local));
    if(Event==0){
        Fracture=.77f;
        if(Local&&Flare)Flare->SetLightColor(DW::C(0xFFA24A));
        const FVector P=Point+FVector(0,0,16);
        // The owner's camera is right inside this blast. The dedicated flash,
        // teal shards and lamp already fill that view. Keep the second, large
        // Niagara plume for the other players who see it from a distance.
        if(!Local)Shatter(P,1.63f);
        for(TActorIterator<ADistrict> I(GetWorld());I;++I){I->Emit(P,P,4,Local?1:2);break;}
    }else if(Event==1){
        Launch=Point+FVector(0,0,62);BeaconTime=7.5f;
        ChoirMix::Signal(this,Launch,false,true);
        // Three pulsing lamps open out in the sky. The distress position stays fixed as the courier moves.
        if(!Beacon&&FApp::CanEverRender()){
            Beacon=DW::Root(this,RootComponent);
            Beacon->SetAbsolute(true,true,true);
            for(int j=-1;j<=1;j++)DW::Bit(Beacon,2,{0,j*48.,0},{37,37,66},j?0xFF3521:0xFFAD70,true);
            WarningLight=NewObject<UPointLightComponent>(this);WarningLight->SetupAttachment(Beacon);
            WarningLight->SetAttenuationRadius(1470);WarningLight->SetLightColor(DW::C(0xff3721));WarningLight->SetCastShadows(false);
            WarningLight->RegisterComponent();
        }
        LaunchRise=DW::Headroom(this,Launch,2930);
        if(Beacon){Beacon->SetWorldLocation(Launch);Beacon->SetVisibility(true,true);}
    }else{
        BeaconTime=0;
        if(Beacon)Beacon->SetVisibility(false,true);
        if(WarningLight)WarningLight->SetIntensity(0);
    }
}
void ARunner::BeaconTick(float Dt){
    const float Before=BeaconTime;
    BeaconTime=FMath::Max(0.f,BeaconTime-Dt);
    if(!Beacon)return;
    if(!BeaconTime||!Active){Beacon->SetVisibility(false,true);WarningLight->SetIntensity(0);BeaconTime=0;return;}
    const float T=7.5f-BeaconTime;
    const float BeaconRise=FMath::Clamp(T/1.82f,0.f,1.f),Fade=FMath::Min(1.f,BeaconTime*1.4f);
    const float PulseLight=.72f+.28f*FMath::Cos(T*9);
    const FVector P=Launch+FVector(64*T,75*FMath::Sin(T),LaunchRise*(2*BeaconRise-BeaconRise*BeaconRise)-FMath::Min(49*T,LaunchRise*.4f));
    Beacon->SetWorldLocationAndRotation(P,FRotator(0,68*T,0));
    if(T>=1.82f&&Before>5.68f){
        ChoirMix::Signal(this,P,true,true);
        Shatter(P,2.55f);
        for(TActorIterator<ADistrict> I(GetWorld());I;++I){
            I->LightAt(P,DW::C(0xFF3520),1980000,3950,.46f);
            for(int i=0;i<6;i++)I->Emit(P+FMath::VRand()*119,P,7,0);
            break;
        }
    }
    Beacon->SetWorldScale3D(FVector(1,.31+2.75*BeaconRise,1.1)*Fade*PulseLight*(1+BeaconRise));
    WarningLight->SetIntensity(290000*PulseLight*Fade);
    if(int(Before*14)!=int(BeaconTime*14)){
        for(TActorIterator<ADistrict> I(GetWorld());I;++I){I->Emit(P,P-FVector(0,0,BeaconRise<1?235:45),2,0);break;}
    }
}


