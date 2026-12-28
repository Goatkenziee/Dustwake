// Does damage arrive, however far away somebody is? T1 to T7 of the list, on a flat floor with nothing in the way. Every shot is counted from the lines
// the game itself writes (LogWeaponDamage), and against the hull of whoever was hit.
#include "stage.h"
#include "Raid.h"
#include "Arsenal.h"
#include "Rounds.h"
#include "Walk.h"
#include "Camera/CameraTypes.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include <cstring>
#include <deque>
#include <filesystem>
#include <fstream>
using namespace Stage;
namespace {
const FKey Keys_[14]={EKeys::Four,EKeys::Two,EKeys::Three,EKeys::One,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine,EKeys::Zero,EKeys::Hyphen,EKeys::Equals,EKeys::BackSpace,EKeys::Backslash};
const char* Names_[14]={"CINDER","VESPERS","KNELL","TIMMY II","WREN","RUSH-9","OXIDE","RIPSAW-9","TOCSIN","LITANY","PRISM","VIGIL","HARROW","COMPLINE"};
constexpr double High=50000,West=-10000;
void Floor(Raid& R){auto* F=R.W->SpawnActor<AStaticMeshActor>(FVector(0,0,High-100),FRotator::ZeroRotator);F->GetStaticMeshComponent()->SetStaticMesh(DW::Shape(0));F->GetStaticMeshComponent()->SetRelativeScale3D(FVector(700,100,2));}
struct Flat{
    Raid R{NM_Standalone,false,TEXT("?Bots=0")};ARelayPilot* P=nullptr;ARunner* M=nullptr;ASentry* T=nullptr;
    explicit Flat(int Gun=3){
        P=R.Join(true);R.Run(.6);P->Pick(0);R.Run(.5);M=R.Man(0);for(auto* S:R.Find<ASentry>())S->Destroy();for(auto* C:R.Find<ABoxCache>())C->Destroy();
        Floor(R);M->ThirdPerson=false;Take(Gun);Back();R.Run(1.4);
    }
    void Take(int Gun){R.Press(P,Keys_[Gun]);R.Run(.1);R.Release(P,Keys_[Gun]);R.Run(.6);}
    void Back(){M->SetActorLocation(FVector(West,0,High+96));M->GetCharacterMovement()->Velocity=FVector::ZeroVector;P->SetControlRotation(FRotator(0,0,0));M->Stamina=100;M->Invulnerable=0;M->TimeLeft=900;}
    // Somebody to shoot at, who stands still and lasts for ever.
    void Post(double Far,int Grade=1){if(T)T->Destroy();T=R.Mode->Post(FVector(West+Far*100,0,High),180,Grade,0,true);T->Hull=30000;Hold(Far,0);R.Run(.2);}
    void Hold(double Far,double Y){T->Jam=1e6;T->Drift=FVector::ZeroVector;T->Reels=0;T->SetActorLocation(FVector(West+Far*100,Y,High+T->Stand()+2));}
    void Look(const FVector& At){const FRotator Want=(At-M->ViewOrigin()).Rotation(),Now=M->HeldAim(),Is=P->GetControlRotation();P->SetControlRotation(FRotator(Is.Pitch+FRotator::NormalizeAxis(Want.Pitch-Now.Pitch),Is.Yaw+FRotator::NormalizeAxis(Want.Yaw-Now.Yaw),0));}
    // The middle of the drawn chest, or of the drawn head.
    FVector Spot(bool Head) const{const auto S=Flesh::Of(*T);return T->Feet()+FRotator(0,T->GetActorRotation().Yaw,0).RotateVector(Head?S.Skull:FMath::Lerp(S.Hips,S.Neck,.55));}
    void Tick(double S=1/60.){R.Run(S-1e-5,S);}
};
// What the log says about the shots since a line: how many left, were let through, met a body, were applied.
struct FTally{int Fired=0,Passed=0,Rejected=0,Body=0,Wall=0,Range=0,Applied=0,Head=0,Told=0;double Raw=0,Took=0;std::string Reasons;};
FTally Count(size_t From){
    FTally C;for(size_t i=From;i<Bench::Logs.size();i++){
        const std::string L=Bench::Narrow(Bench::Logs[i]);if(L.rfind("SHOT ",0))continue;auto Has=[&](const char* W){return L.find(W)!=std::string::npos;};auto Num=[&](const char* W){const size_t k=L.find(W);return k==std::string::npos?0.:std::atof(L.c_str()+k+std::strlen(W));};
        if(Has(" client FIRE"))C.Fired++;if(Has(" server PASS"))C.Passed++;if(Has(" REJECT")){C.Rejected++;C.Reasons+=L.substr(L.find("reason="))+" ";}
        if(Has(" END BODY"))C.Body++;if(Has(" END WALL"))C.Wall++;if(Has(" END RANGE"))C.Range++;if(Has(" DAMAGE ")){C.Raw+=Num(" raw=");if(Has("part=HEAD"))C.Head++;}
        if(Has(" APPLY ")&&!Has("NOTHING")){C.Applied++;C.Took+=Num(" took=");}if(Has(" client HIT"))C.Told++;
    }
    return C;
}
void Keep(const char* Name,size_t From){std::filesystem::create_directories("Saved/Bench/reach");std::string File(Name);for(char& c:File)if(c==' ')c='_';std::ofstream F("Saved/Bench/reach/"+File+".log");for(size_t i=From;i<Bench::Logs.size();i++){const std::string L=Bench::Narrow(Bench::Logs[i]);if(!L.rfind("SHOT ",0))F<<L<<"\n";}}
// One pull of the trigger, over the sights, through the keys a person presses.
void Shoot(Flat& L,double Far,bool Head){
    const float Runs=Arsenal::Settles(L.M->GunId())?1.f:0.f;L.M->Magazine=L.M->MagSize();L.M->Boil=0;L.M->WrenHeat=Runs;for(int k=0;k<200&&(FMath::Abs(L.M->Rise)+FMath::Abs(L.M->SidePull)+L.M->Feel.Climb>.004||L.M->WeaponReady>0||L.M->BurstLeft>0||L.M->RecentShot>0);k++)L.Tick();
    L.M->WrenHeat=Runs;                                     // the flywheel of the HARROW is up to speed: what it does before that is measured in signal.cpp
    L.Hold(Far,0);L.Look(L.Spot(Head));L.Tick();L.Hold(Far,0);L.Look(L.Spot(Head));const int Mag=L.M->Magazine;L.R.Press(L.P,EKeys::LeftMouseButton);for(int k=0;k<12&&L.M->Magazine==Mag;k++)L.Tick();L.R.Release(L.P,EKeys::LeftMouseButton);
    for(int k=0;k<30&&(L.M->BurstLeft>0||(L.M->Flight&&L.M->Flight->Air.Num()));k++){L.Hold(Far,0);L.Tick();}
}
}
// T1. One person alone. Ten rounds at the chest and ten at the head, at 10, 50, 100 and 200 metres. Beyond the end of its reach a gun does nothing at all, on purpose.
static void Alone(std::initializer_list<int> Guns,const char* File,bool Behind=false){
    for(int g:Guns){
        Flat L(g);const size_t All=0;L.M->ThirdPerson=Behind;if(Behind)L.R.Run(1.2);L.R.Press(L.P,EKeys::RightMouseButton);L.R.Run(1.);std::string Line=Text("T1%s %-8s",Behind?" shoulder":"",Names_[g]);
        for(double Far:{10.,50.,100.,200.}){
            L.Post(Far);int Hits[2]={},Top=0;double Took=0;const bool In=Far*100<Arsenal::Fall(g).End;
            // The scatter of the gun is taken out: at two hundred metres it can be wider than a head and as wide as a chest, and this asks about the aim and the reach. T9 is about the scatter.
            for(int Head=0;Head<2;Head++)for(int i=0;i<10;i++){FFlight::Exact=true;const size_t From=Bench::Logs.size();Shoot(L,Far,Head!=0);FFlight::Exact=false;const auto C=Count(From);EXPECT(C.Fired>=1);EXPECT(C.Passed==1);Hits[Head]+=C.Applied>0;Top+=Head&&C.Head>0;Took+=C.Raw;}
            Line+=Text(" | %3.0f m: chest %2d/10 head %2d/10, %5.1f",Far,Hits[0],Hits[1],Took/20);
            if(In){EXPECT(Hits[0]==10);EXPECT(Hits[1]==10);EXPECT(Top==10);}else{EXPECT(Hits[0]+Hits[1]==0);}
        }
        std::printf("%s\n",Line.c_str());Keep((std::string(File)+"_"+Names_[g]).c_str(),All);
    }
}
TEST(reach_t1_alone_a){Alone({3,4,5},"T1a");}
TEST(reach_t1_alone_b){Alone({0,2,6},"T1b");}
TEST(reach_t1_alone_c){Alone({7,8},"T1c");}
TEST(reach_t1_alone_d){Alone({1,9},"T1d");}
TEST(reach_t1_alone_e){Alone({11,12},"T1f");}
TEST(reach_t1_alone_f){Alone({13},"T1g");}
// T9. The same with everything the gun does by itself. Forty rounds at the chest of somebody who stands, one by one, the sights at rest: how many of them does its own scatter let through?
static void Scatter(std::initializer_list<int> Guns){
    for(int g:Guns){
        Flat L(g);L.R.Press(L.P,EKeys::RightMouseButton);L.R.Run(1.);std::string Line=Text("T9 %-8s",Names_[g]);
        for(double Far:{50.,100.,200.}){
            if(Far*100>=Arsenal::Fall(g).End){Line+=Text(" | %3.0f m: out of reach",Far);continue;}
            L.Post(Far);FMath::RandInit(1000+g);int Hits=0;for(int i=0;i<40;i++){const size_t From=Bench::Logs.size();Shoot(L,Far,false);Hits+=Count(From).Applied>0;}
            Line+=Text(" | %3.0f m: %2d of 40",Far,Hits);if(Arsenal::ToolOf(g)!=1){EXPECT(Hits>=(Far<=100?38:28));}
        }
        std::printf("%s\n",Line.c_str());
    }
}
TEST(reach_t9_scatter_a){Scatter({0,2,3,4});}
TEST(reach_t9_scatter_b){Scatter({5,6,7,8});}
TEST(reach_t9_scatter_c){Scatter({11,12,13});}
TEST(reach_t1_from_the_shoulder){Alone({3,0},"T1e",true);}
// T2, T3, T4. A server without a screen and two people on other computers. The line between them is played here: what the shooter sees is as old as the way of the
// news, and what they do arrives just as late. The shooter aims at the middle of the picture they have. In the last ones both of them walk or run sideways meanwhile.
namespace {
struct Wire{
    Raid R{NM_DedicatedServer,false,TEXT("?Bots=0")};ARunner* A=nullptr;ARunner* B=nullptr;ARelayPilot* Pa=nullptr;double Half=0,Far=50,Go=0,Mine=0,T0=0;int Id=0,Gun=3;
    struct FNews{double When,Arrives;FVector Feet;Flesh::FShape Shape;float Yaw;};std::deque<FNews> News;struct FPull{double Arrives;FRotator Way;FVector From;double Seen;int Id;};std::deque<FPull> Sent;
    Wire(double Rtt,int G):Half(Rtt/2),Gun(G){
        Pa=R.Join(false);auto* Pb=R.Join(false);R.Run(.6);A=R.Man(0);B=R.Man(1);(void)Pb;A->Enter(0,0,0,1,0,false);R.Run(.2);B->Enter(0,0,0,2,0,false);R.Run(.4);
        for(auto* S:R.Find<ASentry>())S->Destroy();for(auto* C:R.Find<ABoxCache>())C->Destroy();Floor(R);R.Man(0)->Act(40+G);R.Run(.8);T0=R.W->Time_;
    }
    // Where somebody is who goes to and fro, at that moment.
    static double Sway(double T,double Speed){const double Turn=2.4,U=FMath::Fmod(FMath::Abs(T),2*Turn);return Speed*(U<Turn?U-Turn/2:1.5*Turn-U);}
    void Set(ARunner* W,double X,double Y,double V,float Yaw){W->SetActorLocation(FVector(X,Y,High+W->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+2));W->GetCharacterMovement()->Velocity=FVector(0,V,0);W->GetController()->SetControlRotation(FRotator(0,Yaw,0));W->SetActorRotation(FRotator(0,Yaw,0));W->TimeLeft=900;W->Invulnerable=0;}
    void Tick(double S=1/60.){
        const double T=R.W->Time_-T0;
        // The server has the shooter where they were half a line ago.
        Set(A,West,Sway(T-Half,Mine),Mine,0);Set(B,West+Far*100,Sway(T+.7,Go),Go,180);B->Hp=B->Maximum;B->Buffer=22;B->Fading=0;
        while(!Sent.empty()&&Sent.front().Arrives<=R.W->Time_+1e-6){const auto Q=Sent.front();Sent.pop_front();Pa->SetControlRotation(Q.Way);A->Aiming=true;A->RunBlend=0;A->Fired_Implementation(Q.Way,Q.From,float(Q.Seen),Q.Id,0);}
        R.Run(S-1e-5,S);
        News.push_back({R.W->Time_,R.W->Time_+Half,B->GetActorLocation()-FVector(0,0,B->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()),Flesh::Of(*B),float(B->GetActorRotation().Yaw)});while(News.size()>1&&News[1].Arrives<=R.W->Time_)News.pop_front();
    }
    void Pull(bool Head){
        const auto& N=News.front();const double T=R.W->Time_-T0;const FVector Eye(West,Sway(T,Mine),High+2+159);
        const FVector At=N.Feet+FRotator(0,N.Yaw,0).RotateVector(Head?N.Shape.Skull:FMath::Lerp(N.Shape.Hips,N.Shape.Neck,.55));Sent.push_back({R.W->Time_+Half,(At-Eye).Rotation(),Eye,N.When,++Id});
    }
};
void Line(const char* Name,double Rtt,double Go,double Mine,std::initializer_list<int> Guns,std::string& Note){
    for(int g:Guns){
        Wire W(Rtt,g);const size_t All=0;W.Go=Go;W.Mine=Mine;std::string Out=Text("%s %-8s",Name,Names_[g]);
        for(double Far:{10.,50.,100.,200.}){
            if(Far*100>Arsenal::Fall(g).End)continue;
            W.Far=Far;for(int k=0;k<40;k++)W.Tick();int Hits[2]={};std::string Why;
            for(int Head=0;Head<2;Head++)for(int i=0;i<10;i++){
                W.A->Magazine=W.A->MagSize();W.A->WrenHeat=0;W.A->WeaponReady=0;W.A->BurstLeft=0;W.A->Rise=W.A->SidePull=0;W.A->Feel.Climb=W.A->Feel.Swerve=0;const bool Was=FFlight::Exact;FFlight::Exact=true;const size_t From=Bench::Logs.size();W.Pull(Head!=0);for(int k=0;k<52+i%5;k++)W.Tick();FFlight::Exact=Was;
                const auto C=Count(From);Hits[Head]+=C.Applied>0;EXPECT(C.Passed==1);Why+=C.Reasons;
            }
            Out+=Text(" | %3.0f m: chest %2d/10 head %2d/10",Far,Hits[0],Hits[1]);EXPECT(Hits[0]==10);EXPECT(Hits[1]==10);if(!Why.empty())Out+=" "+Why;
        }
        std::printf("%s\n",Out.c_str());std::string File(Name);while(File.back()==' ')File.pop_back();Keep((File+"_"+Names_[g]).c_str(),All);
    }
    Note="a server and two people on other computers";
}
}
TEST(reach_t2_two_clients){Line("T2 server ",0,0,0,{3,0,2},Note);}
TEST(reach_t3_late_a){Line("T3 +150 ms",.15,0,0,{3,8},Note);}
TEST(reach_t3_late_b){Line("T3 +150 ms",.15,0,0,{6,7},Note);}
TEST(reach_t4_sideways_a){Line("T4 walks  ",.15,414,0,{3,0},Note);}
TEST(reach_t4_sideways_b){Line("T4 runs   ",.15,636,0,{3,2},Note);}
TEST(reach_t4_both_sideways){FFlight::Exact=true;Line("T4 both   ",.15,414,414,{3,8},Note);FFlight::Exact=false;Note+=", the cone that walking opens is left out here";}
// A bumpy line holds rounds back and delivers them in heaps. None of them may get lost, and still nobody shoots faster than the gun.
TEST(reach_t3_in_heaps){
    Wire W(.15,3);W.Far=30;for(int k=0;k<40;k++)W.Tick();W.A->Magazine=W.A->MagSize();const size_t From=Bench::Logs.size();double Next=W.R.W->Time_;const double Gap=W.A->FireGap();int Sent=0;
    for(int k=0;k<150;k++){while(W.R.W->Time_>=Next&&Sent<20){W.Pull(false);W.Sent.back().Arrives+=(Sent%4<3?(3-Sent%4)*Gap:0);Next+=Gap;Sent++;}W.Tick();}
    const auto C=Count(From);Note=Text("20 rounds in heaps of four: %d let through, %d met the body. %s",C.Passed,C.Body,C.Reasons.c_str());EXPECT(C.Passed==20);EXPECT(C.Body==20);
    // Somebody who cheats and sends a hundred at once.
    for(int k=0;k<30;k++)W.Tick();W.A->Magazine=W.A->MagSize();const size_t Then=Bench::Logs.size();for(int i=0;i<100;i++)W.Pull(false);for(int k=0;k<30;k++)W.Tick();const auto Bad=Count(Then);EXPECT(Bad.Passed<=5);Note+=Text(" A hundred at once: %d let through",Bad.Passed);
}
// T5. A round flies as long as it is meant to and not a step further, stops at walls, and none of them stays in the air for ever.
TEST(reach_t5_how_long_a_round_lives){
    for(int g=0;g<Arsenal::Count;g++){
        if(g==Arsenal::Lamp)continue;Flat L(g);L.R.Press(L.P,EKeys::RightMouseButton);L.R.Run(1.);L.M->Magazine=L.M->MagSize();const size_t From=Bench::Logs.size();L.P->SetControlRotation(FRotator(12,0,0));L.Tick();
        const int Mag=L.M->Magazine;L.R.Press(L.P,EKeys::LeftMouseButton);for(int k=0;k<12&&L.M->Magazine==Mag;k++)L.Tick();L.R.Release(L.P,EKeys::LeftMouseButton);L.R.Run(1.);
        double End=0,Flew=0;int n=0;for(size_t i=From;i<Bench::Logs.size();i++){const std::string S=Bench::Narrow(Bench::Logs[i]);const size_t a=S.find("END RANGE at=");if(a==std::string::npos)continue;n++;End=std::atof(S.c_str()+a+13);Flew=std::atof(S.c_str()+S.find("flew=")+5);EXPECT_NEAR(End,Arsenal::Fall(g).End,1.);}
        const double Due=Arsenal::Fall(g).End/(Arsenal::Handle(g).Speed*100.);std::printf("T5 %-8s ends at %.1f m after %.3f s (due %.3f), %d of its rounds, %d left in the air\n",Names_[g],End/100,Flew,Due,n,L.M->Flight->Air.Num());
        EXPECT(n>=1);EXPECT(L.M->Flight->Air.Num()==0);EXPECT(Flew<Due+.034);EXPECT(Flew>Due-.034);
        // And into a wall thirty metres away.
        auto* Wall=L.R.W->SpawnActor<AStaticMeshActor>(FVector(West+3010,0,High+200),FRotator::ZeroRotator);Wall->GetStaticMeshComponent()->SetStaticMesh(DW::Shape(0));Wall->GetStaticMeshComponent()->SetRelativeScale3D(FVector(.2,20,12));L.R.Run(.5);
        Flat& K=L;K.Post(40);const size_t Then=Bench::Logs.size();Shoot(K,40,false);const auto C=Count(Then);EXPECT(C.Wall>=1);EXPECT(C.Applied==0);
    }
}
// The falloff written out once more by hand: full up to, middle and its share, floor from and its share, end. In metres.
struct FHandTable{double Near,Mid,At,Far,Floor,End,Power;};
static const FHandTable Hand_[Arsenal::Count]={{60,100,.85,150,.70,240,28},{9,17,.60,26,.16,60,18},{200,200,1,200,1,250,112},{50,80,.82,110,.65,240,20},{45,75,.80,105,.60,240,15.5},{25,45,.72,70,.50,160,8.5},{70,110,.85,150,.70,240,63},{12,25,.50,45,.25,120,8},{60,100,.86,140,.72,240,34},{8,15.5,.58,23,.16,55,13},{0,0,1,0,1,0,0},{65,100,.90,140,.80,240,62},{55,90,.80,130,.62,240,26},{15,35,.50,50,.35,80,46}};      // the PRISM has two ways to shoot and a table of its own, in prism.cpp
static double ByHand(int g,double M){const auto& T=Hand_[g];if(M>T.End)return 0;if(M<=T.Near)return 1;if(M<T.Mid)return 1+(T.At-1)*(M-T.Near)/(T.Mid-T.Near);if(M<T.Far)return T.At+(T.Floor-T.At)*(M-T.Mid)/(T.Far-T.Mid);return T.Floor;}
// T6. The damage is the one in the table. The table here is written out by hand, so that the game is not measured with its own ruler.
TEST(reach_t6_damage_is_the_table){
    int Lines=0,Wrong=0;
    for(int g=0;g<Arsenal::Count;g++){
        if(g==Arsenal::Lamp)continue;Flat L(g);L.R.Press(L.P,EKeys::RightMouseButton);L.R.Run(1.);std::string Line=Text("T6 %-8s",Names_[g]);const auto& T=Hand_[g];
        for(double Far:{5.,(T.Near+T.Mid)*.5,(T.Mid+T.Far)*.5,(T.Far+T.End)*.5}){
            L.Post(Far);const float Had=L.T->Hull;const size_t From=Bench::Logs.size();Shoot(L,Far,false);double Sum=0,At_=0,Share=0;
            for(size_t i=From;i<Bench::Logs.size();i++){
                const std::string S=Bench::Narrow(Bench::Logs[i]);if(S.find(" DAMAGE ")==std::string::npos)continue;auto Num=[&](const char* W){return std::atof(S.c_str()+S.find(W)+std::strlen(W));};
                const double Base=Num("base="),At=Num(" in=")/100,Fall=Num("falloff="),Place=Num(" x"),Raw=Num("raw=");Lines++;const double Due=Base*ByHand(g,At)*Place;if(FMath::Abs(Raw-Due)>.02||FMath::Abs(Fall-ByHand(g,At))>.0008||FMath::Abs(Base-T.Power)>.01){Wrong++;std::printf("T6 %s: %.2f m due %.3f got %.3f\n",Names_[g],At,Due,Raw);}Sum+=Raw;At_=At;Share=Fall;
            }
            Line+=Text(" | %5.1f m x%.3f = %6.2f",At_,Share,Sum);EXPECT(Sum>0);EXPECT_NEAR(double(Had)-L.T->Hull,Sum,.02);
        }
        std::printf("%s\n",Line.c_str());
    }
    EXPECT(Wrong==0);
    // A person loses exactly what the rounds weigh together, fractions and all: forty rounds of 2.37 points are 94.8. The light plate takes 40 of them and holds back 16; 78.8 reach the body.
    Raid R(NM_ListenServer,false,TEXT("?Bots=0"));R.Join(true);R.Join(false);R.Run(.6);auto* A=R.Man(0);auto* N=R.Man(1);A->Enter(0,0,0,1,0,false);R.Run(.2);N->Enter(0,0,0,2,0,false);R.Run(.3);N->Invulnerable=0;
    const int32 Whole=N->Hp+N->Buffer;for(int i=0;i<40;i++)N->TakeHit(2.37f,A);Note=Text("%d rounds, %d not as in the table written by hand. A person: forty times 2.37 points: %d gone",Lines,Wrong,Whole-N->Hp-N->Buffer);EXPECT(N->Buffer==0);EXPECT(N->Hp==100-78);
}
// T7. The edge of the reach, and the thing that was broken: somebody who crosses at a guard's pace, with the crosshair on the chest one sees.
TEST(reach_t7_edge){
    for(int g:{0,3,5,7}){
        Flat L(g);L.R.Press(L.P,EKeys::RightMouseButton);L.R.Run(1.);const double End=Arsenal::Fall(g).End/100;int In=0,Out=0;
        L.Post(End-1);for(int i=0;i<10;i++){const size_t From=Bench::Logs.size();Shoot(L,End-1,false);In+=Count(From).Applied>0;}
        L.Post(End+1);for(int i=0;i<10;i++){const size_t From=Bench::Logs.size();Shoot(L,End+1,false);Out+=Count(From).Applied>0;}
        std::printf("T7 %-8s a metre before its end (%.0f m) %d/10, a metre behind it %d/10\n",Names_[g],End,In,Out);EXPECT(In==10);EXPECT(Out==0);
    }
}
static double Streak_(int g,double Far,double Speed,double Step,int& All){
    Flat L(g);L.Post(Far);double Y=0,Way=1;L.R.Press(L.P,EKeys::RightMouseButton);L.R.Run(1.0);L.M->Magazine=L.M->MagSize();const size_t From=Bench::Logs.size();
    FMath::RandInit(4711);                                 // the same dice for both. Forty rounds with dice of their own can differ by fifteen in a hundred out of pure luck
    for(double t=0;t<3.6;t+=Step){
        Y+=Way*Speed*Step;if(FMath::Abs(Y)>300)Way=-Way;
        // The hand follows what the last picture showed.
        L.Look(L.Spot(false));L.Hold(Far,Y);if(t>=.2&&t<.2+Step)L.R.Press(L.P,EKeys::LeftMouseButton);if(t>=3.1&&t<3.1+Step)L.R.Release(L.P,EKeys::LeftMouseButton);
        if(L.M->Magazine<4)L.M->Magazine=L.M->MagSize();L.Tick(Step);
    }
    const auto C=Count(From);All=C.Body+C.Wall+C.Range;return All?100.*C.Body/All:0;
}
// Three seconds with the finger on the trigger, at somebody who stands and at somebody who crosses. The cone of the gun is the same for both, so the hits have to be the same too.
static void Crossing(std::initializer_list<int> Guns,double Speed,double Step=1/60.){
    for(int g:Guns){
        std::string Line=Text("T7 %-8s stands / crosses at %3.0f cm/s, %2.0f pictures a second",Names_[g],Speed,1/Step);
        for(double Far:{10.,25.,50.,75.,100.}){int A=0,B=0;const double Stands=Streak_(g,Far,0,Step,A),Goes=Streak_(g,Far,Speed,Step,B);Line+=Text(" | %3.0f m %3.0f/%3.0f%%",Far,Stands,Goes);EXPECT(Goes>=Stands-(A<20?1:13));}
        std::printf("%s\n",Line.c_str());
    }
}
TEST(reach_t7_crossing_a){Crossing({3},394);}
TEST(reach_t7_crossing_b){Crossing({2,5},394);}
TEST(reach_t7_crossing_c){Crossing({0,7},394);}
TEST(reach_t7_crossing_d){Crossing({4,8},636);}
TEST(reach_t7_crossing_slow_computer){Crossing({3,0},394,1/20.);}
// What it means in a fight: a hand that pulls against the climb, the crosshair on the chest, somebody of another crew who stands there in a plain coat. Seconds from the first shot,
// and how many rounds it took. The two guns everybody is lent have to do it within one magazine at fifty metres.
static void Down(std::initializer_list<int> Guns){
    for(int g:Guns){
        std::string Line=Text("T8 %-8s",Names_[g]);
        for(double Far:{10.,25.,50.,75.}){
            Raid R(NM_ListenServer,false,TEXT("?Bots=0"));auto* P=R.Join(true);R.Join(false);R.Run(.6);auto* A=R.Man(0);auto* N=R.Man(1);A->Enter(0,0,0,1,0,false);R.Run(.2);N->Enter(0,0,0,2,0,false);R.Run(.3);for(auto* S:R.Find<ASentry>())S->Destroy();for(auto* C:R.Find<ABoxCache>())C->Destroy();Floor(R);A->ThirdPerson=false;P->Page(0);
            auto Set=[&](ARunner* W,double X,float Yaw){W->SetActorLocation(FVector(X,0,High+96));W->GetCharacterMovement()->Velocity=FVector::ZeroVector;W->TimeLeft=900;W->Invulnerable=0;W->SetActorRotation(FRotator(0,Yaw,0));};
            Set(A,West,0);Set(N,West+Far*100,180);A->Act(40+g);R.Run(1.);R.Press(P,EKeys::RightMouseButton);for(int k=0;k<60;k++){Set(A,West,0);Set(N,West+Far*100,180);R.Run(1/60.-1e-5,1/60.);}
            const size_t From=Bench::Logs.size();A->Magazine=A->MagSize();const int Mag=A->Magazine;double T0=-1,T=0;int Used=0,Last=Mag;R.Press(P,EKeys::LeftMouseButton);
            for(T=R.W->Time_;R.W->Time_-T<6&&N->Active&&N->Fading<=0;){
                Set(N,West+Far*100,180);const auto S=Flesh::Of(*N);const FVector At=N->GetActorLocation()-FVector(0,0,N->GetCapsuleComponent()->GetScaledCapsuleHalfHeight())+FRotator(0,180,0).RotateVector(FMath::Lerp(S.Hips,S.Neck,.55));const FRotator Want=(At-A->ViewOrigin()).Rotation(),Now=A->HeldAim(),Is=P->GetControlRotation();
                P->SetControlRotation(FRotator(Is.Pitch+FRotator::NormalizeAxis(Want.Pitch-Now.Pitch)*.6,Is.Yaw+FRotator::NormalizeAxis(Want.Yaw-Now.Yaw)*.6,0));R.Run(1/60.-1e-5,1/60.);if(A->Magazine<Last){Used+=Last-A->Magazine;if(T0<0)T0=R.W->Time_;}Last=A->Magazine;
                if(Arsenal::ToolOf(g)!=3){R.Release(P,EKeys::LeftMouseButton);R.Run(1/60.-1e-5,1/60.);if(A->Magazine<Last)Used+=Last-A->Magazine;Last=A->Magazine;R.Press(P,EKeys::LeftMouseButton);}
            }
            (void)From;const bool Gone=!N->Active||N->Fading>0;Line+=Gone?Text(" | %2.0f m %.2f s, %2d of %d",Far,R.W->Time_-T0,Used,Mag):Text(" | %2.0f m still standing after %d",Far,Used);
            if(g==3||g==4){if(Far<=50){EXPECT(Gone);EXPECT(Used<=Mag);}}
        }
        std::printf("%s\n",Line.c_str());
    }
}
TEST(reach_t8_how_long_a){Down({3,4,5});}
TEST(reach_t8_how_long_b){Down({0,2,6});}
TEST(reach_t8_how_long_c){Down({7,8});}
TEST(reach_t8_how_long_d){Down({1,9});}
TEST(reach_t8_how_long_e){Down({11,12});}
TEST(reach_t8_how_long_f){Down({13});}
// The body one sees is the body that gets hit: the middle of the drawn head and chest, in everything a person or a guard does.
TEST(reach_body_guard){
    for(int Grade:{0,1}){
        Flat L(2);int Hits[4]={},Tries=0;const TCHAR* Bones[4]={TEXT("head"),TEXT("spine_03"),TEXT("pelvis"),TEXT("calf_l")};auto* T=L.R.Mode->Post(FVector(West+1000,0,High),180,Grade,0,true);
        for(int k=0;k<360;k++){
            L.M->Invulnerable=1e6;L.M->Hp=100;T->Hull=1e6;L.Tick();if(k<60||k%6)continue;Tries++;
            for(int b=0;b<4;b++){const FTransform B=T->HostBody->GetSocketTransform(Bones[b]);const FVector At=B.GetLocation()+(b?FVector::ZeroVector:B.GetRotation().GetAxisX()*8.),Eye=L.M->ViewOrigin(),Way=(At-Eye).GetSafeNormal();double T_=0;const auto Part=Flesh::Meets(Flesh::Of(*T),T->Feet(),T->GetActorRotation().Yaw,Eye,Way,0,T_);if(b?Part!=Flesh::Miss:Part==Flesh::Head)Hits[b]++;}
        }
        std::printf("guard %d: of %d looks at its drawn head %d hit, chest %d, hips %d, knee %d\n",Grade,Tries,Hits[0],Hits[1],Hits[2],Hits[3]);EXPECT(Hits[0]>=Tries*.95);for(int b=1;b<4;b++)EXPECT(Hits[b]==Tries);
    }
}
static void Seen(int From,int To){
    const char* Ways[]={"stands","walks","runs","crouches","slides","rolls"};
    for(int w=From;w<To;w++){
        Raid R(NM_Standalone,true,TEXT("?Bots=0"));auto* P=R.Join(true);R.Run(.6);Stage::Paths(UWalkMap::Of(R.Mode));P->Pick(0);R.Run(.6);for(auto* S:R.Find<ASentry>())S->Destroy();auto* M=R.Man(0);M->ThirdPerson=true;M->SetActorLocation(FVector(2800,0,96));P->SetControlRotation(FRotator(0,0,0));R.Run(.3);
        if(w==1||w==2||w==4)R.Press(P,EKeys::W);if(w==2||w==4)R.Press(P,EKeys::LeftShift);if(w==3)R.Press(P,EKeys::C);R.Run(w==4?.9:.8);if(w==4){R.Press(P,EKeys::C);R.Run(.1);}if(w==5){R.Press(P,EKeys::LeftAlt);R.Run(.1);}
        int Hits[4]={},n=0;double Low=1e9;const TCHAR* Bones[4]={TEXT("head"),TEXT("spine_03"),TEXT("pelvis"),TEXT("calf_l")};
        for(int k=0;k<(w>=4?24:60);k++){
            R.Run(1/60.-1e-5,1/60.);n++;const FVector Feet=M->GetActorLocation()-FVector(0,0,M->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
            for(int b=0;b<4;b++){const FTransform B=M->GetMesh()->GetSocketTransform(Bones[b]);const FVector At=B.GetLocation()+(b?FVector::ZeroVector:B.GetRotation().GetAxisX()*8.),Eye=M->GetActorLocation()+FRotator(0,140,0).Vector()*1000+FVector(0,0,60),Way=(At-Eye).GetSafeNormal();double T=0;Low=FMath::Min(Low,At.Z-Feet.Z);
                const auto Part=Flesh::Meets(Flesh::Of(*M),Feet,M->GetActorRotation().Yaw,Eye,Way,0,T);if(b?Part!=Flesh::Miss:Part==Flesh::Head)Hits[b]++;}
        }
        std::printf("somebody who %-8s: of %d looks head %d, chest %d, hips %d, knee %d hit; the lowest of them %.0f cm above the floor\n",Ways[w],n,Hits[0],Hits[1],Hits[2],Hits[3],Low);
        EXPECT(Hits[0]>=n*.9);for(int b=1;b<4;b++)EXPECT(Hits[b]>=n*.95);EXPECT(Low>-6);
    }
}
TEST(reach_body_courier_a){Seen(0,3);}
TEST(reach_body_courier_b){Seen(3,6);}
