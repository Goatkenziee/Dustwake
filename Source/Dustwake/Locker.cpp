#include "Relay.h"
#include "Haul.h"
// The locker between two raids: which guns hang in it, what the bench made of them, and which two one takes along.
void URelayProfile::Unpack(){
    // Whoever was here before a gun was built gets one of it. The two with the green light are at once in their hands, a later one hangs on their back.
    const int32 Known=Rack.Num();const bool New=!Known;if(Known<Arsenal::Count)Rack.SetNumZeroed(Arsenal::Count);
    for(int32 i=Known;i<Arsenal::Count;i++)Rack[i]=Smith::Lent(i)?0:1;
    if(!New&&Known<Arsenal::Count){if(Known<=Arsenal::Box)GunOne=Arsenal::Box;GunTwo=Known<=Arsenal::Hammer?Arsenal::Hammer:Arsenal::Count-1;}
    if(Smithed.Num()<Arsenal::Count)Smithed.SetNumZeroed(Arsenal::Count);
    for(int32 i=0;i<Arsenal::Count;i++){Rack[i]=FMath::Clamp(Rack[i],0,99);if((Smithed[i]&15)!=i)Smithed[i]=(Smithed[i]&~15)|i;}
    if(!Luck)NextDay();if(!Raid)Settle();
}
bool URelayProfile::Has(int32 Gun) const{return Smith::Lent(Gun)||(Rack.IsValidIndex(Gun)&&Rack[Gun]>0);}
// TIMMY II and the two copper guns have learned their own way since the beginning. All others learn at the bench.
int32 URelayProfile::Level(int32 Gun) const{return FMath::Clamp(Gun==3?TimmyRank:Gun==5?RushLevel:Gun==6?OxideLevel:Smithed.IsValidIndex(Gun)?Smithed[Gun]>>4&3:0,0,3);}
int32 URelayProfile::Build(int32 Gun) const{
    const int32 C=Smithed.IsValidIndex(Gun)?Smithed[Gun]:Gun;
    return Smith::FBuild::Of((C&~63)|Gun|Level(Gun)<<4).Code();
}
void URelayProfile::Loses(int32 Gun){
    if(!Rack.IsValidIndex(Gun)||!Smithed.IsValidIndex(Gun))return;
    if(!Smith::Lent(Gun))Rack[Gun]=FMath::Max(0,Rack[Gun]-1);
    Smithed[Gun]&=63;                                     // the parts are gone, the knowledge is not
}
void URelayProfile::Settle(){
    auto Fine=[this](int32 G){return G>=0&&G<Arsenal::Count&&Has(G);};
    if(!Fine(GunOne))GunOne=GunTwo!=3?3:4;
    if(!Fine(GunTwo)||GunTwo==GunOne)GunTwo=GunOne!=3?3:4;
}
// ---- the bench
int32 URelayProfile::Asks(int32 Gun) const{
    const int32 L=Level(Gun);if(L>=3)return 0;
    return Gun==5||Gun==6?L+1:Gun==3?75*(L+1):Smith::Lesson(Gun,L);
}
bool URelayProfile::Fit(int32 Gun,int32 Piece){
    if(!Has(Gun)||!Smithed.IsValidIndex(Gun)||!Smith::Takes(Gun,Piece))return false;
    const int32 Place=Smith::Piece(Piece).Place;if(!Smith::Open(Level(Gun),Place))return false;
    if(Store.Num()<Haul::Count)Store.SetNumZeroed(Haul::Count);
    auto B=Smith::FBuild::Of(Build(Gun));const int32 Was=int32(B.Part[Place])-1,Id=Smith::First+Piece;
    if(Was!=Piece&&Store[Id]<=0)return false;
    if(Was>=0){Store[Smith::First+Was]++;Bank+=Haul::Worth(Smith::First+Was);}
    B.Part[Place]=0;
    if(Was!=Piece){B.Part[Place]=uint8(Piece+1);Store[Id]--;Bank=FMath::Max(0,Bank-Haul::Worth(Id));}
    Smithed[Gun]=B.Code();return true;
}
bool URelayProfile::Raise(int32 Gun){
    const int32 Cost=Asks(Gun);if(!Cost||!Smithed.IsValidIndex(Gun))return false;
    int32& Purse=Gun==5||Gun==6?Coils:Scrip;if(Purse<Cost)return false;
    Purse-=Cost;auto B=Smith::FBuild::Of(Build(Gun));B.Level=FMath::Min(3,B.Level+1);Smithed[Gun]=B.Code();
    if(Gun==3)TimmyRank=B.Level;if(Gun==5)RushLevel=B.Level;if(Gun==6)OxideLevel=B.Level;
    return true;
}
bool URelayProfile::Make(int32 Gun){
    if(!Rack.IsValidIndex(Gun)||Smith::Lent(Gun)||Rack[Gun]>=9||Scrip<Smith::Price(Gun))return false;
    Scrip-=Smith::Price(Gun);Rack[Gun]++;return true;
}
bool URelayProfile::Trade(int32 Gun){
    if(!Rack.IsValidIndex(Gun)||Smith::Lent(Gun)||Rack[Gun]<=0)return false;
    // With the last one gone, what was screwed onto it goes back into the drawer.
    if(Rack[Gun]==1){const auto B=Smith::FBuild::Of(Build(Gun));for(const uint8 k:B.Part)if(k)Fit(Gun,k-1);}
    Rack[Gun]--;Scrip+=Smith::Price(Gun)/2;Settle();return true;
}
void URelayProfile::Carry(int32 Gun,int32 Which){
    if(!Has(Gun))return;
    int32 &Mine=Which?GunTwo:GunOne,&Other=Which?GunOne:GunTwo;if(Other==Gun)Other=Mine;Mine=Gun;Settle();
}
