#include "ChoirMix.h"
#include "WrenTrack.h"
#include "Camera/PlayerCameraManager.h"
#include "TimerManager.h"

namespace ChoirMix {
void Dress(TArray<FSoftObjectPath>& Assets){
    auto Add=[&](FString N){Assets.Emplace(FString(TEXT("/Game/Relay/Audio/"))+N+TEXT(".")+N);};
    for(int i=0;i<3;i++){
        for(int j=0;j<3;j++){
            FString N=FString(DW::Cue(i))+FString::FromInt(j);
            for(const TCHAR* S:{TEXT("Dry"),TEXT("Body"),TEXT("Catch"),TEXT("Yard"),TEXT("Kiln"),TEXT("Horizon"),TEXT("")})Add(N+S);
        }
        for(const TCHAR* S:{TEXT("Seat"),TEXT("Fracture"),TEXT("Grit"),TEXT("Alloy"),TEXT("Clink"),TEXT("Latch")})Add(FString(S)+FString::FromInt(i));
    }
    for(int j=0;j<4;j++)for(const TCHAR* S:{TEXT("Canvas"),TEXT("Cargo"),TEXT("Tread")})Add(FString(S)+FString::FromInt(j));
    for(int k=0;k<6;k++){
        const FString V=TEXT("Wren")+FString::FromInt(k);
        Add(V+TEXT("Dry"));
        if(k<3){Add(V+TEXT("Yard"));Add(V+TEXT("Kiln"));Add(V+TEXT("Horizon"));Add(TEXT("Field")+FString::FromInt(k));}
    }
    Add(TEXT("DrawWren"));Add(TEXT("LastWren"));Add(TEXT("QuietWren"));Add(TEXT("Seat3"));
    for(const TCHAR* K:{TEXT("Bellmother"),TEXT("Flight"),TEXT("Scent"),TEXT("Burn"),TEXT("Green"),TEXT("Scrape"),TEXT("Tumble"),TEXT("Ignition")})Add(K);
    Add(TEXT("Redline"));Add(TEXT("Restart"));
}
void Play(ARelayPilot* Listener,ARunner* Source,int32 Tool,int32 Take,bool Covered,int32 Demo,int32 Serial){
    if(!Listener||!Listener->IsLocalController()||!Listener->PlayerCameraManager)return;
    const bool Preview=Demo!=Scene;
    if(!Preview&&!Source)return;
    auto* World=Listener->GetWorld();
    const FVector Ear=Listener->PlayerCameraManager->GetCameraLocation();
    const FVector Right=Listener->PlayerCameraManager->GetCameraRotation().RotateVector(FVector::RightVector);
    const bool Local=Preview?(Demo==Street||Demo==Kiln||Demo==Archive):Source->Mine();
    const FVector Ahead=Listener->PlayerCameraManager->GetCameraRotation().Vector();
    const FVector DemoRay=(Ahead+Right*(Demo==Horizon?-.43:.42)).GetSafeNormal();
    const FVector From=Preview?Ear+DemoRay*(Demo==Horizon?4800.:Demo==Wall?1210.:0.):Source->GetActorLocation()+FVector(0,0,46);
    const float Range=Local?0.f:FVector::Dist(From,Ear);
    if(Range>14700)return;
    const FString Id=FString(DW::Cue(Tool))+FString::FromInt(Take);
    const float Pitch=Preview?1.f:FMath::FRandRange(.985f,1.012f);
    FCollisionQueryParams Query(NAME_None,false,Source);
    if(Listener->GetPawn())Query.AddIgnoredActor(Listener->GetPawn());
    bool Shielded=Preview?Demo==Wall:!Local&&World->LineTraceTestByChannel(Ear,From,ECC_Visibility,Query);
    float Nearest=2600.f,Enclosure=0.f;FVector Return=From+Right*680.+Ahead*720.;
    if(!Preview&&Range<6400){
        // Short reflection query per event. The nearest side supplies the bearing of the outdoor return.
        for(FVector Axis:{FVector::ForwardVector,FVector::RightVector,-FVector::ForwardVector,-FVector::RightVector}){
            FHitResult Hit;
            if(World->LineTraceSingleByChannel(Hit,From,From+Axis*2600,ECC_Visibility,Query)){
                Enclosure+=.25f*(1.f-Hit.Distance/2800.f);
                if(Hit.Distance<Nearest){Nearest=Hit.Distance;Return=Hit.ImpactPoint-Axis*18;}
            }
        }
    }else if(Preview){Enclosure=Demo==Kiln?.88f:.23f;Nearest=Demo==Kiln?510:990;}
    float Room=Preview?(Demo==Kiln?1.f:0.f):FMath::Clamp(Enclosure*.34f+(Covered?.78f:0.f),0.f,1.f);
    float Distant=FMath::SmoothStep(970.f,5000.f,Range);
    if(Shielded)Distant=FMath::Max(.58f,Distant);
    const float Travel=Range/34400.f;
    const float Gain=Local?1.f:1.f/(1.f+Range*.00027f)*(Shielded?.55f:1.f);
    const float Cut=Shielded?1120.f:FMath::Lerp(19300.f,3810.f,Distant);
    const float Spacing=Local?1.f:FMath::Clamp(1.f-Range/2400.f,0.f,1.f);
    // Scalar rolloff is handled above. Mono components are spatialized once at the listener.
    auto Voice=[&](const FString& Key,float Level,float Delay,FVector Point,bool WorldSpace,float Filter,float Rate){
        if(Level<.0025f)return;
        auto Start=[Listener,Key,Level,Point,WorldSpace,Filter,Rate,Preview,Serial](){
            if(Preview&&(Listener->Screen!=3||Listener->ListenSerial!=Serial))return;
            auto* Sound=DW::Audio(Key);if(!Sound)return;
            if(!WorldSpace&&Filter>17500){Listener->PlayLocal(Key,Level,Rate);return;}
            auto* W=Listener->GetWorld();
            auto* AC=NewObject<UAudioComponent>(W->GetWorldSettings());
            AC->bAutoActivate=false;AC->bAutoDestroy=true;AC->bOverrideAttenuation=true;
            AC->AttenuationOverrides.bSpatialize=WorldSpace;
            AC->AttenuationOverrides.bAttenuate=false;
            AC->SetSound(Sound);AC->SetVolumeMultiplier(Level);AC->SetPitchMultiplier(Rate);
            AC->RegisterComponentWithWorld(W);AC->SetWorldLocation(Point);
            if(Filter<17500){AC->SetLowPassFilterEnabled(true);AC->SetLowPassFilterFrequency(Filter);}
            AC->Play();
        };
        if(Delay<.002f){Start();return;}
        FTimerHandle Handle;
        World->GetTimerManager().SetTimer(Handle,FTimerDelegate::CreateWeakLambda(Listener,Start),Delay,false);
    };
    // Preserve the original positional mix for distant couriers and occluded shots.
    const int Tone=Listener->Profile?FMath::Clamp(Listener->Profile->GunTone,0,2):0;
    const int32 Metal=!Source?0:Source->Kit==3?1:Source->Kit>3?0:Source->Kit;      // the recordings from before know only the two copper guns. The SHRIKE borrows the lighter one
    if(!Preview&&!Local&&Source&&Metal&&Listener->CloseTrack){
        const float Pan=FVector::DotProduct((From-Ear).GetSafeNormal(),Right);
        if(Listener->CloseTrack->Clip((Metal==1?489:492)+Take%3,Gain*(.78f-.23f*Distant),Pan,Travel,Shielded||Distant>.59f)){
            Listener->CloseTrack->Clip(Metal==1?392:394,Gain*(.13f+.17f*Room),Pan*.55f,Travel+.073f,Shielded);
            return;
        }
    }
    if(!Preview&&Local&&Source&&Metal&&Listener->CloseTrack){
        auto* Track=Listener->CloseTrack.Get();
        const bool Rush=Metal==1;
        const int KitCut=Take%3;
        // One full transient per event. Space the cuff, action and reflection after the initial report.
        if(Track->Clip((Rush?489:492)+KitCut,Rush?.95f:1.02f,0,0,false,Rush?(Source->RunIndex>0?Source->FireGap():-1.f):0.f)){
            Listener->MixDip=Rush?.19f:.30f;
            Track->Clip(472+(Source->RunIndex+Take)%8,Rush?.153f:.25f,0,.002f);
            Track->Clip((Rush?384:404)+KitCut,Rush?.155f:.24f,.22f,Rush?.023f:.077f);
            Track->Clip((Rush?392:394),Room*.21f+(Rush?.065f:.163f),.64f*FVector::DotProduct((Return-Ear).GetSafeNormal(),Right),FMath::Clamp(Nearest/17150.f,.014f,.119f));
            if(FParse::Param(FCommandLine::Get(),TEXT("DustwakeTest")))UE_LOG(LogTemp,Display,TEXT("WIRE mix kit=%d cut=%d"),Source->Kit,KitCut);
            return;
        }
    }
    if(Tool==3){
        if(Listener->CloseTrack)Listener->CloseTrack->Tone=Tone;
        if(Local)Listener->MixDip=.24f;
        if(!Local&&Source&&Source->Timmy()&&Listener->CloseTrack&&Listener->CloseTrack->HasStudio()){
            const int Selected=Listener->Deck.Track[0];
            if(FieldCue(Source,From,260+11*Selected+9,3050,.561f))return;
        }
        if(Local&&!Listener->OldTake&&Listener->CloseTrack){
            const float Pan=FVector::DotProduct((Return-Ear).GetSafeNormal(),Right);
            const bool Link=Preview?Take>1:Source->RunIndex>0;
            const bool Boost=Preview?Listener->Bench==2:Source->Timmy()&&Source->RelayDrive;
            const int Stamp=Preview?(Listener->Bench==0?-1:Boost?3:0):(Source->Timmy()?Source->AnimalStage():-1);
            if(Listener->CloseTrack->Strike(Link,Room,Pan,Nearest*.01f,Source&&Source->Magazine<=0,
                Preview?(Boost?.03552f:.064f):Source->FireGap(),Stamp,Boost,Preview?-1:Listener->Deck.Track[0])){
                if(Stamp>=0 && FParse::Param(FCommandLine::Get(),TEXT("DistrictLine")))
                    UE_LOG(LogTemp,Display,TEXT("WORKS trigger tool=3 following=%d rank=%d boosted=%d"),int(Link),Stamp,int(Boost));
                return;
            }
        }
        const int Slice=Preview?FMath::Max(0,Take-1)%6:(Source?Source->RunIndex%6:Take%3);
        const FString Close=TEXT("Wren")+FString::FromInt(Slice)+TEXT("Dry");
        const FString W=TEXT("Wren")+FString::FromInt(Take%3);
        // Each hit has one attack. Lasting reflections are deliberately lower on consecutive events.
        const bool Follower=Preview?Take>1:(Source&&Source->RunIndex>0);
        const float Direct=Follower?.643f:.79f;
        const float Early=Follower?.079f:.157f;
        Voice(Close,Direct*Gain*(1-.92f*Distant),Travel,From,!Local,Cut,Pitch);
        Voice(W+TEXT("Horizon"),Gain*Distant*(Follower?.45f:.79f),Travel,From,true,Cut,Pitch);
        Voice(W+TEXT("Yard"),Gain*Early*(1-.92f*Room)*(1-.86f*Distant),Travel+.009f+Nearest/17200.f,Return,true,Cut,Pitch);
        Voice(W+TEXT("Kiln"),Gain*Room*(Follower?.165f:.302f)*(1-.74f*Distant),Travel+.016f,From,false,Cut,Pitch);
        if(Local&&!Preview&&Source&&Source->Magazine<5)Voice(TEXT("LastWren"),.085f,.038f,From,false,13600,.984f);
        return;
    }
    if(Demo==Archive){
        Voice(Id,.76f,0,From,false,20000,1.f);
        Voice(TEXT("Clink")+FString::FromInt(Take),Tool?.20f:.105f,Tool==0?.062f:Tool==1?.137f:.21f,From,false,20000,Tool==2?.82f:1.06f);
        return;
    }
    if(Local)Listener->MixDip=.27f;
    const float Weight[]={.36f,.46f,.38f};
    const float Clasp[]={.044f,.109f,.078f};
    const float ReturnTime[]={.056f,.098f,.079f};
    const bool Full=Local&&Listener->CloseTrack&&Listener->CloseTrack->Clip(480+Tool*3+Take%3,Tool==0?.94f:1.08f);
    const bool Custom=Full||(Local&&Listener->CloseTrack&&Listener->CloseTrack->Clip(34+Tone*37+28+Tool*3+Take%3,Tool==0?.53f:.62f));
    if(Full){
        auto* Sampler=Listener->CloseTrack.Get();
        Sampler->Clip(34+Tone*37+28+Tool*3+Take%3,.101f);
        Sampler->Clip(384+Take%4,Tool==1?.294f:Tool==2?.238f:.148f,.19f,Clasp[Tool]);
        Sampler->Clip(392+Tool,.124f+Room*.16f,-.16f,ReturnTime[Tool]);
    }else if(Custom&&Listener->CloseTrack){
        const float Body[]={.26f,.57f,.41f};
        Listener->CloseTrack->Clip(444+Tool,Tool==0?.54f:.71f);
        Listener->CloseTrack->Clip(416+Tool,Body[Tool],0,.003f);
        Listener->CloseTrack->Clip(384+(Take%4),Tool==1?.25f:.16f,.16f,Clasp[Tool]);
        Listener->CloseTrack->Clip(392+Tool,.18f+Room*.18f,-.1f,ReturnTime[Tool]);
    }
    if(!Custom){
        Voice(Id+TEXT("Dry"),.59f*Gain*(1-.89f*Distant),Travel,From,!Local,Cut,Pitch);
        Voice(Id+TEXT("Body"),Weight[Tool]*Gain*(1-Distant*.66f),Travel,From,!Local,Cut,Pitch);
    }
    Voice(TEXT("Field")+FString::FromInt(Tool),Clasp[Tool]*Gain*Spacing,Travel+ReturnTime[Tool],From,!Local,Cut,Pitch);
    Voice(Id+TEXT("Horizon"),.91f*Gain*Distant,Travel,From,true,Cut,Pitch);
    Voice(Id+TEXT("Yard"),Gain*(.15f+.09f*Enclosure)*(1-.79f*Room)*(1-.68f*Distant),Travel+.011f+Nearest/17200.f,Return,true,Cut,Pitch);
    Voice(Id+TEXT("Kiln"),Gain*(.016f+.367f*Room)*(1-.7f*Distant),Travel+.018f,From,false,Cut,Pitch);
    if(FParse::Param(FCommandLine::Get(),TEXT("DustwakeTest")))UE_LOG(LogTemp,Display,TEXT("CHOIR mix %s preview=%d local=%d room=%.2f range=%.0f far=%.2f wall=%d"),*Id,Demo,int(Local),Room,Range,Distant,int(Shielded));
}
}
