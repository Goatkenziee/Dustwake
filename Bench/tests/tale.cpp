// The story: twelve letters, one after the other. What they say can be shown, where they send one is there, and each is answered by doing what it asks for.
#include "stage.h"
#include "Story.h"
#include "Site.h"
#include "Haul.h"
#include "Walk.h"
#include "Front.h"
#include "Strain.h"
using namespace Stage;
namespace {
struct FHill{
    Raid R;ARelayPilot* P;ARunner* M;ARunner* O;
    // One goes in with the letter, and somebody of another crew stays in there, so that the run goes on.
    FHill(int Letter,int Freed=0):R(NM_ListenServer,true){
        P=R.Join(true);R.Join(false);R.Run(.4);Stage::Paths(UWalkMap::Of(R.Mode));M=R.Man(0);O=R.Man(1);
        P->Profile->Chapter=Letter;P->Profile->Freed=Freed;P->Profile->Heard=-1;In();O->Enter(1,1,0,5,1,false);R.Run(.2);Quiet();
    }
    void In(){P->WaitInput=0;P->Pick(0);R.Run(.2);}
    void Quiet(){for(auto* G:R.Find<ASentry>())G->Destroy();R.Run(.05);}
    bool Go(FVector At){                                    // the nearest place to stand from which it can be reached
        auto* Map=UWalkMap::Of(R.Mode);double Best=1e9;FVector To=FVector::ZeroVector;
        for(int32 n=0;n<Map->Num();n++){const FVector S=Map->Spot(n);const double L=FVector::Dist2D(S,At);if(L<170&&FMath::Abs(S.Z-At.Z)<175&&L<Best&&Map->Gap(n)>=34){Best=L;To=S;}}
        if(Best>1e8)return false;M->TeleportTo(To+FVector(0,0,97),(At-To).Rotation());P->SetControlRotation(FRotator(-20,(At-To).Rotation().Yaw,0));R.Run(.3);return true;
    }
    bool There(){FVector At;return M->TaleSpot(At)&&Go(At);}
    int Letter()const{return P->Profile->Chapter;}
    void Falls(){M->Spent=true;for(int i=0;i<60&&M->Active;i++){M->TakeHit(30,O,true);if(i>8)R.Run(.5);}EXPECT(!M->Active);R.Run(.2);}      // for good: nobody there who could help, and no spike left
};
bool Plain(const TCHAR* Text,int Most){int n=0;for(;Text[n];n++)if(Text[n]<32||Text[n]>126||Text[n]=='/')return false;return n<=Most;}
}
TEST(tale_can_be_read){
    int Words=0;
    for(int i=0;i<Tale::Count;i++){
        const auto& L=Tale::Of(Tale::First+i);
        EXPECT(Plain(L.Name,22));EXPECT(Plain(L.Letter,290));EXPECT(Plain(L.Task,52));EXPECT(Plain(L.Verb,12));EXPECT(Plain(L.Thing,18));EXPECT(Plain(L.Found,260));EXPECT(Plain(L.Wire,110));EXPECT(Plain(L.After,260));EXPECT(L.Pays>0);
        const bool Goes=L.Goal==Tale::Read||L.Goal==Tale::Fetch||L.Goal==Tale::Play;EXPECT(Goes==(L.At!=Tale::Nowhere));EXPECT(Goes==(L.Hold>0));EXPECT(Goes==(L.Found[0]!=0));EXPECT(Goes==(L.Wire[0]!=0));
        for(const TCHAR* T:{L.Letter,L.Found,L.Wire,L.After})for(int n=0;T[n];n++)Words+=T[n]==' ';
    }
    EXPECT(Plain(Tale::Asks,300));EXPECT(Plain(Tale::Opened,330));
    // every room somebody has a word for is really there
    for(int i=0;i<Tale::Sayings();i++){EXPECT(Plain(Tale::Line(i),90));for(int n=0;Tale::Line(i)[n];n++)Words+=Tale::Line(i)[n]==' ';}
    int Rooms=0;for(const auto& Q:Site::Rooms){const int k=Tale::Saying(Q.Name);if(k>=0)Rooms++;}EXPECT(Rooms==Tale::Sayings());
    // after the last letter there is always something to do, and never twice the same in a row
    for(int k=0;k<20;k++){EXPECT(!Tale::Is(Tale::Next(Tale::Count,k)));EXPECT(Tale::Next(Tale::Count,k)!=Tale::Next(Tale::Count,k+1));}
    Note=Text("%d words in 12 letters and %d rooms",Words,Rooms);
}
TEST(tale_places_are_there){
    FHill H(1);bool Seen[Tale::Places]={};for(const auto& M:Site::Tales){EXPECT(M.A>=0&&M.A<Tale::Places);Seen[M.A]=true;const auto* In=Site::RoomAt(M.At());EXPECT(In!=nullptr);}
    for(bool s:Seen)EXPECT(s);
    for(int i=0;i<Tale::Count;i++){
        H.M->ContractId=Tale::First+i;FVector At;if(!H.M->TaleSpot(At))continue;const bool Can=H.There();const auto* In=Site::RoomAt(At);
        Note+=Text("%s%s in %s: %.0f cm",i>1?", ":"",Bench::Narrow(Tale::Of(Tale::First+i).Thing).c_str(),In?Bench::Narrow(In->Name).c_str():"?",Can?FVector::Dist2D(At,H.M->GetActorLocation()):-1.);EXPECT(Can);EXPECT(H.M->TaleHere());
    }
}
TEST(tale_what_one_has_read_one_knows){
    FHill H(1);EXPECT(H.M->ContractId==Tale::First+1);EXPECT(!H.M->TaleHere());EXPECT(H.There());EXPECT(H.M->TaleHere());
    // walking away stops it
    H.M->Act(1);EXPECT(H.M->Reading>0);H.R.Run(1);EXPECT(H.M->Reading>.2f&&!H.M->Learned);const FVector Was=H.M->GetActorLocation();H.M->SetActorLocation(Was+FVector(0,90,0));H.R.Run(.1);EXPECT(H.M->Reading==0);H.M->SetActorLocation(Was);H.R.Run(.2);
    H.M->Act(1);double T=0;while(!H.M->Learned&&T<9){H.R.Run(.1);T+=.1;}EXPECT_NEAR(T,2.6,.15);EXPECT(H.M->MetGoal());EXPECT(!H.M->TaleHere());
    // and even who falls has read it
    const int Money=H.P->Profile->Scrip;H.Falls();EXPECT(H.P->Screen==4);EXPECT(!H.P->Success);EXPECT(H.P->Completed);EXPECT(H.Letter()==2);EXPECT(H.P->Profile->Scrip==Money+130);EXPECT(H.P->Answered==Tale::First+1);
    // the next run brings the next letter, and the last one does not pay twice
    H.P->WaitInput=0;H.P->Page(1);H.In();EXPECT(H.M->ContractId==Tale::First+2);EXPECT(!H.M->Learned);H.M->Finish(true);H.R.Run(.2);EXPECT(H.Letter()==2);EXPECT(H.P->Answered==0);
}
TEST(tale_the_reel_has_to_come_home){
    FHill H(5);EXPECT(H.There());
    // a full pack has no room for it
    for(int i=0;i<H.M->Capacity;i++){H.M->Things.Add(9);H.M->Cargo++;}H.M->Act(1);H.R.Run(.3);EXPECT(H.M->Reading==0);EXPECT(!H.M->Learned);EXPECT(H.P->Notice.Contains(TEXT("full")));
    H.M->Things.Reset();H.M->Cargo=0;H.M->Value=0;H.M->Act(1);H.R.Run(3.5);EXPECT(H.M->Learned);EXPECT(H.M->Things.Contains(uint8(Haul::Reel)));EXPECT(H.M->Cargo==1);EXPECT(H.M->MetGoal());
    // whoever loses it has to go again
    H.Falls();EXPECT(H.Letter()==5);EXPECT(!H.P->Completed);
    H.P->Page(1);H.In();H.Quiet();EXPECT(H.There());H.M->Act(1);H.R.Run(3.5);EXPECT(H.M->Learned);H.M->Finish(true);H.R.Run(.2);EXPECT(H.Letter()==6);EXPECT(H.P->Completed);
}
TEST(tale_the_organ_calls_them){
    FHill H(10);EXPECT(H.There());const size_t Before=H.R.Find<ASentry>().size();EXPECT(Before==0);H.M->Act(1);double T=0;while(!H.M->Learned&&T<12){H.R.Run(.1);T+=.1;H.M->Hp=100;}EXPECT_NEAR(T,6,.3);
    H.R.Run(.2);const auto All=H.R.Find<ASentry>();Note=Text("%d come within a moment",int(All.size()));EXPECT(All.size()>=2);
    // it only counts for those who get out again
    H.M->Buffer=0;H.Falls();EXPECT(H.Letter()==10);
}
TEST(tale_from_the_first_letter_to_the_last){
    FHill H(0);int Runs=0,Money=H.P->Profile->Scrip,Pays=0;
    while(H.Letter()<Tale::Count&&Runs<30){
        const int k=H.Letter();EXPECT(H.M->Active);EXPECT(H.M->ContractId==Tale::First+k);const auto& L=Tale::Of(Tale::First+k);H.Quiet();
        switch(L.Goal){
            case Tale::Carry:H.M->Cargo=3;H.M->Things={9,9,9};break;
            case Tale::Read:case Tale::Fetch:case Tale::Play:EXPECT(H.There());H.M->Act(1);H.R.Run(L.Hold+.4);EXPECT(H.M->Learned);break;
            case Tale::Soul:H.M->Carried=1<<3;break;
            case Tale::Bell:H.M->Boss=true;break;
            case Tale::Nine:H.M->Carried=511;break;
        }
        H.M->Finish(true);H.R.Run(.2);Runs++;EXPECT(H.Letter()==k+1);EXPECT(H.P->Answered==Tale::First+k);Pays+=L.Pays;H.P->Page(1);if(H.Letter()<Tale::Count)H.In();
    }
    EXPECT(H.Letter()==Tale::Count);EXPECT(H.P->Profile->Freed==511);Note=Text("%d runs, the letters pay %d, %d scrip in all",Runs,Pays,H.P->Profile->Scrip-Money);
    // the question. Nobody answers it by accident, and only once for every nine
    auto Pick=[&](int What){H.P->WaitInput=0;H.P->Pick(What);H.R.Run(.2);};
    Pick(300);EXPECT(H.P->Screen==12);const int Had=H.P->Profile->Scrip;Pick(320);EXPECT(H.P->Profile->Freed==0);EXPECT(H.P->Profile->Nines==1);EXPECT(H.P->Profile->Scrip==Had+1500);Pick(320);EXPECT(H.P->Profile->Nines==1);EXPECT(H.P->Profile->Scrip==Had+1500);
    // and the house still has work for whoever goes in again
    H.P->Page(1);H.In();EXPECT(H.M->Active);EXPECT(!Tale::Is(H.M->ContractId));
}
TEST(tale_a_new_letter_comes_first){
    FHill H(0);H.M->Finish(false);H.R.Run(.2);H.P->Profile->Opened=0;H.P->Page(1);H.R.Run(.3);
    H.P->WaitInput=0;H.P->Pick(330);EXPECT(H.P->Screen==12);EXPECT(!H.M->Active);H.P->WaitInput=0;H.P->Pick(0);H.R.Run(.2);EXPECT(H.M->Active);EXPECT(H.P->Screen==0);
}
TEST(tale_not_on_the_street){
    Raid R(NM_ListenServer);auto* P=R.Join(true);R.Run(.5);P->WaitInput=0;P->Pick(0);R.Run(.2);auto* M=R.Man(0);EXPECT(M->Active);EXPECT(!Tale::Is(M->ContractId));EXPECT(!M->TaleHere());
}
