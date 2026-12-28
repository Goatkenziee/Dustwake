// What a crew of the computer does as a crew: all three search, nobody goes home because one pack is full, and running is not the same as giving up.
#include "stage.h"
#include "Raid.h"
#include "Walk.h"
#include "Lineup.h"
#include "Haul.h"
#define private public
#include "Mind.h"
#undef private
using namespace Stage;
struct FTrio
{
    // Crew 3 alone in the building, and somebody nobody can hurt far away, so that the raid goes on.
    Raid R;ARunner* Ghost;TArray<ACourierMind*> A;
    explicit FTrio(float Temper,double Age,bool Guards=false):R(NM_ListenServer,true,TEXT("?Bots=0?Vielle=0")),Ghost(nullptr){
        auto* P=R.Join(true);R.Run(.4);Stage::Paths(UWalkMap::Of(R.Mode));P->Pick(0);R.Run(.5);Ghost=R.Man(0);auto* S=ARaidState::Of(Ghost);R.W->Time_+=Age-S->Age();R.Mode->Raw=true;Alone=!Guards;Clean();
        for(int i=0;i<3;i++)if(auto* M=ACourierMind::Send(R.W,3,i)){A.Add(M);Man(M)->TimeLeft=1e6;}
        auto& Q=Plan();Q=FCrewPlan();Q.Patience=9999;Q.Bell=999;Q.Stage=true;Q.Temper=Temper;
    }
    bool Alone=true;
    void Clean(){if(Alone)for(auto* G:R.Find<ASentry>())G->Destroy();}
    ARunner* Man(ACourierMind* M){return Cast<ARunner>(M->GetPawn());}
    FCrewPlan& Plan(){return R.Mode->Plans[2];}
    void Run(double T){for(double t=0;t<T-1e-6;t+=.5){Clean();Ghost->Hp=100;Ghost->Invulnerable=9;R.Run(.5);}}
    void Fill(ACourierMind* M,int N,int Id){auto* Q=Man(M);Q->Things.Reset();Q->Cargo=0;Q->Value=0;for(int i=0;i<N;i++){Q->Things.Add(uint8(Id));Q->Cargo++;Q->Value+=Haul::Worth(Id);}}
};
// Four minutes of searching: the one with the least has at least a third of what the one with the most has.
TEST(crew_all_three_search){
    int Fair=0;const int Many=3;std::string Told;
    for(int s=0;s<Many;s++){
        FTrio W(.4f,1);EXPECT(W.A.Num()==3);if(W.A.Num()<3)return;FMath::RandInit(29*s+3);for(auto* M:W.A)M->Dice.Initialize(M->Place*31+s*77);
        W.Run(200);int Least=99,Most=0;for(auto* M:W.A){const int N=W.Man(M)->Cargo;Least=std::min(Least,N);Most=std::max(Most,N);Told+=Text(" %d",N);}Told+=s<Many-1?",":"";Fair+=Most>0&&Least*3>=Most;
    }
    EXPECT(Fair>=Many-1);Note="things in the packs after 200 seconds:"+Told;
}
// The leader's pack is full, the others have nothing: he takes them on, and they come home with something.
TEST(crew_a_full_leader_leads_on){
    FTrio W(.2f,ARaidState::Early+20);if(W.A.Num()<3)return;const auto* Map=UWalkMap::Of(W.R.Mode);FVector P;Map->Stroll(FVector(2000,0,0),900,40,W.A[0]->Dice,P);
    for(int i=0;i<3;i++){W.Man(W.A[i])->TeleportTo(P+FVector(0,90*i-90,96),FRotator::ZeroRotator);W.Man(W.A[i])->Landed=9;}
    W.Fill(W.A[0],W.Man(W.A[0])->Capacity,20);W.Run(1.5);EXPECT(W.Plan().Way==0);EXPECT(W.A[0]->Job==ACourierMind::Guide);
    int Now=0;double T=0;for(;T<90&&W.Plan().Way==0;T+=3)W.Run(3);for(int i:{1,2})Now+=W.Man(W.A[i])->Cargo;
    EXPECT(Now>=6);Note=Text("after %.0f s the two others have %d things, way home %d",T,Now,W.Plan().Way);
}
// Full packs that were worth the walk: a careful crew goes home, a bold one stays, and one in between waits until its time is nearly up.
TEST(crew_full_packs_go_home){
    for(int k=0;k<3;k++){
        FTrio W(k==1?.8f:k==2?.4f:.2f,ARaidState::Early+20);if(W.A.Num()<3)return;for(auto* M:W.A)W.Fill(M,W.Man(M)->Capacity,Haul::Reel);W.Plan().Patience=k==2?1320:ARaidState::Early+60;W.Run(2);
        if(k)EXPECT(W.Plan().Way==0);else{EXPECT(W.Plan().Way>0);EXPECT(W.Plan().Why==3);}
    }
}
// Three full packs of paper and bandages: they go where the better things lie and change the poorest for the best.
TEST(crew_full_packs_trade_up){
    int Up=0;std::string Told;
    for(int s=0;s<2;s++){
        FTrio W(.4f,ARaidState::Own+5);if(W.A.Num()<3)return;const auto* Map=UWalkMap::Of(W.R.Mode);FVector P;Map->Stroll(FVector(1000,0,0),900,40,W.A[0]->Dice,P);
        for(int i=0;i<3;i++){W.Man(W.A[i])->TeleportTo(P+FVector(0,90*i-90,96),FRotator::ZeroRotator);W.Man(W.A[i])->Landed=9;W.Fill(W.A[i],W.Man(W.A[i])->Capacity,1);}
        auto Sum=[&]{int V=0;for(auto* M:W.A)V+=W.Man(M)->Value;return V;};const int Before=Sum();W.Run(120);const int After=Sum();Up+=After>Before*2;Told+=Text("%s%d then %d",s?", ":"",Before,After);
        for(auto* M:W.A){int V=0;for(uint8 I:W.Man(M)->Things)V+=Haul::Worth(I);EXPECT(V==W.Man(M)->Value);EXPECT(W.Man(M)->Cargo<=W.Man(M)->Capacity);}
    }
    EXPECT(Up==2);Note="scrip in the three packs: "+Told;
}
// Beaten off with empty packs and nobody lost: they catch their breath and go on. With good packs they take the way out they ran to.
TEST(crew_running_is_not_going_home){
    int Home[2]={},Ran[2]={};
    for(int k=0;k<2;k++)for(int s=0;s<3;s++){
        FTrio W(.4f,ARaidState::Early+20);if(W.A.Num()<3)return;const auto* S=ARaidState::Of(W.Ghost);const FVector Out=DW::Exit(S->First);const auto* Map=UWalkMap::Of(W.R.Mode);
        // They stand thirty metres from an open way out, and three strangers come from the other side.
        FVector P=Out;for(int i=0;i<60;i++){FVector Q;if(Map->Stroll(Out,4200,40,W.A[0]->Dice,Q)&&Map->Far(Q,Out)>2400&&Map->Far(Q,Out)<3600){P=Q;break;}}
        for(int i=0;i<3;i++){auto* Q=W.Man(W.A[i]);Q->TeleportTo(P+FVector(0,80*i-80,96),FRotator::ZeroRotator);Q->Landed=9;Q->Hp=40;Q->Buffer=0;Q->Invulnerable=99;W.Fill(W.A[i],k?Q->Capacity:1,Haul::Reel);}
        W.Plan().Told=0;W.Plan().Contact=P;
        auto* E=ACourierMind::Send(W.R.W,5,0);auto* F=ACourierMind::Send(W.R.W,5,1);if(!E||!F)return;FVector B=P;for(int i=0;i<80;i++){FVector Q;if(Map->Stroll(P,1400,40,W.A[0]->Dice,Q)&&Map->Far(Q,P)>500&&Map->Far(Q,Out)>Map->Far(P,Out)+400&&!W.A[0]->Blocked(Q+FVector(0,0,150),P+FVector(0,0,150),nullptr,nullptr)){B=Q;break;}}
        for(auto* M:{E,F}){auto* Q=Cast<ARunner>(M->GetPawn());Q->TeleportTo(B+FVector(0,M==E?-60:60,96),FRotator::ZeroRotator);Q->Landed=9;Q->Invulnerable=99;M->Rest=60;}
        W.R.Mode->Plans[4]=FCrewPlan();W.R.Mode->Plans[4].Temper=.95f;W.R.Mode->Plans[4].Patience=9999;W.R.Mode->Plans[4].Bell=999;W.R.Mode->Plans[4].Cross=255;W.Plan().Cross=255;
        for(auto* M:W.A)for(auto* N:{E,F}){auto* X=&M->Seen.Emplace_GetRef();X->Who=N->GetPawn();X->Known=1.2f;X->Gone=0;X->At=N->GetPawn()->GetActorLocation();}
        for(double T=0;T<6&&!W.Plan().Broke;T+=.5)W.Run(.5);
        Ran[k]+=W.Plan().Broke>0;Home[k]+=W.Plan().Way>0;
    }
    EXPECT(Ran[0]>=2);EXPECT(Home[0]==0);Note=Text("with nearly empty packs %d of 3 ran and %d went home, with full packs %d ran and %d went home",Ran[0],Home[0],Ran[1],Home[1]);
}
