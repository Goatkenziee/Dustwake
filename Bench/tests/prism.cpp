// The PRISM: a cone for whoever only taps, a line for whoever waits until the shutter is closed. Written against the numbers of the plan: 50 and 25, 48 to a hundred metres,
// 55 and 38 a minute, eight cells, 3.2 seconds. None of them is read from the game's own table.
#include "stage.h"
#include "Raid.h"
#include "Mind.h"
#include "Arsenal.h"
#include "Rounds.h"
#include "Physic.h"
#include "Hearing.h"
#include "Earshot.h"
#include "Takes.h"
#include "Walk.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include <cstring>
using namespace Stage;
namespace {
constexpr double High=50000,West=-10000;
struct Yard{
    Raid R;ARelayPilot* P=nullptr;ARunner* M=nullptr;ARunner* N=nullptr;ASentry* T=nullptr;
    explicit Yard(int Coat=-1,ENetMode Net=NM_ListenServer):R(Net,false,TEXT("?Bots=0")){
        P=R.Join(true);if(Coat>=0)R.Join(false);R.Run(.6);P->Pick(0);R.Run(.5);M=R.Man(0);if(Coat>=0){N=R.Man(1);N->Enter(Coat,0,0,2,0,false);R.Run(.3);}
        for(auto* S:R.Find<ASentry>())S->Destroy();for(auto* C:R.Find<ABoxCache>())C->Destroy();
        auto* F=R.W->SpawnActor<AStaticMeshActor>(FVector(0,0,High-100),FRotator::ZeroRotator);F->GetStaticMeshComponent()->SetStaticMesh(DW::Shape(0));F->GetStaticMeshComponent()->SetRelativeScale3D(FVector(700,100,2));
        M->ThirdPerson=false;R.Press(P,EKeys::Hyphen);R.Run(.1);R.Release(P,EKeys::Hyphen);R.Run(.6);Back();R.Run(1.4);
    }
    void Back(){M->SetActorLocation(FVector(West,0,High+96));M->GetCharacterMovement()->Velocity=FVector::ZeroVector;P->SetControlRotation(FRotator(0,0,0));M->Stamina=100;M->Invulnerable=0;M->TimeLeft=900;}
    void Stay(double Far){N->SetActorLocation(FVector(West+Far*100,0,High+96));N->SetActorRotation(FRotator(0,180,0));N->GetCharacterMovement()->Velocity=FVector::ZeroVector;N->Invulnerable=0;N->Stamina=100;}
    void Face(double Far,int Hp=100,int Plate=0){Stay(Far);N->Hp=Hp;N->Buffer=Plate;N->Fading=0;N->Worn=N->Owed=0;}
    void Post(double Far,int Grade){if(T)T->Destroy();T=R.Mode->Post(FVector(West+Far*100,0,High),180,Grade,0,true);T->Hull=30000;Keep(Far);R.Run(.2);}
    void Keep(double Far){T->Jam=1e6;T->Drift=FVector::ZeroVector;T->Reels=0;T->SetActorLocation(FVector(West+Far*100,0,High+T->Stand()+2));}
    void Look(const FVector& At){const FRotator Want=(At-M->ViewOrigin()).Rotation(),Now=M->HeldAim(),Is=P->GetControlRotation();P->SetControlRotation(FRotator(Is.Pitch+FRotator::NormalizeAxis(Want.Pitch-Now.Pitch),Is.Yaw+FRotator::NormalizeAxis(Want.Yaw-Now.Yaw),0));}
    FVector Chest() const{const auto S=N?Flesh::Of(*N):Flesh::Of(*T);const FVector Feet=N?N->GetActorLocation()-FVector(0,0,96):T->Feet();return Feet+FRotator(0,(N?N->GetActorRotation():T->GetActorRotation()).Yaw,0).RotateVector(FMath::Lerp(S.Hips,S.Neck,.6));}
    void Calm(){for(int k=0;k<400&&(FMath::Abs(M->Rise)+FMath::Abs(M->SidePull)+M->Feel.Climb>.004||M->WeaponReady>0||P->FireTimer>0||M->RecentShot>0||M->Iris>0||M->Reload>0);k++)R.Run(1/60.-1e-5,1/60.);}
    // One word: the finger stays down for so many seconds. Returns how many cells it cost.
    int Say(double Held,const std::function<void()>& Aim={}){
        const int Had=M->Magazine;R.Press(P,EKeys::LeftMouseButton);for(double t=0;t<Held-1e-6;t+=1/120.){if(Aim)Aim();R.Run(1/120.-1e-5,1/120.);}if(Aim)Aim();R.Release(P,EKeys::LeftMouseButton);R.Run(1/120.-1e-5,1/120.);if(Aim)Aim();R.Run(1/120.-1e-5,1/120.);return Had-M->Magazine;
    }
};
// Ears for the player, with a short click for every sound there is.
void Ears(ARelayPilot* P){
    TArray<uint8> Raw;auto Word=[&](uint32 V){const int At=Raw.Num();Raw.SetNum(At+4);std::memcpy(&Raw[At],&V,4);};Word(0x31594D46u);Word(48000);Word(Foundry::Total);
    for(int t=0;t<Foundry::Total;t++){Word(9600);const int At=Raw.Num();Raw.SetNum(At+19200);auto* S=reinterpret_cast<int16*>(&Raw[At]);for(int i=0;i<9600;i++)S[i]=int16(6000*std::sin(i*.21)*(1-i/9600.));}
    UHearing::Offer(MoveTemp(Raw));auto* H=NewObject<UHearing>(P);H->OpenBank();H->Start();P->Hearing=H;
}
struct FSum{int Rounds=0,Head=0;double Raw=0,Took=0,In=0;};
FSum Read(size_t From){
    FSum C;for(size_t i=From;i<Bench::Logs.size();i++){
        const std::string L=Bench::Narrow(Bench::Logs[i]);if(L.rfind("SHOT ",0))continue;auto Num=[&](const char* W){const size_t k=L.find(W);return k==std::string::npos?0.:std::atof(L.c_str()+k+std::strlen(W));};
        if(L.find(" DAMAGE ")!=std::string::npos){C.Rounds++;C.Raw+=Num(" raw=");C.In=Num(" in=")/100;C.Head+=L.find("part=HEAD")!=std::string::npos;}
    }
    return C;
}
int Logged(const char* What,size_t From=0){int n=0;for(size_t i=From;i<Bench::Logs.size();i++)n+=Bench::Narrow(Bench::Logs[i]).find(What)!=std::string::npos;return n;}
// The plan, written out by hand: the whole cone up to seven metres, half of it at twenty, and behind twenty-six only light.
double Open(double M){return M>26?0:M<=7?50:M<13?50+(36-50)*(M-7)/6:M<20?36+(25-36)*(M-13)/7:25;}
}
// A tap opens nine shards as wide as the crosshair says. Whoever holds gets one line that goes exactly where the dot is, and it is there after half a second.
TEST(prism_a_tap_is_a_cone_and_a_hold_is_a_line){
    Yard Y;EXPECT(Y.M->Prism());EXPECT(Y.M->GunId()==10);EXPECT(Y.M->Magazine==8);EXPECT(Y.M->MagSize()==8);
    const double Wide=FMath::RadiansToDegrees(Y.M->Spread());EXPECT(Wide>4.5&&Wide<6);
    // Nothing leaves while the finger is down.
    Y.R.Press(Y.P,EKeys::LeftMouseButton);double Shut=-1,Narrow=99;for(double t=0;t<.9;t+=1/120.){Y.R.Run(1/120.-1e-5,1/120.);EXPECT(Y.M->Magazine==8);const double Now=FMath::RadiansToDegrees(Y.M->Spread());EXPECT(Now<=Narrow+.05);Narrow=FMath::Min(Narrow,Now);if(Shut<0&&Y.M->Focus>=1)Shut=t+1/120.;}
    EXPECT_NEAR(Shut,.488,.012);EXPECT(Narrow<.5);EXPECT(Y.M->Iris>.99);
    const int Had=Y.M->Flight?Y.M->Flight->Shots:0;Y.R.Release(Y.P,EKeys::LeftMouseButton);const FVector Aim=Y.M->HeldAim().Vector();Y.R.Run(1/60.);EXPECT(Y.M->Magazine==7);EXPECT(Y.M->Flight&&Y.M->Flight->Shots==Had+1);
    const double Off=FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(double(Y.M->Flight->Newest|Aim),-1.,1.)));EXPECT(Off<Narrow+.02);EXPECT(!Y.M->Squeezed);
    // Its shutter springs open again.
    Y.R.Run(.2);EXPECT(Y.M->Iris<.01);Y.Calm();
    Y.Post(12,1);const size_t From=Bench::Logs.size();EXPECT(Y.Say(.04,[&]{Y.Keep(12);Y.Look(Y.Chest());})==1);Y.R.Run(.1);const auto C=Read(From);EXPECT(C.Rounds>=2&&C.Rounds<=9);
    Note=Text("cone %.1f degrees, shut after %.3f s, then %.2f degrees and %.2f off the dot; %d of 9 shards meet somebody at 12 m",Wide,Shut,Narrow,Off,C.Rounds);
}
// What arrives, at every distance: 50 near and 25 at twenty metres for the whole cone, 48 for the line up to a hundred metres, and nothing behind that. The head counts no more than the chest.
TEST(prism_damage_is_the_plan){
    Yard Y(0);std::string All="open: ";
    for(double Far:{2.,6.9,10.,13.,16.5,20.,24.,25.5,27.5}){
        Y.Calm();Y.M->Magazine=8;Y.Face(Far);FFlight::Exact=true;const size_t From=Bench::Logs.size();
        EXPECT(Y.Say(.04,[&]{Y.Stay(Far);Y.Look(Y.Chest());})==1);for(int k=0;k<6;k++){Y.Stay(Far);Y.R.Run(1/60.-1e-5,1/60.);}
        const auto C=Read(From);FFlight::Exact=false;const double Due=Open(C.Rounds?C.In:Far);All+=Text("%.1f m %.1f | ",Far,C.Raw);if(Far<26){EXPECT(C.Rounds==9);EXPECT_NEAR(C.Raw,Due,.12);}else EXPECT(C.Rounds==0);
    }
    All+="line, over the sights: ";Y.R.Press(Y.P,EKeys::RightMouseButton);Y.R.Run(1.);
    for(double Far:{3.,20.,50.,75.,99.,101.5}){
        Y.Calm();Y.M->Magazine=8;Y.Face(Far);const size_t From=Bench::Logs.size();EXPECT(Y.Say(.60,[&]{Y.Stay(Far);Y.Look(Y.Chest());})==1);for(int k=0;k<8;k++){Y.Stay(Far);Y.R.Run(1/60.-1e-5,1/60.);}
        const auto C=Read(From);All+=Text("%.1f m %.1f | ",Far,C.Raw);if(Far<100){EXPECT(C.Rounds==1);EXPECT_NEAR(C.Raw,48,.12);EXPECT(Y.N->Hp<=53);}else{EXPECT(C.Rounds==0);EXPECT(Y.N->Hp==100);}
    }
    // The head.
    Y.Calm();Y.M->Magazine=8;Y.Face(40);const size_t From=Bench::Logs.size();auto Skull=[&]{Y.Stay(40);const auto S=Flesh::Of(*Y.N);Y.Look(Y.N->GetActorLocation()-FVector(0,0,96)+FRotator(0,180,0).RotateVector(S.Skull));};
    Y.Say(.60,Skull);Y.R.Run(.1);const auto C=Read(From);EXPECT(C.Head==1);EXPECT_NEAR(C.Raw,48,.12);Note=All+Text("head at 40 m %.1f",C.Raw);
}
// 55 a minute for whoever only taps, 38 for whoever always waits. Eight cells, and 3.2 seconds for the next eight.
TEST(prism_how_fast){
    auto Rate=[](bool Hold,int& Cells){
        Yard Y;Cells=0;double First=-1,Last=0,t=0;int Had=Y.M->Magazine;bool Down=false;
        for(;t<20&&Y.M->Magazine>0;t+=1/120.){
            // A hand that is never early and never late.
            const bool Want=Hold?Y.M->Focus<1:!Down;if(Want!=Down){if(Want)Y.R.Press(Y.P,EKeys::LeftMouseButton);else Y.R.Release(Y.P,EKeys::LeftMouseButton);Down=Want;}
            Y.R.Run(1/120.-1e-5,1/120.);if(Y.M->Magazine<Had){Had=Y.M->Magazine;Cells++;if(First<0)First=t;Last=t;}
        }
        return (Cells-1)/(Last-First)*60;
    };
    int A=0,B=0;const double Tapped=Rate(false,A),Held=Rate(true,B);EXPECT(A==8);EXPECT(B==8);EXPECT_NEAR(Tapped,55,1.2);EXPECT_NEAR(Held,38,1.);
    Yard Y;Y.M->Magazine=0;const int Pocket=Y.M->Reserve;Y.R.Press(Y.P,EKeys::R);double t=0;for(;t<6&&Y.M->Magazine==0;t+=1/120.)Y.R.Run(1/120.-1e-5,1/120.);Y.R.Release(Y.P,EKeys::R);EXPECT(Y.M->Magazine==8);EXPECT(Y.M->Reserve==Pocket-8);EXPECT_NEAR(t,3.2,.05);
    Note=Text("tapped %.1f a minute, held %.1f, reload %.2f s",Tapped,Held,t);
}
// How many words each plate stands, near by with the open shutter and at fifty metres with the line, and how long that takes.
TEST(prism_against_every_plate){
    std::string All;
    for(int c=0;c<4;c++)for(int Hold=0;Hold<2;Hold++){
        Yard Y(c);const double Far=Hold?50:4;const int Plate=Y.N->Buffer;EXPECT(Plate==Arsenal::Plate(c).Charge);double First=-1,t=0;int Words=0,Had=8;bool Down=false;
        auto Stand=[&]{Y.N->SetActorLocation(FVector(West+Far*100,0,High+96));Y.N->SetActorRotation(FRotator(0,180,0));Y.N->GetCharacterMovement()->Velocity=FVector::ZeroVector;Y.N->Invulnerable=0;};Stand();if(Hold){Y.R.Press(Y.P,EKeys::RightMouseButton);Y.R.Run(1.);}
        FFlight::Exact=!Hold;for(;t<12&&Y.N->Fading<=0&&Y.N->Active;t+=1/120.){Stand();Y.Look(Y.Chest());const bool Want=Hold?Y.M->Focus<1:!Down;if(Want!=Down){if(Want)Y.R.Press(Y.P,EKeys::LeftMouseButton);else Y.R.Release(Y.P,EKeys::LeftMouseButton);Down=Want;}Y.R.Run(1/120.-1e-5,1/120.);if(Y.M->Magazine<Had){Had=Y.M->Magazine;Words++;if(First<0)First=t;}}
        FFlight::Exact=false;EXPECT(Words==3||(Words==4&&c>1));EXPECT(t-First>1.5&&t-First<5);All+=Text("%s %s: %d, %.2f s | ",TCHAR_TO_UTF8(Arsenal::Plate(c).Name),Hold?"line at 50 m":"open at 4 m",Words,t-First);
    }
    Note=All;
}
// Through the shell of a walking bell comes a third of any round. Of light it is half again as much.
TEST(prism_against_machines){
    Yard Y;std::string All;double Had[4]={};
    for(int g=0;g<4;g++){Y.Post(30,g);Y.Calm();Y.M->Magazine=8;const float Was=Y.T->Hull;EXPECT(Y.Say(.6,[&]{Y.Keep(30);Y.Look(Y.Chest());})==1);for(int k=0;k<6;k++){Y.Keep(30);Y.R.Run(1/60.-1e-5,1/60.);}Had[g]=Was-Y.T->Hull;All+=Text("grade %d: %.0f | ",g,Had[g]);}
    // One of them may just hold an arm before its chest, and an arm counts nine tenths.
    const double Whole=17*.96*9;auto Met=[&](int g,double Want){return std::abs(Had[g]-Want)<1||std::abs(Had[g]-Want*.9)<1;};EXPECT(Met(0,Whole));EXPECT(Met(1,Whole));EXPECT(Met(2,Whole*.35*1.5));EXPECT(Met(3,Whole*.35*1.5));Note=All;
}
// What takes the gun away takes the word back: nothing leaves it, no cell is lost, and the shutter opens.
TEST(prism_a_word_can_be_taken_back){
    Yard Y;Ears(Y.P);auto Fill=[&]{Y.Back();Y.Calm();Y.M->Magazine=8;Y.R.Press(Y.P,EKeys::LeftMouseButton);Y.R.Run(.45,1/60.);EXPECT(Y.M->Focus>.5);EXPECT(Y.M->LensId!=0);};
    auto Gone=[&](const char* How){EXPECT(!Y.M->Squeezed);EXPECT(Y.M->Focus==0);Y.R.Release(Y.P,EKeys::LeftMouseButton);Y.R.Run(.05,1/60.);if(Y.M->Magazine!=8)std::printf("%s cost a cell\n",How);EXPECT(Y.M->Magazine==8);};
    Fill();Y.R.Press(Y.P,EKeys::LeftAlt);Y.R.Run(.15,1/60.);Y.R.Release(Y.P,EKeys::LeftAlt);Gone("a roll");Y.R.Run(1.2);
    Fill();Y.R.Press(Y.P,EKeys::One);Y.R.Run(.1,1/60.);Y.R.Release(Y.P,EKeys::One);EXPECT(!Y.M->Prism());EXPECT(Y.M->LensId==0);Y.R.Release(Y.P,EKeys::LeftMouseButton);Y.R.Run(.4);Y.R.Press(Y.P,EKeys::Hyphen);Y.R.Run(.1);Y.R.Release(Y.P,EKeys::Hyphen);Y.R.Run(.8);EXPECT(Y.M->Prism());EXPECT(Y.M->Magazine==8);
    Fill();Y.M->Hp=40;Y.R.Press(Y.P,EKeys::F);Y.R.Run(.1,1/60.);Y.R.Release(Y.P,EKeys::F);Y.R.Run(.2,1/60.);EXPECT(Y.M->Tending>0||Y.M->Magazine==8);Y.R.Release(Y.P,EKeys::LeftMouseButton);Y.R.Run(4);EXPECT(Y.M->Magazine>=7);
    // The next one works as if nothing had been.
    Y.M->Hp=100;Y.Back();Y.Calm();Y.M->Magazine=8;EXPECT(Y.Say(.6)==1);
}
// Empty: it clicks and begins to load. A finger that stays down through the reload does not fire by itself.
TEST(prism_empty){
    Yard Y;Y.M->Magazine=1;EXPECT(Y.Say(.04)==1);EXPECT(Y.M->Magazine==0);Y.Calm();Y.R.Press(Y.P,EKeys::LeftMouseButton);Y.R.Run(.2,1/60.);EXPECT(Y.M->Reload>0);Y.R.Run(3.4,1/60.);EXPECT(Y.M->Magazine==8);Y.R.Release(Y.P,EKeys::LeftMouseButton);Y.R.Run(.1,1/60.);EXPECT(Y.M->Magazine>=7);
}
// Whoever plays on another computer tells the server how far their shutter was. The server has been counting as well.
TEST(prism_the_server_counts_itself){
    Yard Y(0);auto *Joined=Y.N,*Host=Y.M;Joined->Slung.Reset();Joined->Hold(10);Joined->Magazine=8;EXPECT(Joined->Prism());
    auto Put=[&]{Joined->SetActorLocation(FVector(West,0,High+96));Host->SetActorLocation(FVector(West+6000,0,High+96));Joined->GetCharacterMovement()->Velocity=Host->GetCharacterMovement()->Velocity=FVector::ZeroVector;Host->Invulnerable=0;Host->Hp=100;Host->Buffer=0;if(auto* C=Joined->GetController())C->SetControlRotation((Host->GetActorLocation()+FVector(0,0,20)-Joined->ViewOrigin()).Rotation());};
    auto Word=[&](double Held,double Claimed){
        for(int k=0;k<90;k++){Put();Y.R.Run(1/60.-1e-5,1/60.);}const size_t From=Bench::Logs.size();if(Held>0)Joined->Squeeze_Implementation(true);for(double t=0;t<Held;t+=1/60.){Put();Y.R.Run(1/60.-1e-5,1/60.);}Put();
        Joined->Fired_Implementation(Joined->GetController()->GetControlRotation(),Joined->ViewOrigin(),float(Y.R.W->Time_),77,uint8(FMath::RoundToInt32(Claimed*63)<<2));for(int k=0;k<8;k++){Put();Y.R.Run(1/60.-1e-5,1/60.);}return Read(From);
    };
    // Honest: held for half a second, claimed shut. At sixty metres only the line arrives.
    const auto Honest=Word(.5,1);EXPECT(Honest.Rounds==1);EXPECT_NEAR(Honest.Raw,48,.2);EXPECT(Logged("SHUTTER")==0);
    // A lie: never held, claimed shut. It is an open shutter, and that does not reach sixty metres.
    const auto Lie=Word(0,1);EXPECT(Lie.Raw==0);EXPECT(Logged("SHUTTER")==1);EXPECT(Joined->Magazine==6);
    // A line that was a little late: a twentieth of a second is forgiven.
    const auto Late=Word(.40,1);EXPECT(Late.Rounds==1);EXPECT(Logged("SHUTTER")==1);Note=Text("honest %.0f, a lie %.0f, a little late %.0f",Honest.Raw,Lie.Raw,Late.Raw);
}
// The glass sings while it fills, louder and higher, and stops with the word. Others hear it too.
TEST(prism_one_hears_it_fill){
    struct FHear{int32 Take;float Loud,Pitch;bool Loop;};static std::vector<FHear> Heard;Heard.clear();auto Was=UHearing::Spy;UHearing::Spy=[](int32 Take,float Loud,float Pitch,bool Loop,const FVector*,float){Heard.push_back({Take,Loud,Pitch,Loop});};
    auto Of=[](const Foundry::FSet& S){int n=0;for(const auto& h:Heard)n+=h.Take>=S.First&&h.Take<S.First+S.Count;return n;};
    {Yard Y;Ears(Y.P);Heard.clear();EXPECT(Y.Say(.6)==1);Y.R.Run(.4);EXPECT(Of(Foundry::PrismHum)==1);EXPECT(Of(Foundry::LanceShot)==1);EXPECT(Of(Foundry::PrismShot)==0);EXPECT(Of(Foundry::PrismVent)==1);EXPECT(Y.M->LensId==0);
        Y.Calm();Heard.clear();EXPECT(Y.Say(.04)==1);Y.R.Run(.4);EXPECT(Of(Foundry::PrismHum)==0);EXPECT(Of(Foundry::PrismShot)==1);EXPECT(Of(Foundry::LanceShot)==0);
        Heard.clear();Y.M->Magazine=0;Y.Calm();Y.M->Act(4);Y.R.Run(3.6);EXPECT(Of(Foundry::PrismCell)>=1);}
    UHearing::Spy=Was;
}
// A computer courier who carries it says a short word across a room and a long one down a corridor.
TEST(prism_computers_know_how){
    Raid R(NM_ListenServer,true,TEXT("?Bots=0"));R.Join(true);R.Run(.6);Stage::Paths(UWalkMap::Of(R.Mode));for(auto* S:R.Find<ASentry>())S->Destroy();auto* Me=R.Man(0);Me->Enter(0,0,0,1,0,false);R.Run(.3);
    auto* Mind=ACourierMind::Send(R.W,3,0);auto* C=Mind?Cast<ARunner>(Mind->GetPawn()):nullptr;if(!C){EXPECT(C);return;}R.Mode->Plans[2].Temper=1;R.Mode->Plans[2].Patience=9999;C->TimeLeft=600;std::string All;
    for(double Gap:{420.,2600.}){
        C->Slung.Reset();C->Hold(10);C->Magazine=8;C->WeaponReady=0;double First=-1;std::vector<double> Focus;int Had=8;double Most=0;
        for(double t=0;t<20&&Focus.size()<4;t+=1/60.){
            Me->SetActorLocation(FVector(-6300+Gap,0,96));C->SetActorLocation(FVector(-6300,0,96));if(t==0)Mind->SetControlRotation(FRotator(0,0,0));Me->GetCharacterMovement()->Velocity=FVector::ZeroVector;Me->Invulnerable=0;Me->Hp=100;Me->Buffer=40;Me->Fading=0;C->Hp=C->Maximum;C->Stamina=100;
            Most=FMath::Max(Most,double(C->Focus));R.Run(1/60.-1e-5,1/60.);if(C->Magazine<Had){Focus.push_back(Most);Most=0;if(First<0)First=t;}Had=C->Magazine;
        }
        EXPECT(Focus.size()>=3);double Sum=0;for(double F:Focus)Sum+=F;Sum/=FMath::Max<size_t>(1,Focus.size());All+=Text("at %.0f m: %d words, shutter %.2f, the first after %.1f s | ",Gap/100,int(Focus.size()),Sum,First);if(Gap<700)EXPECT(Sum<.35);else EXPECT(Sum>.9);
    }
    Note=All;
}
// Whoever played before it was built finds one on the rack, and takes it along. It cannot be improved, and nothing can be screwed onto it.
TEST(prism_old_lockers_get_one){
    Raid R(NM_Standalone,true,TEXT("?Bots=0?Guns=0"));auto* P=R.Join(true);R.Run(.6);auto* L=P->Profile.Get();L->Rack.SetNum(10);L->Smithed.SetNum(10);L->GunOne=6;L->GunTwo=1;L->Unpack();
    EXPECT(L->Rack.Num()==Arsenal::Count);EXPECT(L->Has(10));EXPECT(L->GunOne==Arsenal::Box);EXPECT(L->GunTwo==Arsenal::Hammer);L->GunOne=6;L->GunTwo=10;L->Settle();L->Scrip=9000;EXPECT(!L->Raise(10));for(int i=0;i<12;i++)EXPECT(!L->Fit(10,i));EXPECT(L->Level(10)==0);
    P->Pick(0);R.Run(1.);auto* M=R.Man(0);EXPECT(M->GunId()==6);R.Press(P,EKeys::Two);R.Run(.1);R.Release(P,EKeys::Two);R.Run(.6);EXPECT(M->Prism());EXPECT(M->Magazine==8);
}
