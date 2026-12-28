#include "Raid.h"
#include "Loose.h"
#include "Diapason.h"
#include "Kettle.h"
#include "Vielle.h"
#include "Relay.h"
#include "Palette.h"
#include "Site.h"
#include "Mind.h"
#include "Lineup.h"
#include "Net/UnrealNetwork.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"

ARaidState::ARaidState(){SetNetUpdateFrequency(4);Clear();}
ARaidState* ARaidState::Of(const UObject* Asker){
    const UWorld* World=Asker?Asker->GetWorld():nullptr;
    return World?World->GetGameState<ARaidState>():nullptr;
}
void ARaidState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ARaidState,Began);
    DOREPLIFETIME(ARaidState,Sets);
    DOREPLIFETIME(ARaidState,First);
    DOREPLIFETIME(ARaidState,Shift);
    DOREPLIFETIME(ARaidState,Woken);
    DOREPLIFETIME(ARaidState,Men);
    DOREPLIFETIME(ARaidState,Inside);
    DOREPLIFETIME(ARaidState,Home);
    DOREPLIFETIME(ARaidState,People);
}
void ARaidState::Clear(){
    Began=-1;Woken=0;Sets.Init(0.f,Crews);
    for(auto* List:{&Men,&Inside,&Home,&People})List->Init(0,Crews);
}
float ARaidState::ToGo(int32 Crew) const{
    return Running()&&Sets.IsValidIndex(Crew-1)&&Sets[Crew-1]>0?FMath::Max(0.f,float(Sets[Crew-1]-GetServerWorldTimeSeconds())):0.f;
}
void ARaidState::Start(double When){Began=When;Sets.Init(float(When),Crews);ForceNetUpdate();}
float ARaidState::Age() const{return Running()?FMath::Max(0.f,float(GetServerWorldTimeSeconds()-Began)):0.f;}
float ARaidState::Left() const{return FMath::Max(0.f,Span-Age());}
int32 ARaidState::Phase() const{
    if(!Site::Hospital||!Running())return 0;
    const float A=Age();
    return A>=LastCall?3:A>=Bells||(Woken>0&&A>=Woken&&A<Woken+Toll)?2:A>=Early?1:0;
}
float ARaidState::OpensIn(int32 Way) const{
    if(!Site::Hospital||DW::Hatch(Way))return 0;             // a hatch needs a key and no current
    return FMath::Max(0.f,(Soon(Way)?Early:Late)-Age());
}
bool ARaidState::Shut() const{return Site::Hospital&&Running()&&Age()>Doors;}

// ---------------------------------------------------------------- the crews
bool ARelayMode::Seat(ARunner* R,int32 Wish,int32& Crew,FVector& Start,FRotator& Face){
    auto* S=ARaidState::Of(this);if(!S)return false;
    const bool Person=R->Person();
    if(Person&&S->Shut())return false;
    int32 In[ARaidState::Crews]={},Humans[ARaidState::Crews]={};
    for(TActorIterator<ARunner> I(GetWorld());I;++I)if(*I!=R&&I->Active&&I->CrewId>=1&&I->CrewId<=ARaidState::Crews){In[I->CrewId-1]++;Humans[I->CrewId-1]+=I->Somebody();}       // whoever has lost the line keeps the place
    if(!S->Running()){
        S->Clear();Fallen=0;Stood.Reset();Regulars.Reset();Strays.Reset();Felled.Reset();for(auto& F:Fetched)F.Reset();for(TActorIterator<ARunner> I(GetWorld());I;++I)I->Rode=false;if(!Site::Hospital)Came=false;S->Began=S->GetServerWorldTimeSeconds();S->First=uint8(FMath::RandRange(1,2));S->Shift=!Site::Hospital?0:uint8(FirstGate>=0?FirstGate%ARaidState::Crews:FMath::RandRange(0,ARaidState::Crews-1));FirstGate=-1;
        // The clock starts when the crew has gathered, not while they still shake hands.
        if(Person&&Gather>0)S->Start(S->Began+Gather);
        LastStart=S->Began+Lineup::Longest;
        UE_LOG(LogTemp,Display,TEXT("RAID began first=%d shift=%d"),S->First,S->Shift);
    }else if(const double Least=FMath::Min(S->GetServerWorldTimeSeconds()+FMath::Min(Gather,Lineup::Joins),LastStart);Person&&S->Age()<=0&&S->Began<Least)S->Start(Least);
    int32 Mine=Wish-1;
    if(Mine<0||Mine>=ARaidState::Crews||(Person?Humans[Mine]>=ARaidState::Seats:In[Mine]>=ARaidState::Seats)){
        // Nobody asked for a crew: people come together in threes, then the next crew begins.
        Mine=-1;
        for(int32 i=0;i<ARaidState::Crews;i++)if(Humans[i]&&Humans[i]<ARaidState::Full&&(Mine<0||Humans[i]>Humans[Mine]))Mine=i;
        for(int32 i=0;i<ARaidState::Crews&&Mine<0;i++)if(!Humans[i])Mine=i;
        for(int32 i=0;i<ARaidState::Crews&&Mine<0;i++)if(Humans[i]<ARaidState::Seats)Mine=i;
        if(Mine<0)return false;
    }
    if(Person&&In[Mine]>=ARaidState::Seats){
        // A person takes the place of a computer courier: the one farthest from everybody who could see it go.
        ARunner* Out=nullptr;double Best=-1;
        for(TActorIterator<ARunner> I(GetWorld());I;++I)if(I->Active&&!I->Somebody()&&I->CrewId==Mine+1){
            double Near=1e9;
            for(TActorIterator<ARunner> J(GetWorld());J;++J)if(J->Active&&J->Person())Near=FMath::Min(Near,FVector::Dist(I->GetActorLocation(),J->GetActorLocation()));
            if(Near>Best){Best=Near;Out=*I;}
        }
        if(Out&&Out->LineLost>0)Out->Finish(false);          // more than three minutes without a line: what they had with them stays, and the sum waits
        if(Out){In[Mine]--;S->Men[Mine]--;Out->Destroy();}
    }
    Crew=Mine+1;S->Men[Mine]++;
    if(S->ToGo(Crew)>0&&(Person||Humans[Mine])){
        // Side by side. People stand there at once, the computer's couriers come in from the side.
        uint32 Held=0;for(TActorIterator<ARunner> I(GetWorld());I;++I)if(*I!=R&&I->Active&&I->CrewId==Crew)Held|=1u<<I->LinePlace;
        R->LinePlace=0;while(R->LinePlace<3&&(Held>>R->LinePlace&1))R->LinePlace++;
        FVector Floor=Lineup::Mark(this,Crew,R->LinePlace);if(!Person)Lineup::Wing(this,Crew,R->LinePlace,Floor);
        Start=Floor+FVector(0,0,100);Face=FRotator(0,Lineup::Gate(this,Crew).Yaw,0);
    }else if(Site::Hospital){
        const int32 Gate=(Mine+S->Shift)%Site::Gates;
        // The seat farthest from everybody who already stands there.
        const Site::FMark* Place=nullptr;double Room=-2;       // -2: when every seat is taken to the centimetre, the first one still counts
        for(const auto& P:Site::Starts)if(P.A==Gate){
            double Near=1e9;
            for(TActorIterator<ARunner> I(GetWorld());I;++I)if(*I!=R&&I->Active)Near=FMath::Min(Near,FVector::Dist(P.At(100),I->GetActorLocation()));
            Near=FMath::Min(Near,400.);if(Near>Room+1){Room=Near;Place=&P;}
        }
        Start=Place->At(100);Face=Place->Turn();
    }else{
        const auto C=Lineup::Gate(this,Crew);Face=FRotator(0,C.Yaw,0);
        const int32 n=In[Mine];
        Start=C.Floor+FVector(0,0,114)+Face.RotateVector(FVector(-90.*(n/2),220.*((n+1)/2)*(n%2?1:-1),0));
        const auto* Map=UWalkMap::Of(this);
        if(Map&&Map->Ready()&&(Mine||n)){const int32 At=Map->At(Start-FVector(0,0,90),60);if(At>=0)Start=Map->Spot(At)+FVector(0,0,100);}
    }
    if(Person&&!Muster.Num()&&Bots)CallCrews(Mine);
    return true;
}
// The other places are filled by the computer: the crew of the first person at once, everybody else within the next seconds.
void ARelayMode::CallCrews(int32 Ahead){
    const auto* S=ARaidState::Of(this);if(!S||S->Age()>20)return;
    for(int32 Man=0;Man<ARaidState::Full;Man++)for(int32 i=0;i<ARaidState::Crews;i++){
        const int32 Crew=(Ahead+i)%ARaidState::Crews;
        if(i==0?Man<ARaidState::Full-1:true)Muster.Add(uint8(Crew+1));
    }
    Muster.StableSort([Ahead](uint8 A,uint8 B){return (A==Ahead+1)>(B==Ahead+1);});
    MusterClock=S->ToGo(Ahead+1)>0?.9f:0;
    // Every crew has its own way of doing this. Two are careful and leave with the first lift, two stay long, one or two come for the others.
    TArray<float> Kinds={.05f,.2f,.4f,.55f,.8f,.95f};
    for(int32 i=0;i<ARaidState::Crews;i++){
        const int32 k=FMath::RandRange(0,Kinds.Num()-1);Plans[i]=FCrewPlan();
        Plans[i].Temper=Kinds[k];Plans[i].Patience=FMath::Lerp(420.f,1380.f,Kinds[k])+FMath::FRandRange(0.f,60.f);Kinds.RemoveAt(k);
    }
}
void ARelayMode::Fill(float D){
    if(!Muster.Num()||(MusterClock-=D)>0)return;
    auto* S=ARaidState::Of(this);const int32 Crew=Muster[0];Muster.RemoveAt(0);MusterClock=S&&S->ToGo(Crew)>0&&S->People[Crew-1]?1.35f:.22f;
    int32 In=0;for(TActorIterator<ARunner> I(GetWorld());I;++I)In+=I->Active&&I->CrewId==Crew;
    if(!S||In>=ARaidState::Full)return;
    // A founder's own people come first, then whoever else goes in with this crew.
    const int32 k=Regulars.IndexOfByPredicate([Crew](const FRegular& X){return X.Crew==Crew;});FRegular Kin;if(k!=INDEX_NONE){Kin=Regulars[k];Regulars.RemoveAt(k);}
    ACourierMind::Send(GetWorld(),Crew,In,Kin.Crest,Kin.Raids);
}
void ARelayMode::Tick(float D){
    Super::Tick(D);::Loose::Trample(GetWorld(),D);
    auto* S=ARaidState::Of(this);
    int32 All=0,Persons=0;uint8 In[ARaidState::Crews]={},Humans[ARaidState::Crews]={};
    for(TActorIterator<ARunner> I(GetWorld());I;++I){
        if(!I->Active)continue;
        // Somebody who has lost the line may be back in a moment. For three minutes the run waits for them as if they were here.
        const bool Person=I->Somebody();All++;Persons+=Person;
        if(I->CrewId>=1&&I->CrewId<=ARaidState::Crews){In[I->CrewId-1]++;Humans[I->CrewId-1]+=Person;if(I->Person()&&*I!=ACourierMind::Skin.Get())Plans[I->CrewId-1].Led=true;}        // also where nobody of the computer goes with them
    }
    // What the crews of the computer remember fades, and they fight differently while a person can see it.
    const bool Glance=(StageClock-=D)<=0;if(Glance)StageClock=.5f;
    PeaceTick(D);
    for(int32 i=0;i<ARaidState::Crews;i++){
        auto& P=Plans[i];P.Told+=D;P.Away=FMath::Max(0.f,P.Away-D);P.Fight=FMath::Max(0.f,P.Fight-D*.25f);P.Trail=FMath::Max(0.f,P.Trail-D);P.Alarm=FMath::Max(0.f,P.Alarm-D);
        P.Break=FMath::Max(0.f,P.Break-D);P.Shaken=FMath::Max(0.f,P.Shaken-D);P.Sure=FMath::Max(0.f,P.Sure-D);P.Shy=FMath::Max(0.f,P.Shy-D);
        if(!Glance)continue;
        P.Stage=Raw;
        for(TActorIterator<ARunner> I(GetWorld());I&&!P.Stage;++I)if(I->Active&&I->CrewId==i+1)
            for(TActorIterator<ARunner> J(GetWorld());J&&!P.Stage;++J)P.Stage=J->Active&&J->Somebody()&&FVector::DistSquared(I->GetActorLocation(),J->GetActorLocation())<FMath::Square(5500.);
    }
    if(Glance)for(TActorIterator<ASentry> I(GetWorld());I;++I){
        const bool Was=I->Stage;I->Stage=Attended(I->GetActorLocation());
        if(Was&&!I->Stage)I->Heard=FMath::Min(I->Heard,3.f);                       // the person is gone, so it goes home
    }
    if(S)for(int32 i=0;i<ARaidState::Crews;i++)if(S->Inside[i]!=In[i]||S->People[i]!=Humans[i]){S->Inside[i]=In[i];S->People[i]=Humans[i];S->ForceNetUpdate();}
    if(Persons&&Range){WasActive=true;EmptyTicks=0;RangeTick(D);return;}
    if(Persons){WasActive=true;EmptyTicks=0;Fill(D);if(Strays.Num())Scatter(D);if(Bots&&S&&S->Age()>0){Reinforce(D);Drums(D);}if(Glance)Loose();}
    // Everybody has said that they are ready. No reason to stand around any longer.
    if(const double Soon=S?S->GetServerWorldTimeSeconds()+1.6:0;S&&S->Running()&&S->Began>Soon&&Persons){
        bool All_=true;for(TActorIterator<ARunner> I(GetWorld());I;++I)if(I->Active&&I->CrewId>=1&&I->CrewId<=ARaidState::Crews&&Humans[I->CrewId-1])All_&=I->SaidReady;
        for(const uint8 Crew:Muster)All_&=!Humans[Crew-1];
        if(All_)S->Start(Soon);
    }
    // Nobody is watching any more. The building is swept and filled again for the next run.
    if(!Persons&&(WasActive||All)&&++EmptyTicks>=2){
        WasActive=Range=false;Marks.Reset();Muster.Reset();
        for(TActorIterator<ARunner> I(GetWorld());I;++I)if(!I->Person()&&Cast<ACourierMind>(I->GetController())){auto* C=I->GetController();I->Destroy();C->Destroy();}
        for(TActorIterator<ASentry> It(GetWorld());It;++It)It->Destroy();
        for(TActorIterator<ABoxCache> It(GetWorld());It;++It)It->Destroy();
        ::Loose::Restore(GetWorld());
        if(S){S->Clear();S->ForceNetUpdate();}
        Came=false;
        UE_LOG(LogTemp,Display,TEXT("RAID over"));
        Populate();
    }
}
bool ARelayMode::Attended(const FVector& P) const{
    if(Raw)return true;
    for(TActorIterator<ARunner> I(GetWorld());I;++I)if(I->Active&&I->Somebody()&&FVector::DistSquared(P,I->GetActorLocation())<FMath::Square(6000.))return true;
    return false;
}
int32 ARelayMode::MayLose() const{
    static constexpr float At[]={120,ARaidState::Early,ARaidState::Late,ARaidState::LastCall,ARaidState::Span};static constexpr int32 Many[]={0,3,6,9,10};
    const auto* S=ARaidState::Of(this);const float Age=!S?0:Site::Hospital?S->Age():S->Age()*ARaidState::Span/360;    // the street is over in six minutes
    if(Age<=At[0])return 0;
    for(int32 i=1;i<5;i++)if(Age<At[i])return Many[i-1]+FMath::FloorToInt32((Many[i]-Many[i-1])*(Age-At[i-1])/(At[i]-At[i-1])+.001f);
    return Many[4];
}
bool ARelayMode::MayFall() const{
    if(Raw)return true;
    int32 Down=0;for(TActorIterator<ARunner> I(GetWorld());I;++I)Down+=I->Active&&I->Alias&&I->Fading>0;
    return Fallen+Down<MayLose();
}
ASentry* ARelayMode::Post(const FVector& Floor,float Yaw,int32 Grade,int32 Mind,bool Hollow){
    const FTransform At(FRotator(0,Yaw,0),Floor+FVector(0,0,Grade==6?78:Grade==5?56:Grade==3?167:Grade==2?124:98));
    UClass* What=Grade==6?ADiapason::StaticClass():Grade==5?AKettle::StaticClass():ASentry::StaticClass();
    auto* B=GetWorld()->SpawnActorDeferred<ASentry>(What,At,nullptr,nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
    if(!B)return nullptr;
    B->Grade=Grade;B->Mind=Mind;B->Hollow=Hollow;B->Stage=Attended(Floor);B->FinishSpawning(At);return B;
}
// How far a place is from the next courier on foot, and whether one of them could see somebody appear there.
static double Lonely(const UWorld* World,const UWalkMap& Map,const FVector& P,bool& Seen){
    double Near=1e9;Seen=false;
    for(TActorIterator<ARunner> I(World);I;++I)if(I->Active){
        Near=FMath::Min(Near,Map.Far(P,I->GetActorLocation()-FVector(0,0,90)));
        Seen|=!World->LineTraceTestByChannel(I->ViewOrigin(),P+FVector(0,0,120),ECC_Visibility,FCollisionQueryParams(NAME_None,false,*I));
    }
    return Near;
}
// The hunter. In the hospital she lies in the nursery until the bells ring, or until somebody is loud next door. The street has no nursery:
// there she comes out of the far end of the district when two thirds of the time are gone.
AVielle* ARelayMode::Nest(const FVector& Floor,float Yaw){
    const FTransform At(FRotator(0,Yaw,0),Floor+FVector(0,0,96));
    auto* V=GetWorld()->SpawnActorDeferred<AVielle>(AVielle::StaticClass(),At,nullptr,nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
    if(V){V->Stage=Attended(Floor);V->FinishSpawning(At);}
    return V;
}
void ARelayMode::Loose(){
    const auto* S=ARaidState::Of(this);const auto* Map=UWalkMap::Of(this);const bool Soon=Huntress>0;
    if(Came||!Huntress||!S||!S->Running()||!Map||!Map->Ready()||S->Age()<(Soon?2.f:216.f))return;
    const ARunner* Them=nullptr;for(TActorIterator<ARunner> I(GetWorld());I&&!Them;++I)if(I->Active&&I->Person())Them=*I;
    if(!Them)return;
    const FVector Here=Them->GetActorLocation()-FVector(0,0,90);FRandomStream Dice(FMath::Rand());FVector Best;double Top=-1e9;
    for(int32 i=0;i<24;i++){
        FVector P;if(!Map->Stroll(Here,Soon?2900:8200,58,Dice,P))continue;
        bool Seen;const double L=Lonely(GetWorld(),*Map,P,Seen);if(L<(Soon?1000:3000))continue;
        const double Score=(Seen?-6000:0)-FMath::Abs(L-(Soon?1900:5200));if(Score>Top){Top=Score;Best=P;}
    }
    if(Top<-1e8)return;
    Came=true;
    if(auto* V=Nest(Best,(Here-Best).Rotation().Yaw))V->Wake(FVector::ZeroVector,true);
}
void ARelayMode::Reinforce(float D){
    const auto* S=ARaidState::Of(this);const auto* Map=UWalkMap::Of(this);
    if(!Site::Hospital||!S||!S->Running()||S->Age()<75||!Map||!Map->Ready()||(SendClock-=D)>0)return;
    static constexpr int32 Many[]={24,26,32,38};static constexpr float Pause[]={30,24,16,11},Rests=130;
    const int32 Phase=S->Phase();SendClock=Pause[Phase]*FMath::FRandRange(.7f,1.3f);
    TArray<FVector> Held;for(TActorIterator<ASentry> I(GetWorld());I;++I)if(I->Hull>0&&I->Grade<4)Held.Add(I->Beat.IsZero()?I->GetActorLocation():I->Beat);
    // Whoever breaks a machine has a while without it: nobody new is sent to that post for two minutes. So a crew can clear a part of the building and search it.
    const int32 Posts=UE_ARRAY_COUNT(Site::Guards);if(Stood.Num()!=Posts)Stood.Init(S->Age(),Posts);
    auto Kept=[&](const Site::FMark& P){for(const auto& H:Held)if(FVector::Dist(H,P.At(90))<=900)return true;return false;};
    for(int32 i=0;i<Posts;i++)if(Kept(Site::Guards[i]))Stood[i]=S->Age();
    if(Held.Num()>=Many[Phase])return;
    // It comes in somewhere out of sight and walks to a post nobody holds any more. Late in the run that is where the people are.
    const Site::FMark *From=nullptr,*To=nullptr;double Best=-1e9;
    for(int32 i=0;i<7;i++){
        const auto& P=Site::Guards[FMath::RandRange(0,int32(UE_ARRAY_COUNT(Site::Guards))-1)];bool Seen;
        const double L=Lonely(GetWorld(),*Map,P.At(4),Seen);if(Seen||L<2600)continue;
        const double W=-FMath::Abs(L-4200);if(W>Best){Best=W;From=&P;}
    }
    if(!From)return;
    Best=1e9;
    for(int32 i=0;i<Posts;i++){
        const auto& P=Site::Guards[i];if(P.A==3||&P==From||S->Age()-Stood[i]<Rests)continue;
        bool Seen=false;const double L=FMath::FRandRange(0.f,3000.f)+(Phase>=2?Lonely(GetWorld(),*Map,P.At(4),Seen):FVector::Dist(P.At(),From->At())*.4);
        if(L<Best){Best=L;To=&P;}
    }
    if(!To)return;
    const int32 Grade=FMath::FRand()<(Phase>=2?.12f:.05f)?2:FMath::FRand()<.3f?1:0;
    const int32 n=Map->At(From->At(4),Grade>=2?90:39);if(n<0)return;
    if(auto* B=Post(Map->Spot(n),From->Yaw,Grade,FMath::RandRange(0,7),true))B->Beat=To->At(4);
}
// The pipe with the lamp holds one of the long corridors and one end of the warehouse, every run another one. Whoever sees its light goes another way, or together.
void ARelayMode::Perch(){
    for(int32 Group=0;Group<2;Group++){
        TArray<const Site::FMark*> All;for(const auto& P:Site::Perches)if(P.A==Group)All.Add(&P);
        if(All.Num()<1)continue;
        const auto& P=*All[FMath::RandRange(0,All.Num()-1)];if(auto* B=Post(P.At(),P.Yaw,6,8,true))B->Lane[0]=P.At()+P.Turn().Vector()*3000+FVector(0,0,80);
    }
}
// The drums. Two of them when the crews leave their corners, two more with the bells. They come out of nowhere anybody could see, and roll a round where no pipe stands.
void ARelayMode::Drums(float D){
    const auto* S=ARaidState::Of(this);const auto* Map=UWalkMap::Of(this);if(!Site::Hospital||!S||!S->Running()||!Map||!Map->Ready())return;
    const int32 Want=S->Age()<ARaidState::Own?0:S->Age()<ARaidState::Bells?2:4;if(Rolling>=Want||(DrumClock-=D)>0)return;
    DrumClock=3;const Site::FMark *From=nullptr,*To=nullptr;double Best=-1;
    const int32 Ends=UE_ARRAY_COUNT(Site::Rounds);
    // Hospital and warehouse take turns. If somebody has every free corridor of the one in sight, it comes in the other: a crew that camps at a door must not keep it away.
    for(int32 Turn=0;Turn<2&&!From;Turn++)for(int32 i=0;i<Ends;i++){
        const auto& P=Site::Rounds[i];const auto& O=Site::Rounds[i^1];if(P.A!=((Rolling+Turn)&1))continue;
        bool Held=false;for(TActorIterator<ASentry> I(GetWorld());I;++I)if(I->Hull>0&&I->Grade>=5)Held|=I->Grade==5?I->Lane[0].Equals(P.At(),60)||I->Lane[1].Equals(P.At(),60):FVector::Dist(I->GetActorLocation(),FMath::ClosestPointOnSegment(I->GetActorLocation(),P.At(),O.At()))<900;
        if(Held)continue;
        bool Seen;const double L=Lonely(GetWorld(),*Map,P.At(4),Seen);if(Seen||L<2400)continue;
        const double W=FMath::FRand();if(W>Best){Best=W;From=&P;To=&O;}
    }
    if(!From)return;
    if(auto* B=Post(From->At(),From->Yaw,5,8,true)){
        B->Lane[0]=From->At();B->Lane[1]=To->At();B->Leg=0;Rolling++;
        UE_LOG(LogTemp,Display,TEXT("DRUM rolls round=%d from=%.0f %.0f age=%.0f"),From->B,From->X,From->Y,S->Age());
    }
}
// Calling the lift wakes two of them. They come from around a corner, never out of thin air in front of somebody.
void ARelayMode::Ambush(int32 Way,const FVector& Caller){
    const auto* Map=UWalkMap::Of(this);if(!Map||!Map->Ready())return;
    static int32 Beat=0;FRandomStream Dice(++Beat*7919+Way);
    const FVector Lift=DW::Exit(Way);
    // When the building has already sent everybody it has, the two who stand nearest come, and nobody new.
    TArray<ASentry*> Here;for(TActorIterator<ASentry> I(GetWorld());I;++I)if(I->Hull>0)Here.Add(*I);
    if(Here.Num()>=Crowd){
        Here.RemoveAll([](const ASentry* S){return S->Grade>2||S->Chasing||S->Dormant()||S->Dummy;});
        Here.Sort([&](const ASentry& A,const ASentry& B){return FVector::DistSquared(A.GetActorLocation(),Lift)<FVector::DistSquared(B.GetActorLocation(),Lift);});
        for(int32 i=0;i<FMath::Min(2,Here.Num());i++)Here[i]->Listen(Caller,60000);
        return;
    }
    for(int32 N=1;N<=2;N++){
        FVector Best;double Score=-1;
        for(int32 i=0;i<24;i++){
            FVector P;if(!Map->Stroll(Lift,2600,40,Dice,P))continue;
            const double L=Map->Far(Lift,P);if(L<1300)continue;
            bool Seen=false;double Near=1e9;
            for(TActorIterator<ARunner> I(GetWorld());I;++I)if(I->Active){
                const FVector Eyes=I->ViewOrigin();Near=FMath::Min(Near,FVector::Dist(Eyes,P));
                Seen|=!GetWorld()->LineTraceTestByChannel(Eyes,P+FVector(0,0,120),ECC_Visibility,FCollisionQueryParams(NAME_None,false,*I));
            }
            if(Near<900)continue;
            const double S=(Seen?0:4000)-FMath::Abs(L-2000);
            if(S>Score||Score<0){Score=FMath::Max(S,0.);Best=P;}
        }
        if(Score<0)continue;
        if(auto* B=Post(Best,(Lift-Best).Rotation().Yaw,N==1?0:1,(3+N)%8,true))B->Listen(Caller,9000);
    }
}
