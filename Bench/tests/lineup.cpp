// How a run begins: the crew gathers at its gate, one sees who one goes in with, and nothing happens to anybody before all of them stand in the building.
#include "stage.h"
#include <set>
#include "Raid.h"
#include "Mind.h"
#include "Walk.h"
#include "Lineup.h"
#include "Vielle.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
using namespace Stage;
static FVector Feet(const ARunner* M){return M->GetActorLocation()-FVector(0,0,M->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());}
static std::vector<ARunner*> Crew(Raid& R,int Id){std::vector<ARunner*> L;for(auto* M:R.Find<ARunner>())if(M->Active&&M->CrewId==Id)L.push_back(M);return L;}
// Is this courier in the picture, from the knees to the head, and is nothing in front of it?
static bool InPicture(Raid& R,const ARunner* Who,const FVector& Eye,const FRotator& Turn,float Lens){
    const double Half=FMath::Tan(FMath::DegreesToRadians(Lens*.5));
    for(double Up:{60.,115.,168.}){
        const FVector P=Feet(Who)+FVector(0,0,Up),V=Turn.UnrotateVector(P-Eye);if(V.X<60||FMath::Abs(V.Y)/V.X>Half*.96||FMath::Abs(V.Z)/V.X>Half*9/16*.99)return false;
        FHitResult H;if(R.W->LineTraceSingleByObjectType(H,Eye,P,FCollisionObjectQueryParams(ECC_WorldStatic),FCollisionQueryParams(NAME_None,false,Who)))return false;
    }
    return true;
}
struct FGather{
    Raid R;ARelayPilot* P;ARunner* M;
    explicit FGather(int Gate=0,bool Hospital=true):R(NM_ListenServer,Hospital,*FString::Printf(TEXT("?Bots=1?Muster=11?Gate=%d"),Gate)){P=R.Join(true);Stage::Paths(UWalkMap::Of(R.Mode));R.Run(.6);if(!Hospital)P->Crew=Gate+1;P->Pick(0);R.Run(.1);M=R.Man(0);}
};
static void Together(int Gate,std::string& Note){
    {
        FGather G(Gate);auto* S=ARaidState::Of(G.R.Mode);EXPECT(G.M->Active);EXPECT(G.M->Waits());EXPECT(G.P->Screen==0);
        // Nobody appears out of thin air in the middle of the picture.
        int Popped=0;std::set<const ARunner*> Known{G.M};double Last=0,Off=0;int In=0,Set=0;
        for(double t=0;t<8.5;t+=1/30.){
            G.R.Run(1/30.);FVector Eye;FRotator Turn;float Lens;Lineup::Shot(G.M,Eye,Turn,Lens);
            for(auto* C:Crew(G.R,G.M->CrewId))if(!Known.count(C)){Known.insert(C);Last=t;Popped+=t>.5&&InPicture(G.R,C,Eye,Turn,Lens);}
        }
        FVector Eye;FRotator Turn;float Lens;Lineup::Shot(G.M,Eye,Turn,Lens);const auto L=Crew(G.R,G.M->CrewId);
        for(auto* C:L){In+=InPicture(G.R,C,Eye,Turn,Lens);if(C!=G.M){Set+=C->SaidReady;double D=1e9;for(int i=1;i<3;i++)D=FMath::Min(D,FVector::Dist2D(Feet(C),Lineup::Mark(G.R.Mode,G.M->CrewId,i)));Off=FMath::Max(Off,D);}}
        Note+=Text("gate %d: %d stand there, %d in the picture, %d ready, %.0f cm off, last one after %.1f s, %d out of thin air, camera at %.0f cm lens %.0f; ",Gate,int(L.size()),In,Set,Off,Last,Popped,FVector::Dist2D(Eye,Feet(G.M)),Lens);
        EXPECT(L.size()==3);EXPECT(In==3);EXPECT(Set==2);EXPECT(Off<45);EXPECT(Popped==0);EXPECT(G.M->Waits());EXPECT(S->Age()<=0);EXPECT(G.M->TimeLeft>1199);
        G.R.Run(4);EXPECT(!G.M->Waits());EXPECT(S->Age()>.5);int All=0;for(auto* C:G.R.Find<ARunner>())All+=C->Active;EXPECT(All==18);
    }
}
TEST(lineup_gate_a){Together(0,Note);}
TEST(lineup_gate_b){Together(1,Note);}
TEST(lineup_gate_c){Together(2,Note);}
TEST(lineup_gate_d){Together(3,Note);}
TEST(lineup_gate_e){Together(4,Note);}
TEST(lineup_gate_f){Together(5,Note);}
static void Corner(int Gate,std::string& Note){
    FGather G(Gate,false);G.R.Run(8);const auto L=Crew(G.R,G.M->CrewId);FVector Eye;FRotator Turn;float Lens;Lineup::Shot(G.M,Eye,Turn,Lens);int In=0;for(auto* C:L)In+=InPicture(G.R,C,Eye,Turn,Lens);
    int Set=0;double Off=0;for(auto* C:L)if(C!=G.M){Set+=C->SaidReady;double D=1e9;for(int i=1;i<3;i++)D=FMath::Min(D,FVector::Dist2D(Feet(C),Lineup::Mark(G.R.Mode,G.M->CrewId,i)));Off=FMath::Max(Off,D);}
    EXPECT(G.M->CrewId==Gate+1);Note=Text("corner %d: %d stand there, %d in the picture, %d ready, %.0f cm off",Gate,int(L.size()),In,Set,Off);EXPECT(L.size()==3);EXPECT(In==3);EXPECT(Set==2);EXPECT(Off<45);EXPECT(G.M->Waits());EXPECT(G.M->TimeLeft>359);G.R.Run(4);EXPECT(!G.M->Waits());EXPECT(G.M->TimeLeft<360);
}
TEST(lineup_street_a){Corner(0,Note);}
TEST(lineup_street_b){Corner(1,Note);}
TEST(lineup_street_c){Corner(2,Note);}
TEST(lineup_street_d){Corner(3,Note);}
TEST(lineup_street_e){Corner(4,Note);}
TEST(lineup_street_f){Corner(5,Note);}
TEST(lineup_ready_means_ready){
    // Whoever does not want to wait says so. Then it goes as soon as the others stand there.
    FGather G;G.R.Run(1);G.M->Act(20);EXPECT(G.M->SaidReady);double t=1.1;while(G.M->Waits()&&t<12){G.R.Run(.1);t+=.1;}
    int Set=0;for(auto* C:Crew(G.R,G.M->CrewId))Set+=C!=G.M&&C->SaidReady;Note=Text("sets off after %.1f s, %d of the others ready",t,Set);EXPECT(t<9.4&&t>3);EXPECT(Set==2);
}
TEST(lineup_hands_are_tied){
    FGather G;G.R.Run(2);const FVector At=G.M->GetActorLocation();const int Had=G.M->Magazine;
    G.R.Press(G.P,EKeys::W);G.R.Press(G.P,EKeys::LeftMouseButton);G.R.Run(1);G.R.Release(G.P,EKeys::W);G.R.Release(G.P,EKeys::LeftMouseButton);
    EXPECT(FVector::Dist(At,G.M->GetActorLocation())<3);EXPECT(G.M->Magazine==Had);G.M->Trigger(G.M->GetControlRotation(),false,false);G.R.Run(.2);EXPECT(G.M->Magazine==Had);
    G.M->TakeHit(500,nullptr);EXPECT(G.M->Hp==G.M->Maximum);G.M->Reel(true);EXPECT(!G.M->ChainKind);
    // but the gun one takes along can still be changed
    G.M->Act(17);G.R.Run(.2);EXPECT(G.M->Kit==1);
    auto* S=G.R.Mode->Post(Feet(G.M)+G.M->GetActorForwardVector()*900,180,0,0,false);S->Stage=true;G.R.Run(1.5);EXPECT(!S->Chasing);
}
TEST(lineup_can_be_left){
    FGather G;G.R.Run(3);G.R.Press(G.P,EKeys::Escape);G.R.Run(.05);G.R.Release(G.P,EKeys::Escape);G.R.Run(.5);
    EXPECT(!G.M->Active);EXPECT(G.P->Screen==1);auto* S=ARaidState::Of(G.R.Mode);EXPECT(!S->Running());int All=0;for(auto* C:G.R.Find<ARunner>())All+=C->Active;EXPECT(All==0);
    // and begun again
    G.P->Pick(0);G.R.Run(1);EXPECT(G.M->Active);EXPECT(G.M->Waits());
}
TEST(lineup_friends_come_too){
    // A second person comes five seconds later: the same crew, the same picture, and time to say hello.
    Raid R(NM_ListenServer,true,TEXT("?Bots=1?Muster=11?Gate=0"));auto* A=R.Join(true);auto* B=R.Join(false);(void)A;Stage::Paths(UWalkMap::Of(R.Mode));R.Run(.6);
    auto *M=R.Man(0),*N=R.Man(1);M->Enter(0,0,0,0,0,false);R.Run(5);N->Enter(0,0,0,0,0,false);R.Run(.2);EXPECT(M->CrewId==N->CrewId);EXPECT(N->Waits());EXPECT(M->Waits());
    const float Left=Lineup::Left(M);R.Run(5);const auto L=Crew(R,M->CrewId);FVector Eye;FRotator Turn;float Lens;Lineup::Shot(M,Eye,Turn,Lens);int In=0;for(auto* C:L)In+=InPicture(R,C,Eye,Turn,Lens);
    Note=Text("another %.1f s, %d stand there, %d in the picture",Left,int(L.size()),In);EXPECT(Left>6.4);EXPECT(L.size()>=3);EXPECT(In==int(L.size()));R.Run(4);EXPECT(!M->Waits()&&!N->Waits());
}
TEST(lineup_can_be_skipped){
    Raid R(NM_ListenServer,true,TEXT("?Bots=1?Muster=0"));auto* P=R.Join(true);R.Run(.6);P->Pick(0);R.Run(.1);EXPECT(R.Man(0)->Active);EXPECT(!R.Man(0)->Waits());
}
