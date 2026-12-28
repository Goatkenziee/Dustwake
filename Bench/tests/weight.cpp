// What the gun does in one's own hands: every gun answers a shot in its own way, comes back, and never swings out of the picture. The sights stay readable.
#include "stage.h"
#include "Arsenal.h"
#include "Weight.h"
#include "GameFramework/CharacterMovementComponent.h"
using namespace Stage;
namespace {
struct FPeak{double Back=0,Up=0,Nose=0,Side=0,Roll=0,When=0,Rest=0;};
// One shot out of a quiet hand, and what became of it.
FPeak Fire(ARunner& M,int32 Rounds,double Gap,float Aim){
    FWeight W;FPeak P;double T=0,Next=0;int n=0;
    for(;T<4;T+=1/120.){
        if(n<Rounds&&T>=Next){W.Shot(M,n==0,n,Aim>.5f?.84f:1.f);n++;Next+=Gap;}
        W.Tick(M,FRotator::ZeroRotator,Aim,1/120.f);
        if(W.Tip.X>P.Nose){P.Nose=W.Tip.X;P.When=T;}P.Back=FMath::Max(P.Back,-W.At.X);P.Up=FMath::Max(P.Up,W.At.Z);P.Side=FMath::Max(P.Side,FMath::Abs(W.Tip.Y));P.Roll=FMath::Max(P.Roll,FMath::Abs(W.Tip.Z));
        if(W.At.Size()>.12||W.Tip.Size()>.25)P.Rest=T-(Rounds-1)*Gap;
    }
    return P;
}
}
TEST(weight_every_gun_kicks_its_own_way){
    Raid R(NM_Standalone);auto* P=R.Join(true);R.Run(.6);P->Pick(0);R.Run(1);auto* M=R.Man(0);for(TActorIterator<ASentry> I(R.W);I;++I)I->Destroy();std::vector<std::array<double,6>> All;
    static const TCHAR* Names[]={TEXT("CINDER"),TEXT("VESPERS"),TEXT("KNELL"),TEXT("TIMMY"),TEXT("WREN"),TEXT("RUSH"),TEXT("OXIDE"),TEXT("RIPSAW"),TEXT("TOCSIN"),TEXT("LITANY"),TEXT("PRISM"),TEXT("VIGIL"),TEXT("HARROW"),TEXT("COMPLINE")};static_assert(UE_ARRAY_COUNT(Names)==size_t(Arsenal::Count));
    for(int32 s=0;s<Arsenal::Count;s++){
        M->Act(40+s);R.Run(.6);if(M->GunId()!=s){Note+=Text("slot %d is not in the hand (%d); ",s,M->GunId());continue;}
        const auto One=Fire(*M,1,1,0),Many=Fire(*M,8,M->FireGap(),0),Aimed=Fire(*M,8,M->FireGap(),1);
        Note+=Text("\n  %-8s one: back %4.1f up %4.1f nose %5.1f side %4.1f roll %5.1f, at rest after %.2f s | eight: back %4.1f nose %5.1f roll %5.1f | aimed: back %4.1f nose %4.1f",Bench::Narrow(std::wstring(Names[s])).c_str(),One.Back,One.Up,One.Nose,One.Side,One.Roll,One.Rest,Many.Back,Many.Nose,Many.Roll,Aimed.Back*.7,Aimed.Nose*.3);
        EXPECT(One.Rest<1.05);EXPECT(Many.Back<13);EXPECT(Many.Nose<21);EXPECT(Aimed.Nose*.30<5.5);
        All.push_back({One.Back,One.Up*2,One.Nose*.6,One.Side,One.Roll*.5,One.Rest*8});
    }
    double Least=1e9;for(size_t a=0;a<All.size();a++)for(size_t b=0;b<a;b++){double D=0;for(int k=0;k<6;k++)D+=FMath::Square((All[a][k]-All[b][k])/(.4+.5*(std::fabs(All[a][k])+std::fabs(All[b][k]))));Least=FMath::Min(Least,FMath::Sqrt(D));}
    Note+=Text("\n  the two most alike are %.2f apart",Least);EXPECT(All.size()==size_t(Arsenal::Count));EXPECT(Least>.45);
}
TEST(weight_lags_and_swings_past){
    Raid R(NM_Standalone);auto* P=R.Join(true);R.Run(.5);auto* M=R.Man(0);FWeight W;
    // The eyes turn by forty degrees in a quarter of a second, and stop.
    double Behind=0,Past=0,T=0;for(;T<1.2;T+=1/120.){W.Tick(*M,T<.25?FRotator(0,40/30.,0):FRotator::ZeroRotator,0,1/120.f);Behind=FMath::Min(Behind,W.Tip.Y);if(T>.25)Past=FMath::Max(Past,W.Tip.Y);}
    Note=Text("lags %.1f degrees behind, swings %.2f past, %.3f left after a second",-Behind,Past,W.Tip.Y);EXPECT(-Behind>1.6&&-Behind<9);EXPECT(Past>.12);EXPECT(FMath::Abs(W.Tip.Y)<.1);
    // Over the sights hardly any of it is left, or nobody could aim.
    W.Still();double Aimed=0;for(T=0;T<.5;T+=1/120.){W.Tick(*M,T<.25?FRotator(0,40/30.,0):FRotator::ZeroRotator,1,1/120.f);Aimed=FMath::Max(Aimed,FMath::Abs(W.Tip.Y));}
    Note+=Text("; over the sights %.2f",Aimed*.24);EXPECT(Aimed*.24<.35);(void)P;
}
TEST(weight_goes_on_in_a_real_raid){
    // Run, stop, jump, land, shoot, change the magazine: it moves all the time, it always comes back, and it stays in the hands.
    Raid R(NM_Standalone,true);auto* P=R.Join(true);R.Run(.6);P->Pick(0);R.Run(1);auto* M=R.Man(0);for(TActorIterator<ASentry> I(R.W);I;++I)I->Destroy();R.Mode->Raw=true;M->ThirdPerson=false;M->SetActorLocation(FVector(-6300,0,96));P->SetControlRotation(FRotator(0,0,0));R.Run(.5);
    double Far=0,Tilt=0;auto Look=[&](double S){for(double T=0;T<S;T+=1/30.){R.Run(1/30.);Far=FMath::Max(Far,M->Swings->At.Size());Tilt=FMath::Max(Tilt,M->Swings->Tip.Size());}};
    R.Press(P,EKeys::W);Look(1);R.Press(P,EKeys::LeftShift);Look(1.2);R.Press(P,EKeys::SpaceBar);Look(.1);R.Release(P,EKeys::SpaceBar);Look(.8);R.Release(P,EKeys::LeftShift);R.Release(P,EKeys::W);const double Ran=Far;Look(.5);
    Far=Tilt=0;R.Press(P,EKeys::LeftMouseButton);Look(1);R.Release(P,EKeys::LeftMouseButton);const double Shot=Tilt;Look(.6);Tilt=0;R.Press(P,EKeys::R);Look(.1);R.Release(P,EKeys::R);Look(2.2);const double Loaded=Tilt;Look(1.5);
    Note=Text("running %.1f cm, shooting %.1f degrees, magazine %.1f degrees, at rest %.2f cm %.2f degrees",Ran,Shot,Loaded,M->Swings->At.Size(),M->Swings->Tip.Size());
    EXPECT(Ran>.4&&Ran<9);EXPECT(Shot>1.5);EXPECT(Loaded>1);EXPECT(M->Swings->At.Size()<.12);EXPECT(M->Swings->Tip.Size()<.25);
}
