#include "Counter.h"
#include "Relay.h"
#include "Haul.h"
#include "Physic.h"
#include "Smith.h"
#include "Reclaim.h"
#include "Story.h"
// The lost property office, and the book it keeps. A thing is always in exactly one place: in the locker, on a gun, out there with its owner, or behind this window.
namespace Counter {
const FSlip& Slip(int32 i){
    static const FSlip T[]={
        {Thing,0,3,95,0,TEXT("The canteen counts again from Monday. It does not say which one.")},
        {Thing,1,2,75,0,TEXT("Somebody who writes letters has asked for ribbon. She did not leave a name.")},
        {Thing,2,2,85,0,TEXT("Two signatures are missing. Both gentlemen are dead, so it has to be a good pen.")},
        {Thing,4,1,80,0,TEXT("A doctor wants his name back before somebody reads it.")},
        {Thing,5,2,165,0,TEXT("For a door that stands open. We would like to be able to shut it.")},
        {Thing,6,2,150,0,TEXT("The post pays by the letter. Even now.")},
        {Thing,7,1,165,0,TEXT("She looks for one name in it. She has not said whether she wants to find it.")},
        {Thing,8,1,210,0,TEXT("The picture house has light on Saturdays. It has nothing to show.")},
        {Thing,9,4,115,0,TEXT("Fourteen beds in the waiting room, and two sheets.")},
        {Thing,11,2,100,0,TEXT("The glazier takes them for windows. He asks you not to hold them against the light.")},
        {Thing,13,2,150,0,TEXT("For the dentist. He says it is for the patients.")},
        {Thing,18,2,60,0,TEXT("We have eleven left ones. Somewhere there must be a right one.")},
        {Thing,19,2,100,0,TEXT("For a funeral without a body.")},
        {Thing,20,2,130,0,TEXT("She is turning six. Do not say where they are from.")},
        {Thing,22,1,110,0,TEXT("The night porter wants company. Any station will do.")},
        {Thing,23,1,150,0,TEXT("A man describes it very exactly. He does not ask about the hand.")},
        {Thing,25,1,230,0,TEXT("It should know more than four notes. We take what we can get.")},
        {Thing,26,3,110,0,TEXT("For a pram.")},
        {Thing,27,4,190,0,TEXT("The telephone reaches as far as the bridge. We want the other side as well.")},
        {Thing,29,3,180,0,TEXT("A wireless that has listened long enough. Now it wants to say something.")},
        {Thing,30,2,210,0,TEXT("The signal on platform two has been red for nine years.")},
        {Thing,31,1,145,0,TEXT("For a courier with one good arm. The winch on it pulls to the left.")},
        {Thing,34,3,215,0,TEXT("The beekeeper says they are the right size. She did not ask what was in them.")},
        {Thing,35,2,195,0,TEXT("For a violin maker. The last one.")},
        {Thing,37,1,150,0,TEXT("The church has an organ, and it has stopped breathing.")},
        {Thing,38,1,200,0,TEXT("A widow. She pays by the minute.")},
        {Thing,39,1,300,Haul::Key+1,TEXT("For a bell that only calls people to dinner. The porter adds something of his own.")},
        {Thing,40,1,360,Haul::Spring+1,TEXT("A collector. He wears gloves. Do not ask.")},
        {Way,1,1,110,0,TEXT("The stoker wants to know whether the coal hoist still carries a person.")},
        {Way,2,1,110,0,TEXT("Come home over the rope, and tell us what the town looks like from up there.")},
        {Way,3,1,130,0,TEXT("My wife says it goes over the top. I say it stops. Ride it, and tell us.")},
        {Way,4,1,110,0,TEXT("The scales on the goods lift owe us a number. Stand on them.")},
        {Way,5,1,220,0,TEXT("Come out through the floor. The porters would like to know that somebody remembers.")},
        {Machines,0,4,170,0,TEXT("Four of them on the floor. We pay for the silence, not for the iron.")},
        {Silent,0,1,240,0,TEXT("Come home without one shot. Nobody here believes that it can be done.")},
        {Jar,0,1,260,0,TEXT("Carry one of them out. It does not matter who. It matters to somebody.")}};
    static_assert(UE_ARRAY_COUNT(T)==Slips,"the drawer of slips is counted");
    return T[FMath::Clamp(i,0,Slips-1)];
}
FString Wants(const FSlip& S){
    static const TCHAR* Number[]={TEXT("NO"),TEXT("ONE"),TEXT("TWO"),TEXT("THREE"),TEXT("FOUR"),TEXT("FIVE"),TEXT("SIX")};
    static const TCHAR* Ride[]={TEXT(""),TEXT("LEAVE BY THE COAL HOIST"),TEXT("LEAVE BY THE ROPEWAY"),TEXT("RIDE THE PATERNOSTER"),TEXT("LEAVE BY THE GOODS LIFT"),TEXT("LEAVE THROUGH A HATCH")};
    const TCHAR* N=Number[FMath::Clamp<int32>(S.Many,0,6)];
    switch(S.Ask){
        case Way:return Ride[FMath::Clamp<int32>(S.Id,1,5)];
        case Machines:return FString::Printf(TEXT("STOP %s MACHINES"),N);
        case Silent:return TEXT("HOME WITHOUT A SHOT");
        case Jar:return TEXT("BRING SOMEBODY HOME");
        default:return FString::Printf(TEXT("%s x%d"),*FString(Haul::Thing(S.Id).Name).ToUpper(),S.Many);
    }
}
bool Did(const FSlip& S,int32 Deeds,int32 Broken,int32 People){
    const int32 Out=Deeds&7;if(!Out)return false;            // all of it only counts for somebody who came home
    switch(S.Ask){
        case Way:return S.Id==5?Out>=5:Out==S.Id;
        case Machines:return Broken>=S.Many;
        case Silent:return (Deeds&Quiet)!=0;
        case Jar:return People!=0;
        default:return false;
    }
}
int32 Price(int32 Kind){static constexpr int32 P[Physic::Kinds]={15,30,55,85,120,75,140};return P[FMath::Clamp<int32>(Kind,0,Physic::Kinds-1)];}
int32 Fee(int32 Code){
    const auto B=Smith::FBuild::Of(Code);int32 Sum=Smith::Lent(B.Gun)?0:Smith::Price(B.Gun);for(const uint8 k:B.Part)if(k)Sum+=Haul::Worth(Smith::First+k-1);
    return FMath::Max(5,FMath::RoundToInt32(Sum*.1f)*5);      // half, in fives
}
// Two kinds of medicine, a key more often than not, two pieces for the bench, and one gun that somebody else will not fetch any more.
FGood Good(int32 Luck,int32 i){
    FRandomStream Dice(Luck);int32 A=Dice.RandRange(0,2),B=Dice.RandRange(0,2);const bool Locks=Dice.FRand()<.6f;
    static constexpr int32 First[]={Physic::Field,Physic::Stim,Physic::Spray},Second[]={Physic::Dressing,Physic::Cell,Physic::Spike};
    int32 Piece_[3];for(int32 k=0;k<3;k++){bool Again=true;while(Again){Piece_[k]=Dice.RandRange(0,Smith::Pieces-1);Again=false;for(int32 j=0;j<k;j++)Again|=Piece_[j]==Piece_[k];}}
    int32 Whole=0;do Whole=Dice.RandRange(0,Arsenal::Count-1);while(Smith::Lent(Whole));
    auto Bit=[](int32 k){const int32 Id=Smith::First+k;return FGood{Part,Id,Haul::Worth(Id)*2};};
    switch(i){
        case 0:return {Medicine,First[A],Price(First[A])};
        case 1:return {Medicine,Second[B],Price(Second[B])};
        case 2:return Locks?FGood{Key,Haul::Key,240}:Bit(Piece_[2]);
        case 3:case 4:return Bit(Piece_[i-3]);
        default:return {Gun,Whole,FMath::RoundToInt32(Smith::Price(Whole)*.15f)*5};
    }
}
const TCHAR* Name(const FGood& G){return G.Ware==Medicine?Physic::Of(G.Id).Name:G.Ware==Gun?Arsenal::Name(G.Id):Haul::Thing(G.Id).Name;}
const TCHAR* Line(const FGood& G){return G.Ware==Medicine?Physic::Of(G.Id).Does:G.Ware==Gun?TEXT("Used. Somebody has filed the name off the grip."):Haul::Thing(G.Id).Line;}
const TCHAR* Why(EAnswer A){
    switch(A){
        case Done:return TEXT("");
        case Gone:return TEXT("That one is gone. Something else will lie there after the next raid.");
        case Poor:return TEXT("Not enough scrip.");
        case Full:return TEXT("No room for another one.");
        default:return TEXT("It is not in your locker. Somebody left one in there.");
    }
}
}
// ---------------------------------------------------------------------------------------------- the book: out of the house, and back into it
using namespace Counter;
void URelayProfile::NextDay(){
    FRandomStream Dice(FMath::RandRange(1,MAX_int32-1));Luck=Dice.RandRange(1,MAX_int32-1);Sold=0;
    if(Asked.Num()!=Counter::Open){Asked.Reset();for(int32 i=0;i<Counter::Open;i++)Asked.Add(-1);}
    // One slip that asks for something to be done, the others for things. The same one does not come twice in a row.
    for(int32 i=0;i<Counter::Open;i++)if(Asked[i]<0||Asked[i]>=Counter::Slips)for(int32 k=0;k<200;k++){
        const int32 n=Dice.RandRange(0,Counter::Slips-1);const auto& S=Counter::Slip(n);if((S.Ask==Counter::Thing)==(i==0)||n==LastSlip||Asked.Contains(n))continue;
        bool Same=false;for(int32 a:Asked)Same|=a>=0&&S.Ask==Counter::Thing&&Counter::Slip(a).Ask==Counter::Thing&&Counter::Slip(a).Id==S.Id;
        if(!Same){Asked[i]=n;break;}
    }
    // Guns that stayed in there: three out of five are handed in, once the building has been swept. After three raids they belong to the house.
    KeptFor.SetNumZeroed(Kept.Num());
    for(int32 i=Kept.Num()-1;i>=0;i--){
        const bool Stays=KeptFor[i]?KeptFor[i]<Counter::Waits:Dice.FRand()<.6f;
        if(Stays)KeptFor[i]++;else{Kept.RemoveAt(i);KeptFor.RemoveAt(i);}
    }
}
void URelayProfile::Away(int32 Code,int32 Lain){
    const auto B=Smith::FBuild::Of(Code);if(Smith::Lent(B.Gun)&&!(Code>>6))return;      // everybody gets one of those anyway
    Kept.Add(Code);KeptFor.Add(Lain);while(Kept.Num()>3){Kept.RemoveAt(0);KeptFor.RemoveAt(0);}
}
void URelayProfile::Back(int32 Code){
    // Onto the rack, and what is screwed onto it stays there. If another one of its kind has something in the same place by now, the piece goes into the drawer.
    const auto B=Smith::FBuild::Of(Code);if(!Rack.IsValidIndex(B.Gun)||!Smithed.IsValidIndex(B.Gun))return;
    if(!Smith::Lent(B.Gun))Rack[B.Gun]++;
    if(Store.Num()<Haul::Count)Store.SetNumZeroed(Haul::Count);
    auto Mine=Smith::FBuild::Of(Build(B.Gun));
    for(int32 p=0;p<Smith::Places;p++)if(B.Part[p]){if(!Mine.Part[p])Mine.Part[p]=B.Part[p];else{const int32 Id=Smith::First+B.Part[p]-1;Store[Id]++;Bank+=Haul::Worth(Id);}}
    Smithed[B.Gun]=Mine.Code();
}
int32 URelayProfile::Leaves(bool Locks,const FString& Same){
    // Same: the word of a raid that was asked for and never answered. Whoever asks again asks for that one, or the host would know them by a number their own book has forgotten.
    if(Raid)Returns(Raid,false);                              // the last one was never settled: that courier is not coming back
    if(Store.Num()<Haul::Count)Store.SetNumZeroed(Haul::Count);
    Along.Reset();for(const int32 G:{GunOne,GunTwo}){Along.Add(Build(G));Loses(G);}
    Locks=Locks&&Store[Haul::Key]>0;if(Locks){Store[Haul::Key]--;Bank=FMath::Max(0,Bank-Haul::Worth(Haul::Key));}
    AlongToo=int32(Locks)|(Extra&63)<<1;Extra=0;
    Numbers=FMath::Max(Numbers,0)+(Same.Len()?0:1);Raid=Numbers;Forget();Pass=Same.Len()?Same:FGuid::NewGuid().ToString();Since=FDateTime::UtcNow().ToUnixTimestamp();
    UE_LOG(LogTemp,Display,TEXT("BOOK raid=%d out guns=%d,%d key=%d extra=%d"),Raid,Along[0]&15,Along[1]&15,int32(Locks),AlongToo>>1);
    return Raid;
}
bool URelayProfile::Returns(int32 Number,bool Alive){
    if(!Number||Number!=Raid){UE_LOG(LogTemp,Warning,TEXT("BOOK raid=%d is not open (open=%d): nothing is paid twice"),Number,Raid);return false;}
    Raid=0;AlongToo=0;Forget();NextDay();
    for(const int32 Code:Along)if(Alive)Back(Code);else Away(Code,0);
    Along.Reset();Settle();
    UE_LOG(LogTemp,Display,TEXT("BOOK raid=%d back alive=%d"),Number,int32(Alive));
    return true;
}
bool URelayProfile::Pays(const FHome& H,FPaid& Out){
    // A raid is in the book once. Whatever says it a second time, and whatever belongs to another raid, pays nothing. The yard of the Bellmother pays by the job.
    Out=FPaid();Out.Job=H.Job;if(H.Number!=Raid||(!H.Number&&H.Contract!=6))return false;
    const TArray<int32> Took=Along;const bool Spared=(H.Deeds&Counter::Free)!=0;const int32 Saved=H.People&511;
    if(H.Number){
        // What the counter asked for is paid at the door, before it asks for something else.
        if(H.Alive)for(int32 i=0;i<Asked.Num();i++)if(Asked[i]>=0&&Did(Slip(Asked[i]),H.Deeds,H.Broken,H.People)){Out.Filled.Add(Asked[i]);Fills(i);}
        Returns(H.Number,H.Alive||Spared);
    }
    Runs++;Store.SetNumZeroed(FMath::Max(Store.Num(),Haul::Count));
    if(!H.Alive&&H.Sewn>=0&&H.Sewn<Haul::Count){Out.Sewn=H.Sewn;Store[H.Sewn]++;Bank+=Haul::Worth(H.Sewn);Shelf|=int64(1)<<H.Sewn;}      // a key that was not needed comes home with everything else
    if(H.Alive){
        const int32 Fresh=Reclaim::Count(Saved&~Freed);
        int32 Racked=0;for(const uint8 Id:H.Brought)if(Haul::IsGun(Id)){Racked+=Haul::Worth(Id);if(Rack.IsValidIndex(Id-Haul::Guns))Rack[Id-Haul::Guns]++;}      // a gun goes onto the rack, not into the till
        Coils+=H.Signals+Fresh;Scrip+=Fresh*60;Freed|=Saved;if(Fresh&&Freed==511)Scrip+=350;Bank+=FMath::Max(0,H.Worth-Racked);Exits++;
        // Into the locker, and onto the shelf if nobody here has ever seen one.
        for(const uint8 Id:H.Brought)if(Id<Haul::Count){Store[Id]++;if(!(Shelf>>Id&1)){Shelf|=int64(1)<<Id;Out.New|=int64(1)<<Id;Scrip+=10+15*Haul::Things[Id].Rank;}}
    }else if(H.Number&&!Spared)for(const int32 Code:Took){  // what one had over the shoulder stays in there. Nobody loses anything in the yard of the Bellmother
        const auto B=Smith::FBuild::Of(Code);if(!Smith::Lent(B.Gun)||Code>>6)Out.Gone.Add(uint8(B.Gun));
    }
    Settle();
    if(Tale::Is(H.Contract)){
        // A letter is answered once. The last one asks for all nine, and those come home one by one.
        const auto& L=Tale::Of(H.Contract);if(L.Goal==Tale::Nine)Out.Job=Freed==511;
        if(Out.Job&&H.Contract==Tale::First+Chapter){Scrip+=L.Pays;Chapter++;Out.Letter=H.Contract;}
    }
    else if(Out.Job&&H.Contract==6)Scrip+=175;
    else if(Out.Job){Scrip+=120+Story*55;Story=FMath::Min(5,Story+1);}
    return true;
}
void URelayProfile::TurnsBack(int32 Number){
    if(!Number||Number!=Raid)return;
    for(const int32 Code:Along)Back(Code);
    if(AlongToo&1){Store[Haul::Key]++;Bank+=Haul::Worth(Haul::Key);}
    Extra=AlongToo>>1&63;Raid=0;AlongToo=0;Forget();Along.Reset();Settle();
    UE_LOG(LogTemp,Display,TEXT("BOOK raid=%d never began, everything is back"),Number);
}
bool URelayProfile::Vanished(){
    // The game ended in the middle of a raid. What they had with them was found on the tracks: it lies at the counter today, for the usual fee.
    if(!Raid)return false;
    const int32 Was=Raid;Runs++;Raid=0;AlongToo=0;Forget();NextDay();for(const int32 Code:Along)Away(Code,1);
    Along.Reset();Settle();
    UE_LOG(LogTemp,Display,TEXT("BOOK raid=%d broke off, %d guns at the counter"),Was,Kept.Num());
    return true;
}
// ---------------------------------------------------------------------------------------------- the counter
EAnswer URelayProfile::Buys(int32 i){
    if(i<0||i>=Goods||Sold>>i&1)return Gone;
    const auto G=Counter::Good(Luck,i);if(Scrip<G.Price)return Poor;
    if(Store.Num()<Haul::Count)Store.SetNumZeroed(Haul::Count);
    if(G.Ware==Medicine){const int32 Slot=!(Extra&7)?0:!(Extra>>3&7)?3:-1;if(Slot<0)return Full;Extra|=(G.Id+1)<<Slot;}
    else if(G.Ware==Counter::Gun){if(!Rack.IsValidIndex(G.Id)||Rack[G.Id]>=9)return Full;Rack[G.Id]++;}
    else{Store[G.Id]++;Bank+=Haul::Worth(G.Id);}
    Scrip-=G.Price;Sold|=1<<i;
    UE_LOG(LogTemp,Display,TEXT("BOOK bought %s for %d, %d left"),Counter::Name(G),G.Price,Scrip);
    return Done;
}
EAnswer URelayProfile::Fetches(int32 i){
    if(!Kept.IsValidIndex(i)||!KeptFor.IsValidIndex(i)||!KeptFor[i])return Gone;
    const int32 Code=Kept[i],Cost=Counter::Fee(Code),Which=Code&15;if(Scrip<Cost)return Poor;
    if(!Smith::Lent(Which)&&Rack.IsValidIndex(Which)&&Rack[Which]>=9)return Full;
    Scrip-=Cost;Kept.RemoveAt(i);KeptFor.RemoveAt(i);Back(Code);
    UE_LOG(LogTemp,Display,TEXT("BOOK fetched %s for %d, %d left"),Arsenal::Name(Which),Cost,Scrip);
    return Done;
}
EAnswer URelayProfile::Hands(int32 i){
    if(!Asked.IsValidIndex(i)||Asked[i]<0)return Gone;
    const auto& S=Counter::Slip(Asked[i]);if(S.Ask!=Counter::Thing||!Store.IsValidIndex(S.Id)||Store[S.Id]<S.Many)return Missing;
    Store[S.Id]-=S.Many;Bank=FMath::Max(0,Bank-S.Many*Haul::Worth(S.Id));Fills(i);
    return Done;
}
void URelayProfile::Fills(int32 i){
    const auto& S=Counter::Slip(Asked[i]);Scrip+=S.Pays;if(Store.Num()<Haul::Count)Store.SetNumZeroed(Haul::Count);
    if(S.Gift>0){Store[S.Gift-1]++;Bank+=Haul::Worth(S.Gift-1);}
    UE_LOG(LogTemp,Display,TEXT("BOOK slip %d filled for %d"),Asked[i],S.Pays);
    LastSlip=Asked[i];Asked[i]=-1;Served++;
}
int32 URelayProfile::Wanted(int32 Id) const{int32 n=0;for(const int32 a:Asked)if(a>=0&&Counter::Slip(a).Ask==Counter::Thing&&Counter::Slip(a).Id==Id)n+=Counter::Slip(a).Many;return n;}
// What lies there for this courier today: a gun of their own, or a slip they could fill at once.
int32 URelayProfile::Calls() const{
    int32 n=0;for(int32 i=0;i<Kept.Num();i++)n+=KeptFor.IsValidIndex(i)&&KeptFor[i]>0;
    for(const int32 a:Asked)if(a>=0){const auto& S=Counter::Slip(a);n+=S.Ask==Counter::Thing&&Store.IsValidIndex(S.Id)&&Store[S.Id]>=S.Many;}
    return n;
}
