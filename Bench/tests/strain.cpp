// Breath, weight, falls and noise: every line of Strain.h, measured on somebody who presses the keys.
#include "stage.h"
#include "Raid.h"
#include "Walk.h"
#include "Flow.h"
#include "Strain.h"
#include "Haul.h"
#include "Earshot.h"
#include "Palette.h"
#include "Rounds.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
using namespace Stage;
namespace {
struct Hall{
    Raid R{NM_ListenServer,true,TEXT("?Bots=0")};ARelayPilot* P=nullptr;ARunner* M=nullptr;
    explicit Hall(int Coat=0){
        P=R.Join(true);R.Run(.6);Stage::Paths(UWalkMap::Of(R.Mode));P->Profile->Armor=Coat;P->Pick(0);R.Run(.5);M=R.Man(0);
        for(auto* S:R.Find<ASentry>())S->Destroy();for(auto* C:R.Find<ABoxCache>())C->Destroy();M->ThirdPerson=false;Put(3000,0);
    }
    void Put(double X,double Y,double Z=96,double Yaw=0){M->SetActorLocation(FVector(X,Y,Z));M->GetCharacterMovement()->Velocity=FVector::ZeroVector;P->SetControlRotation(FRotator(0,Yaw,0));M->Stamina=100;M->Winded=false;M->Invulnerable=0;M->Breather=0;}
    void Box(FVector At,FVector Size){auto* A=R.W->SpawnActor<AStaticMeshActor>(At,FRotator::ZeroRotator);auto* C=A->GetStaticMeshComponent();C->SetStaticMesh(DW::Shape(0));C->SetRelativeScale3D(Size/100);}
    double Feet() const{return M->GetActorLocation().Z-M->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();}
    double Speed() const{return M->GetVelocity().Size2D();}
    void Tick(){R.Run(1/60.-1e-5,1/60.);}
    void For(double T){for(double t=0;t<T;t+=1/60.)Tick();}
    void On(std::initializer_list<FKey> L){for(const FKey& K:L)R.Press(P,K);}
    void Off(std::initializer_list<FKey> L){for(const FKey& K:L)R.Release(P,K);}
    void Tap(const FKey& K){R.Press(P,K);Tick();R.Release(P,K);}
    // Up and down the hall, so that nobody runs into its end.
    void Turn(){const double X=M->GetActorLocation().X;if(X>8600)P->SetControlRotation(FRotator(0,180,0));if(X<3400)P->SetControlRotation(FRotator(0,0,0));}
};
}
// How long a run lasts, and how long until the next one. With the gun on the back it lasts longer, with a heavy pack it does not.
TEST(strain_breath){
    std::string All;double Lasts[3]={};
    for(int k=0;k<3;k++){
        Hall T;if(k==1)T.Tap(EKeys::H);if(k==2){T.M->Things.Init(39,3);T.M->Cargo=3;}T.For(.5);T.Put(3500,0);T.On({EKeys::W,EKeys::LeftShift});double Run=0;for(;Run<30&&!T.M->Winded;Run+=1/60.){T.Tick();T.Turn();}
        const double Top=T.Speed();T.For(.5);const double After=T.Speed();double Wait=.5;for(;Wait<20&&T.M->Winded;Wait+=1/60.){T.Tick();T.Turn();}double Again=0;for(;Again<5&&T.Speed()<560;Again+=1/60.){T.Tick();T.Turn();}
        T.Off({EKeys::W,EKeys::LeftShift});double Full=0;T.Put(3500,0);T.M->Stamina=0;T.M->Winded=true;T.M->Breather=Strain::Gasp;for(;Full<20&&T.M->Stamina<99.9;Full+=1/60.)T.Tick();
        Lasts[k]=Run;All+=Text("%s: runs %.1f s at %.0f, then %.0f, can run again after %.1f s, full after %.1f s standing. ",k==1?"gun away":k==2?"26 kilos":"as one is",Run,Top,After,Wait,Full);
        if(!k){EXPECT(Run>8.5&&Run<10.5);EXPECT(After<430);EXPECT(Wait>2.5&&Wait<4.5);EXPECT(Again<1);EXPECT(Full>4&&Full<7);}
    }
    EXPECT(Lasts[1]>Lasts[0]*1.18);EXPECT(Lasts[2]<Lasts[0]*.75);Note=All;
}
// Who hears what. A guard that sees nothing stands two metres inside of the distance in the table, and once two metres outside.
static void Hears(int Part,std::string& Note){
    static const char* Name[]={"creeping","walking","running","a jump","a slide","a roll","going over","climbing up","down from two metres","down from three and a half"};
    static constexpr double Said[]={150,640,2510,520+3.1*102,1180,1290,1100,900+300,520+3.1*200,520+3.1*350};
    for(int k=Part;k<10;k+=2)for(int Out=0;Out<2;Out++){
        Hall T;const double X=5200;if(k==6)T.Box(FVector(X,0,45),FVector(40,400,90));if(k==7)T.Box(FVector(X+100,0,80),FVector(240,400,160));if(k>=8)T.Box(FVector(X-150,0,k==8?100:175),FVector(300,400,k==8?200:350));
        T.Put(k>=8?X-60:X-(k==5||k==4||k==6?420:k==7?260:0),0,k==8?298:k==9?448:96);T.For(.3);
        // It stands behind a shelf where it cannot look, and only the ears are left.
        auto* S=T.R.Mode->Post(FVector(X,Said[k]*(Out?1.22:.72)+(Out?60:0),0),90,0,0,true);if(!S){EXPECT(S);continue;}S->Dummy=false;auto Blind=[&]{S->Hunch=-1e6f;S->Chasing=false;};auto Go=[&](double Long){for(double t=0;t<Long;t+=1/60.){Blind();T.Tick();}};Blind();
        if(k==0)T.On({EKeys::W,EKeys::C});else if(k==1)T.On({EKeys::W});else if(k==2||k==4||k==5||k==6)T.On({EKeys::W,EKeys::LeftShift});else if(k>=7)T.On({EKeys::W});
        // Up to there it hears more than what is asked for. What counts begins now.
        if(k==0)Go(.4);if(k==2)Go(.2);if(k==4||k==5||k==6)for(int i=0;i<200&&T.M->GetActorLocation().X<X-(k==6?95:20);i++){Blind();T.Tick();}Blind();
        S->SetActorLocation(FVector(X,Said[k]*(Out?1.22:.72)+(Out?60:0),S->GetActorLocation().Z));S->Heard=0;S->Seek=0;
        if(k==3){T.Tap(EKeys::SpaceBar);}if(k==4)T.On({EKeys::C});if(k==5)T.Tap(EKeys::LeftAlt);if(k==6||k==7){if(k==7)for(int i=0;i<200&&T.M->GetActorLocation().X<X-100;i++){Blind();T.Tick();}S->Heard=0;Blind();T.Tap(EKeys::SpaceBar);}
        if(k>=8){for(int i=0;i<200&&!T.M->Airborne;i++){Blind();T.Tick();}S->Heard=0;for(int i=0;i<200&&T.M->Airborne;i++){Blind();T.Tick();}Blind();T.Tick();}
        const double Long=k<2?1.2:k==2?.7:k==3?1.1:.1;bool Yes=false;for(double t=0;t<Long;t+=1/60.){Blind();T.Tick();Yes|=S->Heard>0;S->SetActorLocation(FVector(T.M->GetActorLocation().X,S->GetActorLocation().Y,S->GetActorLocation().Z));}
        Yes|=S->Heard>0;if(Yes==bool(Out)){Note+=Text("%s %s; ",Name[k],Out?"heard from too far away":"not heard");}EXPECT(Yes==!Out);if(!Out)Note+=Text("%s %.0f; ",Name[k],Said[k]);
    }
}
TEST(strain_who_hears_a){Hears(0,Note);}
TEST(strain_who_hears_b){Hears(1,Note);}
// Falls, against numbers written down by hand: nothing up to 3.6 metres, 11 points from the walks above the jars, dead from nine.
// The round sole sinks six centimetres over a rim before one falls, and those are gone.
TEST(strain_falls){
    static constexpr double High[]={2,3.5,4.8,5.4,6.5,8,9.5},Want[]={0,0,11.0,21.2,45.4,87.6,138.7};std::string All;
    for(int Roll=0;Roll<2;Roll++)for(int k=0;k<7;k++){
        if(Roll&&(k<2||k>5))continue;
        Hall T;T.Box(FVector(4000,0,High[k]*50),FVector(400,400,High[k]*100));T.Put(4120,0,High[k]*100+97);T.For(.25);T.On({EKeys::W});T.M->Buffer=40;bool Pressed=false;int Was=100;
        for(int i=0;i<400;i++){T.Tick();if(Roll&&!Pressed&&T.M->Airborne&&T.Feet()<120){T.Tap(EKeys::LeftAlt);Pressed=true;}if(!T.M->Airborne&&T.Feet()<30&&i>20)break;}
        T.For(.4);const int Lost=Was-T.M->Hp;const double Should=FMath::Min(100.,Want[k]*(Roll?.3:1));All+=Text("%.1f m %d%s; ",High[k],Lost,Roll?" with a roll":"");
        EXPECT(FMath::Abs(Lost-Should)<=1.1);EXPECT(T.M->Buffer==40);if(k==6)EXPECT(T.M->Fading>0||!T.M->Active);if(k==4&&!Roll)EXPECT(T.M->Fading<=0);
    }
    Note=All;
}
// Being put somewhere by the game is no fall, and neither is a lift or a chain that sets one down.
TEST(strain_no_fall){
    Hall T;for(double Z:{900.,96.,1200.,96.}){T.M->SetActorLocation(FVector(4000,0,Z));if(Z<100)T.For(.2);else T.Tick();}T.For(.6);EXPECT(T.M->Hp==100);
}
// What one carries is felt from nine kilos on, and the heavy plate always.
TEST(strain_weight){
    std::string All;double Last=1e9;
    for(int k=0;k<4;k++){Hall T(k==3?2:0);T.M->Things.Reset();if(k==1)T.M->Things.Init(9,6);if(k==2)T.M->Things.Init(39,3);T.M->Cargo=T.M->Things.Num();T.On({EKeys::W,EKeys::LeftShift});T.For(1.2);
        All+=Text("%.1f kilos%s: %.0f; ",T.M->Load(),k==3?" and the heavy plate":"",T.Speed());if(k==1)EXPECT(FMath::Abs(T.Speed()-636)<4);if(k==2){EXPECT(T.Speed()<560);EXPECT(T.Speed()>520);}if(k==3)EXPECT(FMath::Abs(T.Speed()-572.4)<4);Last=T.Speed();}
    for(int i=0;i<Haul::Count;i++){EXPECT(Strain::Weight(uint8(i))>0);EXPECT(Strain::Weight(uint8(i))<9.5f);}Note=All;(void)Last;
}
// The gun goes onto the back and one is faster. A press of the trigger brings it down again, and the round leaves when it is up and not before.
TEST(strain_gun_on_the_back){
    Hall T;T.Tap(EKeys::H);T.For(.5);EXPECT(T.M->Stowed);EXPECT(T.M->StowBlend>.97f);T.On({EKeys::W,EKeys::LeftShift});T.For(1.1);const double Fast=T.Speed();EXPECT(FMath::Abs(Fast-636*1.05)<5);
    T.Off({EKeys::W,EKeys::LeftShift});T.For(.5);const int Had=T.M->Magazine;T.On({EKeys::LeftMouseButton});double Up=0;for(;Up<2&&T.M->Magazine==Had;Up+=1/60.)T.Tick();EXPECT(!T.M->Stowed);EXPECT(Up>.12);EXPECT(Up<.45);T.Off({EKeys::LeftMouseButton});
    // Another gun, a fresh magazine or a look down the sight take it down as well.
    T.Tap(EKeys::H);T.For(.5);EXPECT(T.M->Stowed);T.Tap(EKeys::Two);T.For(.2);EXPECT(!T.M->Stowed);T.Tap(EKeys::H);T.For(.5);T.On({EKeys::RightMouseButton});T.For(.3);EXPECT(!T.M->Stowed);EXPECT(T.M->Zoom);
    Note=Text("running %.0f, first round after %.2f s",Fast,Up);
}
// Out of breath: no run and no slide, a slow roll, a slow way over things.
TEST(strain_out_of_breath){
    double Way[2]={},Time[2]={},Over[2]={};
    for(int k=0;k<2;k++){
        Hall T;T.On({EKeys::W});T.For(.5);T.M->Stamina=k?3:100;T.M->Winded=k==1;const FVector From=T.M->GetActorLocation();T.Tap(EKeys::LeftAlt);EXPECT(T.M->IsRolling());while(T.M->IsRolling()&&Time[k]<3){T.Tick();Time[k]+=1/60.;}Way[k]=FVector::Dist2D(From,T.M->GetActorLocation());
        Hall U;U.Box(FVector(4000,0,45),FVector(40,400,90));U.Put(3700,0);U.On({EKeys::W});U.M->Stamina=k?3:100;U.M->Winded=k==1;for(int i=0;i<200&&U.M->GetActorLocation().X<3890;i++){U.Tick();U.M->Stamina=k?3:100;U.M->Winded=k==1;}U.Tap(EKeys::SpaceBar);for(;Over[k]<3&&U.M->ReelTime>0;Over[k]+=1/60.)U.Tick();
    }
    Hall T;T.M->Stamina=5;T.M->Winded=true;T.On({EKeys::W,EKeys::LeftShift});T.For(.6);EXPECT(T.Speed()<430);T.Tap(EKeys::C);EXPECT(T.M->Skid<=0);
    Note=Text("roll %.2f s %.0f cm, out of breath %.2f s %.0f cm; over a rail %.2f s, out of breath %.2f s",Time[0],Way[0],Time[1],Way[1],Over[0],Over[1]);
    EXPECT(Time[1]>Time[0]*1.3);EXPECT(Way[1]<Way[0]*1.1);EXPECT(Over[1]>Over[0]*1.35);
}
// A roll does not protect. Only being somewhere else does.
TEST(strain_no_shield_in_a_roll){
    Hall T;T.On({EKeys::W});T.For(.4);T.Tap(EKeys::LeftAlt);T.For(.3);EXPECT(T.M->IsRolling());const auto Took=T.M->TakeHit(20,nullptr);EXPECT(!Took.Why);EXPECT(T.M->Buffer==20);
}
// The course: forty metres with everything in it. How long it takes, what is left of the breath, and what a stranger could have heard.
TEST(strain_course){
    Hall T;std::string All;T.Put(2900,0);
    T.Box(FVector(4300,0,45),FVector(40,700,90));T.Box(FVector(5100,0,185),FVector(60,700,110));T.Box(FVector(6100,0,85),FVector(420,700,170));T.Box(FVector(6900,0,30),FVector(60,700,60));
    double Clock=0,Mark=0;auto Say=[&](const char* What){All+=Text("%s %.2f s (%.0f left); ",What,Clock-Mark,T.M->Stamina);Mark=Clock;};auto Until=[&](auto Done){for(int i=0;i<900&&!Done();i++){T.Tick();Clock+=1/60.;}return Done();};
    auto X=[&]{return T.M->GetActorLocation().X;};T.On({EKeys::W,EKeys::LeftShift});
    EXPECT(Until([&]{return X()>4150;}));Say("sprint 12 m");T.Tap(EKeys::SpaceBar);EXPECT(Until([&]{return X()>4400&&T.M->ReelTime<=0;}));Say("over a rail");
    EXPECT(Until([&]{return X()>4760;}));T.On({EKeys::C});EXPECT(Until([&]{return X()>5230;}));T.Off({EKeys::C});Say("slide under a pipe");
    EXPECT(Until([&]{return X()>5800;}));T.Tap(EKeys::SpaceBar);EXPECT(Until([&]{return T.Feet()>165&&T.M->ReelTime<=0;}));Say("up onto a crate of 1.7 m");
    EXPECT(Until([&]{return X()>6320&&T.Feet()<100;}));T.Tap(EKeys::LeftAlt);EXPECT(Until([&]{return T.Feet()<4&&!T.M->Airborne&&!T.M->IsRolling();}));Say("down with a roll");
    EXPECT(Until([&]{return X()>6790;}));T.Tap(EKeys::SpaceBar);EXPECT(Until([&]{return X()>7400;}));Say("over a step and on");EXPECT(T.M->Hp==100);EXPECT(Clock<16);Note=Text("%.1f s in all: ",Clock)+All;
}
