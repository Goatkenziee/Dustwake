// The quiet gun, COMPLINE. A guard that looks the other way does not hear it from fifteen metres off, and it hears every other gun from there.
#include "stage.h"
#include "Raid.h"
#include "Walk.h"
#include "Arsenal.h"
#include "Smith.h"
#include "GameFramework/CharacterMovementComponent.h"
using namespace Stage;
namespace {
struct FDeaf{
    Raid R;ARelayPilot* P;ARunner* M;ASentry* G=nullptr;
    FDeaf(int Gun,double Gap):R(NM_ListenServer,true,TEXT("?Bots=0")){
        P=R.Join(true);R.Run(.6);Stage::Paths(UWalkMap::Of(R.Mode));P->Pick(0);R.Run(.5);M=R.Man(0);for(auto* S:R.Find<ASentry>())S->Destroy();
        M->SetActorLocation(FVector(-6300,0,96));M->GetCharacterMovement()->Velocity=FVector::ZeroVector;P->SetControlRotation(FRotator(0,180,0));M->Act(40+Gun);R.Run(1.4);
        if(Gap>0){G=R.Mode->Post(FVector(-6300+Gap,0,0),0,0,0,false);G->Stage=true;}R.W->Time_+=200;Still(.3);
    }
    void Still(double S){for(double t=0;t<S;t+=.1){if(G)G->Pause=9;R.Run(.1);}}
    void Pull(){R.Press(P,EKeys::LeftMouseButton);R.Run(.05);R.Release(P,EKeys::LeftMouseButton);}
};
}
TEST(felt_nobody_next_door_hears_it){
    for(int Gun:{4,Arsenal::Felt})for(double Gap:{600.,1500.,2600.}){
        // Whether it heard the shot, and nothing else: what it sees when it turns round is another matter.
        FDeaf D(Gun,Gap);EXPECT(D.M->GunId()==Gun);const int Had=D.M->Magazine;D.G->Heard=0;D.Pull();EXPECT(D.M->Magazine<Had);const bool Heard=D.G->Heard>0;
        Note+=Text("%s from %.0f m: %s; ",Bench::Narrow(Arsenal::Name(Gun)).c_str(),Gap/100,Heard?"heard":"nothing");EXPECT(Heard==(Gun!=Arsenal::Felt||Gap<1000));
    }
}
TEST(felt_one_by_one){
    // Held down it works like every gun in here, at the pace of its bolt. And no finger is faster than that.
    FDeaf D(Arsenal::Felt,0);const int Full=D.M->Magazine;EXPECT(Full==10);D.R.Press(D.P,EKeys::LeftMouseButton);D.R.Run(1);const int Held_=Full-D.M->Magazine;EXPECT(Held_==4);D.R.Release(D.P,EKeys::LeftMouseButton);D.R.Run(.4);D.M->Magazine=Full;
    int n=0;const double From=D.R.W->Time_;while(D.M->Magazine>0&&D.R.W->Time_-From<6){D.R.Press(D.P,EKeys::LeftMouseButton);D.R.Run(.02);D.R.Release(D.P,EKeys::LeftMouseButton);D.R.Run(.02);n++;}
    const double t=D.R.W->Time_-From;Note=Text("%d rounds in the first second when held, ten rounds in %.2f s with %d pulls",Held_,t,n);EXPECT(D.M->Magazine==0);EXPECT(t>2.2);EXPECT(t<3.2);
}
TEST(felt_the_bench_knows_it){
    // It has its felt already: no sleeve, no collar, no choke fits on it. A longer magazine and a second one taped to it do.
    std::string W;int Fits=0;for(int i=0;i<Smith::Pieces;i++)if(Smith::Takes(Arsenal::Felt,i)){Fits++;W+=Bench::Narrow(Smith::Piece(i).Name)+", ";EXPECT(Smith::Piece(i).Place!=Smith::Muzzle);}
    Note=W+Text("price %d",Smith::Price(Arsenal::Felt));EXPECT(Fits>=4);EXPECT(!Smith::Lent(Arsenal::Felt));
}
