// The online locker (Backend/) has to do the same sums as the locker in the game. The tables come out of the game and are written down for it here,
// and a few thousand random deeds are played through both of them.
#include "stage.h"
#include "Relay.h"
#include "Haul.h"
#include "Smith.h"
#include "Counter.h"
#include "Physic.h"
#include "Story.h"
#include <fstream>
#include <sstream>
#include <filesystem>
using namespace Stage;
static std::string Quote(const TCHAR* T){std::string S="\"";for(const char c:std::string(TCHAR_TO_UTF8(T))){if(c=='"'||c=='\\')S+='\\';S+=c;}return S+"\"";}
// What the server needs to know, one line for each row, so that a change of a price shows as a change of one line.
static std::string Rules(){
    std::ostringstream O;O<<"// Written by the bench out of the tables of the game (WRITE=1 Saved/Bench/dustwake -only bank_rules_are_the_games). Do not edit.\nvar RULES = {\n    things: [\n";
    for(int i=0;i<Haul::Count;i++)O<<"        { name: "<<Quote(Haul::Things[i].Name)<<", worth: "<<Haul::Things[i].Worth<<", rank: "<<int(Haul::Things[i].Rank)<<" }"<<(i+1<Haul::Count?",":"")<<"\n";
    O<<"    ],\n    guns: [\n";
    for(int g=0;g<Arsenal::Count;g++){O<<"        { name: "<<Quote(Arsenal::Name(g))<<", worth: "<<Haul::Worth(Haul::Guns+g)<<", price: "<<Smith::Price(g)<<", lent: "<<(Smith::Lent(g)?"true":"false")<<", lessons: [";for(int l=0;l<3;l++)O<<(l?", ":"")<<Smith::Lesson(g,l);O<<"] }"<<(g+1<Arsenal::Count?",":"")<<"\n";}
    O<<"    ],\n    pieces: [\n";
    for(int i=0;i<Smith::Pieces;i++){int Fits=0;for(int g=0;g<Arsenal::Count;g++)Fits|=int(Smith::Takes(g,i))<<g;O<<"        { name: "<<Quote(Smith::Piece(i).Name)<<", place: "<<int(Smith::Piece(i).Place)<<", fits: "<<Fits<<" }"<<(i+1<Smith::Pieces?",":"")<<"\n";}
    O<<"    ],\n    open: [";for(int p=0;p<Smith::Places;p++){int L=0;while(!Smith::Open(L,p))L++;O<<(p?", ":"")<<L;}
    O<<"],\n    slips: [\n";
    for(int i=0;i<Counter::Slips;i++){const auto& S=Counter::Slip(i);O<<"        { ask: "<<int(S.Ask)<<", id: "<<S.Id<<", many: "<<int(S.Many)<<", pays: "<<S.Pays<<", gift: "<<S.Gift<<" }"<<(i+1<Counter::Slips?",":"")<<"\n";}
    O<<"    ],\n    medicine: [";for(int i=0;i<Physic::Kinds;i++)O<<(i?", ":"")<<Counter::Price(i);
    O<<"],\n    counterFirst: ["<<int(Physic::Field)<<", "<<int(Physic::Stim)<<", "<<int(Physic::Spray)<<"],\n    counterSecond: ["<<int(Physic::Dressing)<<", "<<int(Physic::Cell)<<", "<<int(Physic::Spike)<<"],\n    letters: [\n";
    for(int i=0;i<Tale::Count;i++){const auto& L=Tale::Of(Tale::First+i);O<<"        { goal: "<<int(L.Goal)<<", pays: "<<L.Pays<<" }"<<(i+1<Tale::Count?",":"")<<"\n";}
    O<<"    ],\n    letter0: "<<Tale::First<<", key: "<<Haul::Key<<", first: "<<Smith::First<<", gun0: "<<Haul::Guns<<", lamp: "<<Arsenal::Lamp<<", animal: "<<Arsenal::Animal<<"\n};\n";
    return O.str();
}
static std::string Slurp(const char* Name){std::ifstream F(Name,std::ios::binary);std::ostringstream O;O<<F.rdbuf();return O.str();}
TEST(bank_rules_are_the_games){
    const std::string Now=Rules();if(std::getenv("WRITE")){std::filesystem::create_directories("Backend");std::ofstream("Backend/rules.js",std::ios::binary)<<Now;}
    const std::string Was=Slurp("Backend/rules.js");EXPECT(Now==Was);Note=Now==Was?Text("%d bytes, the same",int(Now.size())):std::string("Backend/rules.js is old. WRITE=1 Saved/Bench/dustwake -only bank_rules_are_the_games");
}
namespace {
template<class T> std::string List(const T& A){std::string S="[";for(int32 i=0;i<A.Num();i++)S+=(i?",":"")+std::to_string(int64(A[i]));return S+"]";}
std::string Bits(int64 B){std::string S="[";bool First=true;for(int i=0;i<63;i++)if(B>>i&1){S+=(First?"":",")+std::to_string(i);First=false;}return S+"]";}
std::string Whole(const URelayProfile& P){
    TArray<int32> Store=P.Store;Store.SetNumZeroed(FMath::Max(Store.Num(),Haul::Count));
    return Text("{\"scrip\":%d,\"bank\":%d,\"coils\":%d,\"freed\":%d,\"runs\":%d,\"exits\":%d,\"story\":%d,\"armor\":%d,\"pockets\":%d,\"timmy\":%d,\"rush\":%d,\"oxide\":%d,\"chapter\":%d,\"nines\":%d,\"served\":%d,\"one\":%d,\"two\":%d,\"numbers\":%d,\"raid\":%d,\"alongToo\":%d,\"luck\":%d,\"sold\":%d,\"extra\":%d,\"lastSlip\":%d,",
        P.Scrip,P.Bank,P.Coils,P.Freed,P.Runs,P.Exits,P.Story,P.Armor,P.Pockets,P.TimmyRank,P.RushLevel,P.OxideLevel,P.Chapter,P.Nines,P.Served,P.GunOne,P.GunTwo,P.Numbers,P.Raid,P.AlongToo,P.Luck,P.Sold,P.Extra,P.LastSlip)
        +"\"store\":"+List(Store)+",\"shelf\":"+Bits(P.Shelf)+",\"rack\":"+List(P.Rack)+",\"smithed\":"+List(P.Smithed)+",\"along\":"+List(P.Along)+",\"asked\":"+List(P.Asked)+",\"kept\":"+List(P.Kept)+",\"keptFor\":"+List(P.KeptFor)+"}";
}
const char* Said(Counter::EAnswer A){static const char* const N[]={"done","gone","poor","full","missing"};return N[A];}
}
TEST(bank_same_sums){
    // Twelve couriers, some rich, some poor. Every line: what was done, the dice that were thrown for it, and the whole book afterwards.
    std::filesystem::create_directories("Saved/Bank");std::ofstream F("Saved/Bank/trace.jsonl",std::ios::binary);int Deeds=0,Done=0,Raids=0;FRandomStream D(20261226);
    for(int c=0;c<12;c++){
        auto* P=NewObject<URelayProfile>();auto Dice=[&]{const int32 s=D.RandRange(1,MAX_int32-2);FMath::RandInit(s);const int32 n=FMath::RandRange(1,MAX_int32-1);FMath::RandInit(s);return n;};
        const int32 First=Dice();P->Unpack();P->Store.SetNumZeroed(Haul::Count);const int32 Gift=c%3?c*900:0,Coils=c*3;P->Scrip=Gift;P->Coils=Coils;P->Chapter=c>9?Tale::Count:c;P->Freed=c>9?511:0;      // the last two have answered every letter and brought everybody home
        F<<Text("{\"new\":%d,\"scrip\":%d,\"coils\":%d,\"chapter\":%d,\"freed\":%d,\"book\":",First,Gift,Coils,P->Chapter,P->Freed)<<Whole(*P)<<"}\n";
        for(int n=0;n<340;n++){
            const int32 Seed=Dice();std::string What,Word="done",More;const int k=D.RandRange(0,29),g=D.RandRange(0,Arsenal::Count-1);const bool Had=P->Raid!=0;
            if(Had&&k<18){
                // The raid is over, one way or another. Now and then the news comes with a number that is not open.
                Counter::FHome H;H.Number=k==0?P->Raid+D.RandRange(1,3):P->Raid;H.Alive=D.FRand()<.6f;H.Job=D.FRand()<.4f;H.Contract=D.FRand()<.6f?Tale::Next(P->Chapter,P->Runs):D.RandRange(0,5);H.Broken=D.RandRange(0,9);H.Signals=D.RandRange(0,3);H.People=D.FRand()<.5f?1<<D.RandRange(0,8):0;H.Sewn=D.FRand()<.5f?D.RandRange(0,Haul::Count-1):-1;H.Deeds=(H.Alive?D.RandRange(1,6):0)|(D.FRand()<.2f?8:0)|(D.FRand()<.05f?16:0);
                if(H.Alive)for(int i=D.RandRange(0,14);i>0;i--)H.Brought.Add(uint8(D.FRand()<.06f?Haul::Guns+D.RandRange(0,Arsenal::Count-1):D.RandRange(0,Haul::Count-1)));H.Worth=Haul::Worth(H.Brought)+D.RandRange(0,60);
                Counter::FPaid Q;const bool Ok=P->Pays(H,Q);Word=Ok?"done":"gone";What=Text("\"deed\":\"pays\",\"number\":%d,\"contract\":%d,\"alive\":%s,\"job\":%s,\"worth\":%d,\"broken\":%d,\"signals\":%d,\"people\":%d,\"sewn\":%d,\"deeds\":%d,\"brought\":",H.Number,H.Contract,H.Alive?"true":"false",H.Job?"true":"false",H.Worth,H.Broken,H.Signals,H.People,H.Sewn,H.Deeds)+List(H.Brought);
                More=",\"paid\":{\"filled\":"+List(Q.Filled)+",\"gone\":"+List(Q.Gone)+",\"fresh\":"+Bits(Q.New)+Text(",\"sewn\":%d,\"letter\":%d,\"job\":%s}",Q.Sewn,Q.Letter,Q.Job?"true":"false");Raids+=Ok;
            }
            else if(Had&&k<20){const int32 N=P->Raid;P->TurnsBack(N);What=Text("\"deed\":\"turnsback\",\"number\":%d",N);}
            else if(Had&&k<22){P->Vanished();What="\"deed\":\"vanished\"";}
            else if(Had?k==22:k<9){const bool Key=D.FRand()<.7f;P->Leaves(Key);What=Text("\"deed\":\"leaves\",\"key\":%s",Key?"true":"false");}
            else if(k<13){const int i=D.RandRange(0,6);Word=Said(P->Buys(i));What=Text("\"deed\":\"buys\",\"i\":%d",i);}
            else if(k<15){const int i=D.RandRange(0,2);Word=Said(P->Fetches(i));What=Text("\"deed\":\"fetches\",\"i\":%d",i);}
            else if(k<18){const int i=D.RandRange(0,2);Word=Said(P->Hands(i));What=Text("\"deed\":\"hands\",\"i\":%d",i);}
            else if(k<19){int32 Kept=0;for(int32 i=0;i<P->Store.Num();i++){if(!((i>=Smith::First&&i<Smith::First+Smith::Pieces)||i==Haul::Key))P->Store[i]=FMath::Min(P->Store[i],P->Wanted(i));Kept+=Haul::Worth(i)*P->Store[i];}Kept=FMath::Min(Kept,P->Bank);P->Scrip+=P->Bank-Kept;P->Bank=Kept;What="\"deed\":\"sells\"";}
            else if(k<22){const bool Ok=P->Raise(g);Word=Ok?"done":"*";What=Text("\"deed\":\"raises\",\"gun\":%d",g);}
            else if(k<24){const bool Ok=P->Make(g);Word=Ok?"done":"*";What=Text("\"deed\":\"makes\",\"gun\":%d",g);}
            else if(k<25){const bool Ok=P->Trade(g);Word=Ok?"done":"*";What=Text("\"deed\":\"trades\",\"gun\":%d",g);}
            else if(k<28){const int i=D.RandRange(0,Smith::Pieces-1);const bool Ok=P->Fit(g,i);Word=Ok?"done":"*";What=Text("\"deed\":\"fits\",\"gun\":%d,\"piece\":%d",g,i);}
            else if(k<29){const int w=D.RandRange(0,1);const bool Ok=P->Has(g);P->Carry(g,w);Word=Ok?"done":"*";What=Text("\"deed\":\"carries\",\"gun\":%d,\"which\":%d",g,w);}
            else{const bool Ok=P->Chapter>=Tale::Count&&P->Freed==511;if(Ok){P->Freed=0;P->Nines++;P->Scrip+=1500;P->Coils+=3;}Word=Ok?"done":"*";What="\"deed\":\"opens\"";}
            Deeds++;Done+=Word=="done";F<<"{"<<What<<Text(",\"seed\":%d,\"word\":\"%s\"",Seed,Word.c_str())<<More<<",\"book\":"<<Whole(*P)<<"}\n";
        }
    }
    F.close();if(std::system("command -v node > /dev/null 2>&1")){Note=Text("%d deeds written down, but there is no node here to compare them with the server",Deeds);return;}
    const int Bad=std::system("node Backend/test/same.js Saved/Bank/trace.jsonl > Saved/Bank/same.txt 2>&1");std::string Says=Slurp("Saved/Bank/same.txt");while(!Says.empty()&&Says.back()=='\n')Says.pop_back();Note=Text("%d deeds, %d done, %d raids: ",Deeds,Done,Raids)+Says.substr(0,600);EXPECT(Bad==0);
}
