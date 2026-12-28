// Does a round go where one points? Standing, on the walk, on the run, in the air and in a slide, for every gun, through the keys a person presses.
#include "stage.h"
#include "Raid.h"
#include "Arsenal.h"
#include "Rounds.h"
#include "Walk.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
using namespace Stage;
namespace {
const FKey Keys[14]={EKeys::Four,EKeys::Two,EKeys::Three,EKeys::One,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine,EKeys::Zero,EKeys::Hyphen,EKeys::Equals,EKeys::BackSpace,EKeys::Backslash};
const char* Names[14]={"CINDER","VESPERS","KNELL","TIMMY II","WREN","RUSH-9","OXIDE","RIPSAW-9","TOCSIN","LITANY","PRISM","VIGIL","HARROW","COMPLINE"};
struct Lane{ // the great hall, alone, with fifty metres in front
    Raid R{NM_ListenServer,true,TEXT("?Bots=0")};ARelayPilot* P=nullptr;ARunner* M=nullptr;ARunner* Other=nullptr;
    explicit Lane(int Gun=3,bool Second=false){
        P=R.Join(true);if(Second)R.Join(false);R.Run(.6);Stage::Paths(UWalkMap::Of(R.Mode));P->Pick(0);R.Run(.5);M=R.Man(0);if(Second){Other=R.Man(1);Other->Enter(0,0,0,2,0,false);R.Run(.3);}
        for(auto* S:R.Find<ASentry>())S->Destroy();for(auto* C:R.Find<ABoxCache>())C->Destroy();M->ThirdPerson=false;R.Press(P,Keys[Gun]);R.Run(.1);R.Release(P,Keys[Gun]);Back();R.Run(1.4);
    }
    void Back(double X=3300){M->SetActorLocation(FVector(X,0,96));M->GetCharacterMovement()->Velocity=FVector::ZeroVector;P->SetControlRotation(FRotator(0,0,0));M->Stamina=100;M->Invulnerable=0;}
    void Full(){M->Magazine=M->MagSize();M->Reserve=200;}
};
// One tick; every round that left in it, as degrees off the middle of the screen, and the cone the crosshair showed.
struct FSeen{double Off,Cone;};
void Watch(Lane& L,double Step,std::vector<FSeen>& Out){
    const int Had=L.M->Flight?L.M->Flight->Shots:0;const FVector Aim=L.M->HeldAim().Vector();const double Cone=FMath::RadiansToDegrees(L.M->Spread());
    L.R.Run(Step-1e-5,Step);
    if(L.M->Flight&&L.M->Flight->Shots>Had)Out.push_back({FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(double(L.M->Flight->Newest|Aim),-1.,1.))),Cone});
}
}
// The first round of somebody who stands and looks over the sights lands where the dot is.
TEST(aim_first_round_goes_where_the_dot_is){
    std::string All;
    for(int g=0;g<Arsenal::Count;g++){
        if(g==Arsenal::Lamp||Arsenal::Settles(g))continue;       // the first is measured in prism.cpp; the HARROW only holds still once its flywheel runs, that is in signal.cpp
        Lane L(g);L.R.Press(L.P,EKeys::RightMouseButton);L.R.Run(.9);double Worst=0;
        for(int i=0;i<6;i++){L.Full();L.R.Run(1.6);std::vector<FSeen> S;L.R.Press(L.P,EKeys::LeftMouseButton);for(int k=0;k<4&&S.empty();k++)Watch(L,1/60.,S);L.R.Release(L.P,EKeys::LeftMouseButton);EXPECT(!S.empty());if(!S.empty())Worst=FMath::Max(Worst,S[0].Off);}
        All+=Text("%s %.2f ",Names[g],Worst);EXPECT(Worst<.13);                                     // 11 cm at fifty metres
    }
    Note="degrees off, the worst of six: "+All;
}
// However one moves, nothing ever lands outside the lines of the crosshair, and the lines tell the truth about how much worse it gets.
static void Moving(int g,std::string& Note){
    const char* Ways[]={"stand","walk","crouch","jump","slide","aim","aim walk","aim jump","aim slide"};double Mean[9]={},Wide[9]={};
    for(int w=0;w<9;w++){
        Lane L(g);std::vector<FSeen> S;const bool Eye=w>=5;
        for(int Go=0;Go<8&&S.size()<40;Go++){
            L.Back(3000);L.Full();if(Eye&&w!=8)L.R.Press(L.P,EKeys::RightMouseButton);
            if(w==1||w==6)L.R.Press(L.P,EKeys::W);if(w==2)L.R.Press(L.P,EKeys::C);
            if(w==4||w==8){L.R.Press(L.P,EKeys::W);L.R.Press(L.P,EKeys::LeftShift);}
            L.R.Run(.8);
            if(w==3||w==7){L.R.Press(L.P,EKeys::SpaceBar);L.R.Run(.12);}
            if(w==4||w==8){L.R.Press(L.P,EKeys::C);L.R.Run(.08);if(Eye)L.R.Press(L.P,EKeys::RightMouseButton);L.R.Run(.12);}
            L.R.Press(L.P,EKeys::LeftMouseButton);for(double t=0;t<(w==3||w==7?.6:w==4||w==8?.45:1.2);t+=1/60.){const bool In=w==3||w==7?L.M->GetCharacterMovement()->IsFalling():w==4||w==8?L.M->Skid>0:true;std::vector<FSeen> One;Watch(L,1/60.,One);if(In)S.insert(S.end(),One.begin(),One.end());}
            for(const FKey& K:{EKeys::LeftMouseButton,EKeys::RightMouseButton,EKeys::W,EKeys::LeftShift,EKeys::C,EKeys::SpaceBar})L.R.Release(L.P,K);L.R.Run(1.3);
        }
        EXPECT(S.size()>=4);double Sum=0,Over=0,Cones=0;for(const auto& s:S){Sum+=s.Off;Cones+=s.Cone;if(s.Off>s.Cone+.35)Over++;}           // a third of a degree: the kick of that very picture
        Mean[w]=S.empty()?0:Sum/double(S.size());Wide[w]=S.empty()?0:Cones/double(S.size());EXPECT(Over==0);if(!Eye&&g!=1)EXPECT(Mean[w]>Wide[w]*.3);   // the VESPERS throws a pattern: its middle has no luck
        Note+=Text("%s %.2f of %.2f (%d) ",Ways[w],Mean[w],Wide[w],int(S.size()));
    }
    // The order is asked of the cones: the mean of two dozen rounds is luck, the lines of the crosshair are not.
    if(g!=1){EXPECT(Mean[5]<Mean[0]*.5);EXPECT(Wide[1]>Wide[0]);EXPECT(Wide[3]>Wide[1]);EXPECT(Wide[6]>Wide[5]);EXPECT(Wide[7]>Wide[6]);}
}
TEST(aim_moving_cinder){Moving(0,Note);}
TEST(aim_moving_vespers){Moving(1,Note);}
TEST(aim_moving_timmy){Moving(3,Note);}
TEST(aim_moving_rush){Moving(5,Note);}
TEST(aim_moving_oxide){Moving(6,Note);}
TEST(aim_moving_shrike){Moving(7,Note);}
TEST(aim_moving_tocsin){Moving(8,Note);}
// Out of a run the gun comes up first. A single short press is enough, nothing is fired sideways, and it runs on afterwards.
TEST(aim_out_of_a_run){
    std::string All;
    for(int g:{2,3,5}){
        Lane L(g);L.Full();L.R.Press(L.P,EKeys::W);L.R.Press(L.P,EKeys::LeftShift);L.R.Run(1.2,1/60.);EXPECT(L.M->FastRun);EXPECT(L.M->RunBlend>.8);
        const int Mag=L.M->Magazine;L.R.Press(L.P,EKeys::LeftMouseButton);double t=0;bool Bad=false;
        for(;t<1&&L.M->Magazine==Mag;t+=1/60.){L.R.Run(1/60.-1e-5,1/60.);if(t>.05)L.R.Release(L.P,EKeys::LeftMouseButton);if(L.M->Magazine<Mag&&L.M->RunBlend>.2)Bad=true;}
        EXPECT(!Bad);EXPECT(t>.06);EXPECT(t<.32);EXPECT(L.M->Magazine<Mag);L.R.Run(.9,1/60.);EXPECT(L.M->FastRun);All+=Text("%s %.0f ms ",Names[g],t*1000);
    }
    Note="from the run to the first round: "+All;
}
// It climbs, a hand can hold it down, and what the hand took back does not come a second time.
TEST(aim_climb){
    std::string All;
    for(int g:{0,3,4,5,6,7,8}){
        Lane L(g);L.Full();L.R.Press(L.P,EKeys::RightMouseButton);L.R.Run(.8,1/60.);L.R.Press(L.P,EKeys::LeftMouseButton);double Top=0;
        for(double t=0;t<1.2;t+=1/60.){L.R.Run(1/60.-1e-5,1/60.);Top=FMath::Max(Top,double(L.M->HeldAim().Pitch));}
        L.R.Release(L.P,EKeys::LeftMouseButton);L.R.Run(1.6,1/60.);const double After=L.M->HeldAim().Pitch;All+=Text("%s %.1f, then %.2f; ",Names[g],Top,After);
        EXPECT(Top>(g==0||g>=5?1.:3.));EXPECT(Top<11);EXPECT(FMath::Abs(After)<.2);
    }
    // Pulled down as fast as it climbs: the view stays, and it does not sink afterwards.
    Lane L(3);L.Full();L.R.Press(L.P,EKeys::RightMouseButton);L.R.Run(.8,1/60.);L.R.Press(L.P,EKeys::LeftMouseButton);double Far=0;
    for(double t=0;t<1.2;t+=1/60.){float X=0,Up=-FMath::Min(1.f,L.M->Rise);L.M->Counter(X,Up);EXPECT_NEAR(Up,0,1e-4);L.R.Run(1/60.-1e-5,1/60.);Far=FMath::Max(Far,double(L.M->HeldAim().Pitch));}
    L.R.Release(L.P,EKeys::LeftMouseButton);L.R.Run(1.2,1/60.);EXPECT(Far<1.2);EXPECT(L.M->HeldAim().Pitch>-.4);
    Note=All+Text("held down: %.2f at most, %.2f at the end",Far,double(L.M->HeldAim().Pitch));
}
// A round takes its time. Whoever shoots without a picture (the computer couriers) has to lead somebody who crosses fast, and can be outrun. A person is judged by the picture they saw.
// And what flies past close by is no hit.
TEST(aim_lead_and_near_misses){
    Lane L(3,true);auto* N=L.Other;N->SetActorLocation(FVector(3300+4000,0,96));N->SetActorRotation(FRotator(0,180,0));L.R.Run(.4);
    auto Shoot=[&](double Lead,double Speed,double Aside,double Up,bool Picture=false,float Power=13){
        N->Hp=100;N->Buffer=22;N->Fading=0;N->Invulnerable=0;N->SetActorLocation(FVector(7300,-300,96));N->GetCharacterMovement()->Velocity=FVector(0,Speed,0);L.M->WrenHeat=0;L.M->Rise=0;L.Full();L.M->WeaponReady=0;L.M->NextWren=0;
        if(Picture)L.R.Run(1/60.-1e-5,1/60.);                                  // so that there is a picture of where they are now
        const FVector To=N->GetActorLocation()+FVector(0,Aside,Up)+FVector(0,Speed*Lead,0);L.M->Aiming=true;L.M->AimEase=1;L.M->Zoom=true;L.P->SetControlRotation((To-L.M->ViewOrigin()).Rotation());
        if(!L.M->Flight)L.M->Flight=MakeShared<FFlight>();L.M->Flight->Air.Reset();L.M->Flight->Fire(*L.M,L.M->ViewOrigin(),(To-L.M->ViewOrigin()).GetSafeNormal(),Power,Picture?L.R.W->Time_:-1,0,0);
        const int Had=N->Hp+N->Buffer;for(double t=0;t<.3;t+=1/60.){N->GetCharacterMovement()->Velocity=FVector(0,Speed,0);L.R.Run(1/60.-1e-5,1/60.);}return Had-N->Hp-N->Buffer;
    };
    const double Flight=4000/64000.;
    EXPECT(Shoot(0,0,0,20)>0);EXPECT(Shoot(0,1000,0,20)==0);EXPECT(Shoot(Flight,1000,0,20)>0);                                // standing, hauled across on a chain and not led, the same and led
    EXPECT(Shoot(0,1000,0,20,true)>0);EXPECT(Shoot(Flight,1000,0,20,true)==0);                                                // by the picture: on the body is a hit, ahead of it is none
    EXPECT(Shoot(0,0,33,-40)==0);EXPECT(Shoot(0,0,24,72)==0);const int Head=Shoot(0,0,0,74,false,130),Body=Shoot(0,0,0,20,false,130),Shin=Shoot(0,0,12,-60,false,130);EXPECT(Head>Body);EXPECT(Body>Shin);EXPECT(Shin>0);
    Note=Text("head %d, trunk %d, shin %d",Head,Body,Shin);
}
// What that means against somebody who stands there: of a hundred rounds so many hit. A table to look at.
static double Rate(int g,double Gap,bool Aim,double Walk,bool Low){
    const auto& H=Arsenal::Handle(g);int Hit=0;const double Half=FMath::DegreesToRadians((Aim?H.Sight+H.Sway*Walk*1.6:H.Hip+H.Step*Walk+H.Most*.25)*(Low?.72:1.));
    const auto Body=Flesh::Book(180,0);const FVector Eye(0,0,159),To(Gap,0,125);const FVector Way=(To-Eye).GetSafeNormal();FVector A,B;Way.FindBestAxisVectors(A,B);
    for(int i=0;i<4000;i++){const double T=FMath::FRand()*2*PI,O=FMath::Tan(Half)*FMath::Pow(FMath::FRand(),.75f);double At=0;Hit+=Flesh::Meets(Body,FVector(Gap,0,0),180,Eye,(Way+A*(O*FMath::Cos(T))+B*(O*FMath::Sin(T))).GetSafeNormal(),.0011*Gap,At)!=Flesh::Miss;}
    return Hit/40.;
}
TEST(aim_table){
    std::printf("            hip 6 m  12 m  25 m | hip walking 6  12  25 | aimed 25 m  50 m | aimed walking 25  50\n");
    for(int g=0;g<Arsenal::Count;g++){
        if(g==1||g==9||g==Arsenal::Lamp||g==Arsenal::Hammer)continue;std::printf("  %-9s",Names[g]);for(double W:{0.,1.}){for(double D:{600.,1200.,2500.})std::printf(" %5.0f",Rate(g,D,false,W,false));std::printf(" |");}for(double W:{0.,1.}){for(double D:{2500.,5000.})std::printf(" %5.0f",Rate(g,D,true,W,false));std::printf(" |");}std::printf("\n");
        EXPECT(Rate(g,2500,true,0,false)>99);EXPECT(Rate(g,5000,true,0,false)>95);EXPECT(Rate(g,2500,true,1,false)>70);
    }
    Note="see the table";
}
