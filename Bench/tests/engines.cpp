// Where the two machines stand in the building: the pipe at the end of a long corridor and in the warehouse, the drums on their rounds, and never where a crew comes in.
#include "stage.h"
#include "Raid.h"
#include "Walk.h"
#include "Kettle.h"
#include "Diapason.h"
#include "Site.h"
#include "CollisionQueryParams.h"
using namespace Stage;
static UWalkMap* Ground(Raid& R){auto* M=R.W->GetSubsystem<UWalkMap>();Stage::Paths(M);return M;}
TEST(engines_never_look_at_a_gate){
    // Every perch, at the height of the lens: does it see a place where somebody starts, and how far does it see at all?
    Raid R(NM_ListenServer,true);R.Join(true);R.Run(.4);Ground(R);std::string W;int Gates=0;
    for(const auto& P:Site::Perches){
        const FVector E=P.At(148);int Seen=0;double Far=0;
        for(const auto& G:Site::Starts){FHitResult H;Seen+=FVector::Dist(E,G.At(96))<ADiapason::See&&!R.W->LineTraceSingleByObjectType(H,E,G.At(96),FCollisionObjectQueryParams(ECC_WorldStatic),FCollisionQueryParams(NAME_None,false));}
        for(int k=-10;k<=10;k++){FHitResult H;const FVector V=FRotator(0,P.Yaw+k*5,0).Vector();Far=FMath::Max(Far,R.W->LineTraceSingleByObjectType(H,E,E+V*9000,FCollisionObjectQueryParams(ECC_WorldStatic),FCollisionQueryParams(NAME_None,false))?double(H.Distance):9000.);}
        Gates+=Seen;W+=Text("group %d at %.0f %.0f sees %.0f m, %d starts; ",P.A,P.X,P.Y,Far/100,Seen);EXPECT(Far>3500);
    }
    int Here=0;for(auto* D:R.Find<ADiapason>()){Here++;EXPECT(!D->Lane[0].IsNearlyZero());}
    Note=W+Text("%d stand in the house at the start",Here);EXPECT(Gates==0);EXPECT(Here==2);
}
TEST(engines_drums_come_at_their_time){
    // Nobody hears a drum before the crews leave their corners. Then two, and two more with the bells, each on a round of its own, and each round can be rolled from end to end.
    Raid R(NM_ListenServer,true,TEXT("?Bots=0"));auto* P=R.Join(true);R.Run(.6);P->Pick(0);R.Run(.8);auto* Map=Ground(R);auto* S=ARaidState::Of(R.Mode);R.Mode->Bots=true;
    // The worst place for it: whoever stands in the bay looks down the whole Throat, a sniper sits at the north corridor, and the first drum has the south one.
    std::string W;auto* M=R.Man(0);M->SetActorLocation(FVector(-10150,-65,97));auto Age=[&](float A){R.W->Time_+=A-S->Age();M->TimeLeft=1e6;M->Invulnerable=1e6;R.Mode->SendClock=99;R.Mode->DrumClock=0;for(int k=0;k<4;k++){R.Run(3.2);M->TimeLeft=1e6;R.Mode->SendClock=99;}return int(R.Find<AKettle>().size());};
    const int Early=Age(200),Two=Age(ARaidState::Own+1),Later=Age(900),Four=Age(ARaidState::Bells+1);W=Text("drums: %d at 3:20, %d after 5:01, %d at 15:00, %d after 18:01; ",Early,Two,Later,Four);
    EXPECT(Early==0);EXPECT(Two==2);EXPECT(Later==2);EXPECT(Four==4);
    int Same=0;const auto All=R.Find<AKettle>();for(auto* A:All)for(auto* B:All)Same+=A!=B&&(A->Lane[0].Equals(B->Lane[0],80)||A->Lane[0].Equals(B->Lane[1],80));EXPECT(Same==0);
    int Straight=0;for(int i=0;i+1<int(UE_ARRAY_COUNT(Site::Rounds));i+=2){const FVector A=Site::Rounds[i].At(),B=Site::Rounds[i+1].At();const double L=Map->Far(A,B);const bool Ok=L<FVector::Dist2D(A,B)*1.12;Straight+=Ok;if(!Ok)W+=Text("round %d is %.0f m for %.0f; ",i/2,L/100,FVector::Dist2D(A,B)/100);}
    // Each of them rolls for a minute, and none gets stuck.
    // Nobody is near them: the person who came in at the dock stands outside at the ambulance now.
    M->SetActorLocation(FVector(-10380,820,97));R.Run(1);
    TArray<FVector> Was;for(auto* K:All){K->Stage=false;Was.Add(K->GetActorLocation());}TArray<double> Way;Way.Init(0,Was.Num());
    for(int t=0;t<30*60;t++){R.W->Tick_(1/30.f);for(int i=0;i<Was.Num();i++){const FVector At=All[size_t(i)]->GetActorLocation();Way[i]+=FVector::Dist2D(At,Was[i]);Was[i]=At;}}
    double Least=1e9;for(double L:Way)Least=FMath::Min(Least,L);Note=W+Text("%d of 8 rounds are straight, the slowest rolled %.0f m in a minute",Straight,Least/100);EXPECT(Straight>=7);EXPECT(Least>2500);
}
