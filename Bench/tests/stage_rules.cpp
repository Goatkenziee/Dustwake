// What goes on where nobody is looking: the computer's crews may lose people there, but only a few by a given minute, and guards keep their posts.
#include "stage.h"
#include "Raid.h"
#include "Mind.h"
using namespace Stage;
static ACourierMind* Man(Raid& R,int Crew,int Place,const FVector& At){auto* M=ACourierMind::Send(R.W,Crew,Place);if(M)M->GetPawn()->SetActorLocation(At);return M;}
static void Empty(Raid& R){R.Run(.1);Stage::Paths(UWalkMap::Of(R.Mode));for(auto* G:R.Find<ASentry>())G->Destroy();}
TEST(unseen_the_budget_grows_with_the_clock){
    Raid R(NM_ListenServer,true,TEXT("?Bots=0"));Empty(R);R.Join(true);R.Man(0)->Enter(0,0,0,1,0,false);R.Run(.1);
    const double Zero=R.W->Time_;std::string S;int Last=0;
    for(double t:{0.,100.,200.,330.,500.,780.,1380.,1550.}){R.W->Time_=Zero+t;const int n=R.Mode->MayLose();S+=Text(" %.0f:%d",t,n);EXPECT(n>=Last);Last=n;}
    Note=S;R.W->Time_=Zero;EXPECT(R.Mode->MayLose()==0);R.W->Time_=Zero+ARaidState::Early+1;EXPECT(R.Mode->MayLose()==3);R.W->Time_=Zero+1550;EXPECT(R.Mode->MayLose()>=9);EXPECT(R.Mode->MayLose()<=10);
}
// Two crews in the same room. Far from every person nobody dies in the first minutes, and they let go of each other.
static void Meet(bool Watched,double Age,int& Dead,int& Shots,float& Low){
    Raid R(NM_ListenServer,true,TEXT("?Bots=0"));Empty(R);FMath::RandInit(4);R.Join(true);auto* P=R.Man(0);P->Enter(0,0,0,1,0,false);P->Maximum=P->Hp=2000000000;
    P->SetActorLocation(Watched?FVector(5200,2300,100):FVector(-8090,-2870,580));R.Run(.2);R.W->Time_+=Age;
    std::vector<ARunner*> All;for(int i=0;i<3;i++)for(int c=0;c<2;c++){auto* M=Man(R,3+c,i,FVector(3300+c*2100,-200+i*180,100));if(M){All.push_back(Cast<ARunner>(M->GetPawn()));M->SetControlRotation(FRotator(0,c?180:0,0));}}
    R.Mode->Plans[2].Temper=R.Mode->Plans[3].Temper=1;R.Mode->Plans[2].Patience=R.Mode->Plans[3].Patience=1e9;
    Dead=0;Shots=0;Low=1e9;std::map<ARunner*,int> Mag;
    for(double t=0;t<45;t+=.1){R.Run(.1,.05);for(auto* A:All){if(Mag.count(A)&&A->Magazine<Mag[A])Shots+=Mag[A]-A->Magazine;Mag[A]=A->Magazine;if(A->Active)Low=FMath::Min(Low,float(A->Hp));}}
    for(auto* A:All)Dead+=!A->Active;
}
TEST(unseen_nobody_dies_too_early){int Dead,Shots;float Low;Meet(false,60,Dead,Shots,Low);Note=Text("%d dead, %d rounds, lowest health %.0f",Dead,Shots,Low);EXPECT(Dead==0);EXPECT(Low>=20);}
TEST(unseen_some_die_later){int Dead,Shots;float Low;Meet(false,700,Dead,Shots,Low);Note=Text("%d dead, %d rounds, lowest health %.0f",Dead,Shots,Low);EXPECT(Dead<=6);EXPECT(Shots>20);}
TEST(seen_they_fight_for_real){int Dead,Shots;float Low;Meet(true,60,Dead,Shots,Low);Note=Text("%d dead, %d rounds, lowest health %.0f",Dead,Shots,Low);EXPECT(Low<=0);EXPECT(Shots>60);}      // somebody goes down. Whether they die is up to their crew now
// A guard ten metres from a computer courier: with a person near it hunts, alone it keeps its post.
static float Hunt(bool Watched){
    Raid R(NM_ListenServer,true,TEXT("?Bots=0"));Empty(R);R.Join(true);auto* P=R.Man(0);P->Enter(0,0,0,1,0,false);P->Maximum=P->Hp=2000000000;
    P->SetActorLocation(Watched?FVector(5200,2500,100):FVector(-8090,-2870,580));R.Run(.2);
    auto* M=Man(R,3,0,FVector(4300,-250,100));auto* G=R.Mode->Post(FVector(5300,-250,4),180,0,0,false);G->Hull=9000;      // the question is what it does, not how long it lives
    float Chased=0;for(double t=0;t<8;t+=.1){R.Run(.1,.05);if(M&&M->GetPawn())M->GetPawn()->SetActorLocation(FVector(4300,-250,100));Chased+=G->Chasing?.1f:0;}
    return Chased;
}
TEST(unseen_guards_keep_their_post){const float a=Hunt(false),b=Hunt(true);Note=Text("chased %.1f s unseen, %.1f s near a person",a,b);EXPECT(a==0);EXPECT(b>3);}
