// The bell: who hears it, who answers, how long the peace holds, and what it costs to break it.
#include "stage.h"
#include "Raid.h"
#include "Mind.h"
#include "Walk.h"
#include "Parley.h"
using namespace Stage;
struct FMeet
{
    Raid R;ARelayPilot* P;ARunner* M;ARunner* Them=nullptr;ACourierMind* Mind=nullptr;FVector Here;
    // Two in the longest corridor, so many centimetres apart, and nothing between them.
    explicit FMeet(double Gap=1500,float Temper=.2f):R(NM_ListenServer,true,TEXT("?Bots=0")),P(R.Join(true)),M(nullptr),Here(-6300,20,96){
        R.Run(.4);Stage::Paths(UWalkMap::Of(R.Mode));P->Pick(0);R.Run(.5);M=R.Man(0);Clean();auto* S=ARaidState::Of(M);R.W->Time_+=200-S->Age();M->TimeLeft=1e6;M->Landed=9;Clean();
        M->TeleportTo(Here,FRotator::ZeroRotator);P->SetControlRotation(FRotator::ZeroRotator);
        Mind=ACourierMind::Send(R.W,3,0);Them=Mind?Cast<ARunner>(Mind->GetPawn()):nullptr;if(!Them)return;
        Them->TeleportTo(Here+FVector(Gap,0,0),FRotator(0,180,0));Mind->SetControlRotation(FRotator(0,180,0));Plan().Temper=Temper;Plan().Patience=9999;Plan().Bell=999;Hold();
    }
    FCrewPlan& Plan(){return R.Mode->Plans[2];}
    FCrewPlan& Own(){return R.Mode->Plans[M->CrewId-1];}
    void Clean(){for(auto* G:R.Find<ASentry>())G->Destroy();for(auto* C:R.Find<ABoxCache>())C->Destroy();}
    void Hold(){Them->SetActorTickEnabled(true);}
    void Run(double T){for(double t=0;t<T-1e-6;t+=.1){Clean();R.Run(.1);}}
};
TEST(parley_a_bell_is_answered){
    int Yes=0,Lies=0;double Mean=0;const int Many=24;
    for(int i=0;i<Many;i++){FMeet W(1500,.2f);EXPECT(W.Them);if(!W.Them)return;FMath::RandInit(977*i+5);W.M->Act(25);double T=0;while(T<3&&!W.M->Truce){W.Run(.1);T+=.1;}if(W.M->Truce){Yes++;Mean+=T;Lies+=W.Plan().Lies;EXPECT(W.M->Truce==1<<3);EXPECT(W.Own().Peace[3]>40);EXPECT(W.Plan().Peace[W.M->CrewId]>4);EXPECT(W.P->Notice.Contains(TEXT("ring back")));}}
    EXPECT(Yes>=Many*.7);EXPECT(Lies==0);Note=Text("%d of %d careful crews ring back, after %.1f s on average",Yes,Many,Mean/FMath::Max(1,Yes));
}
TEST(parley_the_bold_answer_less_and_some_lie){
    int Yes=0,Lies=0;const int Many=40;
    for(int i=0;i<Many;i++){FMeet W(1500,.95f);if(!W.Them)return;W.Mind->Foe.Reset();FMath::RandInit(131*i+17);W.M->Act(25);W.R.Mode->Plans[2].Fight=0;double T=0;while(T<2.2&&!W.M->Truce){W.M->Hp=100;W.M->Invulnerable=9;W.Run(.1);T+=.1;}if(W.M->Truce){Yes++;Lies+=W.Plan().Lies;if(W.Plan().Lies)EXPECT(W.Plan().Peace[W.M->CrewId]<11.1f);}}
    EXPECT(Yes>=Many*.15);EXPECT(Yes<=Many*.75);Note=Text("%d of %d bold crews ring back, %d of those do not mean it",Yes,Many,Lies);
}
// Out of earshot, or behind too many walls, nobody answers.
TEST(parley_is_not_heard_far_away){
    FMeet W(3600,.1f);if(!W.Them)return;W.M->Act(25);W.Run(2);EXPECT(!W.M->Truce);EXPECT(W.Plan().Asked[W.M->CrewId]<=0);
    EXPECT(Parley::Hears(W.R.W,W.Here,W.Here+FVector(2400,0,0)));EXPECT(!Parley::Hears(W.R.W,W.Here,W.Here+FVector(2700,0,0)));EXPECT(!Parley::Hears(W.R.W,W.Here,FVector(-6400,-3200,96)));
}
// While it holds they look at each other and that is all, even an arm's length away. Without it a bold one shoots.
TEST(parley_holds_the_fire){
    int Shots[2]={};
    for(int k=0;k<2;k++)for(int s=0;s<4;s++){FMeet W(900,.95f);if(!W.Them)return;FMath::RandInit(71*s+3);W.Mind->Dice.Initialize(71*s+3);if(k){W.Plan().Peace[W.M->CrewId]=45;W.Own().Peace[3]=45;}for(double t=0;t<9;t+=.1){const int32 Had=W.Them->Magazine;W.M->Hp=100;W.M->Invulnerable=9;W.Run(.1);Shots[k]+=FMath::Max(0,Had-W.Them->Magazine);}}
    EXPECT(Shots[0]>20);EXPECT(Shots[1]==0);Note=Text("in nine seconds, four times: %d rounds without the peace, %d with it",Shots[0],Shots[1]);
}
TEST(parley_a_shot_ends_it_for_good){
    FMath::RandInit(5);FMeet W(1200,.1f);if(!W.Them)return;W.Plan().Peace[W.M->CrewId]=45;W.Own().Peace[3]=45;W.Run(.3);EXPECT(W.M->Truce==1<<3);
    W.Them->TakeHit(12,W.M);W.Run(.2);EXPECT(!W.M->Truce);EXPECT(W.Plan().Cross>>W.M->CrewId&1);EXPECT(W.P->Notice.Contains(TEXT("will not believe you")));
    // Ring as much as one likes.
    for(int i=0;i<6;i++){W.M->Hp=100;W.M->Invulnerable=9;W.M->Act(25);W.Run(1.4);EXPECT(!W.M->Truce);}
    // And whoever rings first and then shoots before anybody has answered has said the same.
    FMeet V(1200,.1f);if(!V.Them)return;V.M->Act(25);V.Them->TakeHit(12,V.M);V.Run(2.5);EXPECT(!V.M->Truce);EXPECT(V.Plan().Cross>>V.M->CrewId&1);
}
// It runs out by itself. Another ring keeps it going.
TEST(parley_runs_out){
    FMeet W(1200,.1f);if(!W.Them)return;W.Plan().Peace[W.M->CrewId]=2;W.Own().Peace[3]=2;W.Run(1);EXPECT(W.M->Truce);W.M->Act(25);W.Run(.2);EXPECT(W.Own().Peace[3]>44);EXPECT(W.Plan().Peace[W.M->CrewId]>44);
    W.Plan().Peace[W.M->CrewId]=W.Own().Peace[3]=.5f;W.Run(.8);EXPECT(!W.M->Truce);
}
// They ring first, and a person can answer.
TEST(parley_a_person_can_ring_back){
    int Rang=0,Peace=0;const int Many=12;
    for(int i=0;i<Many;i++){FMeet W(1600,.05f);if(!W.Them)return;FMath::RandInit(313*i+1);W.Mind->Dice.Initialize(313*i+1);W.Plan().Bell=0;double T=0;while(T<8&&!W.M->Calls){W.Run(.1);T+=.1;}if(!W.M->Calls)continue;Rang++;EXPECT(W.M->Calls==1<<3);EXPECT(W.P->BellShow>0);EXPECT(W.P->Notice.Contains(TEXT("A bell.")));W.R.Press(W.P,EKeys::N);W.Run(.2);W.R.Release(W.P,EKeys::N);W.Run(.2);Peace+=W.M->Truce==1<<3;}
    EXPECT(Rang>=5);EXPECT(Peace==Rang);Note=Text("%d of %d careful crews ring by themselves; one key and there was peace %d times",Rang,Many,Peace);
}
