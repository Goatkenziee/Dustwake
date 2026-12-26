// Somebody loses the line in the middle of a run: the courier stays in there, the crew takes them along, and their player finds them again. Comeback.cpp
#include "stage.h"
#include "Raid.h"
#include "Walk.h"
#include "Mind.h"
#include "Counter.h"
#include "Haul.h"
using namespace Stage;
namespace {
const TCHAR* const Word=TEXT("0123456789ABCDEF0123456789ABCDEF");
// A host who is in there, and a guest of the same crew with the number 7 and a word.
struct FGuest{
    Raid R;ARelayPilot *Host=nullptr,*Guest=nullptr;ARunner *Mate=nullptr,*Body=nullptr;
    FGuest():R(NM_ListenServer,true,TEXT("?Bots=0?Guns=0")){
        Host=R.Join(true);Guest=R.Join(false);R.Run(.3);Host->WaitInput=0;Host->Pick(0);R.Run(.4);Mate=R.Man(0);
        Body=R.Man(1);Body->Books(7,Word);Body->Sling(11,12);Body->Enter(1,1,0,Mate->CrewId,0,false);R.Run(.8);
        for(auto* M:{Mate,Body})M->Invulnerable=1e6f;
        Stage::Paths(UWalkMap::Of(R.Mode));
    }
    // The line breaks: Unreal takes the controller away, and with it, as a rule, the body.
    void Cut(){Guest->Player_=false;Guest->Destroy();Guest=nullptr;}
    ARelayPilot* Again(){auto* P=R.Join(false);R.Run(.2);return P;}
    int Minds(){return int(R.Find<ACourierMind>().size());}
};
}
TEST(comeback_the_body_stays_and_goes_along){
    FGuest G;EXPECT(G.Body->Active&&G.Body->Booked==7);G.Body->Things.Add(3);G.Body->Cargo=1;G.Body->Hp=61;
    auto* B=G.Body;const int32 Gun=B->GunId();G.Cut();
    EXPECT(IsValid(B)&&B->Active);auto* Led=Cast<ACourierMind>(B->GetController());EXPECT(Led!=nullptr);EXPECT(B->Alias==ARunner::Lineless);EXPECT(B->Hp==61&&B->Things.Num()==1&&B->GunId()==Gun);
    EXPECT(std::wstring(ACourierMind::Name(B->Alias))==L"NO LINE");
    // It follows its crew: the other one goes sixty steps away.
    const auto* Map=UWalkMap::Of(G.R.Mode);int32 To=-1;const FVector From=G.Mate->GetActorLocation();
    for(int32 n=0;n<Map->Num();n+=7){const double L=Map->Far(From,Map->Spot(n));if(L>2600&&L<3400&&FMath::Abs(Map->Spot(n).Z-From.Z+90)<120){To=n;break;}}
    EXPECT(To>=0);G.Mate->SetActorLocation(Map->Spot(To)+FVector(0,0,96));const double Was=FVector::Dist(B->GetActorLocation(),G.Mate->GetActorLocation());
    G.R.Run(14);const double Now=FVector::Dist(B->GetActorLocation(),G.Mate->GetActorLocation());
    Note=Text("the others went %.0f m away, after 14 seconds it is %.0f m behind",Was/100,Now/100);EXPECT(Now<Was*.5||Now<900);
}
TEST(comeback_finds_its_own_courier){
    FGuest G;auto* B=G.Body;B->Things.Add(3);B->Things.Add(Haul::Key);B->Cargo=2;B->Hp=48;B->Kills=2;G.Cut();G.R.Run(5);
    auto* P=G.Again();auto* Fresh=Cast<ARunner>(P->GetPawn());EXPECT(Fresh&&Fresh!=B&&!Fresh->Active);const float Hp=B->Hp;const FVector At=B->GetActorLocation();
    P->Knocks(7,Word);
    EXPECT(P->GetPawn()==B);EXPECT(B->GetController()==P);EXPECT(!IsValid(Fresh)||Fresh->IsActorBeingDestroyed());EXPECT(G.Minds()==0);
    EXPECT(B->Active&&B->Alias==0&&B->LineLost==0);EXPECT(B->Hp==Hp&&B->Things.Num()==2&&B->Kills==2&&B->Booked==7);EXPECT_NEAR(FVector::Dist(At,B->GetActorLocation()),0,1);EXPECT(P->Screen==0);
    // And from here on it is an ordinary courier: it walks where the player wants.
    G.R.Run(2);EXPECT(B->Active&&P->GetPawn()==B);
}
TEST(comeback_only_with_the_right_word){
    FGuest G;auto* B=G.Body;G.Cut();G.R.Run(1);auto* P=G.Again();
    P->Knocks(7,TEXT("0123456789ABCDEF0123456789ABCDEE"));EXPECT(P->GetPawn()!=B);G.R.Run(2.5);
    P->Knocks(8,Word);EXPECT(P->GetPawn()!=B);G.R.Run(2.5);P->Knocks(7,TEXT(""));EXPECT(P->GetPawn()!=B);
    // Trying quickly one after the other is no use either: the right word too soon after a wrong one is not heard.
    P->Knocks(7,Word);EXPECT(P->GetPawn()!=B);EXPECT(Cast<ACourierMind>(B->GetController())!=nullptr);
    G.R.Run(2.5);P->Knocks(7,Word);EXPECT(P->GetPawn()==B);
}
TEST(comeback_the_sum_waits){
    for(bool Won:{false,true}){
        FGuest G;auto* B=G.Body;B->Things.Add(3);B->Cargo=1;B->Value=Haul::Worth(3);G.Cut();G.R.Run(1);
        B->Finish(Won);EXPECT(!B->Active);EXPECT(G.R.Mode->Sums.Num()==1);
        auto* P=G.Again();auto* L=NewObject<URelayProfile>();L->Unpack();L->Store.SetNumZeroed(Haul::Count);P->Profile=L;L->Numbers=6;L->Leaves(false);EXPECT(L->Raid==7);const int32 Had=L->Store[3];
        P->Knocks(7,Word);EXPECT(P->Screen==4);EXPECT(P->Success==Won);EXPECT(L->Raid==0);EXPECT(G.R.Mode->Sums.Num()==0);
        // What they carried comes home with them. After a defeat only what is sewn into the lining does, and here that is the same small thing.
        Note+=Text("%s: %d of it before, %d after, VIGIL %s. ",Won?"out":"fell",Had,L->Store[3],L->Has(11)?"on the rack":"gone");EXPECT(L->Store[3]==Had+1);EXPECT(L->Has(11)==Won);
        G.R.Run(2.5);const int32 Then=L->Store[3];P->Knocks(7,Word);EXPECT(L->Store[3]==Then&&L->Runs==1);
    }
}
TEST(comeback_no_way_out_of_a_fight){
    FGuest G;auto* B=G.Body;B->Invulnerable=0;B->Buffer=0;B->Hp=70;G.Cut();
    B->TakeHit(30,G.Mate,true);                                 // one's own crew does not count
    EXPECT(B->Hp==70);auto* S=G.R.Mode->Post(B->GetActorLocation()-FVector(300,0,90),0,0,0,false);EXPECT(S!=nullptr);
    B->TakeHit(30,S);EXPECT(B->Hp<45);B->TakeHit(200,S);EXPECT(B->Fading>0||!B->Active);
}
TEST(comeback_not_before_the_run_and_not_from_the_range){
    // In the line-up nobody has anything to lose yet: whoever goes there is gone.
    {Raid R(NM_ListenServer,true,TEXT("?Bots=0?Muster=11"));auto* H=R.Join(true);auto* P=R.Join(false);R.Run(.3);H->WaitInput=0;H->Pick(0);R.Run(.3);auto* B=R.Man(1);B->Books(7,Word);B->Enter(1,1,0,R.Man(0)->CrewId,0,false);R.Run(.3);
     EXPECT(B->Active&&B->Waits());P->Player_=false;P->Destroy();R.Run(.1);EXPECT(!IsValid(B)||B->IsActorBeingDestroyed());EXPECT(R.Find<ACourierMind>().empty());}
    // And whoever never said a word, as the scripts of the workshop do, leaves nothing behind.
    {FGuest G;auto* B=G.Body;B->Pass.Empty();G.Cut();G.R.Run(.1);EXPECT(!IsValid(B)||B->IsActorBeingDestroyed());}
}
TEST(comeback_while_the_old_line_is_not_buried_yet){
    // The new line is there before the host has noticed that the old one is dead.
    FGuest G;auto* B=G.Body;auto* Old=G.Guest;auto* P=G.Again();P->Knocks(7,Word);EXPECT(P->GetPawn()==B);EXPECT(Old->GetPawn()==nullptr);
    Old->Player_=false;Old->Destroy();G.R.Run(.5);EXPECT(IsValid(B)&&B->Active&&P->GetPawn()==B);EXPECT(G.Minds()==0);
}
TEST(comeback_the_run_waits_three_minutes){
    // The only one in there loses the line. The building is not swept under their feet.
    Raid R(NM_ListenServer,true,TEXT("?Bots=0"));R.Join(true);auto* P=R.Join(false);R.Run(.3);auto* B=R.Man(1);B->Books(7,Word);B->Enter(1,1,0,1,0,false);R.Run(.8);B->Invulnerable=1e6f;
    auto* S=ARaidState::Of(R.Mode);const double Began=S->Began;P->Player_=false;P->Destroy();R.Run(20);EXPECT(IsValid(B)&&B->Active);EXPECT(S->Running()&&S->Began==Began);
    R.W->Time_+=170;R.Run(3);EXPECT(!IsValid(B)||B->IsActorBeingDestroyed()||!B->Active||!S->Running());
}
TEST(comeback_the_book_keeps_the_place){
    auto* L=NewObject<URelayProfile>();L->Unpack();L->Store.SetNumZeroed(Haul::Count);EXPECT(!L->MayGoBack());
    L->Leaves(false);EXPECT(L->Pass.Len()==32);EXPECT(!L->MayGoBack());const FString One=L->Pass;      // on one's own computer there is nothing to go back to
    L->House=TEXT("192.168.0.7");EXPECT(L->MayGoBack());L->Since-=int64(ARaidState::Span)+200;EXPECT(!L->MayGoBack());L->Since+=300;EXPECT(L->MayGoBack());
    EXPECT(L->Vanished());EXPECT(!L->MayGoBack()&&L->Pass.IsEmpty()&&L->House.IsEmpty());L->Leaves(false);EXPECT(L->Pass!=One);
    // Whoever goes in somewhere else while the courier is still out there does not get the two guns back for free.
    const int32 N=L->Raid;L->House=TEXT("192.168.0.7");const bool Had=L->Has(11);L->Vanished();EXPECT(!Had);EXPECT(!L->Has(11)||L->Kept.Num()==0);EXPECT(!L->Returns(N,true));
}
