// The green flare of a machine that had somebody in it. Under a roof it does not go up: it falls out of the chest, lies on the floor, burns out and is gone.
#define private public
#define protected public
#include "stage.h"
#undef private
#undef protected
#include "Ember.h"
#include "Components/InstancedStaticMeshComponent.h"
using namespace Stage;
struct FFlare{
    struct FScreen{bool Was=Bench::Set.Screen;FScreen(){Bench::Set.Screen=true;}~FScreen(){Bench::Set.Screen=Was;}} Screen;
    Raid R{NM_ListenServer,true,TEXT("?Bots=0")};ARelayPilot* P=nullptr;ARunner* M=nullptr;ADistrict* D=nullptr;
    explicit FFlare(FVector At){P=R.Join(true);R.Run(.6);P->Pick(0);R.Run(.8);M=R.Man(0);for(auto* S:R.Find<ASentry>())S->Destroy();for(TActorIterator<ADistrict> I(R.W);I;++I)D=*I;M->Invulnerable=1e6;M->SetActorLocation(At);R.Run(.1);}
    void Frame(int N=1){for(int i=0;i<N;i++)R.W->Tick_(1/60.f);}
    TArray<UEmber*> Lit(){TArray<UEmber*> A;D->GetComponents(A);TArray<UEmber*> B;for(auto* E:A)if(!E->Dead_)B.Add(E);return B;}
    double Widest(int Kind){double W=0;auto* S=D->Shards[Kind];if(S)for(int32 i=0;i<S->GetInstanceCount();i++){FTransform T;S->GetInstanceTransform(i,T,true);W=std::max(W,100*double(T.GetScale3D().X));}return W;}
};
TEST(ember_falls_out_of_the_guard_and_burns_on_the_floor){
    FFlare F(FVector(-6300,0,96));auto* S=F.R.Mode->Post(FVector(-5300,0,0),180,0,2,false);EXPECT(S&&F.D);if(!S||!F.D)return;F.Frame(20);
    S->Strike(F.M,5000);EXPECT(S->Hull<=0);double Star=0,Glow=0;int Most=0;double Low=1e9,When=-1;
    for(int i=0;i<60*4;i++){F.Frame();const auto L=F.Lit();Most=std::max(Most,int(L.Num()));Star=std::max(Star,F.Widest(9));Glow=std::max(Glow,F.Widest(10));if(L.Num()){Low=L[0]->GetComponentLocation().Z;if(!L[0]->Falls_&&When<0)When=i/60.;}}
    const int Rockets=F.D->Flights.Num();F.Frame(60*5);const int Left=F.Lit().Num();
    Note=Text("%d flare, at rest %.0f cm above the floor after %.2f s; widest star %.0f cm, widest flash %.0f cm; rockets %d; left after 9 s: %d",Most,Low,When,Star,Glow,Rockets,Left);
    EXPECT(Most==1);EXPECT(Low>0&&Low<20);EXPECT(When>.2&&When<1.6);EXPECT(Star<40);EXPECT(Glow<70);EXPECT(Rockets==0);EXPECT(Left==0);
}
TEST(ember_four_are_enough){
    FFlare F(FVector(-6300,0,96));int Most=0;for(int k=0;k<7;k++){auto* S=F.R.Mode->Post(FVector(-5300+k*160,0,0),180,0,k,false);if(!S)continue;F.Frame(8);S->Strike(F.M,5000);F.Frame(8);Most=std::max(Most,int(F.Lit().Num()));}
    Note=Text("seven guards within two seconds: at most %d lights",Most);EXPECT(Most>=3);EXPECT(Most<=4);
}
TEST(ember_goes_up_where_there_is_sky){
    FFlare F(FVector(-5200,-1100,96));auto* S=F.R.Mode->Post(FVector(-4600,-1100,0),180,0,2,false);EXPECT(S&&F.D);if(!S||!F.D)return;F.Frame(20);S->Strike(F.M,5000);F.Frame(30);
    Note=Text("in the court: rockets %d, flares on the ground %d",int(F.D->Flights.Num()),int(F.Lit().Num()));EXPECT(F.D->Flights.Num()==1);EXPECT(F.Lit().Num()==0);
}
