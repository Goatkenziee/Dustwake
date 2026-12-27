// The bell that means peace, who believes it, and what happens to those who ring and shoot.
#include "Parley.h"
#include "Relay.h"
#include "Raid.h"
#include "Mind.h"
#include "Walk.h"
#include "EngineUtils.h"

static bool IsCrew(int32 C){return C>=1&&C<=ARaidState::Crews;}
static void Tell(UWorld* World,int32 Whom,const TCHAR* Text,int32 Cue){
    for(TActorIterator<ARunner> I(World);I;++I)if(I->Active&&I->CrewId==Whom&&I->Person())I->Message(Text,Cue);
}
bool Parley::Hears(const UWorld* World,const FVector& Bell,const FVector& Listener){
    if(FVector::DistSquared(Bell,Listener)>FMath::Square(double(Reach)))return false;
    const auto* Map=UWalkMap::Of(World);return !Map||!Map->Ready()||Map->Heard(Bell,Listener)<=Reach;
}
float Parley::Raised(const ARunner& R){return R.BellTime<=0?0.f:FMath::SmoothStep(0.f,.13f,Wave-R.BellTime)*FMath::SmoothStep(0.f,.24f,R.BellTime);}
float Parley::Flick(const ARunner& R){const float T=Wave-R.BellTime-.10f;return R.BellTime<=0||T<0||T>.70f?0.f:FMath::Sin(T/.35f*2*PI)*(1-.35f*T);}

void ARunner::Ring(){
    if(!HasAuthority()||!Active||Fading>0||BellRest>0||Roped()||IsRolling()||Practises())return;
    BellRest=Parley::Rest;RelayCue(7,GetActorLocation());
    if(Bound())return;                                      // in the line it is only a greeting
    SendNoise(Parley::Noise);
    if(auto* Mode=GetWorld()->GetAuthGameMode<ARelayMode>())Mode->Rings(this);
}
void ARelayMode::Rings(ARunner* Who){
    const int32 W=Who->CrewId;if(!IsCrew(W))return;
    const FVector Place=Who->GetActorLocation();auto& Ours=Plans[W-1];bool Close[ARaidState::Crews+1]={};
    for(TActorIterator<ARunner> I(GetWorld());I;++I)if(I->Active&&I->CrewId!=W&&IsCrew(I->CrewId)&&I->Fading<=0&&Parley::Hears(GetWorld(),Place,I->GetActorLocation())){
        Close[I->CrewId]=true;if(auto* Mind=Cast<ACourierMind>(I->GetController()))Mind->Hear(Place,Parley::Reach*1.12f,Who);
    }
    for(int32 c=1;c<=ARaidState::Crews;c++)if(Close[c]){
        auto& Them=Plans[c-1];
        if((Ours.Cross>>c&1)||(Them.Cross>>W&1))continue;   // between these two no bell counts any more
        if(Ours.Asked[c]>0||Ours.Peace[c]>0){
            // This is the answer, or the same word once more. Whoever lies only means the next few seconds.
            const bool Fresh=Ours.Peace[c]<=0;Ours.Asked[c]=0;
            Ours.Peace[c]=Ours.Lies&&!Ours.Led?FMath::FRandRange(5.f,11.f):Parley::Holds;Them.Peace[W]=Parley::Holds;
            if(!Fresh)continue;
            Ours.Fight=Them.Fight=0;
            for(TActorIterator<ACourierMind> M(GetWorld());M;++M)if(const auto* R=Cast<ARunner>(M->GetPawn());R&&(R->CrewId==W||R->CrewId==c))if(const auto* F=Cast<ARunner>(M->Foe.Get());F&&F->CrewId==(R->CrewId==W?c:W))M->Foe.Reset();
            Tell(GetWorld(),c,TEXT("They ring back. Nobody shoots first."),3);Tell(GetWorld(),W,TEXT("You ring back. Nobody shoots first."),3);
            UE_LOG(LogTemp,Display,TEXT("PARLEY peace crews=%d,%d lies=%d"),c,W,int(Ours.Lies&&!Ours.Led));
            continue;
        }
        const bool Again=Them.Asked[W]>0;Them.Asked[W]=Parley::Waits;
        if(!Again)Tell(GetWorld(),c,TEXT("A bell. Somebody wants no trouble."),-1);
        if(Them.Led||Them.Answer>0)continue;
        // The one who leads thinks about it. The careful ones are glad, the bold ones would rather have the pack.
        // Badges that came home are remembered, and so is every one that was kept.
        const int32 Tie=Who->Likes(c);const float Mood=FMath::Lerp(.96f,.42f,Them.Temper),Liked=Tie>=0?FMath::Lerp(Mood,1.f,Tie/3.f):Mood*(1+Tie/3.f);
        const float Yes=Liked*(Them.Fight>0?.5f:1.f)*(Them.Grudge[W]>0?.2f:1.f);
        Them.Answer=FMath::FRandRange(.55f,1.35f);Them.Says=FMath::FRand()<Yes;Them.Lies=Them.Says&&Them.Temper>.6f&&FMath::FRand()<.22f*(1-Tie/3.f);
    }
}
void ARelayMode::Offends(int32 By,int32 Whom){
    if(!IsCrew(By)||!IsCrew(Whom)||By==Whom)return;
    auto& Us=Plans[By-1];auto& Them=Plans[Whom-1];Them.Grudge[By]=Parley::Sore;
    if(Them.Peace[By]<=0&&Us.Peace[Whom]<=0&&Them.Asked[By]<=0)return;
    // They had rung, or rung back.
    for(TActorIterator<ARunner> I(GetWorld());I;++I)if(I->Active&&I->CrewId==By)I->Wronged|=1<<Whom;
    Them.Cross|=uint8(1<<By);Them.Peace[By]=Us.Peace[Whom]=Them.Asked[By]=Us.Asked[Whom]=0;
    Tell(GetWorld(),Whom,TEXT("They rang, and they shot."),1);Tell(GetWorld(),By,TEXT("That was the peace. This crew will not believe you again."),1);
    UE_LOG(LogTemp,Display,TEXT("PARLEY broken by=%d with=%d"),By,Whom);
}
void ARelayMode::PeaceTick(float D){
    for(int32 i=0;i<ARaidState::Crews;i++){
        auto& P=Plans[i];
        for(int32 c=1;c<=ARaidState::Crews;c++){
            const bool Was=P.Peace[c]>0;P.Peace[c]=FMath::Max(0.f,P.Peace[c]-D);P.Asked[c]=FMath::Max(0.f,P.Asked[c]-D);P.Grudge[c]=FMath::Max(0.f,P.Grudge[c]-D);
            if(Was&&P.Peace[c]<=0&&P.Led)Tell(GetWorld(),i+1,TEXT("The peace has run out."),-1);
        }
        P.Bell=FMath::Max(0.f,P.Bell-D);
        if(P.Answer>0&&(P.Answer-=D)<=0){P.Answer=0;if(P.Says)if(auto* L=P.Lead.Get())L->Ring();}
    }
    for(TActorIterator<ARunner> I(GetWorld());I;++I){
        I->BellRest=FMath::Max(0.f,I->BellRest-D);
        if(!I->Active||!I->Person()||!IsCrew(I->CrewId))continue;
        const auto& P=Plans[I->CrewId-1];uint8 Calm=0,Call=0;
        for(int32 c=1;c<=ARaidState::Crews;c++){if(P.Peace[c]>0)Calm|=uint8(1<<c);else if(P.Asked[c]>0)Call|=uint8(1<<c);}
        if(I->Truce!=Calm||I->Calls!=Call){I->Truce=Calm;I->Calls=Call;I->ForceNetUpdate();}
    }
}
