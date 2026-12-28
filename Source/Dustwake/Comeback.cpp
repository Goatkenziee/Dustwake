#include "Relay.h"
#include "Raid.h"
#include "Mind.h"
#include "Counter.h"
#include "EngineUtils.h"
#include "Misc/DateTime.h"

// Somebody's line breaks in the middle of a run. Their courier stays in there and goes on with the crew: a computer courier leads them until their player is back.
// Nobody gets out of a fight by pulling the plug, and nobody loses a run because of a bad line.
// What proves that a courier is one's own is a word that only the player's book and the host know (URelayProfile::Pass). It is made anew for every run.

bool URelayProfile::MayGoBack() const{
    return Raid>0&&Pass.Len()>=16&&House.Len()>0&&FDateTime::UtcNow().ToUnixTimestamp()-Since<int64(ARaidState::Span)+180;
}
void URelayProfile::Forget(){Pass.Empty();House.Empty();Since=0;Underway=false;}
// ---------------------------------------------------------------------------------------------- on the host
bool ARunner::Somebody() const{return Person()||(LineLost>0&&GetWorld()->GetTimeSeconds()-LineLost<180);}
void ARelayPilot::PawnLeavingGame(){
    auto* R=Cast<ARunner>(GetPawn());auto* Mode=GetWorld()?GetWorld()->GetAuthGameMode<ARelayMode>():nullptr;
    if(R&&Mode&&Mode->Leads(R))return;
    // Nobody can come back for this one. At the gate their place in the line is free again. In the building they fall, and what they carried lies there for whoever won it.
    if(R&&Mode&&R->Active){if(R->Waits())R->StepOut();else R->Finish(false);}
    Super::PawnLeavingGame();
}
bool ARelayMode::Leads(ARunner* R){
    // Before the run, on the range, and without a word there is nothing to come back to.
    if(!R||!R->Active||R->Practises()||R->Waits()||R->Pass.Len()<16||!ACourierMind::Lead(R))return false;
    R->LineLost=GetWorld()->GetTimeSeconds();R->ForceNetUpdate();
    for(TActorIterator<ARunner> I(GetWorld());I;++I)if(I->Active&&I->CrewId==R->CrewId&&I->Person())I->Message(TEXT("One of you has lost the line. They come along with you."),-1);
    UE_LOG(LogTemp,Display,TEXT("LINE gone raid=%d crew=%d hp=%d"),R->Booked,R->CrewId,R->Hp);
    return true;
}
void ARelayMode::Knock(ARelayPilot* Who,int32 Number,const FString& Word){
    if(!Who)return;
    if(Number>0&&Word.Len()>=16)for(TActorIterator<ARunner> I(GetWorld());I;++I){
        auto* R=*I;if(!R->Active||R->Booked!=Number||R->Pass!=Word)continue;
        // Whoever holds them now lets go: the computer courier, or a line that is dead without anybody having noticed yet.
        auto* Before=R->GetController();
        if(Before!=Who){
            // Nobody has two bodies. A second one they came in with stays behind, with its pack.
            if(auto* Second=Cast<ARunner>(Who->GetPawn());Second&&Second!=R&&Second->Active){if(Second->Waits())Second->StepOut();else Second->Finish(false);}
            const FRotator View=R->GetControlRotation();
            if(Before)Before->UnPossess();
            if(auto* Led=Cast<ACourierMind>(Before))Led->Destroy();
            APawn* Fresh=Who->GetPawn();Who->Possess(R);if(Fresh&&Fresh!=R)Fresh->Destroy();
            Who->SetControlRotation(View);Who->ClientSetRotation(View,true);
        }
        UE_LOG(LogTemp,Display,TEXT("LINE back raid=%d after=%.0f hp=%d"),Number,R->LineLost>0?GetWorld()->GetTimeSeconds()-R->LineLost:0.,R->Hp);
        R->Alias=0;R->LineLost=0;R->FastRun=R->Aiming=false;R->ForceNetUpdate();Who->Opens(1);
        return;
    }
    for(int32 i=0;i<Sums.Num();i++)if(Number>0&&Sums[i].Home->Number==Number&&Sums[i].Pass==Word){
        const FMarks Theirs=Sums[i].Marks;const Counter::FHome H=*Sums[i].Home;Sums.RemoveAt(i);
        Who->Later(H.Alive,H.Worth,int32(H.Brought.Num()),H.Broken,H.Job,H.Signals,H.People,H.Brought,H.Sewn,H.Number,H.Deeds,H.Contract);Who->Badges(H.Number,H.Alive,Theirs.Found,Theirs.Fell,Theirs.Beside,Theirs.Taker,Theirs.Wronged);Who->Opens(2);
        UE_LOG(LogTemp,Display,TEXT("LINE sum raid=%d alive=%d"),Number,int32(H.Alive));
        return;
    }
    UE_LOG(LogTemp,Display,TEXT("LINE unknown raid=%d"),Number);
    Who->Opens(0);
}
void ARelayPilot::Knocks_Implementation(int32 Number,const FString& Word){
    // Nobody tries words one after the other.
    const double Now=GetWorld()->GetRealTimeSeconds();if(Now-Knocked<2){Opens(0);return;}Knocked=Now;
    if(auto* Mode=GetWorld()->GetAuthGameMode<ARelayMode>())Mode->Knock(this,Number,Word);
}
// ---------------------------------------------------------------------------------------------- at the player's own computer
void ARelayPilot::Opens_Implementation(int32 What){
    if(What==1){Page(0);WaitInput=.3f;Notice=TEXT("You are back in your boots. Your crew took you along.");NoticeTime=5;return;}
    if(What==2){Notice=TEXT("It was over before the line came back. This is what they brought.");NoticeTime=8;return;}
    if(Profile&&Profile->Vanished())Commit();
    Page(1);Notice=TEXT("In there nobody knows you any more. What was found on the tracks lies at the counter: LOCKER, LOST PROPERTY.");NoticeTime=12;
}
void ARelayPilot::Later_Implementation(bool Alive,int32 Worth,int32 Count,int32 Frags,bool Job,int32 Signals,int32 People,const TArray<uint8>& Things,int32 Lining,int32 Number,int32 Deeds,int32 Contract){
    Counter::FHome H;H.Number=Number;H.Contract=Contract;H.Alive=Alive;H.Job=Job;H.Worth=Worth;H.Broken=Frags;H.Signals=Signals;H.People=People;H.Sewn=Lining;H.Deeds=Deeds;H.Brought=Things;
    Report(H,Count);
}
void ARelayPilot::Inside(const ARunner* R){
    if(!Profile||!Profile->Raid||(Profile->Underway&&(Profile->House.Len()||GetNetMode()!=NM_Client))||!R||!R->Active||R->Waits()||R->Practises())return;
    // The first step behind the gate. From here on the run counts, whatever happens to the line or to the light.
    bool Write=!Profile->Underway;Profile->Underway=true;
    // Only whoever has really stood in somebody else's building can want to go back there.
    if(const FURL& There=GetWorld()->URL;GetNetMode()==NM_Client&&Profile->House.IsEmpty()&&There.Host.Len()){Profile->House=There.Port&&There.Port!=7777?FString::Printf(TEXT("%s:%d"),*There.Host,There.Port):There.Host;Write=true;}
    if(Write)Commit();
}
