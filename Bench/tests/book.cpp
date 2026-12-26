// The lost property office and the book it keeps: a thing is always in exactly one place, a raid is paid once, and pulling the plug makes nobody richer.
#include "stage.h"
#include "Raid.h"
#include "Walk.h"
#include "Haul.h"
#include "Physic.h"
#include "Smith.h"
#include "Counter.h"
#include "Vault.h"
#include <map>
#include <random>
using namespace Stage;
namespace {
// Everything a courier owns, wherever it is just now: things and pieces, guns, and money.
struct FOwn{
    std::map<int,int> Things,Guns;long long Scrip=0;
    explicit FOwn(const URelayProfile& P){
        for(int i=0;i<P.Store.Num();i++)if(P.Store[i])Things[i]+=P.Store[i];
        for(int g=0;g<P.Rack.Num();g++)if(P.Rack[g])Guns[g]+=P.Rack[g];
        auto Parts=[&](int32 Code){for(uint8 k:Smith::FBuild::Of(Code).Part)if(k)Things[Smith::First+k-1]++;};
        for(int g=0;g<Arsenal::Count;g++)Parts(P.Build(g));
        for(const auto* L:{&P.Along,&P.Kept})for(int32 c:*L){Parts(c);if(!Smith::Lent(c&15))Guns[c&15]++;}
        if(P.AlongToo&1)Things[Haul::Key]++;Scrip=P.Scrip;
    }
    bool operator==(const FOwn& O)const{return Things==O.Things&&Guns==O.Guns&&Scrip==O.Scrip;}
    int Whole()const{int n=0;for(auto& g:Guns)n+=g.second;return n;}
    int Pieces()const{int n=0;for(auto& t:Things)n+=t.second;return n;}
};
int32 Pile(const URelayProfile& P){int32 n=0;for(int32 i=0;i<P.Store.Num();i++)n+=P.Store[i]*Haul::Worth(i);return n;}
URelayProfile* Someone(){auto* P=NewObject<URelayProfile>();P->Unpack();P->Store.SetNumZeroed(Haul::Count);P->Scrip=4000;return P;}
const FString Slot=TEXT("BenchBook");
void Sweep(){auto& F=IFileManager::Get();for(const TCHAR* E:{TEXT(".sav"),TEXT("-previous.sav"),TEXT("-next.sav"),TEXT("-unreadable.sav")})F.Delete(*(FPaths::ProjectSavedDir()/TEXT("SaveGames")/(Slot+E)));Bench::Set.Power=-1;Bench::Set.DiskFull=false;}
URelayProfile* Reopen(){Vault::EState S;return Vault::Open(Slot,S);}
}
// Six thousand times something happens to a locker, in any order. After each of them everything is where the rule says, and nothing twice.
TEST(book_nothing_is_lost_and_nothing_is_doubled){
    int Did[9]={},No=0,Wrong=0;
    for(int Who=0;Who<12;Who++){
        std::mt19937 Dice(unsigned(100+Who));auto Roll=[&](int n){return int(Dice()%unsigned(n));};FMath::RandInit(500+Who);auto* P=Someone();
        for(int Step=0;Step<500;Step++){
            FOwn Due(*P);const int What=Roll(9);bool Was=true;
            if(What==0){                                    // into a raid. The medicine that was bought is used up in there
                if(P->Raid)continue;const bool Key=Roll(2)&&P->Store[Haul::Key]>0;P->Leaves(Key);if(!P->Raid)Wrong++;
            }else if(What==1){                               // home, with a pack
                if(!P->Raid)continue;const int32 N=P->Raid;const auto Lay=P->Kept;std::vector<int> Loot;for(int i=Roll(7);i>0;i--)Loot.push_back(Roll(Haul::Count));if(P->AlongToo&1)Due.Things[Haul::Key]--;
                if(!P->Returns(N,true))Wrong++;for(int Id:Loot){P->Store[Id]++;P->Bank+=Haul::Worth(Id);Due.Things[Id]++;}
                // What lay at the counter for too long is gone, and what nobody handed in.
                for(int32 c:Lay)if(!P->Kept.Contains(c)){if(!Smith::Lent(c&15))Due.Guns[c&15]--;for(uint8 k:Smith::FBuild::Of(c).Part)if(k)Due.Things[Smith::First+k-1]--;}
                if(P->Returns(N,true))Wrong++;               // the same raid a second time
            }else if(What==2){                               // not home. The guns may turn up at the counter later
                if(!P->Raid)continue;const int32 N=P->Raid;const auto Lay=P->Kept;const auto Took=P->Along;if(P->AlongToo&1)Due.Things[Haul::Key]--;if(!P->Returns(N,false))Wrong++;
                TArray<int32> All=Lay;for(int32 c:Took)if(!Smith::Lent(c&15)||c>>6)All.Add(c);TArray<int32> Still=P->Kept;
                for(int32 c:All){const int32 k=Still.IndexOfByKey(c);if(k!=INDEX_NONE){Still.RemoveAt(k);continue;}if(!Smith::Lent(c&15))Due.Guns[c&15]--;for(uint8 p:Smith::FBuild::Of(c).Part)if(p)Due.Things[Smith::First+p-1]--;}
                if(P->Returns(N,false)||P->Returns(N,true))Wrong++;
            }else if(What==3){                               // buys
                if(P->Raid)continue;const int i=Roll(Counter::Goods);const auto G=Counter::Good(P->Luck,i);Was=P->Buys(i)==Counter::Done;
                if(Was){Due.Scrip-=G.Price;if(G.Ware==Counter::Gun)Due.Guns[G.Id]++;else if(G.Ware!=Counter::Medicine)Due.Things[G.Id]++;if(P->Buys(i)==Counter::Done)Wrong++;}
            }else if(What==4){                               // fetches one's own gun
                if(P->Raid||!P->Kept.Num())continue;const int i=Roll(P->Kept.Num());const int32 Cost=Counter::Fee(P->Kept[i]);Was=P->Fetches(i)==Counter::Done;if(Was)Due.Scrip-=Cost;
            }else if(What==5){                               // fills a slip
                if(P->Raid)continue;const int i=Roll(Counter::Open);const int32 n=P->Asked[i];if(n>=0&&Roll(2)&&Counter::Slip(n).Ask==Counter::Thing){const auto& S=Counter::Slip(n);P->Store[S.Id]+=S.Many;P->Bank+=S.Many*Haul::Worth(S.Id);Due.Things[S.Id]+=S.Many;}
                Was=P->Hands(i)==Counter::Done;if(Was){const auto& S=Counter::Slip(n);Due.Things[S.Id]-=S.Many;Due.Scrip+=S.Pays;if(S.Gift)Due.Things[S.Gift-1]++;if(P->Hands(i)==Counter::Done)Wrong++;}
            }else if(What==6){                               // the bench: a piece on or off
                if(P->Raid)continue;const int g=Roll(Arsenal::Count),k=Roll(Smith::Pieces);P->Smithed[g]|=3<<4;Was=P->Fit(g,k);
            }else if(What==7){                               // the doors were shut
                if(P->Raid)continue;const int32 Had=P->Extra;const FOwn Before(*P);const int32 N=P->Leaves(Roll(2)!=0);P->TurnsBack(N);if(!(FOwn(*P)==Before)||P->Extra!=Had||P->Raid)Wrong++;if(P->Returns(N,true))Wrong++;
            }else{                                           // somebody pulls the plug in there
                if(!P->Raid)continue;const auto Lay=P->Kept;const auto Took=P->Along;if(P->AlongToo&1)Due.Things[Haul::Key]--;if(!P->Vanished())Wrong++;
                TArray<int32> All=Lay;for(int32 c:Took)if(!Smith::Lent(c&15)||c>>6)All.Add(c);TArray<int32> Still=P->Kept;
                for(int32 c:All){const int32 k=Still.IndexOfByKey(c);if(k!=INDEX_NONE){Still.RemoveAt(k);continue;}if(!Smith::Lent(c&15))Due.Guns[c&15]--;for(uint8 p:Smith::FBuild::Of(c).Part)if(p)Due.Things[Smith::First+p-1]--;}
            }
            FOwn Now(*P);for(auto* M:{&Due.Things,&Due.Guns,&Now.Things,&Now.Guns})for(auto i=M->begin();i!=M->end();)if(!i->second)i=M->erase(i);else ++i;
            if(!(Now==Due)){if(Wrong++<6)std::printf("courier %d, step %d, deed %d: scrip %lld should be %lld, %d guns should be %d, %d things should be %d\n",Who,Step,What,Now.Scrip,Due.Scrip,Now.Whole(),Due.Whole(),Now.Pieces(),Due.Pieces());}
            if(P->Bank!=Pile(*P)){if(Wrong++<6)std::printf("courier %d, step %d, deed %d: the till says %d, the pile is worth %d\n",Who,Step,What,P->Bank,Pile(*P));P->Bank=Pile(*P);}
            if(P->Scrip<0||P->Kept.Num()!=P->KeptFor.Num()||P->Kept.Num()>3)Wrong++;
            if(!P->Raid&&(!P->Has(P->GunOne)||!P->Has(P->GunTwo)||P->GunOne==P->GunTwo))Wrong++;
            Was?Did[What]++:No++;if(P->Scrip<300)P->Scrip+=2000;
        }
    }
    int Sum=0;for(int n:Did)Sum+=n;Note=Text("%d deeds (%d raids, %d home, %d not, %d bought, %d fetched, %d slips, %d at the bench, %d turned away, %d plugs pulled), %d refused, %d wrong",Sum,Did[0],Did[1],Did[2],Did[3],Did[4],Did[5],Did[6],Did[7],Did[8],No,Wrong);
    EXPECT(Wrong==0);for(int n:Did)EXPECT(n>20);
}
// The light goes out after so many bytes of a save. What is left is one whole locker: the one from before or the one from after.
TEST(book_the_light_goes_out_while_saving){
    int Cuts=0,Old=0,New=0,Mixed=0,Late=0;long long Long=0;
    {Sweep();auto* P=Someone();Vault::Keep(P,Slot);P->Scrip+=1;Bench::Set.Power=1<<30;Vault::Keep(P,Slot);Long=(1<<30)-Bench::Set.Power;}
    for(long long At=0;At<=Long;At+=At<64||Long-At<64||std::abs(At-Long/3)<40||std::abs(At-2*Long/3)<40?1:41){
        Sweep();FMath::RandInit(9);auto* P=Someone();EXPECT(Vault::Keep(P,Slot));P->Scrip=100;EXPECT(Vault::Keep(P,Slot));const FOwn A(*P);
        P->Scrip=900;P->Store[7]=3;P->Bank=Pile(*P);const FOwn B(*P);Bench::Set.Power=At;const bool Said=Vault::Keep(P,Slot);Bench::Set.Power=-1;Cuts++;
        auto* Q=Reopen();const FOwn Is(*Q);if(Is==A)Old++;else if(Is==B)New++;else Mixed++;if(Said&&!(Is==B))Late++;
        // And it goes on from there: the next save is read back like any other.
        Q->Scrip+=5;const FOwn C(*Q);EXPECT(Vault::Keep(Q,Slot));EXPECT(FOwn(*Reopen())==C);
    }
    Sweep();Note=Text("%d cuts in %lld bytes: %d times the locker from before, %d times the one from after, %d something else, %d times it said saved and was not",Cuts,Long,Old,New,Mixed,Late);
    EXPECT(Mixed==0);EXPECT(Late==0);EXPECT(Old>10);EXPECT(New>10);
}
// The plug is pulled anywhere between the locker and the locker: on the way in, in there, and while the loot is being put away. Nobody ends up with more than they had, and no gun is there twice.
TEST(book_the_plug_is_pulled_around_a_raid){
    int Cuts=0,Home=0,Broke=0,Paid=0,More=0,Fewer=0;long long In=0,Out=0;
    for(int Pass=0;Pass<2;Pass++)for(int Phase=0;Phase<2;Phase++){
        const long long End=Phase?Out:In;for(long long At=0;At<=(Pass?End:0);At+=59){
            Sweep();FMath::RandInit(77);auto* P=Someone();P->Store[Haul::Key]=1;P->Bank=Pile(*P);P->Fit(11,8);Vault::Keep(P,Slot);const FOwn A(*P);
            auto Save=[&](bool Cut,long long& Size){if(!Pass){Bench::Set.Power=1<<30;Vault::Keep(P,Slot);Size=(1<<30)-Bench::Set.Power;}else{Bench::Set.Power=Cut?At:-1;Vault::Keep(P,Slot);}Bench::Set.Power=-1;};
            P->Leaves(true);Save(Phase==0,In);
            if(Phase){const int32 N=P->Raid;P->Returns(N,true);P->Store[40]++;P->Store[Haul::Key]++;P->Bank=Pile(*P);Save(true,Out);}
            if(!Pass)continue;
            auto* Q=Reopen();Cuts++;const bool Gone=Q->Vanished();const FOwn Is(*Q);Gone?Broke++:Is.Things.count(40)?Paid++:Home++;
            More+=Is.Whole()>A.Whole()||Is.Pieces()>A.Pieces()+(Is.Things.count(40)?1:0);Fewer+=Is.Whole()<A.Whole();
            // Guns of a raid that broke off lie at the counter at once.
            if(Gone){EXPECT(Q->Kept.Num()==2);EXPECT(Q->KeptFor[0]==1);Q->Scrip=5000;EXPECT(Q->Fetches(0)==Counter::Done);EXPECT(Q->Fetches(0)==Counter::Done);EXPECT(FOwn(*Q).Whole()==A.Whole());}
        }
    }
    Sweep();Note=Text("%d times: %d still at home, %d broke off and the guns lay at the counter, %d paid out; more than before %d, a gun missing %d",Cuts,Home,Broke,Paid,More,Fewer);
    EXPECT(More==0);EXPECT(Fewer==0);EXPECT(Home>0);EXPECT(Broke>0);EXPECT(Paid>0);
}
// The same with the game itself: in through the door, out through the hatch, and the server says it twice.
TEST(book_the_server_says_it_twice){
    Raid R(NM_ListenServer,true,TEXT("?Bots=0?Guns=0"));auto* P=R.Join(true);R.Run(.4);Stage::Paths(UWalkMap::Of(R.Mode));auto* L=P->Profile.Get();FMath::RandInit(4);
    L->Store.SetNumZeroed(Haul::Count);L->Store[Haul::Key]=1;L->Bank=Pile(*L);L->Asked={32,34,33};L->Extra=(Physic::Stim+1)|(Physic::Spike+1)<<3;const FOwn A(*L);
    P->Pick(0);R.Run(.5);auto* M=R.Man(0);EXPECT(M->Active);EXPECT(L->Raid>0);EXPECT(L->Rack[11]==0);EXPECT(L->Rack[12]==0);EXPECT(L->Store[Haul::Key]==0);EXPECT(M->HasKey());EXPECT(M->GunId()==11);
    EXPECT(M->Satchel[Physic::Stim]==1);EXPECT(M->Satchel[Physic::Spike]==2);EXPECT(L->Extra==0);EXPECT(FOwn(*L)==A);
    const int32 N=L->Raid;for(auto* G:R.Find<ASentry>())G->Destroy();M->Invulnerable=99;M->TimeLeft=1e6;M->Things.Add(8);M->Cargo++;M->Value+=Haul::Worth(8);M->Kills=4;
    const auto H=Site::Hatches[0];M->TeleportTo(H.At()+FVector(0,0,100),FRotator::ZeroRotator);R.Run(.3);EXPECT(M->LiftHere()==5);M->Act(1);R.Run(4.4);EXPECT(!M->Active);EXPECT(P->Success);EXPECT(P->Screen==4);
    // Out through the floor, without one shot, and four machines stopped: all three slips are paid at the door.
    EXPECT(P->Filled.Num()==3);EXPECT(L->Scrip-A.Scrip==220+240+170+10+15*Haul::Things[8].Rank);EXPECT(L->Raid==0);EXPECT(L->Rack[11]==1);EXPECT(L->Rack[12]==1);EXPECT(L->Store[8]==1);
    const FOwn B(*L);const int32 Runs=L->Runs;TArray<uint8> Loot;for(int i=0;i<9;i++)Loot.Add(uint8(45));
    M->Debrief(true,9000,9,20,true,3,511,Loot,-1,N,1);M->Debrief(true,9000,9,20,true,3,511,Loot,-1,0,1+Counter::Free);R.Run(.2);const bool Same=FOwn(*L)==B;
    M->Debrief(true,9000,9,20,true,3,511,Loot,-1,N+1,1);R.Run(.2);EXPECT(FOwn(*L)==B);
    Note=Text("one way out paid %lld scrip, the second and the third time nothing (%s), %d raids in the book",B.Scrip-A.Scrip,Same?"as it should be":"NOT the same",L->Runs);EXPECT(Same);EXPECT(L->Runs==Runs);
}
// A slow line: GO IN is clicked again before the server has answered. And a server that never answers.
TEST(book_a_second_click_costs_nothing){
    Raid R(NM_ListenServer,true,TEXT("?Bots=0?Guns=0"));auto* P=R.Join(true);R.Run(.4);auto* L=P->Profile.Get();const FOwn A(*L);
    P->Pick(0);R.Run(.1);const int32 N=L->Raid;EXPECT(N>0);R.Man(0)->Active=false;                                      // as a guest sees it for the time of one round trip
    for(int i=0;i<5;i++){P->WaitInput=0;P->Pick(0);EXPECT(L->Raid==N);EXPECT(L->Along.Num()==2);}EXPECT(FOwn(*L)==A);EXPECT(L->Kept.Num()==0);
    P->WentAt-=20;P->WaitInput=0;P->Pick(0);R.Run(.2);EXPECT(L->Raid==N+1);EXPECT(L->Along.Num()==2);EXPECT(FOwn(*L)==A);EXPECT(L->Kept.Num()==0);EXPECT(R.Man(0)->Active);
    Note=Text("five clicks and one raid; twenty seconds without an answer, and the guns went in with raid %d",L->Raid);
}
// Whoever comes too late stands in front of shut doors with everything they had, the medicine they had bought included.
TEST(book_shut_doors_give_everything_back){
    Raid R(NM_ListenServer,true,TEXT("?Bots=0?Guns=0"));auto* H=R.Join(true);R.Run(.4);H->Pick(0);R.Run(.3);R.Man(0)->TimeLeft=1e6;R.Man(0)->Invulnerable=1e6;auto* S=ARaidState::Of(R.Man(0));R.W->Time_+=ARaidState::Doors+5-S->Age();
    auto* P=R.Join(false);R.Run(.3);auto* L=P->Profile.Get();L->Store.SetNumZeroed(Haul::Count);L->Store[Haul::Key]=1;L->Bank=Pile(*L);L->Extra=Physic::Stim+1;const FOwn A(*L);const int32 Before_=L->Numbers;
    P->WaitInput=0;P->Pick(0);R.Run(.3);EXPECT(L->Numbers==Before_+1);EXPECT(!R.Man(1)->Active);EXPECT(P->Screen==1);EXPECT(L->Raid==0);EXPECT(L->Extra==Physic::Stim+1);EXPECT(FOwn(*L)==A);EXPECT(L->Has(L->GunOne));EXPECT(L->Has(L->GunTwo));EXPECT(P->Notice.Contains(TEXT("shut")));
}
// Whoever walks out of the line-up has not been anywhere: guns, key and medicine lie in the locker again, and GO IN works at once.
TEST(book_leaving_the_line_up_costs_nothing){
    Raid R(NM_ListenServer,true,TEXT("?Bots=0?Guns=0?Muster=11"));auto* P=R.Join(true);R.Run(.6);auto* L=P->Profile.Get();L->Store.SetNumZeroed(Haul::Count);L->Store[Haul::Key]=1;L->Bank=Pile(*L);L->Extra=Physic::Stim+1;L->TakesKey=true;const FOwn A(*L);
    for(int k=0;k<3;k++){P->Pick(0);R.Run(.5);EXPECT(R.Man(0)->Active);EXPECT(R.Man(0)->Waits());EXPECT(L->Raid>0);EXPECT(L->Along.Num()==2);EXPECT(!L->Has(L->GunOne));R.Press(P,EKeys::Escape);R.Run(.05);R.Release(P,EKeys::Escape);R.Run(.4);EXPECT(!R.Man(0)->Active);EXPECT(P->Screen==1);EXPECT(L->Raid==0);EXPECT(FOwn(*L)==A);}
    // The same for a guest whose answer is still on its way when they click again.
    P->Pick(0);R.Run(.5);R.Man(0)->Act(99);EXPECT(L->Raid==0);EXPECT(P->Screen==1);EXPECT(FOwn(*L)==A);
    Note=Text("three times out of the line-up, %d numbers used, nothing missing",L->Numbers);
}
// Whoever falls loses the guns, and after the next raid some of them lie at the counter.
TEST(book_what_fell_is_handed_in){
    int There=0,Tries=60,Fee=0;
    for(int k=0;k<Tries;k++){FMath::RandInit(k*31+7);auto* P=Someone();P->Leaves(false);P->Returns(P->Raid,false);EXPECT(P->Rack[11]==0);EXPECT(P->Rack[12]==0);EXPECT(P->GunOne==3);EXPECT(P->Kept.Num()==2);EXPECT(P->Calls()==0);EXPECT(P->Fetches(0)==Counter::Gone);
        P->Leaves(false);P->Returns(P->Raid,true);There+=P->Kept.Num();if(P->Kept.Num()){Fee=Counter::Fee(P->Kept[0]);EXPECT(P->Calls()>=P->Kept.Num());const int32 g=P->Kept[0]&15,S=P->Scrip;EXPECT(P->Fetches(0)==Counter::Done);EXPECT(P->Scrip==S-Fee);EXPECT(P->Has(g));}
        for(int i=0;i<4;i++){P->Leaves(false);P->Returns(P->Raid,true);}EXPECT(P->Kept.Num()==0);}
    Note=Text("%d of %d guns came back to the counter, the last one for %d scrip, and after four more raids nothing of it is left",There,2*Tries,Fee);EXPECT(There>50);EXPECT(There<96);
}
// Three slips, one of them always asks for a deed, and never the same thing twice at once. Everything the window sells has a price above what a junk dealer pays.
TEST(book_slips_and_window){
    std::map<int,int> Seen,Ware;int Bad=0;FMath::RandInit(12);auto* P=Someone();
    for(int i=0;i<Counter::Slips;i++){const auto& S=Counter::Slip(i);if(S.Ask==Counter::Thing){const int32 W=Haul::Worth(S.Id)*S.Many;if(S.Pays<W*1.35||S.Pays>W*2.6)std::printf("slip %d pays %d for %d\n",i,S.Pays,W),Bad++;}EXPECT(!Counter::Wants(S).IsEmpty());for(const TCHAR* c=S.Says;*c;c++)Bad+=*c<32||*c>126||*c=='/';}
    for(int d=0;d<400;d++){
        P->NextDay();std::map<int,int> Now;int Deeds=0;for(int32 a:P->Asked){EXPECT(a>=0);Seen[a]++;const auto& S=Counter::Slip(a);if(S.Ask==Counter::Thing)Bad+=Now[S.Id]++>0;else Deeds++;}Bad+=Deeds!=1;
        std::map<int,int> Lies;for(int i=0;i<Counter::Goods;i++){const auto G=Counter::Good(P->Luck,i);Ware[G.Ware]++;Bad+=G.Price<=0||(G.Ware!=Counter::Medicine&&G.Ware!=Counter::Gun&&G.Price<=Haul::Worth(G.Id));Bad+=Lies[G.Ware*1000+G.Id]++>0;if(G.Ware==Counter::Gun)Bad+=Smith::Lent(G.Id)||G.Price>=Smith::Price(G.Id);}
        P->Asked={-1,-1,-1};P->LastSlip=-1;
    }
    Note=Text("%d of %d slips came up in 400 days, %d medicines, %d keys, %d pieces, %d guns lay there, %d wrong",int(Seen.size()),int(Counter::Slips),Ware[0],Ware[1],Ware[2],Ware[3],Bad);EXPECT(Bad==0);EXPECT(int(Seen.size())==Counter::Slips);
}
// A click on the page does what the word says.
TEST(book_the_page_works){
    Raid R(NM_Standalone,true);auto* P=R.Join(true);R.Run(.6);auto* L=P->Profile.Get();L->Scrip=5000;L->Luck=1234;L->Sold=0;L->Asked={29,7,9};L->Store.SetNumZeroed(Haul::Count);L->Store[8]=1;L->Bank=Pile(*L);L->Kept={L->Build(6)};L->KeptFor={1};
    P->Pick(140);R.Run(.3);EXPECT(P->Screen==13);const auto G=Counter::Good(L->Luck,5);const int32 Had=L->Rack[G.Id];P->Pick(146);R.Run(.3);EXPECT(L->Rack[G.Id]==Had+1);EXPECT(L->Scrip==5000-G.Price);P->Pick(146);R.Run(.3);EXPECT(L->Rack[G.Id]==Had+1);EXPECT(P->Notice.Contains(TEXT("gone")));
    const int32 S=L->Scrip;P->Pick(161);R.Run(.3);EXPECT(L->Scrip==S+210);EXPECT(L->Store[8]==0);EXPECT(L->Asked[1]==-1);P->Pick(162);R.Run(.3);EXPECT(L->Scrip==S+210);EXPECT(P->Notice.Contains(TEXT("locker")));
    const int32 Ox=L->Rack[6];P->Pick(150);R.Run(.3);EXPECT(L->Rack[6]==Ox+1);EXPECT(L->Kept.Num()==0);
    // What a slip asks for stays in the locker when everything is sold.
    L->Store[11]=5;L->Store[20]=4;L->Bank=Pile(*L);P->Pick(2);R.Run(.3);P->Pick(9);R.Run(.3);EXPECT(L->Store[11]==2);EXPECT(L->Store[20]==0);EXPECT(L->Bank==Pile(*L));
}
