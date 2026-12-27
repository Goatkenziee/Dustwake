// Posts and their badges, everything but the looks: who founded one, who belongs to it, whose badge is where.
// A badge is always in exactly one place: on a coat, in a pocket, in the bag of whoever fell, on something that walks in there, or on a wall at home.
// The server says what is brought out. The book at home says what that means, once for every raid.
#include "Relay.h"
#include "Mind.h"
#include "Haul.h"
#include "Walk.h"
#include "Front.h"
#include "Earshot.h"
#include "Parley.h"
#include "Misc/Crc.h"
#include "CollisionQueryParams.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "InputKeyEventArgs.h"
#include "GameFramework/PlayerState.h"
#include "HAL/PlatformApplicationMisc.h"
#include "Components/CapsuleComponent.h"
using namespace Badge;
namespace {
constexpr int32 Hooks=12,Shown_=2,Pay=30,Again=150,Fresh=60;      // how many belong to a Post at the most, how many come along, and what things cost
constexpr int32 Somewhere=7;                            // TakenBy: not a crew but something in the building
int32 Limit(int32 v){return FMath::Clamp(v,-3,3);}
FString Loud(const FString& T){return T.ToUpper();}
// Five bits a letter, without the four one mistakes for others.
const TCHAR* const Letters=TEXT("0123456789ABCDEFGHJKMNPQRSTVWXYZ");
const TCHAR* const Signs_=TEXT(" ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789'-.&");
int32 Where(const TCHAR* All,TCHAR c){for(int32 i=0;All[i];i++)if(All[i]==c)return i;return -1;}
struct FBits
{
    TArray<uint8> All;int32 At=0;
    void Put(uint32 v,int32 n){for(int32 i=n-1;i>=0;i--)All.Add(uint8(v>>i&1));}
    uint32 Take(int32 n){uint32 v=0;for(int32 i=0;i<n;i++)v=v<<1|uint32(At<All.Num()?All[At]:0),At++;return v;}
    uint32 Sum(int32 n) const{return FCrc::MemCrc32(All.GetData(),FMath::Min(n,All.Num()))&0xFFFFF;}
};
}
// ---------------------------------------------------------------------------------------------- in letters
FString FMember::Text() const{return FString::Printf(TEXT("%d|%s|%d|%d|%d"),Number,*Name,Alias,Raids,int32(State));}
FMember FMember::Of(const FString& Text){
    FMember M;TArray<FString> P;if(Text.Len()>80)return M;Text.ParseIntoArray(P,TEXT("|"),false);if(P.Num()!=5)return M;
    M.Number=FMath::Clamp(FCString::Atoi(*P[0]),0,9999);M.Name=Clean(P[1],OwnerMost,true);M.Alias=FMath::Clamp(FCString::Atoi(*P[2]),0,254);M.Raids=FMath::Clamp(FCString::Atoi(*P[3]),0,99999);M.State=uint8(FMath::Clamp(FCString::Atoi(*P[4]),0,int32(Free)));return M;
}
FString Badge::Spell(const FBadge& B){
    if(!B.Real())return FString();
    FBits Q;Q.Put(1,2);Q.Put(B.Look.Code(),30);Q.Put(uint32(B.Seal)&0xFFFFFFF,28);Q.Put(uint32(B.Number)&0x3FFF,14);Q.Put(uint32(B.Name.Len()),5);Q.Put(uint32(B.Motto.Len()),5);
    for(int32 i=0;i<B.Name.Len();i++)Q.Put(uint32(FMath::Max(0,Where(Signs_,B.Name[i]))),6);
    for(int32 i=0;i<B.Motto.Len();i++)Q.Put(uint32(B.Motto[i])&127,7);
    while((Q.All.Num()+20)%5)Q.All.Add(0);
    Q.Put(Q.Sum(Q.All.Num()),20);
    FString Out;for(int32 n=0;Q.At<Q.All.Num();n++){if(n&&n%5==0)Out.AppendChar('-');Out.AppendChar(Letters[Q.Take(5)]);}
    return Out;
}
FBadge Badge::Unspell(const FString& Code){
    FBits Q;FBadge B;
    for(int32 i=0;i<Code.Len()&&i<400;i++){
        TCHAR c=Code[i];if(c>='a'&&c<='z')c=TCHAR(c-32);if(c=='O')c='0';if(c=='I'||c=='L')c='1';
        if(c=='-'||c==' '||c==10||c==13||c==9)continue;const int32 k=Where(Letters,c);if(k<0)return B;Q.Put(uint32(k),5);
    }
    const int32 Body=Q.All.Num()-20;if(Body<84)return B;
    const uint32 Sum=Q.Sum(Body);Q.At=Body;if(Q.Take(20)!=Sum)return B;
    Q.At=0;if(Q.Take(2)!=1)return B;
    const uint32 Look=Q.Take(30);const int32 Seal=int32(Q.Take(28)),Number=int32(Q.Take(14)),Long=int32(Q.Take(5)),Words=int32(Q.Take(5));FString Name,Motto;
    for(int32 i=0;i<Long;i++){const int32 k=int32(Q.Take(6));if(k>40)return B;Name.AppendChar(Signs_[k]);}
    for(int32 i=0;i<Words;i++){const TCHAR c=TCHAR(Q.Take(7));if(c<32||c>126||c=='|')return B;Motto.AppendChar(c);}
    if(Q.At>Body)return B;
    B.Look=FLook::Of(Look);B.Seal=Seal;B.Number=Number;B.Name=Name;B.Motto=Motto;return FBadge::Of(B.Text());
}
// ---------------------------------------------------------------------------------------------- the book at home
FBadge URelayProfile::Own() const{return Wears>0&&Given.IsValidIndex(Wears-1)?FBadge::Of(Given[Wears-1]):FBadge::Of(Founded);}
FBadge URelayProfile::Issue(const FMember& M) const{FBadge B=FBadge::Of(Founded);B.Number=M.Number;B.Owner=M.Name;return B;}
bool URelayProfile::Founds(const FBadge& D){
    const FBadge Was=FBadge::Of(Founded);FBadge B=D;
    B.Seal=Was.Real()?Was.Seal:FMath::RandRange(1000,0xFFFFFFF);B.Number=1;if(B.Owner.IsEmpty())B.Owner=TEXT("THE FOUNDER");B=FBadge::Of(B.Text());
    if(!B.Real()||!Reads(B.Look))return false;
    if(Was.Real()){
        // One's own name is nobody's business. Everything else means that all of them have to be struck again.
        const bool Same=B.Look==Was.Look&&B.Name==Was.Name&&B.Motto==Was.Motto;if(!Same&&Scrip<Again)return false;
        if(!Same)Scrip-=Again;
    }else{Issued=1;Roster.Reset();Wears=0;TakenBy=0;}
    Founded=B.Text();UE_LOG(LogTemp,Display,TEXT("POST %s %s"),Was.Real()?TEXT("struck anew"):TEXT("founded"),*Founded);return true;
}
int32 URelayProfile::Gives(int32 Alias,const FString& Name){
    const FString N=Clean(Name,OwnerMost,true);if(!FBadge::Of(Founded).Real()||N.IsEmpty()||Roster.Num()>=Hooks||Issued>=9999)return 0;
    int32 With=0;for(const FString& T:Roster){const auto M=FMember::Of(T);if(Alias?M.Alias==Alias:!M.Alias&&M.Name==N)return 0;With+=M.State==FMember::Along;}
    FMember M;M.Number=Issued=FMath::Max(Issued,1)+1;M.Alias=Alias;M.Name=N;M.State=!Alias?FMember::Free:With<Shown_?FMember::Along:FMember::Stays;
    Roster.Add(M.Text());UE_LOG(LogTemp,Display,TEXT("POST number %d goes to %s"),M.Number,*N);return M.Number;
}
// The hook it hangs on from now on, counted from one. Nothing if nothing has changed.
int32 URelayProfile::Accepts(const FString& Text){
    const auto B=FBadge::Of(Text);const auto Mine=FBadge::Of(Founded);if(!B.Real()||B.Number<2||(B.Seal>6&&B.Kin(Mine)))return 0;
    // Another number of the same Post takes the place of the old one.
    for(int32 i=0;i<Given.Num();i++)if(FBadge::Of(Given[i]).Seal==B.Seal){
        if(Given[i]==B.Text())return 0;
        Given[i]=B.Text();if(Wears==i+1)TakenBy=0;return i+1;          // whoever had lost theirs gets another one, and the old one means nothing any more
    }
    if(Given.Num()>=Hooks)return 0;
    return Given.Add(B.Text())+1;
}
// One person, one name, whatever they wear.
bool URelayProfile::Signs(const FString& Name){
    const FString N=Clean(Name,OwnerMost,true);if(N.IsEmpty())return false;
    bool Did=false;auto Put=[&](FString& T){auto B=FBadge::Of(T);if(B.Real()&&B.Owner!=N){B.Owner=N;T=B.Text();Did=true;}};
    Put(Founded);for(FString& T:Given)Put(T);return Did;
}
bool URelayProfile::Strikes(){if(!TakenBy||Scrip<Fresh)return false;Scrip-=Fresh;TakenBy=0;return true;}
bool URelayProfile::Summons(int32 i){
    if(!Roster.IsValidIndex(i))return false;auto M=FMember::Of(Roster[i]);if(M.State>FMember::Stays)return false;
    if(M.State==FMember::Along)M.State=FMember::Stays;
    else{
        // Two places. Whoever has had one for longest makes room.
        TArray<int32> On;for(int32 k=0;k<Roster.Num();k++)if(FMember::Of(Roster[k]).State==FMember::Along)On.Add(k);
        if(On.Num()>=Shown_){auto O=FMember::Of(Roster[On[0]]);O.State=FMember::Stays;Roster[On[0]]=O.Text();}
        M.State=FMember::Along;
    }
    Roster[i]=M.Text();return true;
}
void URelayProfile::Follow(TArray<FString>& Come,TArray<uint8>& Times,TArray<FString>& Abroad) const{
    Come.Reset();Times.Reset();Abroad.Reset();const auto Me=Own();if(!Me.Real())return;
    if(TakenBy>0)Abroad.Add(FString::FromInt(FMath::Clamp(TakenBy,1,Somewhere))+Me.Text());
    if(Wears>0)return;                                      // under somebody else's badge one goes with their people
    for(const FString& T:Roster){
        const auto M=FMember::Of(T);if(!M.Number)continue;
        if(M.State==FMember::Along&&Come.Num()<Shown_){Come.Add(Issue(M).Text());Times.Add(uint8(FMath::Min(M.Raids,7)));}
        else if(M.State==FMember::Taken&&Abroad.Num()<3)Abroad.Add(FString::FromInt(Somewhere)+Issue(M).Text());
    }
}
int32 URelayProfile::Repute() const{int32 v=0;for(int32 c=1;c<=6;c++)v|=((Ties.IsValidIndex(c)?Limit(Ties[c]):0)&7)<<(3*(c-1));return v;}
bool URelayProfile::Homecoming(int32 Number,bool Alive,const TArray<FString>& Found,const TArray<FString>& Fell,const TArray<FString>& Beside,int32 Taker,int32 Wronged,TArray<FString>& News){
    News.Reset();if(Number<=0||Number<=Settled)return false;
    Settled=Number;if(Ties.Num()<7)Ties.SetNumZeroed(7);
    const FBadge Me=Own(),Post_=FBadge::Of(Founded);TArray<FBadge> In,Out;for(const FString& T:Found)if(const auto B=FBadge::Of(T);B.Real())In.Add(B);for(const FString& T:Fell)if(const auto B=FBadge::Of(T);B.Real())Out.Add(B);
    auto Has=[](const TArray<FBadge>& L,int32 Seal,int32 No){return L.ContainsByPredicate([&](const FBadge& B){return B.Seal==Seal&&B.Number==No;});};
    // One's own.
    if(Me.Real()){
        if(Has(In,Me.Seal,Me.Number)){if(TakenBy){TakenBy=0;News.Add(TEXT("Your badge is back on your coat."));}}
        else if(!Alive){                                    // with the badge still missing nobody can take it: then the taker is nobody
            if(Taker<0){TakenBy=0;News.Add(TEXT("Your people were close by. They brought your badge home."));}
            else if(Taker>0){TakenBy=FMath::Min(Taker,Somewhere);News.Add(TakenBy<Somewhere?FString::Printf(TEXT("%s have your badge now."),*OfCrew(TakenBy).Name):FString(TEXT("Something in there wears your badge now.")));}
        }
    }
    // One's own people.
    int32 With=0;for(const FString& T:Roster)With+=FMember::Of(T).State==FMember::Along;
    if(Post_.Real())for(FString& T:Roster){
        auto M=FMember::Of(T);const bool Back=Has(In,Post_.Seal,M.Number);
        if(M.State==FMember::Taken){if(Back){M.State=With<Shown_?FMember::Along:FMember::Stays;With+=M.State==FMember::Along;News.Add(M.Name+TEXT(" is home again."));}}
        else if(M.State==FMember::Along){
            if(Has(Out,Post_.Seal,M.Number)&&!Back){M.State=FMember::Taken;With--;News.Add(M.Name+TEXT(" did not come out. Something in there wears that badge now."));}
            else if(Back)News.Add(FString::Printf(TEXT("%s fell, but you carried the badge out. They will be back on their feet."),*M.Name));
            else if(Alive&&Beside.ContainsByPredicate([&](const FString& W){TArray<FString> P;W.ParseIntoArray(P,TEXT("|"),false);return P.Num()==4&&FCString::Atoi(*P[3])==M.Number;})){M.Raids++;if(M.Raids==1||M.Raids%5==0)News.Add(FString::Printf(TEXT("%s has come home with you %s."),*M.Name,M.Raids==1?TEXT("for the first time"):*FString::Printf(TEXT("%d times"),M.Raids)));}
        }
        T=M.Text();
    }
    // Everybody else's wait at home for a decision.
    int32 Laid=0,Late=0;
    for(const FBadge& B:In){
        if(B.Seal==Me.Seal&&B.Number==Me.Number)continue;
        if(Post_.Real()&&B.Seal==Post_.Seal&&Roster.ContainsByPredicate([&](const FString& T){const auto M=FMember::Of(T);return M.Number==B.Number&&M.State!=FMember::Free;}))continue;
        if(Board.Num()>=Hooks){Late++;continue;}
        if(!Board.Contains(B.Text())){Board.Add(B.Text());Laid++;}
    }
    if(Laid)News.Add(Laid==1?FString(TEXT("One badge of somebody else lies on your table: bring it back, or keep it.")):FString::Printf(TEXT("%d badges of others lie on your table: bring them back, or keep them."),Laid));
    if(Late)News.Add(TEXT("There was no room left on your table for another badge."));
    for(int32 c=1;c<=6;c++)if(Wronged>>c&1){Ties[c]=Limit(Ties[c]-1);News.Add(FString::Printf(TEXT("%s will remember that you rang, and shot."),*OfCrew(c).Name));}
    UE_LOG(LogTemp,Display,TEXT("POST raid=%d alive=%d found=%d fell=%d taken=%d board=%d"),Number,int32(Alive),In.Num(),Out.Num(),TakenBy,Board.Num());return true;
}
bool URelayProfile::Decides(int32 i,bool Return){
    if(!Board.IsValidIndex(i))return false;if(Ties.Num()<7)Ties.SetNumZeroed(7);
    const auto B=FBadge::Of(Board[i]);Board.RemoveAt(i);const bool Crew=B.Seal>=1&&B.Seal<=6;
    if(Return){
        Scrip+=Pay;if(!Crew)return true;
        // Whoever has brought home three of theirs gets one of their own.
        const int32 Was=Ties[B.Seal];Ties[B.Seal]=Limit(Was+1);
        if(Was==2&&!Given.ContainsByPredicate([&](const FString& T){return FBadge::Of(T).Seal==B.Seal;})){auto G=OfCrew(B.Seal);G.Number=FMath::RandRange(100,999);G.Owner=Own().Owner.IsEmpty()?FString(TEXT("A FRIEND")):Own().Owner;Accepts(G.Text());}
    }else{
        Trophies.Add(B.Text());if(Trophies.Num()>24)Trophies.RemoveAt(0);if(Crew)Ties[B.Seal]=Limit(Ties[B.Seal]-1);
    }
    return true;
}
// ---------------------------------------------------------------------------------------------- in the raid
int32 ARunner::Likes(int32 Who) const{if(Who<1||Who>6)return 0;const int32 v=Repute>>(3*(Who-1))&7;return Limit(v>3?v-8:v);}
void ARunner::PinOn(const FString& Text){const auto B=FBadge::Of(Text);Crest=B.Real()?B.Text():FString();ForceNetUpdate();OnRep_Crest();}
void ARunner::OnRep_Medals(){
    if(auto* PC=Cast<ARelayPilot>(GetController());PC&&PC->IsLocalController()&&Medals.Num()>MedalsSeen){PC->Medal=Medals.Last();PC->MedalTime=4.6f;Ear::Found(this,3,1);}
    MedalsSeen=Medals.Num();
}
void ARunner::Introduce_Implementation(const FString& Text,bool Missing,const TArray<FString>& Come,const TArray<uint8>& Times,const TArray<FString>& Lost,int32 Standing_){
    if(Active)return;
    Papers=FBadge::Of(Text);if(!Papers.Real()||Papers.Number<1)Papers=FBadge();
    Tin=Missing&&Papers.Real();Repute=Alias?0:Standing_&0x3FFFF;Company.Reset();CompanyTimes.Reset();Abroad.Reset();PinOn(Papers.Real()&&!Tin?Papers.Text():FString());
    // Only people of their own Post, only those who have a name in there, and no more than fit in beside them.
    if(Papers.Seal>6){
        for(int32 i=0;i<Come.Num()&&Company.Num()<Shown_;i++){const auto B=FBadge::Of(Come[i]);if(B.Kin(Papers)&&B.Number>1&&ACourierMind::Called(B.Owner)){Company.Add(B.Text());CompanyTimes.Add(uint8(FMath::Min<int32>(7,Times.IsValidIndex(i)?Times[i]:0)));}}
    }
    if(Papers.Real())for(int32 i=0;i<Lost.Num()&&Abroad.Num()<3;i++){
        const int32 By=Lost[i].Len()?int32(Lost[i][0])-'0':0;const auto B=FBadge::Of(Lost[i].Mid(1));if(By>=1&&By<=Somewhere&&B.Kin(Papers)&&B.Number>0)Abroad.Add(FString::FromInt(By)+B.Text());
    }
}
void ARunner::Musters(){
    if(!HasAuthority())return;
    Medals.Reset();MedalsSeen=0;Wronged=0;Rode=false;if(Alias||Practises())return;
    // Whoever has no Post goes in under the badge of the crew, as a guest.
    if(!Tin&&(!Emblem.Real()||!Emblem.Number)){FBadge B=OfCrew(CrewId);PinOn(B.Real()?B.Text():FString());}
    if(auto* Mode=GetWorld()->GetAuthGameMode<ARelayMode>()){
        for(int32 i=0;i<Company.Num();i++)Mode->Regulars.Add(ARelayMode::FRegular{CrewId,int32(CompanyTimes[i]),Company[i]});
        for(const FString& T:Abroad)Mode->Strays.Add(ARelayMode::FStray{int32(T[0])-'0',T.Mid(1),GetActorLocation()});
    }
    Company.Reset();CompanyTimes.Reset();Abroad.Reset();
}
// What was taken in earlier runs: a crew's leader has it in the pocket, or something in the building wears it.
void ARelayMode::Scatter(float D){
    const auto* S=ARaidState::Of(this);if(!S||!S->Running()||S->Age()<=0||(StrayClock-=D)>0)return;StrayClock=1;
    const auto* Map=UWalkMap::Of(this);const bool Walks=Map&&Map->Ready();
    for(int32 i=Strays.Num()-1;i>=0;i--){
        const FStray X=Strays[i];
        if(X.Holder>=1&&X.Holder<=ARaidState::Crews&&!Plans[X.Holder-1].Led){
            ARunner* Who=nullptr;for(TActorIterator<ARunner> I(GetWorld());I;++I)if(I->Active&&I->Alias&&I->Alias!=ARunner::Lineless&&I->CrewId==X.Holder&&(!Who||*I==Plans[X.Holder-1].Lead.Get()))Who=*I;
            if(Who){Who->Medals.AddUnique(X.Crest);Strays.RemoveAt(i);UE_LOG(LogTemp,Display,TEXT("POST crew %d carries %s"),X.Holder,*X.Crest);continue;}
            if(S->Age()<45)continue;                        // they are not in there yet
        }
        ASentry* Best=nullptr;double Top=-1e9;
        for(TActorIterator<ASentry> I(GetWorld());I;++I){
            if(I->Hull<=0||I->Grade>1||I->Dummy||!I->Crest.IsEmpty())continue;
            const FVector To=I->GetActorLocation()-FVector(0,0,I->Stand());const double L=Walks?Map->Far(X.From-FVector(0,0,90),To):FVector::Dist(X.From,To);if(L>1e8)continue;
            const double Score=-FMath::Abs(L-6500)+FMath::FRandRange(0.f,3200.f);if(Score>Top){Top=Score;Best=*I;}
        }
        if(!Best)continue;
        Best->Crest=X.Crest;Best->ForceNetUpdate();Best->OnRep_Crest();Strays.RemoveAt(i);UE_LOG(LogTemp,Display,TEXT("POST something wears %s"),*X.Crest);
    }
}
// It falls, and the badge it wore lies beside it.
void ASentry::Sheds(){
    if(Crest.IsEmpty()||!HasAuthority())return;
    const auto B=FBadge::Of(Crest);const FVector P=GetActorLocation()-GetActorRightVector()*58;FHitResult Floor;const FCollisionQueryParams Not(NAME_None,false,this);
    if(GetWorld()->LineTraceSingleByObjectType(Floor,P+FVector(0,0,40),P-FVector(0,0,900),FCollisionObjectQueryParams(ECC_WorldStatic),Not)){
        const FTransform At(FRotator(0,GetActorRotation().Yaw+70,0),Floor.ImpactPoint);
        if(auto* C=GetWorld()->SpawnActorDeferred<ABoxCache>(ABoxCache::StaticClass(),At,nullptr,nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn)){C->Tier=1;C->Kind=Haul::Bag;C->Medals.Add(Crest);C->Whose=B.Owner;C->FinishSpawning(At);}
    }
    Crest.Reset();OnRep_Crest();
}
void ARunner::Rummage(ABoxCache* C){
    if(!C->Medals.Num())return;
    for(const FString& T:C->Medals){
        const auto B=FBadge::Of(T);if(!B.Real())continue;
        Medals.AddUnique(B.Text());
        if(Tin&&B.Seal==Papers.Seal&&B.Number==Papers.Number){Tin=false;PinOn(B.Text());Message(TEXT("Your own badge. It is back on your coat."),-1);}
    }
    C->Medals.Reset();ForceNetUpdate();if(Mine())OnRep_Medals();
    UE_LOG(LogTemp,Display,TEXT("POST %s carries %d badges"),Alias?ACourierMind::Name(Alias):TEXT("a person"),Medals.Num());
}
// The end of a run, on the server: which badges come home with whom.
ARelayMode::FMarks ARunner::Homeward(bool Won){
    ARelayMode::FMarks Out;auto* Mode=GetWorld()->GetAuthGameMode<ARelayMode>();if(!Mode||!HasAuthority())return Out;
    Rode=Won;const bool Crewed=CrewId>=1&&CrewId<=ARaidState::Crews;
    if(!Won&&Emblem.Seal>6)Mode->Felled.AddUnique(Crest);
    if(Alias&&Alias!=Lineless){if(Won&&Crewed&&Medals.Num()){Mode->Fetched[CrewId].Append(Medals);Medals.Reset();}return Out;}
    TArray<ARunner*> Mates;bool Others=false,Stands=false;
    if(Crewed)for(TActorIterator<ARunner> I(GetWorld());I;++I)if(*I!=this&&I->CrewId==CrewId&&(I->Active||I->Rode)){Mates.Add(*I);Others|=I->Active&&I->Somebody();Stands|=I->Active&&I->Fading<=0;}
    // What they carry themselves, and what the computer's couriers of the crew have or had with them, unless somebody else of the crew is still in there and gets it later.
    if(Won)Out.Found.Append(Medals);
    if(Crewed&&!Others){Out.Found.Append(Mode->Fetched[CrewId]);Mode->Fetched[CrewId].Reset();for(auto* M:Mates)if(M->Alias&&M->Alias!=Lineless&&(M->Fading<=0||Stands)){Out.Found.Append(M->Medals);M->Medals.Reset();}}
    if(!Won&&Papers.Real()){
        const auto* By=Cast<ARunner>(HurtBy.Get());Out.Taker=Tin?0:By&&By!=this&&By->CrewId!=CrewId&&By->CrewId>=1&&By->CrewId<=ARaidState::Crews?By->CrewId:Somewhere;
        // Somebody of the same Post stands close by: they take the badge along, and whatever else of that kind is in the pack.
        for(auto* M:Mates)if(Papers.Seal>6&&M->Active&&M->Alias&&M->Alias!=Lineless&&M->Fading<=0&&M->Emblem.Kin(Papers)&&FVector::Dist(M->GetActorLocation(),GetActorLocation())<2500){
            Out.Taker=Tin?0:-1;Out.Found.Append(Medals);Medals.Reset();Mode->Felled.Remove(Crest);PinOn(FString());break;
        }
    }
    // Whose of their people are gone. Whoever still lies there with nobody left to pull them up is gone as well.
    if(Papers.Seal>6){
        for(auto* M:Mates)if(M->Active&&!M->Rides&&M->Fading>0&&!Stands&&M->Emblem.Kin(Papers)&&M->Alias)Mode->Felled.AddUnique(M->Crest);
        for(const FString& T:Mode->Felled)if(const auto B=FBadge::Of(T);B.Kin(Papers)&&B.Number!=Papers.Number&&!Out.Found.Contains(T))Out.Fell.Add(T);
    }
    if(Won)for(auto* M:Mates)if(M->Rode||M->Rides){
        // Somebody who belongs to another Post already keeps their badge.
        const int32 No=M->Emblem.Kin(Papers)?M->Emblem.Number:M->Emblem.Seal>6?-1:0;const auto* Who=M->GetPlayerState();
        if(M->Alias&&M->Alias!=Lineless)Out.Beside.Add(FString::Printf(TEXT("C|%d|%s|%d"),int32(M->Alias),*Loud(ACourierMind::Name(M->Alias)),No));
        else if(Who&&!M->Alias)Out.Beside.Add(FString::Printf(TEXT("P|%d|%s|%d"),Who->GetPlayerId(),*Clean(M->Emblem.Number>0&&!M->Emblem.Owner.IsEmpty()?M->Emblem.Owner:Who->GetPlayerName(),OwnerMost,true),No));
    }
    Out.Wronged=Wronged;return Out;
}
// ---------------------------------------------------------------------------------------------- at the player's own computer
void ARelayPilot::Badges_Implementation(int32 Number,bool Alive,const TArray<FString>& Found,const TArray<FString>& Fell,const TArray<FString>& Beside,int32 Taker,int32 Wronged){
    if(!Profile||!Profile->Homecoming(Number,Alive,Found,Fell,Beside,Taker,Wronged,Told))return;
    Trove=Found;Mates=Beside;Awarded.Reset();Commit();
}
// From one person's hand into another's. The server looks who it is: only the founder gives out badges, and only their own.
void ARelayPilot::Hands_Implementation(const FString& Text,int32 Whom){
    const auto B=FBadge::Of(Text);auto* R=Cast<ARunner>(GetPawn());if(!B.Real()||!R||B.Seal<=6)return;
    if(Whom&&(!R->Papers.Kin(B)||R->Papers.Number!=1||B.Number<2||R->Loaned>=32))return;
    for(TActorIterator<ARelayPilot> I(GetWorld());I;++I){
        const auto* Q=Cast<ARunner>(I->GetPawn());if(*I==this||!Q)continue;
        if(Whom?I->PlayerState&&I->PlayerState->GetPlayerId()==Whom:Q->Papers.Seal==B.Seal&&Q->Papers.Number==B.Number){R->Loaned++;I->Offered(B.Text());if(!Whom)Offered(TEXT("=")+B.Text());return;}
    }
    if(!Whom)Offered(TEXT("?")+B.Text());
}
void ARelayPilot::Offered_Implementation(const FString& Text){
    if(!Profile||Text.IsEmpty())return;const TCHAR Mark=Text[0];const auto B=FBadge::Of(Mark=='='||Mark=='?'?Text.Mid(1):Text);if(!B.Real())return;
    if(Mark=='='){const int32 i=Profile->Board.IndexOfByKey(B.Text());if(i!=INDEX_NONE&&Profile->Decides(i,true)){Commit();Notice=TEXT("They have it back.");NoticeTime=4;}return;}
    if(Mark=='?'){Notice=TEXT("They are not on this line. It waits here until they are.");NoticeTime=5;return;}
    const auto Me=Profile->Own();
    if(Me.Real()&&Me.Seal==B.Seal&&Me.Number==B.Number){if(Profile->TakenBy){Profile->TakenBy=0;Commit();Notice=TEXT("Somebody has brought your badge back.");NoticeTime=6;Ear::Ui(this,Ear::Good);}return;}
    if(B.Number>1&&Offers.Num()<4&&!Offers.Contains(B.Text())&&!Profile->Given.Contains(B.Text())){Offers.Add(B.Text());Ear::Ui(this,Ear::Good);}
}
// ---------------------------------------------------------------------------------------------- the page: YOUR POST
void ARelayPilot::Posts(int32 Item){
    auto* Book=Profile.Get();FLook& L=Draft.Look;FRandomStream Dice(FMath::Rand()*37+FMath::Rand());
    auto Tell=[this](const FString& T,float For=4){Notice=T;NoticeTime=For;};auto Does=[this](bool Ok,Ear::EUi Good_=Ear::Press){Ear::Ui(this,Ok?Good_:Ear::Deny);return Ok;};
    WaitInput=.10f;if(Typing)Written(true);                 // whatever was being written is kept when the hand goes somewhere else
    if(Item==490){
        Draft=FBadge::Of(Book->Founded);if(!Draft.Real()){Draft=FBadge();Draft.Look=Roll(Dice);Draft.Name=RollName(Dice);Draft.Motto=RollMotto(Dice);}
        Sheet=Book->Board.Num()?2:0;Slip.Reset();Does(true);Page(14);return;
    }
    if(Item<=402){Does(true);Sheet=Item-400;return;}
    if(Item>=410&&Item<424){
        const int32 By=Item&1?1:-1;auto Turn=[By](uint8& v,int32 Many){v=uint8((v+By+Many)%Many);};
        switch((Item-410)/2){case 0:Turn(L.Shape,Shapes);break;case 1:Turn(L.Field,Fields);break;case 2:Turn(L.Sign,Signs);break;case 3:Turn(L.Metal,Metals);break;case 4:Turn(L.Ground,Paints);break;case 5:Turn(L.Second,Paints);break;default:Turn(L.Figure,Bare+1);}
        Does(true);WaitInput=.05f;return;
    }
    if(Item==424){L=Roll(Dice);Does(true);return;}
    if(Item==425){Draft.Name=RollName(Dice);Does(true);return;}
    if(Item==426){Draft.Motto=RollMotto(Dice);Does(true);return;}
    if(Item==427||Item==428||Item==433){Typing=Item==427?1:Item==428?2:4;Writing=Item==427?Draft.Name:Item==428?Draft.Motto:Book->Own().Owner;Does(true);return;}
    if(Item==429){
        const bool First_=Book->Founded.IsEmpty();if(!First_)Draft.Owner=FBadge::Of(Book->Founded).Owner;
        if(!Does(Book->Founds(Draft),First_?Ear::Good:Ear::Money)){Tell(Reads(L)?TEXT("Not enough scrip for that."):TEXT("From afar nobody could tell the sign from what is behind it."));return;}
        Draft=FBadge::Of(Book->Founded);Commit();Tell(First_?FString(TEXT("It is struck. You wear number one. Bring somebody home, and give them the next.")):FString(TEXT("Struck anew, for everybody who wears one.")),7);if(First_)Sheet=1;return;
    }
    if(Item==430){if(Does(!Book->Founded.IsEmpty()&&Book->Roster.Num()<Hooks)){Typing=5;Writing.Reset();}return;}
    if(Item==431){
        // What lies on the clipboard, if that is a badge. Otherwise there is a line to paste or type it into.
        FString T;FPlatformApplicationMisc::ClipboardPaste(T);Does(true);Sheet=1;Typing=3;Writing.Reset();if(Unspell(T).Real()){Writing=T;Written(true);}return;
    }
    if(Item==432){if(Does(!Book->TakenBy&&Book->Given.Num()>0)){do Book->Wears=(Book->Wears+1)%(Book->Given.Num()+1);while(!Book->Own().Real());Commit();}return;}
    if(Item==434){if(Does(Book->Strikes(),Ear::Money))Commit();return;}
    if(Item>=440&&Item<460){if(Does(Book->Summons(Item-440)))Commit();return;}
    if(Item>=460&&Item<476){
        const int32 i=(Item-460)/2;if(!Book->Board.IsValidIndex(i))return;const auto B=FBadge::Of(Book->Board[i]);const bool Back=!(Item&1);
        if(Back&&B.Seal>6){Does(true);Hands(B.Text(),0);return;}     // that one has to go into somebody's hand
        const int32 Gifts=Book->Given.Num();if(!Does(Book->Decides(i,Back),Back?Ear::Good:Ear::Stamp))return;
        Commit();Tell(Book->Given.Num()>Gifts?FString::Printf(TEXT("%s have not forgotten. They give you a badge of theirs."),*B.Name):Back?FString::Printf(TEXT("%s will remember that."),*B.Name):B.Seal<=6?FString::Printf(TEXT("It hangs on your wall. %s will remember that as well."),*B.Name):FString(TEXT("It hangs on your wall.")),5);return;
    }
    if(Item>=476&&Item<484){
        const int32 i=Item-476;TArray<FString> W;if(!Mates.IsValidIndex(i)||Awarded.Contains(i))return;Mates[i].ParseIntoArray(W,TEXT("|"),false);if(W.Num()!=4)return;
        const bool Machine=W[0]==TEXT("C");const int32 Id=FCString::Atoi(*W[1]),No=Book->Gives(Machine?Id:0,W[2]);if(!Does(No>0,Ear::Good)){Tell(TEXT("They have one already, or there is no hook left for another."));return;}
        Awarded.Add(i);Commit();if(!Machine){FMember M;M.Number=No;M.Name=W[2];Hands(Book->Issue(M).Text(),Id);}
        Tell(FString::Printf(TEXT("%s wears number %d now."),*W[2],No),5);return;
    }
    if((Item==484||Item==485)&&Offers.Num()){
        const FString T=Offers[0];Offers.RemoveAt(0);if(Item==485){Does(true);return;}
        if(const int32 k=Book->Accepts(T);Does(k>0,Ear::Good)){if(!Book->TakenBy)Book->Wears=k;Commit();Tell(FString::Printf(TEXT("You are number %d of %s."),FBadge::Of(T).Number,*FBadge::Of(T).Name),6);}
        return;
    }
}
void ARelayPilot::Written(bool Keep){
    const int32 Was=Typing;const FString T=Writing;Typing=0;Writing.Reset();if(!Keep||!Profile)return;
    const FString Name=Clean(T,NameMost,true);
    if(Was==1){if(Name.Len()>=NameLeast)Draft.Name=Name;}
    else if(Was==2)Draft.Motto=Clean(T,MottoMost,false);
    else if(Was==4){if(Profile->Signs(Name)){Commit();Ear::Ui(this,Ear::Stamp);}}
    else if(Was==5&&Name.Len()){
        const int32 No=Profile->Gives(0,Name);if(!No){Notice=TEXT("Somebody of that name has one already.");NoticeTime=4;return;}
        FMember M;M.Number=No;M.Name=Name;Slip=Spell(Profile->Issue(M));FPlatformApplicationMisc::ClipboardCopy(*Slip);Commit();
        Notice=FString::Printf(TEXT("Number %d for %s. The letters are copied: send them, and they paste them here."),No,*Name);NoticeTime=9;Ear::Ui(this,Ear::Good);
    }else if(Was==3&&T.Len()){
        auto B=Unspell(T);const auto Mine_=FBadge::Of(Profile->Founded);const bool Kin=B.Real()&&B.Kin(Mine_);if(B.Real()&&Profile->Own().Real())B.Owner=Profile->Own().Owner;
        if(const int32 k=B.Real()?Profile->Accepts(B.Text()):0){if(!Profile->TakenBy)Profile->Wears=k;Commit();Notice=FString::Printf(TEXT("You are number %d of %s."),B.Number,*B.Name);Ear::Ui(this,Ear::Good);}
        else{Notice=Kin?TEXT("That is one of your own."):B.Real()?TEXT("You have that one already."):TEXT("That is not a badge. Copy the letters again, all of them.");Ear::Ui(this,Ear::Deny);}
        NoticeTime=6;
    }
}
void ARelayPilot::Types(const FString& What){
    if(!Typing)return;const int32 Most=Typing==3?160:Typing==2?MottoMost:NameMost;
    for(int32 i=0;i<What.Len()&&Writing.Len()<Most;i++){
        TCHAR c=What[i];if(Typing==3){if(c>32&&c<127)Writing.AppendChar(c);continue;}
        if(c==' '){if(Writing.Len()&&Writing[Writing.Len()-1]!=' ')Writing.AppendChar(c);continue;}
        if(Typing==2&&!Writing.Len()&&c>='a'&&c<='z')c=TCHAR(c-32);
        Writing+=Clean(FString::Chr(c),1,Typing!=2);
    }
    if(Typing==3&&Unspell(Writing).Real())Written(true);    // it is all there, nobody has to say so
}
// While something is being written the keys are letters and nothing else.
bool ARelayPilot::InputKey(const FInputKeyEventArgs& Args){
    const FKey& K=Args.Key;const bool Held=K==EKeys::LeftShift||K==EKeys::RightShift||K==EKeys::LeftControl||K==EKeys::RightControl;
    if(!Typing||Args.Event==IE_Released||Args.Event==IE_Axis||Held||K.IsMouseButton()||K.IsGamepadKey())return Super::InputKey(Args);
    if(K==EKeys::Enter){Written(true);return true;}
    if(K==EKeys::Escape){Written(false);return true;}
    if(K==EKeys::BackSpace){Writing=Writing.Left(FMath::Max(0,Writing.Len()-1));return true;}
    const bool Shift=IsInputKeyDown(EKeys::LeftShift)||IsInputKeyDown(EKeys::RightShift);
    if(IsInputKeyDown(EKeys::LeftControl)||IsInputKeyDown(EKeys::RightControl)){if(K==EKeys::V){FString T;FPlatformApplicationMisc::ClipboardPaste(T);Types(T);}return true;}
    static const FKey Digits[]={EKeys::Zero,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine};
    for(int32 i=0;i<10;i++)if(K==Digits[i]){Types(Shift&&i==1?FString(TEXT("!")):Shift&&i==7?FString(TEXT("&")):FString::FromInt(i));return true;}
    const FString Name=K.GetFName().ToString();
    if(Name.Len()==1&&Name[0]>='A'&&Name[0]<='Z')Types(Shift?Name:Name.ToLower());
    else if(K==EKeys::SpaceBar)Types(TEXT(" "));else if(K==EKeys::Hyphen)Types(TEXT("-"));else if(K==EKeys::Apostrophe)Types(TEXT("'"));else if(K==EKeys::Period)Types(Shift?TEXT(":"):TEXT("."));
    else if(K==EKeys::Comma)Types(TEXT(","));else if(K==EKeys::Slash)Types(Shift?TEXT("?"):TEXT("-"));else if(K==EKeys::Semicolon)Types(TEXT(":"));
    return true;
}
