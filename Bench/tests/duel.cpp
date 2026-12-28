// How long a fight between two people lasts when every round hits: long enough to turn round and answer, short enough to matter.
#include "stage.h"
#include "Raid.h"
#include "Arsenal.h"
#include "Walk.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
using namespace Stage;
static double Duel(int Key,double Gap,double Up,int& Rounds){
    Raid R(NM_ListenServer,true,TEXT("?Bots=0"));auto* P=R.Join(true);auto* Q=R.Join(false);R.Run(.6);P->Pick(0);R.Run(.3);
    auto *M=R.Man(0),*N=R.Man(1);N->Enter(0,0,0,2,0,false);R.Run(.3);(void)Q;for(auto* S:R.Find<ASentry>())S->Destroy();M->Act(Key);R.Run(1);
    M->SetActorLocation(FVector(-6300,0,96));N->SetActorLocation(FVector(-6300+Gap,0,96));M->Invulnerable=N->Invulnerable=0;
    // They look at each other. From the side an arm hangs in front of the hip, and an arm counts for less.
    if(auto* C=N->GetController())C->SetControlRotation(FRotator(0,180,0));N->SetActorRotation(FRotator(0,180,0));R.Run(.5);M->Magazine=M->MagSize();
    // Over the sights, and a hand that holds the climbing gun on its mark: this is about the guns, not about the hands.
    const FVector To=N->GetActorLocation()+FVector(0,0,Up);const int Had=M->Magazine;double t=0,First=-1;
    auto Hold=[&]{const FRotator Off=(M->HeldAim()-P->GetControlRotation()).GetNormalized(),Want=(To-M->ViewOrigin()).Rotation();P->SetControlRotation(FRotator(Want.Pitch-Off.Pitch,Want.Yaw-Off.Yaw,0));};
    R.Press(P,EKeys::RightMouseButton);for(int i=0;i<90;i++){Hold();R.Run(1/120.-1e-5,1/120.);}R.Press(P,EKeys::LeftMouseButton);
    for(;t<9&&N->Fading<=0&&N->Active;t+=1/120.){Hold();if(M->Magazine==0)break;R.Run(1/120.-1e-5,1/120.);if(First<0&&M->Magazine<Had)First=t;}
    Rounds=Had-M->Magazine;return N->Fading>0||!N->Active?t-First:99;
}
static void Gun(const char* Name,int Key,double Gap,bool Heads,std::string& Note){
    int n=0,h=0;const double Body=Duel(Key,Gap,0,n),Head=Heads?Duel(Key,Gap,78,h):0;
    Note=Text("%s: %.2f s with %d rounds%s",Name,Body,n,Heads?Text(", at the head %.2f s with %d",Head,h).c_str():"");EXPECT(Body>1.1);EXPECT(Body<2.4);EXPECT(Head<Body);
}
TEST(duel_cinder){Gun("CINDER",10,900,true,Note);}
TEST(duel_vespers){Gun("VESPERS",11,300,false,Note);}
TEST(duel_knell){Gun("KNELL",12,900,true,Note);}
TEST(duel_timmy){Gun("TIMMY II",13,900,true,Note);}
TEST(duel_wren){Gun("WREN",15,900,true,Note);}
TEST(duel_rush){Gun("RUSH-9",17,900,true,Note);}
TEST(duel_oxide){Gun("OXIDE",18,900,true,Note);}
TEST(duel_ripsaw){Gun("RIPSAW-9",47,700,true,Note);}
TEST(duel_tocsin){Gun("TOCSIN",48,900,true,Note);}
TEST(duel_litany){Gun("LITANY",49,300,false,Note);}
