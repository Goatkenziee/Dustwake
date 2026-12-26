// The bench, the two gun places, and what becomes of a gun: lost with whoever carried it, found by whoever looks into the bag.
#include "stage.h"
#include "Smith.h"
#include "Works.h"
#include "Haul.h"
#include "Raid.h"
#include "Mind.h"
#include "Arsenal.h"
#include "Components/StaticMeshComponent.h"
#include <set>
using namespace Stage;
using Smith::FBuild;
// Every combination that the bench allows survives the way over the wire, and nothing else does.
TEST(smith_a_build_is_one_number){
    int All=0;for(int g=0;g<Arsenal::Count;g++)for(int l=0;l<4;l++)for(int k=0;k<Smith::Pieces;k++){
        FBuild B;B.Gun=g;B.Level=l;B.Part[Smith::Piece(k).Place]=uint8(k+1);const auto C=FBuild::Of(B.Code());EXPECT(C.Gun==g);EXPECT(C.Level==(g==Arsenal::Lamp?0:l));       // the PRISM is one of its kind
        const bool May=Smith::Takes(g,k)&&Smith::Open(l,Smith::Piece(k).Place);EXPECT((C.Part[Smith::Piece(k).Place]==k+1)==May);All+=May;
    }
    EXPECT(FBuild::Of(-1).Gun==Arsenal::Animal);EXPECT(FBuild::Of(14).Gun==Arsenal::Animal);EXPECT(FBuild::Of(0x7FFFFFF7).Gun==7);
    // The things and the pieces stand in the same order, and every gun has something for each of its places except where it cannot be.
    const char* Same[]={"Felt sleeve","Slotted collar","Choke ring","Long magazine","Taped pair","Peg grip","Tarred linen","Broken governor","Hard spring","Watchmaker's sear","Felt pad","Saw and file"};
    for(int k=0;k<Smith::Pieces;k++)EXPECT(Bench::Narrow(Haul::Thing(Smith::First+k).Name)==Same[k]);
    Note=Text("%d ways to fit one piece",All);
}
TEST(smith_every_piece_does_what_it_says){
    FBuild B;B.Gun=7;B.Level=3;const auto Was=Smith::Tune(B);auto With=[&](int k){FBuild N=B;N.Part[Smith::Piece(k).Place]=uint8(k+1);return Smith::Tune(N);};
    EXPECT(With(0).Noise<Was.Noise*.5);EXPECT(With(0).Hand.Speed<Was.Hand.Speed);EXPECT(With(1).Hand.Up<Was.Hand.Up*.85);EXPECT(With(2).Hand.Hip<Was.Hand.Hip);EXPECT(With(3).Rounds>1.35);EXPECT(With(3).Gun.Load>Was.Gun.Load);
    EXPECT(With(4).Gun.Load<Was.Gun.Load*.8);EXPECT(With(5).Hand.Side<Was.Hand.Side*.7);EXPECT(With(6).Hand.Up<Was.Hand.Up);EXPECT(With(7).Rate>1.14);EXPECT(With(7).Hand.Up>Was.Hand.Up*1.15);EXPECT(With(8).Hand.Speed>Was.Hand.Speed*1.2);
    EXPECT(With(9).First<1.05);EXPECT(With(10).Hand.Most<Was.Hand.Most*.75);
    // The bench alone makes it calmer as well, step by step.
    double Last=9;for(int l=0;l<4;l++){B.Level=l;const auto T=Smith::Tune(B);EXPECT(T.Hand.Most+T.Hand.Side+T.Gun.Load<Last);Last=T.Hand.Most+T.Hand.Side+T.Gun.Load;}
}
// A new locker holds one of each to try. One goes in with two of them, and only with those.
struct FKit{Raid R;ARelayPilot* P;ARunner* M;FKit(int A=7,int B=9,const TCHAR* More=TEXT("?Guns=0"),int Build=0):R(NM_ListenServer,true,More){P=R.Join(true);R.Run(.6);P->Profile->GunOne=A;P->Profile->GunTwo=B;if(Build)P->Profile->Smithed[Build&15]=Build;P->Pick(0);R.Run(.8);M=R.Man(0);for(auto* S:R.Find<ASentry>())S->Destroy();}
    void Tap(const FKey& K){R.Press(P,K);R.Run(.1);R.Release(P,K);R.Run(.5);}};
TEST(smith_two_guns_go_in){
    FKit K;auto* L=K.P->Profile.Get();EXPECT(L->Rack.Num()==Arsenal::Count);for(int g=0;g<Arsenal::Count;g++)EXPECT(L->Has(g)==(g!=7&&g!=9));      // what one has over the shoulder is not at home as well
    EXPECT(K.M->Slung.Num()==2);EXPECT(K.M->GunId()==7);EXPECT(K.M->Magazine==20);K.Tap(EKeys::Two);EXPECT(K.M->GunId()==9);EXPECT(K.M->Magazine==6);K.Tap(EKeys::Three);EXPECT(K.M->GunId()==9);
    K.Tap(EKeys::MouseScrollDown);EXPECT(K.M->GunId()==7);K.Tap(EKeys::MouseScrollUp);EXPECT(K.M->GunId()==9);K.Tap(EKeys::One);EXPECT(K.M->GunId()==7);K.M->Act(12);EXPECT(K.M->GunId()==7);
    // What was fired is still missing when it comes back into the hand.
    K.M->Magazine=11;K.Tap(EKeys::Two);K.Tap(EKeys::One);EXPECT(K.M->Magazine==11);
}
TEST(smith_a_fitted_gun_shoots_like_one){
    FKit K(3,4);auto* L=K.P->Profile.Get();K.M->Finish(false);K.R.Run(.5);
    FBuild B;B.Gun=7;B.Level=3;B.Part[Smith::Muzzle]=2;B.Part[Smith::Feed]=4;B.Part[Smith::Works]=8;L->Smithed[7]=B.Code();L->GunOne=7;L->GunTwo=9;K.P->Page(1);K.R.Run(.4);K.P->Pick(0);K.R.Run(.8);
    EXPECT(K.M->Active);EXPECT(K.M->GunId()==7);EXPECT(K.M->MagSize()==35);EXPECT(K.M->Magazine==35);EXPECT_NEAR(K.M->FireGap(),.0612/1.15,1e-4);EXPECT(K.M->LoadSpan()>2.0);
    // And it is that much faster at the trigger as well.
    K.M->SetActorLocation(FVector(-6300,0,96));K.P->SetControlRotation(FRotator(0,0,0));K.R.Run(.6);K.R.Press(K.P,EKeys::LeftMouseButton);K.R.Run(1.,1/120.);K.R.Release(K.P,EKeys::LeftMouseButton);const int Gone=35-K.M->Magazine;EXPECT(Gone>=17);EXPECT(Gone<=20);Note=Text("%d rounds in a second",Gone);
}
TEST(smith_what_falls_stays_there){
    FBuild B;B.Gun=7;B.Level=2;B.Part[Smith::Muzzle]=1;B.Part[Smith::Works]=8;FKit K(7,3,TEXT("?Guns=0"),B.Code());auto* L=K.P->Profile.Get();
    K.M->SetActorLocation(FVector(-6300,0,96));K.R.Run(.5);K.M->Finish(false);                          // looked at in the same moment: the building is swept as soon as the last one has left
    EXPECT(L->Rack[7]==0);EXPECT(!L->Has(7));EXPECT(L->Level(7)==2);EXPECT(FBuild::Of(L->Build(7)).Part[Smith::Works]==0);EXPECT(L->Has(3));EXPECT(K.P->Gone.Num()==1);EXPECT(L->GunOne!=7);EXPECT(L->GunOne!=L->GunTwo);
    // The bag has the gun and both pieces, not the one that is lent to everybody.
    std::multiset<int> In;for(auto* C:K.R.Find<ABoxCache>())if(C->Kind==Haul::Bag)for(uint8 Id:C->Open)In.insert(Id);
    EXPECT(In.count(Haul::Guns+7)==1);EXPECT(In.count(Smith::First)==1);EXPECT(In.count(Smith::First+7)==1);EXPECT(In.count(Haul::Guns+3)==0);
}
TEST(smith_a_found_gun_goes_onto_the_rack){
    FKit K(3,4);auto* L=K.P->Profile.Get();const int Had=L->Rack[8],Bank=L->Bank;K.M->Things={uint8(Haul::Guns+8),uint8(Smith::First+7),uint8(27)};K.M->Cargo=3;K.M->Value=Haul::Worth(K.M->Things);K.M->Finish(true);K.R.Run(.5);
    EXPECT(L->Rack[8]==Had+1);EXPECT(L->Store[Smith::First+7]==1);EXPECT(L->Bank==Bank+Haul::Worth(Smith::First+7)+Haul::Worth(27));EXPECT(K.P->Gone.IsEmpty());
    // Selling everything leaves the pieces for the bench, and what the counter has asked for. Today it asks for nothing.
    L->Asked={-1,-1,-1};K.P->Page(2);K.R.Run(.4);const int Scrip=L->Scrip;K.P->Pick(9);EXPECT(L->Scrip==Scrip+Haul::Worth(27));EXPECT(L->Store[Smith::First+7]==1);EXPECT(L->Bank==Haul::Worth(Smith::First+7));
}
// Computer couriers carry two guns like everybody, and leave them behind when they fall.
TEST(smith_couriers_carry_two){
    Raid R(NM_ListenServer,true,TEXT("?Bots=1?Guns=0"));auto* P=R.Join(true);R.Run(.6);P->Pick(0);R.Run(6);std::set<int> Seen;int Men=0,Parts=0;
    for(auto* M:R.Find<ARunner>())if(M->Alias&&M->Active){Men++;EXPECT(M->Slung.Num()==2);for(int32 C:M->Slung){const auto B=FBuild::Of(C);Seen.insert(B.Gun);for(uint8 k:B.Part)Parts+=k>0;}}
    EXPECT(Men>10);EXPECT(Seen.size()>=5);Note=Text("%d couriers, %d kinds of guns, %d pieces on them",Men,int(Seen.size()),Parts);
}
// The number on the left of the drum is what is left in it. The hand wheel runs on after a burst.
TEST(works_drum_wheel_and_hammer){
    FKit K(9,7);auto* M=K.M;EXPECT(M->GunId()==9);if(!M->Works||!M->Works->Has(9)){Note="not from the workshop yet";return;}
    M->SetActorLocation(FVector(-6300,0,96));K.R.Run(1.);double Drum=M->Works->Drum(*M);EXPECT_NEAR(Drum,0,1e-3);
    for(int i=1;i<=6;i++){M->Trigger(K.P->GetControlRotation(),false,false);double Down=0;for(int k=0;k<110;k++){K.R.W->Tick_(1/240.f);const double Now=M->Works->Drum(*M);EXPECT(Now<=Drum+.01);Drum=Now;for(const auto& H:M->Works->View[1].Rest)if(H.Of&&H.Move==FGunWorks::Hammer)Down=FMath::Max(Down,double(FMath::Abs(H.Part->GetRelativeRotation().Pitch)));}
        EXPECT(M->Magazine==6-i);EXPECT_NEAR(Drum,-60*i,.5);EXPECT(Down>30);}
    K.Tap(EKeys::Two);EXPECT(M->GunId()==7);K.R.Run(.5);K.R.Press(K.P,EKeys::LeftMouseButton);K.R.Run(1,1/120.);K.R.Release(K.P,EKeys::LeftMouseButton);const float Fast=M->Works->SpinRate;K.R.Run(.5,1/120.);const float Slow=M->Works->SpinRate;EXPECT(Fast>600);EXPECT(Slow>100);EXPECT(Slow<Fast*.7);K.R.Run(6);EXPECT(M->Works->SpinRate==0);
    Note=Text("the wheel: %.0f degrees a second in the burst, %.0f half a second later",Fast,Slow);
}
