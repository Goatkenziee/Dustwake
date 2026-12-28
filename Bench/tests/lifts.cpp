// The ways out move. They come when somebody calls, they carry the crew away, and on the way nobody can do anything to them any more.
#include "stage.h"
#include "Raid.h"
#include "Walk.h"
#include "Haul.h"
#include "Rounds.h"
#include "Mind.h"
#include "Counter.h"
#define private public
#include "Lifts.h"
#undef private
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
using namespace Stage;
namespace {
// Everything has power, nobody shoots, and one stands where one can call it.
struct FCall {
    Raid R;ARelayPilot *P,*Q=nullptr;ARunner *M,*B=nullptr;ULifts* L;double Longest=0,Quickest=0;std::map<const UStaticMeshComponent*,FVector> Was;
    // With: somebody else is there too, of the same crew (0) or of the next one (1).
    FCall(int N,bool Hospital=true,int With=-1,bool Number=false):R(NM_ListenServer,Hospital,TEXT("?Bots=0?Guns=0")){
        P=R.Join(true);R.Run(.4);if(Hospital)Stage::Paths(UWalkMap::Of(R.Mode));P->WaitInput=0;P->Pick(0);R.Run(.5);M=R.Man(0);
        // The doors shut after six minutes: whoever wants to be there later has to go in now.
        if(With>=0){Q=R.Join(false);R.Run(.2);B=R.Man(1);if(Number)B->Books(7,TEXT("0123456789ABCDEF0123456789ABCDEF"));B->Enter(1,1,0,(M->CrewId-1+With)%6+1,0,false);R.Run(.2);if(B->Active)B->CrewId=(M->CrewId-1+With)%6+1;}
        auto* S=ARaidState::Of(M);R.W->Time_+=ARaidState::Late+10-S->Age();
        L=ULifts::Of(M);Calm();M->Landed=9;if(N==5||N==6){M->Things.Add(uint8(Haul::Key));M->Cargo++;}
        M->TeleportTo(DW::Exit(N)+FVector(0,0,110),FRotator::ZeroRotator);for(int i=0;i<40;i++)Frame();
    }
    void Calm(){for(auto* G:R.Find<ASentry>())G->Destroy();R.Mode->SendClock=99;for(auto* C:R.Find<ARunner>()){C->TimeLeft=1e6;if(!C->Rides)C->Invulnerable=99;}}
    // One picture, and how far the piece that moved most has come in it.
    void Frame(float D=1/60.f){
        Calm();R.W->Tick_(D);if(!L||!L->Holder)return;
        TArray<UStaticMeshComponent*> All;L->Holder->GetComponents(All);for(auto* C:All){const FVector Now=C->GetComponentLocation();auto I=Was.find(C);if(I!=Was.end()){const double S=FVector::Dist(Now,I->second);Longest=FMath::Max(Longest,S);Quickest=FMath::Max(Quickest,S/D);}Was[C]=Now;}
    }
    double Until(double Most,std::function<bool()> Is){double T=0;while(T<Most&&!Is()){Frame();T+=1/60.;}return T;}
    // Somewhere on the floor of the same room, so far away that nobody can say they are still waiting.
    FVector Away(int N,double Least,double Most){const auto* Map=UWalkMap::Of(R.Mode);const FVector E=DW::Exit(N);for(int32 i=0;i<Map->Num();i++){const FVector S=Map->Spot(i);const double L=FVector::Dist2D(S,E);if(L>Least&&L<Most&&FMath::Abs(S.Z-E.Z)<60&&Map->Look(i).Main)return S+FVector(0,0,100);}return E;}
    static double Rest(int N){return N==1?392:N==2?2600:0;}
};
int Standing(Raid& R,const TCHAR* Mesh){int n=0;const FName Name(Mesh);for(auto* A:R.Find<AActor>()){TArray<UStaticMeshComponent*> All;A->GetComponents(All);for(auto* C:All)if(C->GetStaticMesh()&&C->GetStaticMesh()->GetFName()==Name){if(auto* I=Cast<UInstancedStaticMeshComponent>(C))n+=I->GetInstanceCount();else n+=C->IsVisible();}}return n;}
}
TEST(lifts_are_in_the_building){
    FCall C(1);auto* L=C.L;for(int i=1;i<=6;i++)EXPECT(L->Has(i));EXPECT(!L->Has(0)&&!L->Has(7));EXPECT(L->Holes().Num()==21);
    // Every piece is there once: either in the building or as something that moves.
    struct{const TCHAR* Mesh;int Many;}All[]={{TEXT("SM_s_hoistcage"),1},{TEXT("SM_s_liftgate_b"),2},{TEXT("SM_s_ropecar"),2},{TEXT("SM_s_patercab"),9},{TEXT("SM_s_liftgate"),2},{TEXT("SM_s_liftcage"),1},{TEXT("SM_s_hatchleaf_a"),2},{TEXT("SM_s_hatchleaf_b"),2}};
    for(const auto& A:All)EXPECT(Standing(C.R,A.Mesh)==A.Many);
    EXPECT_NEAR(L->Off(1),392,1);EXPECT_NEAR(L->Off(2),2600,1);EXPECT(L->Off(4)==0);EXPECT(L->Off(5)==1&&L->Off(6)==1);Note=Text("%d pieces of the building can move",L->Holes().Num());
}
// Ten seconds from the call to the first step. The cage and the car have to stand there before that, and the cabin exactly then.
TEST(lifts_come_when_called){
    for(int N=1;N<=4;N++){
        FCall C(N);C.Longest=C.Quickest=0;EXPECT(C.M->LiftHere()==N);C.M->Act(1);EXPECT(C.M->Lift>9.9f);double There=-1;double T=0;
        while(C.M->Lift>0&&T<12){C.Frame();T+=1/60.;const bool Here=C.L->Off(N)<(N==4?1:1.5);if(Here&&There<0)There=T;if(!Here&&N!=3)There=-1;if(N==3&&C.M->Lift>.05f)There=-1;}
        EXPECT(C.M->Rides>0);EXPECT(There>=0);EXPECT(N==3?There>9.8:There<Ferry::Lands);EXPECT(C.Quickest<700);
        Note+=Text("%d: there after %.1f s, never faster than %.1f m/s; ",N,There,C.Quickest/100);
    }
}
// Whoever stands in it goes with it: the floor under their boots does not slip away, nothing jumps, and nobody can hurt them.
TEST(lifts_carry_the_crew){
    for(int N=1;N<=6;N++){
        FCall C(N,true,0);auto *Q=C.Q;auto* B=C.B;EXPECT(B->Active);C.Calm();B->TeleportTo(DW::Exit(N)+FVector(90,-60,110),FRotator::ZeroRotator);for(int i=0;i<30;i++)C.Frame();
        auto* S=ARaidState::Of(C.M);const int32 Home=S->Home[C.M->CrewId-1];C.M->Act(1);const double Called=C.Until(12,[&]{return C.M->Rides>0;});EXPECT_NEAR(Called,N>4?4:10,.15);EXPECT(B->Rides>0);EXPECT((B->Rides>>3)!=(C.M->Rides>>3));
        C.Longest=C.Quickest=0;double Jump=0,Slip=0,T=0,Two=0;const FVector First=C.M->GetActorLocation();FVector Last=First,Off=FVector::ZeroVector;bool Set_=false;const float Hp=C.M->Hp;const bool Lamp=C.M->LampOn;
        const auto* Floor=(N==1?C.L->Cage:N==2?C.L->Car:N==4?C.L->Platform:ULifts::FPiece()).Body.Get();
        while(C.M->Active&&T<9){
            C.Frame();T+=1/60.;const FVector At=C.M->GetActorLocation();if(!C.M->Active)break;Jump=FMath::Max(Jump,FVector::Dist(At,Last));Last=At;
            // Two in one cage do not stand in each other.
            if(T>1&&N<5&&B->Active)Two=FVector::Dist2D(At,B->GetActorLocation());
            if(T>.8&&Floor){const FVector Now=At-Floor->GetComponentLocation();if(Set_)Slip=FMath::Max(Slip,FMath::Abs(Now.Z-Off.Z));else{Off=Now;Set_=true;}}
            if(T>1&&T<1.05){
                C.M->Invulnerable=0;const auto Took=C.M->TakeHit(60,B);EXPECT(Took.Health==Took.HealthWas);EXPECT(FString(Took.Why)==TEXT("ON_THE_WAY_OUT"));EXPECT(C.M->Hp==Hp);
                EXPECT(C.M->Judge(FRotator::ZeroRotator,C.R.W->Time_)==EVerdict::NotIn);C.M->Act(6);EXPECT(C.M->LampOn==Lamp);C.M->Act(1);EXPECT(C.M->Lift<=0);C.M->Dodge(FVector(1,0,0));EXPECT(!C.M->IsRolling());C.M->Reel(true);EXPECT(!C.M->Roped());
            }
        }
        // The eyes have turned towards the opening by themselves.
        if(N<5)EXPECT(FMath::Abs(FRotator::NormalizeAxis(C.P->GetControlRotation().Yaw-Ferry::Sights(N,FRotator::ZeroRotator).Yaw))<3);
        EXPECT_NEAR(T,Ferry::Long(N,0),.1);C.Until(1,[&]{return !B->Active;});EXPECT(!B->Active);EXPECT(C.P->Success);EXPECT(Q->Success);EXPECT(C.M->Rides==0&&B->Rides==0);EXPECT(S->Home[C.M->CrewId-1]==Home+2);EXPECT(C.P->Screen==4);
        EXPECT(Jump<16);EXPECT(Slip<1);if(N<5)EXPECT(Two>38);EXPECT(FVector::Dist(Last,First)>(N>4?100:200));
        Note+=Text("%d: %.1f s, %.0f cm carried, at most %.1f cm in one picture, the floor slips %.2f cm; ",N,T,FVector::Dist(Last,First),Jump,Slip);
    }
}
// Called, and then one runs away: it turns round, without a jump, and is as far away again as before.
TEST(lifts_turn_round_when_nobody_waits){
    for(int N:{1,2,5}){
        FCall C(N);C.Longest=C.Quickest=0;C.M->Act(1);for(int i=0;i<(N==5?150:330);i++)C.Frame();const double Near=C.L->Off(N);EXPECT(N==5?Near<.6:Near<FCall::Rest(N)*.8);
        EXPECT(C.M->TeleportTo(C.Away(N,N==5?300:650,1300),FRotator::ZeroRotator));C.Frame();C.Frame();EXPECT(C.M->Lift<=0);const double Back=C.Until(20,[&]{return N==5?C.L->Off(N)>.999:C.L->Off(N)>FCall::Rest(N)-1;});EXPECT(Back<18);EXPECT(C.Longest<11);
        Note+=Text("%d: %.0f of %.0f cm away when it turned, %.1f s until it is gone; ",N,N==5?Near*100:Near,N==5?100:FCall::Rest(N),Back);
    }
}
// The platform of the goods lift is up in the roof after a crew has left. The next one calls it down again.
TEST(lifts_the_platform_comes_down_again){
    FCall C(4,true,1);auto* B=C.B;EXPECT(B->Active);B->TeleportTo(C.Away(4,700,1500),FRotator::ZeroRotator);C.M->Act(1);C.Until(20,[&]{return !C.M->Active;});for(int i=0;i<150;i++)C.Frame();EXPECT(C.L->Off(4)>700);const double Up=C.L->Off(4);
    EXPECT(B->Active);B->TeleportTo(DW::Exit(4)+FVector(-300,0,110),FRotator::ZeroRotator);for(int i=0;i<10;i++)C.Frame();
    B->Act(1);EXPECT(B->Lift>9);const double Down=C.Until(12,[&]{return C.L->Off(4)<1;});EXPECT(Down<Ferry::Lands);C.Until(20,[&]{return !B->Active;});EXPECT(!B->Active);
    // And when nobody calls it comes by itself.
    const double Alone=C.Until(40,[&]{return C.L->Off(4)<1;});EXPECT(Alone<20);Note=Text("%.0f cm up, called down in %.1f s, by itself after %.1f s",Up,Down,Alone);
}
// The gates are shut as long as there is nothing behind them: nobody walks into the pit.
TEST(lifts_gates_keep_people_out_of_the_pit){
    for(int N:{1,3}){
        FCall C(N);const FVector E=DW::Exit(N);const double X=N==1?-60:-64,Y0=N==1?80:110,Y1=N==1?260:280;
        auto Free=[&](double At){FHitResult H;FCollisionQueryParams Q(NAME_None,false,C.M);return !C.R.W->SweepSingleByChannel(H,E+FVector(At,Y0,100),E+FVector(At,Y1,100),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(24),Q);};
        EXPECT(!Free(X));C.M->Act(1);double Opened=-1;double T=0;while(C.M->Lift>.02f&&T<12){C.Frame();T+=1/60.;if(Opened<0&&Free(X)){Opened=T;EXPECT(C.L->Off(N)<(N==1?3:40));}}
        EXPECT(Opened>7.5&&Opened<10);if(N==3)EXPECT(!Free(64));C.Until(9,[&]{return !C.M->Active;});for(int i=0;i<60;i++)C.Frame();EXPECT(!Free(X));Note+=Text("%d: open after %.1f s, shut again behind them; ",N,Opened);
    }
}
// Nobody waits for a picture on the street: there is nothing there that could carry anybody.
TEST(lifts_the_street_has_none){
    FCall C(1,false);for(int i=1;i<=6;i++)EXPECT(!C.L->Has(i));EXPECT(C.M->LiftHere()==1);C.M->Act(1);EXPECT(C.M->Lift>9.9f);const double T=C.Until(14,[&]{return !C.M->Active;});EXPECT_NEAR(T,10,.2);EXPECT(C.P->Success);
}
// The line breaks while they are in the cage: they get out all the same, and the host keeps what they carried.
TEST(lifts_the_line_breaks_on_the_way){
    FCall C(2,true,0,true);auto* Q=C.Q;auto* B=C.B;EXPECT(B->Active);B->TeleportTo(DW::Exit(2)+FVector(90,-60,110),FRotator::ZeroRotator);for(int i=0;i<20;i++)C.Frame();
    B->Things.Add(3);B->Cargo=1;B->Value=Haul::Worth(3);C.M->Act(1);C.Until(12,[&]{return B->Rides>0;});for(int i=0;i<60;i++)C.Frame();Q->Player_=false;Q->Destroy();C.Frame();EXPECT(B->Active);EXPECT(Cast<ACourierMind>(B->GetController())!=nullptr);
    C.Until(9,[&]{return !B->Active;});EXPECT(!B->Active);EXPECT(C.R.Mode->Sums.Num()==1);if(C.R.Mode->Sums.Num())EXPECT(C.R.Mode->Sums[0].Home->Alive);
}
