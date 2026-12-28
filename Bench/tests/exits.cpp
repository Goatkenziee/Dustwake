// Four loud ways out in two pairs, two quiet ones behind them. And the rules that decide how long a raid stays alive.
#include "stage.h"
#include "Raid.h"
#include "Walk.h"
#include "Haul.h"
#include "Mind.h"
#include "Strain.h"
#include "Lifts.h"
using namespace Stage;
static double Feet_(const UWalkMap* Map,const FVector& A,const FVector& B){TArray<FVector> W;if(!Map->Route(A,B,40,W))return -1;double L=FVector::Dist(A,W[0]);for(int i=1;i<W.Num();i++)L+=FVector::Dist(W[i-1],W[i]);return L;}
TEST(exits_two_pairs_far_apart){
    Raid R(NM_ListenServer,true,TEXT("?Bots=0"));R.Join(true);R.Run(.4);auto* Map=UWalkMap::Of(R.Mode);Stage::Paths(Map);auto* S=ARaidState::Of(R.Mode);
    EXPECT(DW::Louds()==4);EXPECT(DW::Exits()==6);EXPECT(DW::Hatch(5)&&DW::Hatch(6)&&!DW::Hatch(4));
    for(int F:{1,2}){
        S->First=uint8(F);TArray<int32> Pair;for(int32 i=1;i<=DW::Louds();i++)if(S->Soon(i))Pair.Add(i);EXPECT(Pair.Num()==2);if(Pair.Num()!=2)return;
        const double Apart=Feet_(Map,DW::Exit(Pair[0]),DW::Exit(Pair[1]));EXPECT(Apart>10000);double Most=0,Least=1e9;
        for(const auto& G:Site::Starts)if(G.B==0){double Near=1e9;for(int32 i:Pair){const double L=Feet_(Map,G.At(),DW::Exit(i));EXPECT(L>0);Near=FMath::Min(Near,L);}Most=FMath::Max(Most,Near);Least=FMath::Min(Least,Near);}
        EXPECT(Most<15000);EXPECT(Least>2500);Note+=Text("%d and %d: %.0f m apart, the nearer one lies %.0f to %.0f m from a gate; ",Pair[0],Pair[1],Apart/100,Least/100,Most/100);
    }
}
TEST(exits_wake_in_pairs){
    Raid R(NM_ListenServer,true,TEXT("?Bots=0"));auto* P=R.Join(true);R.Run(.4);Stage::Paths(UWalkMap::Of(R.Mode));P->Pick(0);R.Run(.5);auto* S=ARaidState::Of(R.Mode);
    auto Open=[&]{int32 n=0;for(int32 i=1;i<=DW::Louds();i++)n+=S->Open(i);return n;};
    auto At=[&](double Age){R.W->Time_+=Age-S->Age();};
    At(100);EXPECT(Open()==0);for(int32 i=1;i<=4;i++)EXPECT(S->OpensIn(i)>200);At(ARaidState::Early+5);EXPECT(Open()==2);for(int32 i=1;i<=4;i++)EXPECT(S->Open(i)==S->Soon(i));At(ARaidState::Late+5);EXPECT(Open()==4);EXPECT(S->Open(5));
}
// Anybody can stand at each of them, call it, steps in after ten seconds and rides away. Two of the Choir hear it.
TEST(exits_every_one_works){
    for(int N=1;N<=4;N++){
        Raid R(NM_ListenServer,true,TEXT("?Bots=0"));auto* P=R.Join(true);R.Run(.4);Stage::Paths(UWalkMap::Of(R.Mode));P->Pick(0);R.Run(.5);auto* M=R.Man(0);auto* S=ARaidState::Of(M);
        R.W->Time_+=ARaidState::Late+10-S->Age();M->TimeLeft=1e6;M->Landed=9;M->Invulnerable=1e6;R.Mode->SendClock=99;for(auto* G:R.Find<ASentry>())G->Destroy();
        const auto* Map=UWalkMap::Of(R.Mode);const int32 n=Map->At(DW::Exit(N),40);EXPECT(n>=0&&Map->Look(n).Main);M->TeleportTo(DW::Exit(N)+FVector(0,0,110),FRotator::ZeroRotator);R.Run(.6,1/60.);
        EXPECT(M->LiftHere()==N);R.Press(P,EKeys::E);R.Run(.1);R.Release(P,EKeys::E);EXPECT(M->Lift>9);const int32 Men=int32(R.Find<ASentry>().size());EXPECT(Men==2);
        double T=0;while(M->Active&&T<19){R.Mode->SendClock=99;M->Invulnerable=1e6;R.Run(.1);T+=.1;}EXPECT(!M->Active);EXPECT(P->Success);EXPECT_NEAR(T,9.9+Ferry::Long(N,0),.5);Note+=Text("%d: out after %.1f s, %d came; ",N,T,Men);
    }
}
// Whoever breaks a machine has a while without it.
TEST(exits_the_building_needs_time){
    Raid R(NM_ListenServer,true,TEXT("?Bots=0"));auto* P=R.Join(true);R.Run(.4);Stage::Paths(UWalkMap::Of(R.Mode));P->Pick(0);R.Run(.5);auto* M=R.Man(0);auto* S=ARaidState::Of(M);M->TimeLeft=1e6;M->Invulnerable=1e9;R.Mode->Bots=true;
    int32 Came=0;double Next=60;std::vector<ASentry*> Known;for(auto* G:R.Find<ASentry>())Known.push_back(G);const int32 First=int32(Known.size());
    // Every machine is broken as soon as it stands there: this is the most the building can ever send.
    for(int k=0;k<1600&&S->Age()<1190;k++){for(auto* G:R.Find<ASentry>()){if(G->Grade<4){Came+=k>0;G->Destroy();}}R.W->Time_+=.9;R.Mode->SendClock-=.9;M->TimeLeft=1e6;R.Run(.1);if(S->Age()>Next){Note+=Text("%.0f s: %d; ",S->Age(),Came);Next+=240;}}
    EXPECT(First>=12);EXPECT(Came>=25);EXPECT(Came<=64);Note+=Text("%d at the start, %d more in twenty minutes",First,Came);
}
TEST(exits_keys_are_rare){
    FRandomStream Dice(77);int32 Keys=0,Places=0;const int N=400;for(int n=0;n<N;n++)for(const auto& C:Site::Caches){TArray<uint8> In;Haul::Fill(Dice,C.B,C.A,In);Places+=n==0;for(uint8 I:In)Keys+=I==Haul::Key;}
    const double Mean=double(Keys)/N;EXPECT(Mean>1&&Mean<2.2);Note=Text("%.2f keys in a building, in %d places",Mean,Places);
}
TEST(exits_a_pack_holds_more_than_a_pocket){
    int32 Was=0;for(int Pack=0;Pack<4;Pack++){Raid R(NM_ListenServer,true,TEXT("?Bots=0"));auto* P=R.Join(true);R.Run(.4);P->Profile->Pockets=Pack;P->Pick(0);R.Run(.4);auto* M=R.Man(0);EXPECT(M->Capacity==10+2*Pack);EXPECT(M->Capacity>Was);Was=M->Capacity;Note+=Text("%d ",Was);}
}
// Crews of the computer use both doors of a pair, not one.
TEST(exits_crews_spread){
    Raid R(NM_ListenServer,true,TEXT("?Bots=0"));R.Join(true);R.Run(.4);auto* Map=UWalkMap::Of(R.Mode);Stage::Paths(Map);auto* S=ARaidState::Of(R.Mode);
    for(int F:{1,2}){S->First=uint8(F);std::map<int,int> To;for(const auto& C:Site::Caches){int Best=0;double Near=1e9;for(int32 i=1;i<=DW::Louds();i++)if(S->Soon(i)){const double L=Map->Far(C.At(),DW::Exit(i));if(L<Near){Near=L;Best=i;}}To[Best]++;}
        EXPECT(To.size()==2);int32 Less=1000,All=0;for(auto& t:To){Less=FMath::Min(Less,t.second);All+=t.second;}EXPECT(Less>=All/6);for(auto& t:To)Note+=Text("way %d is the nearer one for %d of %d places; ",t.first,t.second,All);}
}
