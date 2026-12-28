// A crew of the computer that is losing breaks off and runs. And nobody walks into the room of somebody who sleeps with strings on.
#include "stage.h"
#include "Raid.h"
#include "Walk.h"
#include "Lineup.h"
#include "Vielle.h"
#define private public
#include "Mind.h"
#undef private
using namespace Stage;
struct FBrawl
{
    // Crew 3 against crew 5 in the long corridor, and somebody nobody can hurt far away, so that the raid goes on.
    Raid R;ARunner* Ghost;TArray<ACourierMind*> A,B;
    explicit FBrawl(float Temper,int Many=3,int Others=3):R(NM_ListenServer,true,TEXT("?Bots=0?Vielle=0")),Ghost(nullptr){
        auto* P=R.Join(true);R.Run(.4);Stage::Paths(UWalkMap::Of(R.Mode));P->Pick(0);R.Run(.5);Ghost=R.Man(0);auto* S=ARaidState::Of(Ghost);R.W->Time_+=400-S->Age();R.Mode->Raw=true;Clean();
        for(int i=0;i<Many;i++)if(auto* M=ACourierMind::Send(R.W,3,i)){A.Add(M);Put(M,FVector(-5600,-70+70*i,96),0);}
        for(int i=0;i<Others;i++)if(auto* M=ACourierMind::Send(R.W,5,i)){B.Add(M);Put(M,FVector(-4300,-70+70*i,96),180);}
        for(int c:{2,4}){auto& Q=R.Mode->Plans[c];Q=FCrewPlan();Q.Patience=9999;Q.Bell=999;Q.Stage=true;Q.Temper=c==2?Temper:.95f;}
    }
    void Put(ACourierMind* M,const FVector& At,float Yaw){auto* Q=Cast<ARunner>(M->GetPawn());Q->TeleportTo(At,FRotator(0,Yaw,0));M->SetControlRotation(FRotator(0,Yaw,0));Q->TimeLeft=1e6;Q->Landed=9;}
    void Clean(){for(auto* G:R.Find<ASentry>())G->Destroy();for(auto* C:R.Find<ABoxCache>())C->Destroy();}
    ARunner* Man(ACourierMind* M){return Cast<ARunner>(M->GetPawn());}
    FCrewPlan& Plan(){return R.Mode->Plans[2];}
    void Run(double T){for(double t=0;t<T-1e-6;t+=.1){Clean();Ghost->Hp=100;Ghost->Invulnerable=9;R.Run(.1);}}
};
// Two of three left, both hurt: they run, and they run away from the others, not past them.
TEST(retreat_a_beaten_crew_runs){
    int Ran=0,Apart=0;double Won=0;const int Many=8;
    for(int s=0;s<Many;s++){
        FBrawl W(.4f);EXPECT(W.A.Num()==3&&W.B.Num()==3);if(W.A.Num()<3||W.B.Num()<3)return;FMath::RandInit(41*s+7);for(auto* M:W.A)M->Dice.Initialize(M->Place*17+s*101);
        for(int i=0;i<3;i++){auto* Q=W.Man(W.A[i]);Q->Buffer=0;Q->Hp=i==2?1:45;}W.Man(W.A[2])->TakeHit(50,W.Man(W.B[0]));for(auto* M:W.B){W.Man(M)->Invulnerable=99;M->Rest=30;}
        const FVector Foe=W.Man(W.B[1])->GetActorLocation();double T=0;while(T<4&&W.Plan().Break<=0){W.Run(.1);T+=.1;}
        if(W.Plan().Break<=0)continue;Ran++;const auto* Map=UWalkMap::Of(W.R.Mode);const double Before=Map->Far(Foe,W.Man(W.A[0])->GetActorLocation());
        EXPECT(W.A[0]->Job==ACourierMind::Flee||W.A[1]->Job==ACourierMind::Flee);EXPECT(Map->Far(Foe,W.Plan().Fall)>Map->Far(W.Man(W.A[0])->GetActorLocation(),W.Plan().Fall));
        W.Run(6);const double After=Map->Far(Foe,W.Man(W.A[0])->GetActorLocation());Won+=After-Before;Apart+=After>Before+900;
    }
    EXPECT(Ran>=Many-1);EXPECT(Apart>=Ran*.7);Note=Text("%d of %d run, %d of them are more than nine metres farther away after six seconds, %.0f m on average",Ran,Many,Apart,Won/FMath::Max(1,Ran)/100);
}
// Three healthy ones against three healthy ones: nobody runs from the first shot.
TEST(retreat_a_fresh_crew_stands){
    FBrawl W(.55f);if(W.A.Num()<3||W.B.Num()<3)return;for(auto* M:W.B){W.Man(M)->Invulnerable=99;M->Rest=30;}for(auto* M:W.A)W.Man(M)->Invulnerable=99;W.Run(4);EXPECT(W.Plan().Told<4);EXPECT(W.Plan().Broke==0);
}
// The bold ones let go later than the careful ones: at three fifths of their strength a careful crew is gone and a bold one is still there.
TEST(retreat_the_bold_stay_longer){
    int Gone[2]={};for(int k=0;k<2;k++)for(int s=0;s<4;s++){
        FBrawl W(k?.95f:.05f);if(W.A.Num()<3||W.B.Num()<3)return;FMath::RandInit(13*s+1);W.Plan().Cross=255;for(auto* M:W.B){W.Man(M)->Invulnerable=99;M->Rest=30;}
        for(auto* M:W.A){auto* Q=W.Man(M);Q->Invulnerable=99;Q->Buffer=int32(Arsenal::Plate(Q->Coat).Charge*.6f);Q->Hp=60;}W.Run(3);Gone[k]+=W.Plan().Broke>0;}
    EXPECT(Gone[0]>=3);EXPECT(Gone[1]<=1);Note=Text("at three fifths of their strength: %d of 4 careful crews run, %d of 4 bold ones",Gone[0],Gone[1]);
}
// Nothing in her room is worth a visit while she sleeps.
TEST(retreat_nobody_walks_in_on_her){
    Raid R(NM_ListenServer,true,TEXT("?Bots=0"));auto* P=R.Join(true);R.Run(.4);auto* Map=UWalkMap::Of(R.Mode);Stage::Paths(Map);P->Pick(0);R.Run(.5);auto* Ghost=R.Man(0);R.W->Time_+=400-ARaidState::Of(Ghost)->Age();
    auto* V=AVielle::Of(R.W);EXPECT(V!=nullptr);if(!V)return;for(auto* G:R.Find<ASentry>())if(G!=V)G->Destroy();
    auto* M=ACourierMind::Send(R.W,3,0);EXPECT(M!=nullptr);if(!M)return;auto* Q=Cast<ARunner>(M->GetPawn());R.Mode->Plans[2].Temper=.95f;R.Mode->Plans[2].Patience=9999;
    const auto* Room=Site::RoomAt(V->Feet()+FVector(0,0,60));int Inside=0;for(auto* C:R.Find<ABoxCache>())Inside+=Site::RoomAt(C->Spot()+FVector(0,0,60))==Room;
    Q->TeleportTo(FVector(-4700,-2400,576),FRotator::ZeroRotator);M->Loot.Reset();M->Pick(Q,R.Mode,*Map);EXPECT(M->Loot.IsValid());if(M->Loot.IsValid())EXPECT(Site::RoomAt(M->Loot->Spot()+FVector(0,0,60))!=Room);
    // Once she is up and out there is no reason left.
    V->Act=AVielle::Prowl;for(auto* C:R.Find<ABoxCache>())if(Site::RoomAt(C->Spot()+FVector(0,0,60))!=Room)C->Destroy();M->Loot.Reset();M->Pick(Q,R.Mode,*Map);EXPECT(!Inside||M->Loot.IsValid());Note=Text("%d boxes in her room",Inside);
}
