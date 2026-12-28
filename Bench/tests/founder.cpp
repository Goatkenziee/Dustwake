// Posts: who founded one, who belongs to it, whose badge is where, and what the crews think of it. Founder.cpp
#include "stage.h"
#include "Raid.h"
#include "Mind.h"
#include "Haul.h"
#include "Walk.h"
#include "Badge.h"
#include "Parley.h"
#include "Vault.h"
#include <random>
#include <set>
using namespace Stage;
using Badge::FBadge;using Badge::FMember;
namespace {
FBadge Draft(int Seed,const TCHAR* Name=TEXT("LAST TRAM")){FRandomStream D(Seed);FBadge B;B.Look=Badge::Roll(D);B.Name=Name;B.Motto=TEXT("Hold on to something.");return B;}
URelayProfile* Founder(int Seed=5,int32 Scrip=1000){auto* P=NewObject<URelayProfile>();P->Unpack();P->Scrip=Scrip;P->Founds(Draft(Seed));return P;}
FMember Who(const URelayProfile& P,int i){return P.Roster.IsValidIndex(i)?FMember::Of(P.Roster[i]):FMember();}
FString Issued(const URelayProfile& P,int i){return P.Issue(Who(P,i)).Text();}
FString Beside(const FMember& M){return FString::Printf(TEXT("C|%d|%s|%d"),M.Alias,*M.Name,M.Number);}
// Everything that has to be true of a book, whatever has happened.
std::string Broken(const URelayProfile& P){
    std::set<int> Numbers;int Along=0;const auto Post_=FBadge::Of(P.Founded);
    for(const FString& T:P.Roster){const auto M=FMember::Of(T);if(M.Text()!=T)return "a member that does not read back";if(M.Number<2||M.Number>P.Issued)return "a number nobody gave out";if(!Numbers.insert(M.Number).second)return "a number twice";Along+=M.State==FMember::Along;}
    if(Along>2)return "three come along";if(P.Roster.Num()>12||P.Board.Num()>12||P.Given.Num()>12||P.Trophies.Num()>24)return "too many of something";
    for(int32 v:P.Ties)if(v<-3||v>3)return "a crew that is more than a friend";
    if(P.TakenBy<0||P.TakenBy>7||P.Wears<0||P.Wears>P.Given.Num()||P.Scrip<0)return "a value out of its range";
    std::set<std::wstring> Laid;for(const FString& T:P.Board){const auto B=FBadge::Of(T);if(!B.Real()||B.Text()!=T)return "a badge on the table that is none";if(!Laid.insert(std::wstring(*T)).second)return "a badge twice on the table";
        if(Post_.Real()&&B.Kin(Post_))for(int i=0;i<P.Roster.Num();i++)if(Who(P,i).Number==B.Number&&Who(P,i).State!=FMember::Free)return "one's own people on the table";}
    return "";
}
}
// ---------------------------------------------------------------------------------------------- the book
TEST(post_founding_is_free_and_striking_anew_is_not){
    auto* P=NewObject<URelayProfile>();P->Unpack();P->Scrip=100;EXPECT(!P->Own().Real());
    auto D=Draft(3);EXPECT(P->Founds(D));const auto A=P->Own();EXPECT(A.Real()&&A.Number==1&&A.Seal>=1000&&A.Look==D.Look&&P->Scrip==100);EXPECT(std::wstring(*A.Owner)==L"THE FOUNDER");
    // Another look costs a hundred and fifty, and there are only a hundred.
    auto E=Draft(4);EXPECT(!P->Founds(E));EXPECT(P->Own().Look==D.Look);P->Scrip=200;EXPECT(P->Founds(E));EXPECT(P->Scrip==50&&P->Own().Seal==A.Seal&&P->Own().Number==1&&P->Own().Look==E.Look);
    // How one is called is nobody's business.
    EXPECT(P->Signs(TEXT("tamsin")));EXPECT(std::wstring(*P->Own().Owner)==L"TAMSIN"&&P->Scrip==50);EXPECT(!P->Signs(TEXT("  ")));EXPECT(!P->Signs(TEXT("TAMSIN")));
    // Nobody can found something that cannot be read from afar, or that has no name.
    auto F=E;F.Look.Field=0;F.Look.Ground=3;F.Look.Figure=3;P->Scrip=900;EXPECT(!Badge::Reads(F.Look));EXPECT(!P->Founds(F));auto G=E;G.Name=TEXT("ab");EXPECT(!P->Founds(G));EXPECT(P->Scrip==900);
    std::set<int> Seals;for(int i=0;i<200;i++)Seals.insert(Founder(i)->Own().Seal);EXPECT(Seals.size()>=199);
}
TEST(post_numbers_are_given_once){
    auto* P=Founder();std::set<int> No;const TCHAR* Names[]={TEXT("MARLOW"),TEXT("QUILL"),TEXT("SABLE"),TEXT("TAMSIN"),TEXT("ORIEL"),TEXT("BRANDT"),TEXT("IVES"),TEXT("CORDA"),TEXT("PETRA"),TEXT("HOLLIS"),TEXT("WICK"),TEXT("MAREN"),TEXT("DOV")};
    for(int i=0;i<12;i++){const int n=P->Gives(i+1,Names[i]);EXPECT(n>1);EXPECT(No.insert(n).second);}
    EXPECT(P->Gives(13,Names[12])==0);EXPECT(P->Gives(1,Names[0])==0);EXPECT(Who(*P,0).State==FMember::Along&&Who(*P,1).State==FMember::Along&&Who(*P,2).State==FMember::Stays);EXPECT(Broken(*P).empty());
    // The third one comes along: the first one makes room.
    EXPECT(P->Summons(4));EXPECT(Who(*P,4).State==FMember::Along);EXPECT(Who(*P,0).State==FMember::Stays);EXPECT(Broken(*P).empty());EXPECT(P->Summons(4));EXPECT(Who(*P,4).State==FMember::Stays);EXPECT(!P->Summons(40));
    TArray<FString> Come,Lost;TArray<uint8> Times;P->Follow(Come,Times,Lost);EXPECT(Come.Num()==1&&Times.Num()==1&&!Lost.Num());EXPECT(std::wstring(*FBadge::Of(Come[0]).Owner)==L"QUILL"&&FBadge::Of(Come[0]).Kin(P->Own()));
}
// Sent to a friend as a row of letters. One wrong letter, and it is not a badge.
TEST(post_a_badge_travels_as_letters){
    int Slips=0,Long=0;
    for(int s=0;s<40;s++){
        FRandomStream D(900+s);auto* P=Founder(s);auto Q=P->Own();Q.Name=Badge::RollName(D);Q.Motto=Badge::RollMotto(D);P->Scrip=999;P->Founds(Q);const int No=P->Gives(0,TEXT("A FRIEND"));EXPECT(No>1);
        const auto Mine=P->Issue(Who(*P,0));const FString Code=Badge::Spell(Mine);const auto Back=Badge::Unspell(Code);Long=FMath::Max(Long,Code.Len());
        EXPECT(Back.Real()&&Back.Look==Mine.Look&&Back.Seal==Mine.Seal&&Back.Number==No&&Back.Name==Mine.Name&&Back.Motto==Mine.Motto);
        EXPECT(Badge::Unspell(TEXT("  ")+Code.ToLower().Replace(TEXT("-"),TEXT(" "))+TEXT("\r\n")).Real());
        for(int i=0;i<Code.Len();i++)if(Code[i]!='-')for(const TCHAR* c=TEXT("0A5KZ");*c;c++)if(*c!=Code[i]){FString W=Code;W[i]=*c;Slips+=Badge::Unspell(W).Real();}
        FString Short=Code.Left(Code.Len()-3);EXPECT(!Badge::Unspell(Short).Real());
    }
    EXPECT(Slips==0);EXPECT(!Badge::Unspell(TEXT("")).Real());EXPECT(!Badge::Unspell(TEXT("hello there, this is only a message")).Real());EXPECT(Long<120);Note=Text("the longest one has %d signs",Long);
}
TEST(post_a_friend_wears_it){
    auto* P=Founder(7);auto* Q=Founder(8);P->Gives(0,TEXT("ALEX"));const auto B=P->Issue(Who(*P,0));
    EXPECT(!P->Accepts(B.Text()));const int k=Q->Accepts(B.Text());EXPECT(k==1);EXPECT(!Q->Accepts(B.Text()));Q->Wears=k;EXPECT(Q->Own().Kin(P->Own())&&Q->Own().Number==2);
    // Under somebody else's badge one's own people stay at home.
    Q->Gives(3,TEXT("SABLE"));TArray<FString> Come,Lost;TArray<uint8> Times;Q->Follow(Come,Times,Lost);EXPECT(!Come.Num());Q->Wears=0;Q->Follow(Come,Times,Lost);EXPECT(Come.Num()==1);
    // Another number of the same Post takes the place of the first, and heals the loss of it.
    Q->Wears=1;Q->TakenBy=3;auto C=B;C.Number=9;EXPECT(Q->Accepts(C.Text())==1);EXPECT(Q->Given.Num()==1&&!Q->TakenBy&&Q->Own().Number==9);auto Bad=B;Bad.Number=1;EXPECT(!Q->Accepts(Bad.Text()));
}
TEST(post_a_raid_is_settled_once){
    auto* P=Founder();P->Gives(1,TEXT("MARLOW"));P->Gives(2,TEXT("QUILL"));TArray<FString> News;
    // Both come home.
    EXPECT(P->Homecoming(1,true,{},{},{Beside(Who(*P,0)),Beside(Who(*P,1))},0,0,News));EXPECT(Who(*P,0).Raids==1&&Who(*P,1).Raids==1&&News.Num()==2);EXPECT(!P->Homecoming(1,true,{},{},{Beside(Who(*P,0))},0,0,News));EXPECT(Who(*P,0).Raids==1);
    // One falls and stays there. Nobody comes along under that name until the badge is back.
    EXPECT(P->Homecoming(2,true,{},{Issued(*P,0)},{Beside(Who(*P,1))},0,0,News));EXPECT(Who(*P,0).State==FMember::Taken&&Who(*P,1).Raids==2);EXPECT(!P->Summons(0));
    TArray<FString> Come,Lost;TArray<uint8> Times;P->Follow(Come,Times,Lost);EXPECT(Come.Num()==1&&Lost.Num()==1&&Lost[0][0]=='7');
    EXPECT(P->Homecoming(3,true,{Issued(*P,0)},{},{},0,0,News));EXPECT(Who(*P,0).State==FMember::Along&&Who(*P,0).Raids==1);EXPECT(!P->Board.Num());
    // One falls, and somebody carries the badge out: nothing is lost.
    EXPECT(P->Homecoming(4,true,{Issued(*P,1)},{Issued(*P,1)},{},0,0,News));EXPECT(Who(*P,1).State==FMember::Along&&Who(*P,1).Raids==2);
    // The founder falls. A crew has it, and it comes back three runs later.
    EXPECT(P->Homecoming(5,false,{},{},{},4,0,News));EXPECT(P->TakenBy==4);P->Follow(Come,Times,Lost);EXPECT(Lost.Num()==1&&Lost[0][0]=='4');EXPECT(P->Homecoming(6,false,{},{},{},0,0,News));EXPECT(P->TakenBy==4);
    EXPECT(P->Homecoming(8,true,{P->Own().Text()},{},{},0,0,News));EXPECT(!P->TakenBy&&!P->Board.Num());EXPECT(!P->Homecoming(7,false,{},{},{},2,0,News));EXPECT(!P->TakenBy);
    // Found again in there, and lost a second time to somebody else.
    P->TakenBy=4;EXPECT(P->Homecoming(9,false,{},{},{},2,0,News));EXPECT(P->TakenBy==2);EXPECT(P->Homecoming(10,false,{},{},{},-1,0,News));EXPECT(!P->TakenBy);
    P->TakenBy=7;P->Scrip=59;EXPECT(!P->Strikes());P->Scrip=61;EXPECT(P->Strikes());EXPECT(P->Scrip==1&&!P->TakenBy&&!P->Strikes());EXPECT(Broken(*P).empty());
}
TEST(post_crews_remember_what_one_does_with_theirs){
    auto* P=Founder();TArray<FString> News;auto Of=[](int c,int n){auto B=Badge::OfCrew(c);B.Number=n;B.Owner=TEXT("WICK");return B.Text();};
    EXPECT(P->Homecoming(1,true,{Of(2,11),Of(2,12),Of(2,13),Of(5,40),Of(2,11)},{},{},0,0,News));EXPECT(P->Board.Num()==4);const int32 Had=P->Scrip;
    for(int i=0;i<3;i++)EXPECT(P->Decides(0,true));EXPECT(P->Scrip==Had+90&&P->Ties[2]==3);EXPECT(P->Given.Num()==1&&FBadge::Of(P->Given[0]).Seal==2&&FBadge::Of(P->Given[0]).Number>=100);
    EXPECT(P->Decides(0,false));EXPECT(P->Ties[5]==-1&&P->Trophies.Num()==1&&P->Scrip==Had+90&&!P->Board.Num());EXPECT(!P->Decides(0,true));
    // Rang the bell and shot.
    EXPECT(P->Homecoming(2,true,{},{},{},0,1<<2|1<<5,News));EXPECT(P->Ties[2]==2&&P->Ties[5]==-2);
    // What the server hears of it.
    Raid R(NM_ListenServer);R.Join(true);auto* M=R.Man(0);M->Repute=P->Repute();EXPECT(M->Likes(2)==2&&M->Likes(5)==-2&&M->Likes(1)==0&&M->Likes(6)==0&&M->Likes(0)==0&&M->Likes(7)==0);
    for(int c=1;c<=6;c++)for(int v=-3;v<=3;v++){P->Ties[c]=v;M->Repute=P->Repute();EXPECT(M->Likes(c)==v);}
}
// Ten thousand runs with everything that can come home in any order. After each of them the book is right.
TEST(post_ten_thousand_runs_and_nobody_is_in_two_places){
    int Homes=0,Gone=0,Back=0,Gifts=0;std::string Bad;
    for(int s=0;s<20&&Bad.empty();s++){
        std::mt19937 Dice(unsigned(700+s));auto Roll=[&](int n){return int(Dice()%unsigned(n));};FMath::RandInit(40+s);auto* P=Founder(s,500);TArray<FString> News;
        for(int k=1;k<=500&&Bad.empty();k++){
            TArray<FString> Found,Fell,With;const bool Alive=Roll(3)>0;const int32 Before=P->TakenBy;
            for(int i=0;i<P->Roster.Num();i++){
                const auto M=Who(*P,i);if(M.State==FMember::Taken){if(!Roll(4))Found.Add(Issued(*P,i));}
                else if(M.State==FMember::Along){if(!Roll(3)){Fell.Add(Issued(*P,i));if(!Roll(2))Found.Add(Issued(*P,i));}else With.Add(Beside(M));}
            }
            for(int i=Roll(4);i>0;i--){auto B=Badge::OfCrew(1+Roll(6));B.Number=2+Roll(90);B.Owner=TEXT("LARK");Found.Add(B.Text());}
            if(P->TakenBy&&!Roll(3))Found.Add(P->Own().Text());if(!Roll(9))Found.Add(TEXT("rubbish|1|2"));
            const int32 Taker=Alive?0:P->TakenBy?0:Roll(9)-1;if(!P->Homecoming(k,Alive,Found,Fell,With,Taker,Roll(20)?0:1<<(1+Roll(6)),News))Bad="not settled";
            Homes+=Alive;Gone+=!Before&&P->TakenBy;Back+=Before&&!P->TakenBy;
            if(P->Homecoming(k,true,Found,{},With,0,0,News))Bad="settled twice";
            if(!Roll(3)&&P->Roster.Num()<12){const int a=1+Roll(24);const int32 Was=P->Roster.Num();const bool Has=P->Roster.ContainsByPredicate([&](const FString& T){return FMember::Of(T).Alias==a;});const int No=P->Gives(a,ACourierMind::Name(a));if((No>0)==Has||P->Roster.Num()!=Was+(No>0))Bad="a badge for somebody who has one";}
            if(P->Roster.Num()&&!Roll(3))P->Summons(Roll(P->Roster.Num()));
            for(int i=0;i<3&&P->Board.Num();i++){const int32 Had=P->Given.Num();P->Decides(Roll(P->Board.Num()),Roll(3)>0);Gifts+=P->Given.Num()-Had;}
            if(P->TakenBy&&!Roll(12))P->Strikes();
            if(Bad.empty())Bad=Broken(*P);if(!Bad.empty())Bad+=Text("  after run %d of founder %d",k,s);
        }
    }
    EXPECT(Bad.empty());if(!Bad.empty())Fails.push_back(Bad);EXPECT(Gone>200&&Back>200&&Gifts>20);Note=Text("%d times home, the own badge %d times gone and %d times back, %d crews gave one of theirs",Homes,Gone,Back,Gifts);
}
TEST(post_the_book_is_kept){
    const FString Slot=TEXT("BenchPost");auto& F=IFileManager::Get();auto Sweep=[&]{for(const TCHAR* E:{TEXT(".sav"),TEXT("-previous.sav"),TEXT("-next.sav"),TEXT("-unreadable.sav")})F.Delete(*(FPaths::ProjectSavedDir()/TEXT("SaveGames")/(Slot+E)));};Sweep();
    auto* P=Founder(12);P->Gives(4,TEXT("TAMSIN"));P->Gives(0,TEXT("ALEX"));TArray<FString> News;auto B=Badge::OfCrew(3);B.Number=20;B.Owner=TEXT("ROOK");P->Homecoming(3,false,{B.Text()},{Issued(*P,0)},{},5,1<<4,News);P->Trophies.Add(B.Text());auto G=Badge::OfCrew(6);G.Number=300;P->Accepts(G.Text());P->Wears=1;
    EXPECT(Vault::Keep(P,Slot));Vault::EState S;auto* Q=Vault::Open(Slot,S);EXPECT(Q!=nullptr);
    if(Q)EXPECT(Q->Founded==P->Founded&&Q->Given==P->Given&&Q->Wears==1&&Q->Issued==P->Issued&&Q->Roster==P->Roster&&Q->Board==P->Board&&Q->Trophies==P->Trophies&&Q->Ties==P->Ties&&Q->TakenBy==5&&Q->Settled==3);
    Sweep();
}
// ---------------------------------------------------------------------------------------------- in the raid
namespace {
const FVector Yard(-9000,-400,100);
void Quiet(Raid& R){for(auto* G:R.Find<ASentry>())G->Destroy();for(auto* C:R.Find<ABoxCache>())C->Destroy();R.Run(.1);}
void Go(Raid& R,ARelayPilot* P){P->WaitInput=0;P->Pick(0);R.Run(.1);}
void Put(ARunner* M,FVector At,float Yaw=0){M->TeleportTo(At,FRotator(0,Yaw,0));if(auto* C=M->GetController())C->SetControlRotation(FRotator(0,Yaw,0));}
ABoxCache* Bag(Raid& R,const TCHAR* Name){for(auto* C:R.Find<ABoxCache>())if(C->Kind==Haul::Bag&&C->Whose==Name)return C;return nullptr;}
// Goes there, kneels down, and takes everything out of it.
void Empty(Raid& R,ARunner* M,ABoxCache* C){Put(M,C->GetActorLocation()+FVector(-110,0,96));if(auto* P=M->GetController())P->SetControlRotation(FRotator(-35,0,0));R.Run(.2);M->Act(1);for(int i=0;i<60&&(M->Digging==C||!i);i++)R.Run(.1);}
}
TEST(post_ones_own_people_come_along_by_name){
    int Kin=0;double Skill=0;
    for(int s=0;s<3;s++){
        FMath::RandInit(60+s);Raid R(NM_ListenServer,true,TEXT("?Bots=1?Guns=0"));auto* P=R.Join(true);R.Run(.1);Stage::Paths(UWalkMap::Of(R.Mode));auto* L=P->Profile.Get();L->Founds(Draft(5+s));L->Gives(1,TEXT("MARLOW"));L->Gives(9,TEXT("PETRA"));L->Gives(14,TEXT("LARK"));auto V=Who(*L,1);V.Raids=5;L->Roster[1]=V.Text();
        Go(R,P);auto* M=R.Man(0);EXPECT(M->Active&&M->Crest==L->Own().Text()&&M->Emblem.Number==1);R.Run(12);int Here=0,Named=0,Strangers=0,Bare=0;
        for(auto* C:R.Find<ACourierMind>()){auto* W=Cast<ARunner>(C->GetPawn());if(!W||!W->Active)continue;const std::wstring N=ACourierMind::Name(W->Alias);const bool Own=N==L"MARLOW"||N==L"PETRA"||N==L"LARK";
            if(W->CrewId==M->CrewId){Here++;if(Own){Named++;EXPECT(N!=L"LARK");EXPECT(W->Emblem.Kin(M->Emblem)&&W->Emblem.Number==(N==L"MARLOW"?2:3));if(N==L"PETRA"){Skill=C->Skill;EXPECT_NEAR(C->Skill,.8,.001);}}else EXPECT(W->Emblem.Seal==M->CrewId&&W->Emblem.Number>1);}
            else{Strangers++;EXPECT(!Own||N==L"LARK");EXPECT(W->Emblem.Seal==W->CrewId);}
            Bare+=!W->Emblem.Real();}
        EXPECT(Here==2&&Named==2&&Strangers==15&&!Bare);if(Here!=2||Strangers!=15)Note+=Text(" [%d with them, %d others]",Here,Strangers);Kin+=Named;
    }
    Note+=Text("%d of 6 came, one with five runs behind them shoots with %.2f",Kin,Skill);
}
TEST(post_whoever_has_none_is_a_guest_of_the_crew){
    Raid R(NM_ListenServer,true,TEXT("?Bots=0?Guns=0"));auto* P=R.Join(true);R.Run(.2);Go(R,P);auto* M=R.Man(0);EXPECT(M->Active&&M->Emblem.Seal==M->CrewId&&!M->Emblem.Number);
    Quiet(R);M->Things.Add(3);M->Cargo=1;M->Finish(false);auto Bags=R.Find<ABoxCache>();EXPECT(Bags.size()==1);if(Bags.size()==1)EXPECT(!Bags[0]->Medals.Num()&&Bags[0]->Whose.IsEmpty());EXPECT(!P->Profile->TakenBy&&!P->Profile->Board.Num());
}
// One of their own falls. With the badge in the pack they are home again, without it they stay in there.
TEST(post_the_badge_of_the_fallen_is_brought_out_or_not){
    for(int k=0;k<2;k++){
        Raid R(NM_ListenServer,true,TEXT("?Bots=0?Guns=0"));auto* P=R.Join(true);R.Run(.2);auto* L=P->Profile.Get();L->Founds(Draft(5));L->Gives(1,TEXT("MARLOW"));Go(R,P);auto* M=R.Man(0);R.Run(.3);Quiet(R);M->Invulnerable=1e6f;
        const int32 No=L->Raid;EXPECT(No>0&&M->Booked==No);auto* C=ACourierMind::Send(R.W,M->CrewId,1,Issued(*L,0),2);EXPECT(C!=nullptr);if(!C)return;auto* W=Cast<ARunner>(C->GetPawn());Put(M,Yard);Put(W,Yard+FVector(700,0,0));R.Run(.3);
        W->Finish(false);R.Run(.3);auto* B=Bag(R,TEXT("MARLOW"));EXPECT(B&&B->Medals.Num()==1);if(!B)return;EXPECT(R.Mode->Felled.Num()==1);
        if(k){Empty(R,M,B);EXPECT(M->Medals.Num()==1&&!B->Medals.Num());EXPECT(P->MedalTime>0&&P->Medal==M->Medals[0]);}
        M->Finish(true);R.Run(.2);EXPECT(L->Settled==No);EXPECT(Who(*L,0).State==(k?FMember::Along:FMember::Taken));EXPECT(!L->Board.Num());EXPECT(P->Told.Num()==1);EXPECT(!L->TakenBy);
    }
}
// A person falls to another person, who carries the badge home and has to decide.
TEST(post_a_strangers_badge_lies_on_the_table){
    Raid R(NM_ListenServer,true,TEXT("?Bots=0?Guns=0"));auto* A=R.Join(true);auto* Z=R.Join(false);R.Run(.2);auto* L=A->Profile.Get();if(!Z->Profile)Z->Profile=NewObject<URelayProfile>();auto* K=Z->Profile.Get();K->Unpack();
    K->Founds(Draft(9,TEXT("NIGHT DESK")));Go(R,A);auto* M=R.Man(0);auto* W=R.Man(1);W->Introduce(K->Own().Text(),false,{},{},{},0);K->Leaves(false);W->Books(K->Raid,TEXT("0123456789ABCDEF0123456789ABCDEF"));W->Sling(11,12);W->Enter(1,1,0,M->CrewId%6+1,0,false);R.Run(.4);Quiet(R);
    EXPECT(W->Active&&W->CrewId!=M->CrewId&&W->Emblem.Number==1);Put(M,Yard);Put(W,Yard+FVector(600,0,0));R.Run(.3);W->Invulnerable=0;W->TakeHit(900,M);R.Run(.2);W->Fading=.01f;R.Run(.5);EXPECT(!W->Active);
    auto* B=Bag(R,TEXT("THE FOUNDER"));EXPECT(B!=nullptr);if(!B)return;M->Invulnerable=1e6f;Empty(R,M,B);EXPECT(M->Medals.Num()==1);const int32 Had=L->Scrip;M->Finish(true);R.Run(.2);EXPECT(L->Board.Num()==1);
    // Theirs is in the hands of that crew now. Nobody but them gets it back, and only when they are on the line.
    Z->Badges(K->Raid,false,{},{},{},M->CrewId,0);EXPECT(K->TakenBy==M->CrewId);A->WaitInput=0;A->Pick(490);EXPECT(A->Screen==14&&A->Sheet==2);A->WaitInput=0;A->Pick(460);R.Run(.1);
    EXPECT(!L->Board.Num());EXPECT(L->Scrip==Had+30);EXPECT(!K->TakenBy);Note=Text("scrip %d and %d",Had,L->Scrip);
}
// What was taken earlier walks in there on something. Break it, and the badge lies beside it.
TEST(post_a_lost_badge_hangs_on_something_in_there){
    int Worn=0;double Way=0;
    for(int s=0;s<3;s++){
        FMath::RandInit(90+s);Raid R(NM_ListenServer,true,TEXT("?Bots=0"));auto* P=R.Join(true);R.Run(.2);Stage::Paths(UWalkMap::Of(R.Mode));auto* L=P->Profile.Get();L->Founds(Draft(5));L->Gives(1,TEXT("MARLOW"));auto V=Who(*L,0);V.State=FMember::Taken;L->Roster[0]=V.Text();L->TakenBy=7;
        Go(R,P);auto* M=R.Man(0);M->Invulnerable=1e6f;EXPECT(M->Tin&&M->Crest.IsEmpty());const FVector From=M->GetActorLocation();auto* S=ARaidState::Of(M);R.Until(40,[&]{return S->Age()>2;});R.Run(1.5);
        TArray<ASentry*> Has;for(auto* G:R.Find<ASentry>())if(!G->Crest.IsEmpty())Has.Add(G);EXPECT(Has.Num()==2);EXPECT(!R.Mode->Strays.Num());if(Has.Num()!=2)return;
        for(auto* G:Has){const double L_=UWalkMap::Of(R.Mode)->Far(From-FVector(0,0,90),G->GetActorLocation()-FVector(0,0,G->Stand()));EXPECT(L_>1500&&L_<12000);Way+=L_;Worn++;EXPECT(G->Grade<=1);}
        // The first of the two is broken.
        auto* G=FBadge::Of(Has[0]->Crest).Number==1?Has[0]:Has[1];const FVector At=G->GetActorLocation();for(auto* O:R.Find<ASentry>())if(O!=G)O->Destroy();for(auto* C:R.Find<ABoxCache>())C->Destroy();G->Strike(M,9999);R.Run(.3);
        auto* B=Bag(R,TEXT("THE FOUNDER"));EXPECT(B&&FVector::Dist2D(B->GetActorLocation(),At)<150);if(!B)return;EXPECT(B->Label().Contains(TEXT("'S BADGE")));EXPECT(G->Crest.IsEmpty());
        Empty(R,M,B);EXPECT(!M->Tin&&M->Emblem.Number==1&&M->Medals.Num()==1);M->Finish(true);R.Run(.1);EXPECT(!L->TakenBy);EXPECT(Who(*L,0).State==FMember::Taken);
    }
    Note=Text("%d badges on guards, %.0f m to walk on average",Worn,Way/100/FMath::Max(1,Worn));
}
TEST(post_a_crew_carries_what_it_took){
    FMath::RandInit(17);Raid R(NM_ListenServer,true,TEXT("?Bots=1?Guns=0"));auto* P=R.Join(true);R.Run(.2);Stage::Paths(UWalkMap::Of(R.Mode));auto* L=P->Profile.Get();L->Founds(Draft(5));const int32 Mine=1;P->Crew=Mine;const int32 Theirs=4;L->TakenBy=Theirs;Go(R,P);auto* M=R.Man(0);M->Invulnerable=1e6f;EXPECT(M->CrewId!=Theirs);
    ARunner* Has=nullptr;R.Until(60,[&]{for(auto* W:R.Find<ARunner>())if(W->Active&&W->Medals.Num())Has=W;return Has!=nullptr;},.1);EXPECT(Has!=nullptr);if(!Has)return;EXPECT(Has->CrewId==Theirs&&Has->Medals[0]==L->Own().Text());EXPECT(!R.Mode->Strays.Num());
    // Whoever takes it out of that pack has two: theirs, and one's own.
    for(auto* W:R.Find<ARunner>())if(W!=M&&W!=Has&&W->Active)W->Finish(false);Put(M,Yard);Put(Has,Yard+FVector(600,0,0));R.Run(.1);const FString Name=FString(ACourierMind::Name(Has->Alias)).ToUpper();for(auto* C:R.Find<ABoxCache>())C->Destroy();Has->Finish(false);R.Run(.2);
    auto* B=Bag(R,*Name);EXPECT(B&&B->Medals.Num()==2);if(!B)return;for(auto* G:R.Find<ASentry>())G->Destroy();Empty(R,M,B);EXPECT(!M->Tin&&M->Medals.Num()==2);M->Finish(true);R.Run(.1);EXPECT(!L->TakenBy&&L->Board.Num()==1&&FBadge::Of(L->Board[0]).Seal==Theirs);
}
// Their own people stand beside them when they fall: the badge comes home without having been lost.
TEST(post_ones_people_bring_the_badge_home){
    for(int k=0;k<2;k++){
        Raid R(NM_ListenServer,true,TEXT("?Bots=0?Guns=0"));auto* P=R.Join(true);R.Run(.2);auto* L=P->Profile.Get();L->Founds(Draft(5));L->Gives(1,TEXT("MARLOW"));Go(R,P);auto* M=R.Man(0);R.Run(.3);Quiet(R);auto* C=ACourierMind::Send(R.W,M->CrewId,1,Issued(*L,0),2);if(!C)return;auto* W=Cast<ARunner>(C->GetPawn());
        Put(M,Yard);Put(W,Yard+FVector(k?6000:500,0,0));W->SetActorTickEnabled(false);C->SetActorTickEnabled(false);R.Run(.1);M->Finish(false);EXPECT(L->TakenBy==(k?7:0));EXPECT(Who(*L,0).State==FMember::Along);
        auto Bags=R.Find<ABoxCache>();int Laid=0;for(auto* B:Bags)Laid+=B->Medals.Num();EXPECT(Laid==(k?1:0));
    }
}
// A friend, a stranger, and somebody whose badges hang on a wall, ringing at the same crew.
TEST(post_a_crew_answers_the_bell_of_a_friend){
    int Yes[3]={};const int Many=20,Ties[3]={3,0,-3};
    for(int k=0;k<3;k++)for(int i=0;i<Many;i++){
        Raid R(NM_ListenServer,true,TEXT("?Bots=0?Guns=0"));auto* P=R.Join(true);R.Run(.3);Stage::Paths(UWalkMap::Of(R.Mode));auto* L=P->Profile.Get();L->Founds(Draft(5));L->Ties.SetNumZeroed(7);L->Ties[3]=Ties[k];Go(R,P);auto* M=R.Man(0);auto* S=ARaidState::Of(M);R.W->Time_+=200-S->Age();M->TimeLeft=1e6;M->Landed=9;Quiet(R);
        const FVector Here(-6300,20,96);Put(M,Here);auto* C=ACourierMind::Send(R.W,3,0);auto* W=C?Cast<ARunner>(C->GetPawn()):nullptr;if(!W)return;Put(W,Here+FVector(1500,0,0),180);auto& Plan=R.Mode->Plans[2];Plan.Temper=.7f;Plan.Patience=9999;Plan.Bell=999;FMath::RandInit(977*i+5);
        M->Act(25);for(double T=0;T<3&&!M->Truce;T+=.1){M->Hp=100;M->Invulnerable=9;R.Run(.1);}Yes[k]+=M->Truce!=0;
    }
    EXPECT(Yes[0]>=Many*.9);EXPECT(Yes[1]>Many*.25&&Yes[1]<Many*.9);EXPECT(Yes[2]==0);Note=Text("of %d: %d for a friend, %d for a stranger, %d for somebody who kept three of theirs",Many,Yes[0],Yes[1],Yes[2]);
}
// Two people on one server: the founder hands one over at the end, and the other wears it.
TEST(post_from_hand_to_hand){
    Raid R(NM_ListenServer,true,TEXT("?Bots=0?Guns=0"));auto* A=R.Join(true);auto* Z=R.Join(false);R.Run(.2);auto* L=A->Profile.Get();if(!Z->Profile)Z->Profile=NewObject<URelayProfile>();auto* K=Z->Profile.Get();K->Unpack();L->Founds(Draft(5));Go(R,A);auto* M=R.Man(0);auto* W=R.Man(1);
    W->Introduce(FString(),false,{},{},{},0);K->Leaves(false);W->Books(K->Raid,TEXT("0123456789ABCDEF0123456789ABCDEF"));W->Sling(11,12);W->Enter(1,1,0,M->CrewId,0,false);R.Run(.4);EXPECT(W->Active&&W->CrewId==M->CrewId&&!W->Emblem.Number);
    W->Finish(true);M->Finish(true);R.Run(.2);EXPECT(A->Mates.Num()==1&&A->Mates[0].StartsWith(TEXT("P|"))&&A->Mates[0].EndsWith(TEXT("|0")));
    A->WaitInput=0;A->Pick(476);R.Run(.1);EXPECT(L->Roster.Num()==1&&Who(*L,0).State==FMember::Free&&Who(*L,0).Number==2);EXPECT(Z->Offers.Num()==1);A->WaitInput=0;A->Pick(476);EXPECT(L->Roster.Num()==1);
    Z->WaitInput=0;Z->Pick(484);EXPECT(K->Own().Kin(L->Own())&&K->Own().Number==2&&!Z->Offers.Num());
    // Only the founder hands out, and only their own. A stranger's badge from somebody who did not found it goes nowhere.
    auto Fake=L->Own();Fake.Number=9;Z->Hands(Fake.Text(),A->PlayerState?A->PlayerState->GetPlayerId():0);EXPECT(!A->Offers.Num());auto Other=Draft(33);Other.Seal=5000;Other.Number=4;A->Hands(Other.Text(),Z->PlayerState?Z->PlayerState->GetPlayerId():0);EXPECT(!Z->Offers.Num());
    // The next run together: both under one badge.
    R.Run(1);W=R.Man(1);W->Introduce(K->Own().Text(),false,{},{},{},0);Go(R,A);K->Leaves(false);W->Books(K->Raid,TEXT("0123456789ABCDEF0123456789ABCDEF"));W->Enter(1,1,0,R.Man(0)->CrewId,0,false);R.Run(.3);EXPECT(W->Active&&W->Emblem.Kin(R.Man(0)->Emblem)&&W->Emblem.Number==2);
}
// The page itself: draw, write, found, call people, copy and paste.
TEST(post_the_page_does_what_it_says){
    Raid R(NM_ListenServer,true,TEXT("?Bots=0?Guns=0"));auto* P=R.Join(true);R.Run(.2);auto* L=P->Profile.Get();auto Pick=[&](int32 i){P->WaitInput=0;P->Pick(i);};auto Key=[&](const FKey& K){P->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId(),K,IE_Pressed,1,false,0));P->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId(),K,IE_Released,0,false,0));};
    Pick(490);EXPECT(P->Screen==14&&P->Sheet==0&&P->Draft.Name.Len()>=3&&Badge::Reads(P->Draft.Look));
    const auto Was=P->Draft.Look;for(int i=0;i<7;i++){Pick(411+2*i);EXPECT(!(P->Draft.Look==Was));Pick(410+2*i);EXPECT(P->Draft.Look==Was);}Pick(424);Pick(425);Pick(426);
    // Written with the keyboard. The keys do nothing else in the meantime.
    Pick(427);EXPECT(P->Typing==1);for(int i=0;i<20;i++)Key(EKeys::BackSpace);for(const TCHAR* c=TEXT("NIGHT");*c;c++)Key(FKey(*FString::Chr(*c)));Key(EKeys::SpaceBar);Key(EKeys::SpaceBar);for(const TCHAR* c=TEXT("DESK");*c;c++)Key(FKey(*FString::Chr(*c)));Key(EKeys::Seven);R.Run(.1);EXPECT(P->Screen==14&&P->Typing==1);Key(EKeys::Enter);EXPECT(!P->Typing&&std::wstring(*P->Draft.Name)==L"NIGHT DESK7");
    Pick(427);Key(FKey(TEXT("X")));Key(EKeys::Escape);R.Run(.1);EXPECT(P->Screen==14&&std::wstring(*P->Draft.Name)==L"NIGHT DESK7");Pick(427);for(int i=0;i<40;i++)Key(FKey(TEXT("M")));EXPECT(P->Writing.Len()==16);Key(EKeys::Escape);
    Pick(428);for(int i=0;i<40;i++)Key(EKeys::BackSpace);P->Types(TEXT("we do not close|\n today."));Key(EKeys::Enter);EXPECT(std::wstring(*P->Draft.Motto)==L"We do not close today.");
    Pick(429);EXPECT(L->Own().Real()&&std::wstring(*L->Own().Name)==L"NIGHT DESK7"&&P->Sheet==1);
    Pick(433);P->Types(TEXT("rook"));Key(EKeys::Enter);EXPECT(L->Own().Owner.StartsWith(TEXT("THE FOUNDER")));Pick(433);for(int i=0;i<20;i++)Key(EKeys::BackSpace);P->Types(TEXT("rook"));Key(EKeys::Enter);EXPECT(std::wstring(*L->Own().Owner)==L"ROOK");
    // A badge for a friend, as letters. The friend pastes them.
    Pick(430);EXPECT(P->Typing==5);P->Types(TEXT("alex"));Key(EKeys::Enter);EXPECT(L->Roster.Num()==1&&P->Slip.Len()>40);FString Board;FPlatformApplicationMisc::ClipboardPaste(Board);EXPECT(Board==P->Slip);
    Pick(431);EXPECT(!P->Typing&&!L->Given.Num()&&P->Notice.Contains(TEXT("one of your own")));
    Raid Q(NM_ListenServer,true,TEXT("?Bots=0?Guns=0"));auto* Z=Q.Join(true);Q.Run(.2);auto* K=Z->Profile.Get();K->Founded.Reset();K->Roster.Reset();Z->WaitInput=0;Z->Pick(490);Z->WaitInput=0;Z->Pick(431);EXPECT(K->Given.Num()==1&&K->Wears==1&&K->Own().Kin(L->Own())&&K->Own().Number==2);Z->WaitInput=0;Z->Pick(431);EXPECT(Z->Notice.Contains(TEXT("already")));
    FPlatformApplicationMisc::ClipboardCopy(TEXT("nothing of the kind"));Z->WaitInput=0;Z->Pick(431);EXPECT(Z->Typing==3);Z->Types(P->Slip.Left(20));Z->Written(true);EXPECT(Z->Notice.Contains(TEXT("not a badge")));
    // Leaving the page forgets what was half written.
    Pick(428);P->Types(TEXT("zzz"));P->WaitInput=0;P->Pick(1);EXPECT(!P->Typing&&P->Screen==1);
}
