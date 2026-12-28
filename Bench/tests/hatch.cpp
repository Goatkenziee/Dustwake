// The quiet way out: two hatches in the floor, one key, four seconds. And what is sewn into the lining.
#include "stage.h"
#include "Raid.h"
#include "Walk.h"
#include "Haul.h"
#include "Mind.h"
#include "Strain.h"
using namespace Stage;
struct FWell
{
    Raid R;ARelayPilot* P;ARunner* M;
    explicit FWell(bool Keyed,int32 Way=5,const TCHAR* Options=TEXT("?Bots=0")):R(NM_ListenServer,true,Options),P(R.Join(true)),M(nullptr){
        R.Run(.4);Stage::Paths(UWalkMap::Of(R.Mode));P->Pick(0);R.Run(.5);M=R.Man(0);for(auto* G:R.Find<ASentry>())G->Destroy();
        auto* S=ARaidState::Of(M);R.W->Time_+=200-S->Age();M->TimeLeft=1e6;M->Landed=9;M->Invulnerable=99;for(auto* G:R.Find<ASentry>())G->Destroy();
        if(Keyed)Give(M,Haul::Key);
        Stand(M,Way);R.Run(.4,1/60.);
    }
    static void Give(ARunner* Who,int32 Id){Who->Things.Add(uint8(Id));Who->Cargo++;Who->Value+=Haul::Worth(uint8(Id));}
    static void Stand(ARunner* Who,int32 Way,double Off=60){const auto H=Site::Hatches[Way-5];Who->TeleportTo(H.At()+FRotator(0,H.Yaw+180,0).RotateVector(FVector(Off,0,0))+FVector(0,0,100),FRotator::ZeroRotator);}
    int32 Store(int32 Id) const{return P->Profile->Store.IsValidIndex(Id)?P->Profile->Store[Id]:0;}
};
// Every crew can walk to both of them, and one stands on them like on any floor.
TEST(hatch_can_be_reached_from_every_gate){
    Raid R(NM_ListenServer,true,TEXT("?Bots=0"));auto* P=R.Join(true);R.Run(.4);auto* Map=UWalkMap::Of(R.Mode);Stage::Paths(Map);P->Pick(0);R.Run(.5);auto* M=R.Man(0);for(auto* G:R.Find<ASentry>())G->Destroy();
    for(int w:{5,6}){
        const FVector H=DW::Exit(w);double Far=0;int Ways=0;
        for(const auto& S:Site::Starts)if(S.B==0){TArray<FVector> Way;const bool Can=Map->Route(S.At(),H,40,Way);double L=Can?FVector::Dist(S.At(),Way[0]):0;for(int i=1;i<Way.Num();i++)L+=FVector::Dist(Way[i-1],Way[i]);EXPECT(Can);Ways+=Can;Far=FMath::Max(Far,L);EXPECT(L>1500);}
        FWell::Stand(M,w,0);R.Run(.6,1/60.);EXPECT(M->LiftHere()==w);EXPECT_NEAR(M->GetActorLocation().Z-H.Z,100,14);
        const auto* Room=Site::RoomAt(H+FVector(0,0,60));Note+=Text("hatch %d in %s: %d of %d gates, the longest way %.0f m, one stands %.0f cm above the floor; ",w-4,Room?Bench::Narrow(Room->Name).c_str():"?",Ways,int(Site::Gates),Far/100,M->GetActorLocation().Z-H.Z-94);
    }
}
TEST(hatch_needs_a_key){
    FWell W(false);EXPECT(W.M->LiftHere()==5);W.M->Act(1);W.R.Run(.3);EXPECT(W.M->Lift<=0);EXPECT(W.M->Active);EXPECT(W.P->Notice.Contains(TEXT("porter's key")));
}
TEST(hatch_opens_quietly_and_eats_the_key){
    FWell W(true);auto* M=W.M;FWell::Give(M,8);const int32 Mine=M->Value;
    // Two of the Choir: one behind the next wall, one far away. A lift would bring both.
    auto* Close=W.R.Mode->Post(DW::Exit(5)+FVector(0,1150,0),0,0,0,true);if(Close){Close->SetActorTickEnabled(false);Close->Seek=0;Close->Heard=0;}
    W.R.Press(W.P,EKeys::E);W.R.Run(.1);W.R.Release(W.P,EKeys::E);EXPECT(M->Lift>3.5f);if(Close){EXPECT(Close->Heard<=0);EXPECT(Close->Seek<=0);}double T=0;int32 Men=0;while(M->Active&&T<8){Men=0;for(auto* G:W.R.Find<ASentry>())Men+=G!=Close;W.R.Mode->SendClock=99;W.R.Run(.1);T+=.1;}
    EXPECT(!M->Active);EXPECT_NEAR(T,3.95+1.9,.3);EXPECT(W.P->Success);EXPECT(!M->Things.Contains(uint8(Haul::Key)));
    EXPECT(W.Store(8)==1);EXPECT(W.Store(Haul::Key)==0);EXPECT(W.P->Profile->Bank==Mine-Haul::Worth(uint8(Haul::Key)));
    EXPECT(Men==0);
    Note=Text("open after %.2f s, %d scrip home, the machine eleven metres away noticed nothing, nobody was sent",T,W.P->Profile->Bank);
}
TEST(hatch_stops_when_one_walks_away){
    FWell W(true,6);W.M->Act(1);W.R.Run(1.5);EXPECT(W.M->Lift>1.5f);FWell::Stand(W.M,6,420);W.R.Run(.3);EXPECT(W.M->Lift<=0);EXPECT(W.M->Active);EXPECT(W.M->HasKey());
}
// One key for the whole crew, whoever has it.
TEST(hatch_takes_the_crew_along){
    FWell W(false);auto* Q=W.R.Join(false);W.R.Run(.4);Q->Crew=1;Q->Pick(0);W.R.Run(.5);auto* B=W.R.Man(1);
    if(!B->Active){B->Enter(0,0,0,W.M->CrewId,10,false);W.R.Run(.3);}
    B->CrewId=W.M->CrewId;B->Invulnerable=99;B->TimeLeft=1e6;FWell::Give(B,Haul::Key);FWell::Give(B,5);FWell::Stand(B,5,-60);W.R.Run(.4,1/60.);
    EXPECT(B->LiftHere()==5);B->Act(1);W.R.Run(7);EXPECT(!B->Active);EXPECT(!W.M->Active);EXPECT(W.P->Success);EXPECT(Q->Success);EXPECT(!Q->Brought.Contains(uint8(Haul::Key)));EXPECT(Q->Brought.Contains(uint8(5)));
}
// From the locker into the raid and back: it is there once, whatever happens.
TEST(hatch_key_from_the_locker){
    std::string All;const int32 K=Haul::Key,Costs=Haul::Worth(uint8(K));
    for(int How=0;How<4;How++){
        Raid R(NM_ListenServer,true,TEXT("?Bots=0"));auto* P=R.Join(true);R.Run(.4);Stage::Paths(UWalkMap::Of(R.Mode));
        P->Profile->Store.SetNumZeroed(Haul::Count);P->Profile->Store[K]=2;P->Profile->Bank=2*Costs;P->Profile->TakesKey=How!=3;
        P->Pick(0);R.Run(.5);auto* M=R.Man(0);for(auto* G:R.Find<ASentry>())G->Destroy();M->TimeLeft=1e6;
        EXPECT(M->HasKey()==(How!=3));EXPECT(M->Cargo==(How!=3));EXPECT(M->Value==(How!=3?Costs:0));
        if(How==0)M->Finish(true);                                          // home by the lift, the key unused
        if(How==1){M->Act(99);R.Run(.1);}                                   // gives up: gone
        if(How==2){M->Things.Add(8);M->Cargo++;M->Value+=Haul::Worth(8);M->Finish(false);}      // falls: the lining saves the better of two small things
        if(How==3)M->Finish(false);                                         // never took it along
        R.Run(.2);const int32 Left=P->Profile->Store[K],Bank=P->Profile->Bank;All+=Text("%d keys %d scrip; ",Left,Bank);
        if(How==0||How==3){EXPECT(Left==2);EXPECT(Bank==2*Costs);}
        if(How==1){EXPECT(Left==1);EXPECT(Bank==Costs);}
        if(How==2){EXPECT(Left+P->Profile->Store[8]==2);EXPECT(P->Sewn>=0);EXPECT(Bank==Costs+Haul::Worth(uint8(P->Sewn)));}
    }
    Note=All;
}
TEST(pocket_keeps_one_small_thing){
    FWell W(false);auto* M=W.M;const int32 Old=Haul::Archive;
    // The heaviest, the best and the archive are not for the lining.
    TArray<uint8> All;for(int32 i=0;i<Haul::Count;i++)All.Add(uint8(i));const int32 Best=Strain::Pocket(All);EXPECT(Best>=0);
    for(int32 i=0;i<Haul::Count;i++)if(Haul::Worth(uint8(i))>Haul::Worth(All[Best]))EXPECT(Haul::Things[i].Rank>3||Strain::Weight(uint8(i))>.85f||i==Old||i==Haul::Reel);
    EXPECT(Strain::Pocket(TArray<uint8>())==-1);{TArray<uint8> Big;Big.Add(uint8(Haul::Guns+5));EXPECT(Strain::Pocket(Big)==-1);}
    const uint8 Small=All[Best];FWell::Give(M,Small);FWell::Give(M,6);FWell::Give(M,8);const int32 Was=M->Things.Num();
    M->Finish(false);EXPECT(!W.P->Success);EXPECT(W.P->Sewn==Small);EXPECT(W.Store(Small)==1);EXPECT(W.P->Profile->Bank==Haul::Worth(Small));EXPECT(!M->Things.Contains(Small));EXPECT(M->Things.Num()==Was-1);
    // Whoever finds the pack finds the rest, and not that.
    int32 Bags=0;for(auto* C:W.R.Find<ABoxCache>())if(C->Kind==Haul::Bag){Bags++;EXPECT(!C->Open.Contains(Small));EXPECT(C->Open.Num()==Was-1);}EXPECT(Bags==1);
    Note=Text("the lining saves the %s, %d scrip",Bench::Narrow(Haul::Things[Small].Name).c_str(),Haul::Worth(Small));
}
// A computer crew that finds a key uses it.
TEST(hatch_crews_know_it_too){
    Raid R(NM_ListenServer,true,TEXT("?Bots=0"));auto* P=R.Join(true);R.Run(.4);Stage::Paths(UWalkMap::Of(R.Mode));P->Pick(0);R.Run(.5);auto* M=R.Man(0);M->TimeLeft=1e6;M->Invulnerable=1e6;for(auto* G:R.Find<ASentry>())G->Destroy();for(auto* C:R.Find<ABoxCache>())C->Destroy();
    TArray<ARunner*> Men;for(int i=0;i<3;i++){auto* B=ACourierMind::Send(R.W,3,i);EXPECT(B);if(!B)return;auto* C=Cast<ARunner>(B->GetPawn());C->SetActorLocation(DW::Exit(5)+FVector(900+90*i,2350-1700,100));Men.Add(C);}
    FWell::Give(Men[0],Haul::Key);R.Mode->Plans[2].Patience=0;R.Mode->Plans[2].Way=0;double T=0;int Left=3;
    while(T<60&&Left){for(auto* G:R.Find<ASentry>())G->Destroy();R.Run(.5);T+=.5;Left=0;for(auto* C:Men)Left+=C->Active;}
    EXPECT(DW::Hatch(R.Mode->Plans[2].Way));EXPECT(Left==0);EXPECT(ARaidState::Of(M)->Home[2]==3);Note=Text("way %d, all three gone after %.0f s",R.Mode->Plans[2].Way,T);
}
