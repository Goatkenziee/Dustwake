#include "Foundry.h"
#include "Ember.h"
#include "ChoirMix.h"
#include "Earshot.h"
#include "Parley.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"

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
    if(Event==7){
        BellTime=Parley::Wave;Ear::Rings(this,Point);
        // Whoever hears it also sees where it came from: on the strip at the top, for a few seconds.
        for(TActorIterator<ARunner> I(GetWorld());I;++I)if(I->Mine()&&*I!=this&&(I->CrewId!=CrewId||!CrewId)&&Parley::Hears(GetWorld(),Point,I->GetActorLocation()))if(auto* PC=Cast<ARelayPilot>(I->GetController())){PC->BellPoint=Point;PC->BellShow=6;}
        return;
    }
    if(Event>=5){Ear::Sings(this,Event==5,Point);return;}     // the organ in the chapel, and somebody who lets go of it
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
        // One red star goes up under the roof or into the sky and hangs there. Where it hangs stays, however far the courier crawls.
        LaunchRise=DW::Headroom(this,Launch,2930);
        if(Beacon){Beacon->SetWorldLocation(Launch);Beacon->Again(BeaconTime);}else Beacon=UEmber::Strike(this,Launch,BeaconTime,true);
    }else if(Event!=3){
        BeaconTime=0;if(Beacon)Beacon->Quench();
    }
}
void ARunner::BeaconTick(float Dt){
    const float Before=BeaconTime;
    BeaconTime=FMath::Max(0.f,BeaconTime-Dt);
    if(!Beacon)return;
    if(!BeaconTime||!Active){Beacon->Quench();BeaconTime=0;return;}
    const float T=7.5f-BeaconTime;
    const float BeaconRise=FMath::Clamp(T/1.82f,0.f,1.f);
    const FVector P=Launch+FVector(64*T,75*FMath::Sin(T),LaunchRise*(2*BeaconRise-BeaconRise*BeaconRise)-FMath::Min(49*T,LaunchRise*.4f));
    Beacon->SetWorldLocation(P);
    if(T>=1.82f&&Before>5.68f){
        ChoirMix::Signal(this,P,true,true);
        Shatter(P,2.55f);
        for(TActorIterator<ADistrict> I(GetWorld());I;++I){
            I->LightAt(P,DW::C(0xFF3520),1980000,3950,.46f);
            for(int i=0;i<3;i++)I->Emit(P+FMath::VRand()*60,P,7,0);
            break;
        }
    }
}


