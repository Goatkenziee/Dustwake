// The two that burn green and are worked like machines: VIGIL, whose left hand pulls a signal box lever after every round, and HARROW, which steadies while it
// speaks and boils over when it speaks too long. The numbers here are written down by hand, not read from the game's own tables.
#include "stage.h"
#include "Raid.h"
#include "Arsenal.h"
#include "Carry.h"
#include "Rounds.h"
#include "Walk.h"
#include "Works.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
using namespace Stage;
namespace {
struct Box{ // the great hall, alone, with fifty metres in front
    Raid R{NM_ListenServer,true,TEXT("?Bots=0")};ARelayPilot* P=nullptr;ARunner* M=nullptr;
    explicit Box(const FKey& Key){
        P=R.Join(true);R.Run(.6);Stage::Paths(UWalkMap::Of(R.Mode));P->Pick(0);R.Run(.5);M=R.Man(0);
        for(auto* S:R.Find<ASentry>())S->Destroy();for(auto* C:R.Find<ABoxCache>())C->Destroy();M->ThirdPerson=false;R.Press(P,Key);R.Run(.1);R.Release(P,Key);Back();R.Run(1.4);
    }
    void Back(){M->SetActorLocation(FVector(3300,0,96));M->GetCharacterMovement()->Velocity=FVector::ZeroVector;P->SetControlRotation(FRotator(0,0,0));M->Stamina=100;M->Invulnerable=0;M->TimeLeft=900;}
    void Turn(double D){R.Run(D-1e-5,D);}
    double Cone() const{return FMath::RadiansToDegrees(M->Spread());}
};
}
// It is a rifle for one round at a time. Between two of them the hand goes down and up once, and the lamp says when it may go on.
TEST(signal_vigil_works_the_lever){
    Box B(EKeys::Equals);auto* M=B.M;auto& W=*M->Works;EXPECT(M->GunId()==11);EXPECT(M->Magazine==8);EXPECT(W.Has(11));EXPECT(W.Clear>.9f);
    const FVector Held=Carry::OnFore(11).Wrist().GetLocation();std::vector<double> Left;double T=0,Deep=0,Low=0,Dark=1,Lit=-1,Bolt=0;int Had=8;
    // The finger does nothing but pull.
    for(;T<6&&Left.size()<8;T+=1/120.){
        if(int(T*120)%8==0)B.R.Press(B.P,EKeys::LeftMouseButton);if(int(T*120)%8==4)B.R.Release(B.P,EKeys::LeftMouseButton);B.Turn(1/120.);B.M->Stamina=100;
        if(M->Magazine<Had){Left.push_back(T);Had=M->Magazine;}
        if(Left.size()==1){
            const double Now=T-Left[0];Deep=FMath::Max(Deep,W.Levered(*M));Bolt=FMath::Max(Bolt,W.Slide(*M));Low=FMath::Max(Low,Held.Z-W.Pulled(*M,Carry::OnFore(11).Wrist()).GetLocation().Z);
            if(Now>.12&&Now<.35)Dark=FMath::Min(Dark,double(W.Clear));if(Now>.35&&Lit<0&&W.Clear>.9f)Lit=Now;if(Now>.40)EXPECT(W.Levered(*M)<.001);
        }
    }
    double Least=9,Most=0;for(size_t i=1;i<Left.size();i++){Least=FMath::Min(Least,Left[i]-Left[i-1]);Most=FMath::Max(Most,Left[i]-Left[i-1]);}
    Note=Text("%d rounds, %.3f to %.3f s apart; the hand goes %.1f cm down, the bolt %.1f cm back; the lamp is dark at %.2f and green again after %.2f s",int(Left.size()),Least,Most,Low,Bolt,Dark,Lit);
    EXPECT(Left.size()==8);EXPECT(Least>.645);EXPECT(Most<.72);EXPECT(Deep>.99);EXPECT(Low>10);EXPECT(Low<16);EXPECT(Bolt>5.5);EXPECT(Dark<.06);EXPECT(Lit>.38&&Lit<.60);
}
// A fresh magazine takes 2.7 seconds, and the last thing the left hand does is the lever.
TEST(signal_vigil_loads_with_the_lever){
    Box B(EKeys::Equals);auto* M=B.M;M->Magazine=0;B.Turn(1/60.);B.R.Press(B.P,EKeys::R);double T=0,From=-1,To=-1,Done=-1,Green=-1;
    for(;T<4&&(Done<0||Green<0);T+=1/60.){B.Turn(1/60.);if(T>.1)B.R.Release(B.P,EKeys::R);const double L=M->Works->Levered(*M);if(L>.02&&From<0)From=T;if(L>.02)To=T;if(M->Magazine==8&&Done<0)Done=T;if(Done>0||M->Reload>0){if(M->Works->Clear>.9f&&Green<0&&T>.5)Green=T;}}
    Note=Text("lever from %.2f to %.2f s, eight rounds after %.2f s, green after %.2f s",From,To,Done,Green);
    EXPECT(From>1.7&&From<2.0);EXPECT(To<2.35);EXPECT_NEAR(Done,2.7,.08);EXPECT(Green>2.2&&Green<3.1);
}
// The flywheel holds it. The first rounds go wide, after a second and a half it is a different gun, and somebody who crouches has it on a rail.
TEST(signal_harrow_steadies_while_it_speaks){
    Box B(EKeys::BackSpace);auto* M=B.M;EXPECT(M->GunId()==12);EXPECT(M->Magazine==60);const double Cold=B.Cone();B.R.Press(B.P,EKeys::LeftMouseButton);double Warm=0;for(double T=0;T<1.9;T+=1/60.){B.Turn(1/60.);Warm=B.Cone();}
    B.R.Release(B.P,EKeys::LeftMouseButton);B.R.Run(1.2);const double Again=B.Cone();B.R.Run(1.8);const double Cool=B.Cone();
    M->Boil=0;M->Magazine=60;B.R.Press(B.P,EKeys::LeftControl);B.R.Run(.5);const double Low=B.Cone();B.R.Press(B.P,EKeys::LeftMouseButton);for(double T=0;T<1.9;T+=1/60.)B.Turn(1/60.);const double Best=B.Cone();
    Note=Text("cone from the hip: %.2f before the first round, %.2f after two seconds, %.2f after 1.2 s of quiet, %.2f after three; crouched %.2f and %.2f",Cold,Warm,Again,Cool,Low,Best);
    EXPECT_NEAR(Cold,4.7,.1);EXPECT(Warm<1.7);EXPECT(Again>2.5&&Again<4.);EXPECT(Cool>4.6);EXPECT(Low<2.3);EXPECT(Best<.8);
}
// Five glasses. After 46 rounds without a pause all of them are full: it opens its flaps and screams, and nobody can make it go on before the steam is out.
TEST(signal_harrow_boils_over){
    Box B(EKeys::BackSpace);auto* M=B.M;std::vector<double> Left;int Had=60;double T=0,Cry=-1,Quiet=-1,Hot=0;B.R.Press(B.P,EKeys::LeftMouseButton);
    for(;T<12&&M->Magazine>0;T+=1/60.){B.Turn(1/60.);if(M->Magazine<Had){Left.push_back(T);Had=M->Magazine;}Hot=FMath::Max(Hot,double(M->Works->Heat));if(M->Shriek>0&&Cry<0)Cry=T;if(Cry>0&&Quiet<0&&M->Shriek<=0)Quiet=T;}
    B.R.Release(B.P,EKeys::LeftMouseButton);double Gap=0;int Until=0;for(size_t i=1;i<Left.size();i++)if(Left[i]-Left[i-1]>Gap){Gap=Left[i]-Left[i-1];Until=int(i);}
    Note=Text("%d rounds, then it boils for %.2f s, then the last %d; %.3f s a round",Until,Quiet-Cry,int(Left.size())-Until,(Left[Until-1]-Left[0])/FMath::Max(1,Until-1));
    EXPECT(Until==46);EXPECT(Left.size()==60);EXPECT_NEAR(Quiet-Cry,1.75,.06);EXPECT(Gap>1.7&&Gap<2.0);EXPECT_NEAR((Left[45]-Left[0])/45,.112,.002);EXPECT(Hot>.98);
}
// Whoever lets it breathe can empty the whole belt.
TEST(signal_harrow_with_pauses_never_boils){
    Box B(EKeys::BackSpace);auto* M=B.M;double Most=0;for(int k=0;k<8&&M->Magazine>0;k++){B.R.Press(B.P,EKeys::LeftMouseButton);for(double T=0;T<1.1&&M->Magazine>0;T+=1/60.){B.Turn(1/60.);Most=FMath::Max(Most,double(M->Boil));EXPECT(M->Shriek<=0);}B.R.Release(B.P,EKeys::LeftMouseButton);B.R.Run(.9,1/60.);}
    Note=Text("the belt is empty, the boiler never fuller than %.0f percent",Most*100);EXPECT(M->Magazine==0||M->Reload>0);EXPECT(Most<.95);
}
// Whoever played before they were built finds one of each: the older one over the shoulder, the newer one on the back.
TEST(signal_old_lockers_get_both){
    Raid R(NM_Standalone,true,TEXT("?Bots=0?Guns=0"));auto* P=R.Join(true);R.Run(.6);auto* L=P->Profile.Get();L->Rack.SetNum(11);L->Smithed.SetNum(11);L->GunOne=7;L->GunTwo=10;L->Unpack();
    EXPECT(L->Has(11));EXPECT(L->Has(12));EXPECT(L->GunOne==11);EXPECT(L->GunTwo==12);P->Pick(0);R.Run(1.);auto* M=R.Man(0);EXPECT(M->GunId()==11);EXPECT(M->Magazine==8);
    R.Press(P,EKeys::Two);R.Run(.1);R.Release(P,EKeys::Two);R.Run(.6);EXPECT(M->GunId()==12);EXPECT(M->Magazine==60);
    // Whoever has both of them already finds the next new one on the back, and what they liked over the shoulder stays there.
    auto* K=NewObject<URelayProfile>();K->Unpack();K->Rack.SetNum(13);K->Smithed.SetNum(13);K->GunOne=8;K->GunTwo=12;K->Unpack();EXPECT(K->GunOne==8);EXPECT(K->GunTwo==Arsenal::Count-1);EXPECT(K->Has(Arsenal::Felt));
    // And whoever begins today gets the same two.
    auto* N=NewObject<URelayProfile>();N->Unpack();EXPECT(N->GunOne==11);EXPECT(N->GunTwo==12);
}
