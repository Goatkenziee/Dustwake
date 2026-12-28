// The bench between two raids, and the shooting range.
#include "stage.h"
#include "Arsenal.h"
#include "Smith.h"
#include "Haul.h"
#include "Raid.h"
#include "Walk.h"
#include "Rounds.h"
#include "GameFramework/CharacterMovementComponent.h"
using namespace Stage;
namespace {
int32 Sum(const URelayProfile& P){int32 n=0;for(int i=0;i<P.Store.Num();i++)n+=Haul::Worth(uint8(i))*P.Store[i];return n;}
// How often a piece exists: in the drawer and screwed onto the guns.
int32 Pieces(const URelayProfile& P,int32 Piece){int32 n=P.Store.IsValidIndex(Smith::First+Piece)?P.Store[Smith::First+Piece]:0;for(int32 g=0;g<Arsenal::Count;g++)for(const uint8 k:Smith::FBuild::Of(P.Build(g)).Part)n+=k==Piece+1;return n;}
}
// Two thousand random clicks at the bench. Nothing may come from nowhere and nothing may vanish: every piece is counted, every coin too.
TEST(armoury_nothing_lost_nothing_doubled){
    auto* P=NewObject<URelayProfile>();P->Scrip=4000;P->Coils=20;P->Store.Init(0,Haul::Count);for(int i=0;i<Smith::Pieces;i++)P->Store[Smith::First+i]=1+i%2;P->Bank=Sum(*P);P->Unpack();
    int32 Was[Smith::Pieces];for(int i=0;i<Smith::Pieces;i++)Was[i]=Pieces(*P,i);
    FMath::RandInit(5);int Fits=0,Raises=0,Makes=0,Trades=0,Refused=0;
    for(int n=0;n<2000;n++){
        const int32 G=FMath::RandRange(0,Arsenal::Count-1),Money=P->Scrip,Coil=P->Coils,Rack=P->Rack[G],Level=P->Level(G);bool Did=false;
        switch(FMath::RandRange(0,5)){
            case 0:case 1:Did=P->Fit(G,FMath::RandRange(0,Smith::Pieces-1));Fits+=Did;EXPECT(P->Scrip==Money);break;
            case 2:{const int32 Cost=P->Asks(G);Did=P->Raise(G);Raises+=Did;if(Did){EXPECT(P->Level(G)==Level+1);EXPECT(G==5||G==6?P->Coils==Coil-Cost:P->Scrip==Money-Cost);}else{EXPECT(P->Scrip==Money);EXPECT(P->Coils==Coil);}break;}
            case 3:Did=P->Make(G);Makes+=Did;EXPECT(P->Scrip==Money-(Did?Smith::Price(G):0));EXPECT(P->Rack[G]==Rack+Did);break;
            case 4:Did=P->Trade(G);Trades+=Did;EXPECT(P->Scrip==Money+(Did?Smith::Price(G)/2:0));EXPECT(P->Rack[G]==Rack-Did);break;
            default:P->Carry(G,FMath::RandRange(0,1));Did=true;
        }
        Refused+=!Did;EXPECT(P->Scrip>=0);EXPECT(P->Coils>=0);EXPECT(P->Bank==Sum(*P));EXPECT(P->GunOne!=P->GunTwo);EXPECT(P->Has(P->GunOne));EXPECT(P->Has(P->GunTwo));
        for(int i=0;i<Smith::Pieces;i++)EXPECT(Pieces(*P,i)==Was[i]);
        for(int32 g=0;g<Arsenal::Count;g++){const auto B=Smith::FBuild::Of(P->Build(g));EXPECT(B.Gun==g);for(int k=0;k<Smith::Places;k++)if(B.Part[k]){EXPECT(Smith::Takes(g,B.Part[k]-1));EXPECT(Smith::Open(B.Level,k));EXPECT(P->Has(g));}}
        if(n==1000){P->Scrip+=4000;P->Coils+=10;}
    }
    // The guns one is lent can be neither sold nor lost.
    EXPECT(!P->Trade(3));EXPECT(!P->Make(4));P->Loses(3);EXPECT(P->Has(3));
    Note=Text("%d pieces moved, %d lessons, %d built, %d sold, %d refused",Fits,Raises,Makes,Trades,Refused);EXPECT(Fits>50);EXPECT(Raises>8);EXPECT(Makes>5);EXPECT(Trades>5);
}
// The figures on the page are the ones the gun has: measured in the hand and not only read.
TEST(armoury_figures_are_true){
    for(int g=0;g<Arsenal::Count;g++){
        const auto Read=Smith::Read(Smith::FBuild::Of(g));std::printf("%-9s",TCHAR_TO_UTF8(Arsenal::Name(g)));
        for(int i=0;i<Smith::Bars;i++){std::printf(" %s %s",TCHAR_TO_UTF8(Smith::BarName(i)),TCHAR_TO_UTF8(*Smith::Figure(i,Read.Figure[i])));EXPECT(Read.Of[i]>=0&&Read.Of[i]<=1);}std::printf("\n");
        EXPECT_NEAR(Read.Figure[Smith::Reach]*100,g==Arsenal::Lamp?10000:Arsenal::Fall(g).Near,1);       // of the PRISM the page names the line
    }
}
static void Open_(bool Hospital,std::string& Note){
    Raid R(NM_Standalone,Hospital,TEXT("?Bots=1"));auto* P=R.Join(true);R.Run(.6);Stage::Paths(UWalkMap::Of(R.Mode));
    auto* Pr=P->Profile.Get();Pr->Unpack();const int32 Scrip=Pr->Scrip,Bank=Pr->Bank;const auto Rack=Pr->Rack;P->Looked=8;P->Page(11);R.Run(.3);P->Pick(221);R.Run(1.);
    auto* M=R.Man(0);EXPECT(M&&M->Active);if(!M||!M->Active)return;EXPECT(M->Practises());EXPECT(P->Screen==0);EXPECT(M->GunId()==8);const int Marks=R.Mode->Marks.Num();EXPECT(Marks>=6);int Walk=0;for(auto& K:R.Mode->Marks)Walk+=!K.From.Equals(K.To);EXPECT(Walk==1);
    int Men=0;for(auto* S:R.Find<ASentry>())Men+=S->Dummy&&S->Hull>0;EXPECT(Men==R.Mode->Marks.Num());int Others=0;for(auto* N:R.Find<ARunner>())Others+=N!=M&&N->Active;EXPECT(Others==0);
    // Nobody shoots back, and nobody goes away.
    const float Hp=M->Hp;std::vector<FVector> At;for(auto& K:R.Mode->Marks)At.push_back(K.Man.IsValid()?K.Man->Feet():FVector::ZeroVector);R.Run(4.);EXPECT(M->Hp==Hp);
    for(int i=0;i<R.Mode->Marks.Num();i++){auto& K=R.Mode->Marks[i];if(K.From.Equals(K.To)&&K.Man.IsValid())EXPECT(FVector::Dist2D(K.Man->Feet(),At[size_t(i)])<30);}
    // Shoot the first one: it falls, is counted and stands up again.
    M->ThirdPerson=false;auto* T=R.Mode->Marks[0].Man.Get();if(!T){EXPECT(T);return;}R.Press(P,EKeys::RightMouseButton);R.Run(.8);
    for(int i=0;i<40&&T->Hull>0;i++){
        const auto S=Flesh::Of(*T);const FVector Chest=T->Feet()+FRotator(0,T->GetActorRotation().Yaw,0).RotateVector(FMath::Lerp(S.Hips,S.Neck,.55));const FRotator Want=(Chest-M->ViewOrigin()).Rotation(),Now=M->HeldAim(),Is=P->GetControlRotation();
        P->SetControlRotation(FRotator(Is.Pitch+FRotator::NormalizeAxis(Want.Pitch-Now.Pitch),Is.Yaw+FRotator::NormalizeAxis(Want.Yaw-Now.Yaw),0));R.Press(P,EKeys::LeftMouseButton);R.Run(.05);R.Release(P,EKeys::LeftMouseButton);R.Run(.15);
    }
    EXPECT(T->Hull<=0);EXPECT(M->Drill.Down);EXPECT(M->Drill.Hits>=1);const float Dealt=M->Drill.Dealt;EXPECT(Dealt>=75);const int Hits=M->Drill.Hits;R.Run(3.4);EXPECT(R.Mode->Marks[0].Man.IsValid()&&R.Mode->Marks[0].Man->Hull>0);
    // Rounds without end: the pocket is never empty.
    EXPECT(M->Reserve>=M->MagSize());
    // Leaving costs nothing, brings nothing, and leads back to the bench.
    P->Pick(6);R.Run(1.);EXPECT(!M->Active);EXPECT(P->Screen==11);EXPECT(Pr->Scrip==Scrip);EXPECT(Pr->Bank==Bank);EXPECT(Pr->Rack==Rack);
    // And the next raid is a real one again.
    P->Page(1);R.Run(.4);P->Pick(0);R.Run(1.5);M=R.Man(0);EXPECT(M&&M->Active);EXPECT(M&&!M->Practises());int Dummies=0,Guards=0;for(auto* S:R.Find<ASentry>()){Dummies+=S->Dummy;Guards++;}EXPECT(Dummies==0);EXPECT(Guards>3);
    Note=Text("%d marks stand, %d of them walks up and down, one down after %d hits and %.0f damage; afterwards %d guards in the next raid",Men,Walk,Hits,Dealt,Guards);
}
TEST(armoury_range_hospital){Open_(true,Note);}
TEST(armoury_range_street){Open_(false,Note);}
