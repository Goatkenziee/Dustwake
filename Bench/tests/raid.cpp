// The raid itself: six crews, their gates, the clock, the lifts, and the computer couriers that fill the empty places.
#include "stage.h"
#include "Raid.h"
#include "Mind.h"
#include "Carry.h"
using namespace Stage;
static ARaidState* State(Raid& R){return ARaidState::Of(R.Mode);}
// The walk map at once: spread over frames it takes as long as the machine is busy, and every run would be another raid.
static void Measure(Raid& R){R.Run(.1);Stage::Paths(UWalkMap::Of(R.Mode));}
static void Go(ARunner* M,int32 Crew=0){M->Enter(0,0,0,Crew,0,false);}
static double Apart(const AActor* A,const AActor* B){return FVector::Dist(A->GetActorLocation(),B->GetActorLocation());}

TEST(raid_people_come_together){
    Raid R(NM_ListenServer,true);Measure(R);
    for(int i=0;i<7;i++){R.Join();Go(R.Man(i));}
    int In[7]={};for(int i=0;i<7;i++){EXPECT(R.Man(i)->Active);EXPECT(R.Man(i)->CrewId>=1&&R.Man(i)->CrewId<=6);In[R.Man(i)->CrewId]++;}
    EXPECT(In[1]==3);EXPECT(In[2]==3);EXPECT(In[3]==1);
    double Same=0,Other=1e9;
    for(int i=0;i<7;i++)for(int j=0;j<i;j++){
        const double L=Apart(R.Man(i),R.Man(j));
        if(R.Man(i)->CrewId==R.Man(j)->CrewId){Same=std::max(Same,L);EXPECT(L>75);}else Other=std::min(Other,L);
    }
    EXPECT(Same<900);EXPECT(Other>1500);
    // Everybody looks into the building, not at a wall behind them.
    for(int i=0;i<7;i++){
        auto* M=R.Man(i);const FVector Eyes=M->ViewOrigin();FHitResult H;
        const bool Wall=R.W->LineTraceSingleByChannel(H,Eyes,Eyes+M->GetControlRotation().Vector()*260,ECC_Visibility,FCollisionQueryParams(NAME_None,false,M))&&!Cast<ARunner>(H.GetActor());
        EXPECT(!Wall);if(Wall)Note+=Text(" [%d of crew %d at %.0f %.0f %.0f yaw %.0f sees %s %.0f cm away]",i,M->CrewId,M->GetActorLocation().X,M->GetActorLocation().Y,M->GetActorLocation().Z,M->GetControlRotation().Yaw,H.GetActor()?Bench::Narrow(*H.GetActor()->GetClass()->GetName()).c_str():"-",H.Distance);
        const auto* Gate=std::find_if(std::begin(Site::Starts),std::end(Site::Starts),[&](const Site::FMark& P){return FVector::Dist2D(P.At(0),M->GetActorLocation())<60;});
        EXPECT(Gate!=std::end(Site::Starts));if(Gate!=std::end(Site::Starts))EXPECT_NEAR(FRotator::NormalizeAxis(M->GetControlRotation().Yaw-Gate->Yaw),0,.5);
    }
    R.Run(1);for(int i=0;i<7;i++)EXPECT(R.Man(i)->GetCharacterMovement()->IsMovingOnGround());
    Note+=Text("mates within %.0f m, other crews at least %.0f m away",Same/100,Other/100);
}
TEST(raid_chosen_crew){
    Raid R(NM_ListenServer,true);Measure(R);
    for(int i=0;i<5;i++){R.Join();Go(R.Man(i),4);}
    for(int i=0;i<4;i++)EXPECT(R.Man(i)->CrewId==4);
    EXPECT(R.Man(4)->Active);EXPECT(R.Man(4)->CrewId!=4);     // four is the most a crew can be
}
// Only the clock matters here: no guards, and big steps.
static void Hush(Raid& R){for(auto* G:R.Find<ASentry>())G->Destroy();}
TEST(raid_clock_and_lifts){
    Raid R(NM_ListenServer,true);Measure(R);Hush(R);auto* S=State(R);
    EXPECT(S!=nullptr);if(!S)return;
    EXPECT(!S->Running());EXPECT(S->Phase()==0);
    R.Join();auto* M=R.Man(0);Go(M);
    EXPECT(S->Running());EXPECT_NEAR(M->TimeLeft,ARaidState::Span,.1);EXPECT(!S->Open(1));EXPECT(!S->Open(2));
    const int F=S->First,L=3-F;
    // Too early: the lift says how long it takes.
    M->SetActorLocation(DW::Exit(F)+FVector(0,0,100));R.Run(.2);EXPECT(M->LiftHere()==F);
    M->Act(1);EXPECT(M->Lift<=0);
    M->TimeLeft=1e6;                                        // the courier only watches here
    R.Until(ARaidState::Early+60,[&]{return S->Open(F);},.1);EXPECT_NEAR(S->Age(),ARaidState::Early,.2);EXPECT(!S->Open(L));EXPECT(S->Phase()==1);
    R.Until(500,[&]{return S->Open(L);},.1);EXPECT_NEAR(S->Age(),ARaidState::Late,.2);
    R.Until(500,[&]{return S->Phase()==2;},.1);EXPECT_NEAR(S->Age(),ARaidState::Bells,.2);
    R.Until(500,[&]{return S->Phase()==3;},.1);EXPECT_NEAR(S->Age(),ARaidState::LastCall,.2);
    Note=Text("the first lift is %d",F);
}
TEST(raid_doors_shut){
    Raid R(NM_ListenServer,true);Measure(R);Hush(R);
    R.Join();Go(R.Man(0));R.Man(0)->TimeLeft=1e6;R.Join();R.Join();
    R.Run(300,.1);Go(R.Man(1));EXPECT(R.Man(1)->Active);EXPECT_NEAR(R.Man(1)->TimeLeft,ARaidState::Span-300,1);
    R.Run(70,.1);Go(R.Man(2));EXPECT(!R.Man(2)->Active);EXPECT(R.Pilots[2]->Screen==1);
}
TEST(raid_lift_takes_the_crew){
    Raid R(NM_ListenServer,true);Measure(R);auto* S=State(R);
    for(int i=0;i<4;i++){R.Join();Go(R.Man(i),i<3?2:5);R.Man(i)->Maximum=R.Man(i)->Hp=9999;}
    Hush(R);
    R.W->Time_+=ARaidState::Early+1;const FVector E=DW::Exit(S->First);
    for(int i=0;i<4;i++)R.Man(i)->SetActorLocation(E+FVector(i*140-200,0,100));
    R.Man(1)->Hp=1;R.Man(1)->TakeHit(500,nullptr);EXPECT(R.Man(1)->Fading>0);
    R.Run(.2);R.Man(0)->Act(1);EXPECT(R.Man(0)->Lift>9);R.Run(.2);EXPECT(R.Man(2)->Lift>9);EXPECT(R.Man(3)->Lift<=0);
    R.Run(16.4);                                            // ten seconds until it is there, and then the ride
    for(int i=0;i<3;i++)EXPECT(!R.Man(i)->Active);
    EXPECT(R.Man(3)->Active);                               // another crew stays where it is
    EXPECT(S->Home[1]==3);
}
TEST(raid_place_is_filled_again){
    Raid R(NM_ListenServer,true);Measure(R);R.Join();
    const size_t Boxes=R.Find<ABoxCache>().size(),Guards=R.Find<ASentry>().size();
    for(int n=0;n<2;n++){
        Go(R.Man(0));R.Run(1);EXPECT(State(R)->Running());
        for(auto* B:R.Find<ABoxCache>())B->Destroy();
        for(auto* G:R.Find<ASentry>())G->Destroy();
        R.Man(0)->Act(99);R.Run(.5);
        EXPECT(!State(R)->Running());EXPECT(R.Find<ASentry>().size()==Guards);EXPECT(R.Find<ABoxCache>().size()>Boxes/2);
    }
}
TEST(raid_computer_fills_the_crews){
    for(bool Hospital:{true,false}){
        Raid R(NM_ListenServer,Hospital,TEXT("?Bots=1"));Measure(R);R.Join(true);Go(R.Man(0));
        EXPECT(R.Until(6,[&]{int N=0;for(auto* M:R.Find<ARunner>())N+=M->Active;return N==18;}));
        int In[7]={},All=0;double Mates=0;
        const auto* Map=UWalkMap::Of(R.Mode);
        for(auto* M:R.Find<ARunner>())if(M->Active){
            All++;EXPECT(M->CrewId>=1&&M->CrewId<=6);In[M->CrewId]++;
            EXPECT(M->GetActorLocation().Z>-50);EXPECT(M->Person()==(M==R.Man(0)));EXPECT((M->Alias>0)==(M!=R.Man(0)));
            EXPECT(Map->At(M->GetActorLocation()-FVector(0,0,80))>=0);
            if(M->CrewId==R.Man(0)->CrewId)Mates=std::max(Mates,Apart(M,R.Man(0)));
        }
        EXPECT(All==18);for(int i=1;i<=6;i++)EXPECT(In[i]==3);
        EXPECT(Mates<1600);
        // Leaving ends the run for the computer as well.
        R.Man(0)->Act(99);R.Run(1);int Left=0;for(auto* M:R.Find<ARunner>())Left+=M->Active;EXPECT(Left==0);EXPECT(R.Find<ACourierMind>().empty());
    }
}
// Four people press start in the same second, and somebody already stands on every one of the four places.
TEST(raid_a_taken_place_is_no_place_under_the_floor){
    for(bool Hospital:{true,false}){
        Raid R(NM_ListenServer,Hospital);Measure(R);for(int i=0;i<8;i++)R.Join();
        for(int i=0;i<4;i++)R.Man(i)->Enter(0,0,0,2,0,false);
        FVector At[4];for(int i=0;i<4;i++)At[i]=R.Man(i)->GetActorLocation();
        for(int i=0;i<4;i++)R.Man(i)->CrewId=5;                  // the same gate again, and nobody has moved yet
        for(int i=4;i<8;i++)R.Man(i)->Enter(0,0,0,2,0,false);
        const auto* Map=UWalkMap::Of(R.Mode);
        for(int i=4;i<8;i++){
            const FVector A=R.Man(i)->GetActorLocation();
            EXPECT(R.Man(i)->Active);EXPECT(FVector::Dist2D(A,At[0])<1500);EXPECT(std::fabs(A.Z-At[0].Z)<60);EXPECT(Map->At(A-FVector(0,0,90))>=0);
            for(int k=0;k<i;k++)EXPECT(FVector::Dist2D(A,R.Man(k)->GetActorLocation())>60);
        }
        R.Run(1);for(int i=0;i<8;i++)EXPECT(std::fabs(R.Man(i)->GetActorLocation().Z-At[0].Z)<60);
    }
}
TEST(raid_people_take_places_of_the_computer){
    Raid R(NM_ListenServer,true,TEXT("?Bots=1"));Measure(R);R.Join(true);Go(R.Man(0));R.Run(6);
    const int Crew=R.Man(0)->CrewId;
    for(int i=1;i<4;i++){R.Join();Go(R.Man(i));EXPECT(R.Man(i)->CrewId==(i<3?Crew:R.Man(i)->CrewId));R.Run(.3);}
    int In=0,Persons=0;for(auto* M:R.Find<ARunner>())if(M->Active&&M->CrewId==Crew){In++;Persons+=M->Person();}
    EXPECT(In<=4);EXPECT(Persons==3);EXPECT(R.Man(3)->CrewId!=Crew);
}
TEST(raid_street_crews){
    Raid R(NM_ListenServer,false);Measure(R);
    for(int i=0;i<18;i++){R.Join();Go(R.Man(i));}
    double Other=1e9;
    for(int i=0;i<18;i++)for(int j=0;j<i;j++)if(R.Man(i)->CrewId!=R.Man(j)->CrewId)Other=std::min(Other,Apart(R.Man(i),R.Man(j)));else EXPECT(Apart(R.Man(i),R.Man(j))>75);
    EXPECT(Other>4000);
    R.Run(1);
    for(int i=0;i<18;i++){auto* M=R.Man(i);EXPECT(M->GetCharacterMovement()->IsMovingOnGround());EXPECT(std::fabs(M->GetActorLocation().Z-96)<60);
        FHitResult H;const FVector Eyes=M->ViewOrigin();EXPECT(!R.W->LineTraceTestByChannel(Eyes,Eyes+M->GetControlRotation().Vector()*200,ECC_Visibility,FCollisionQueryParams(NAME_None,false,M)));}
    Note=Text("crews at least %.0f m apart",Other/100);
}
