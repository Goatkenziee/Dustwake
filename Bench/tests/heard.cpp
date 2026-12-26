// Is every sound of the bank really used by the game? These tests go through every call that makes a noise and write down which takes began.
// Bench/heard.py puts the lists together and names what nobody has ever heard.
#include "stage.h"
#define private public
#define protected public
#include "Hearing.h"
#undef private
#undef protected
#include "Physic.h"
#include "Earshot.h"
#include "Kettle.h"
#include "Diapason.h"
#include "Vielle.h"
#include "Loose.h"
#include "Haul.h"
#include "Mind.h"
#include "Press.h"
#include "Story.h"
#include "FeelState.h"
#include "Works.h"
#include "EngineUtils.h"
#include "Raid.h"
#include "Walk.h"
#include "Palette.h"
#include <filesystem>
#include <fstream>
#include <vector>
using namespace Stage;
namespace {
constexpr int Rate=48000;
std::vector<int> Times;
void Count(int32 Take,float,float,bool,const FVector*,float){if(Take>=0&&Take<int32(Times.size()))Times[size_t(Take)]++;}
// A bank of short clicks is enough: what counts is which take begins.
void Quiet(){
    TArray<uint8> Raw;auto Word=[&](uint32 V){const int At=Raw.Num();Raw.SetNum(At+4);std::memcpy(&Raw[At],&V,4);};
    Word(0x31594D46u);Word(Rate);Word(Foundry::Total);
    for(int t=0;t<Foundry::Total;t++){const int N=2400;Word(uint32(N));const int At=Raw.Num();Raw.SetNum(At+N*2);auto* S=reinterpret_cast<int16*>(&Raw[At]);for(int i=0;i<N;i++)S[i]=int16((i*7919+t*131)%6000-3000);}
    UHearing::Offer(MoveTemp(Raw));
}
struct FBook{
    std::string Name;Raid R;ARelayPilot* P;ARunner* M;UHearing* H;std::vector<float> Out;std::string Mute;
    explicit FBook(const char* N,const TCHAR* Options=TEXT("?Bots=0")):Name(N),R(NM_ListenServer,true,Options),P(R.Join(true)),M(nullptr),H(nullptr){
        R.Run(.4);Stage::Paths(UWalkMap::Of(R.Mode));P->Pick(0);R.Run(.6);M=R.Man(0);M->Maximum=M->Hp=100000;M->Invulnerable=1e6;M->TimeLeft=1e6;R.Mode->SendClock=99;
        Quiet();H=NewObject<UHearing>(P);H->OpenBank();H->Start();P->Hearing=H;Times.assign(size_t(Foundry::Total),0);UHearing::Spy=Count;
    }
    ~FBook(){
        UHearing::Spy=nullptr;std::filesystem::create_directories("Saved/Bench/heard");std::ofstream F("Saved/Bench/heard/"+Name+".txt");
        for(size_t i=0;i<Times.size();i++)if(Times[i])F<<i<<' '<<Times[i]<<'\n';
    }
    void Hear(double S=.05){const int N=int(S*Rate)*2;Out.resize(size_t(N));H->Gen_->OnGenerateAudio(Out.data(),N);}
    void Try(const char* What,TFunction<void()> Do){const uint32 Was=H->Asked();Do();if(H->Asked()==Was)Mute+=std::string(" ")+What;Hear();}
    int Heard()const{int n=0;for(int t:Times)n+=t>0;return n;}
};
}
// All fourteen guns, in one's own hands and in somebody else's, near and far.
TEST(heard_guns){
    FBook B("guns");auto* M=B.M;const FVector To=M->GetActorLocation()+M->GetActorForwardVector()*900;auto* O=B.R.W->SpawnActor<ARunner>(To+FVector(0,300,0),FRotator::ZeroRotator);EXPECT(O);
    for(ARunner* Who:{M,O})for(int g=0;g<Arsenal::Count;g++){
        Who->Tool=g;for(int k=0;k<8&&Who->GunId()!=g;k++)Who->Kit=k;
        for(int s=0;s<5;s++)B.Try("shot",[&]{Ear::Shot(Who,g,To,s);});B.Try("shutter shut",[&]{Ear::Shot(Who,g,To,2,1);});
        for(int s=0;s<5;s++)B.Try("reload",[&]{Ear::Load(Who,s);});B.Try("draw",[&]{Ear::Draw(Who);});B.Try("dry",[&]{Ear::Dry(Who);});
        for(int s:{3,4}){Ear::Lands(Who,To,FVector(1,0,0),s);B.Hear();}
        uint32 Id=0;Ear::Shutter(Who,Id,true,.6f);Ear::Shutter(Who,Id,false,0);for(bool Heavy:{false,true}){Ear::Runs(Who,Id,true,.7f,Heavy);Ear::Runs(Who,Id,false,0,Heavy);}Ear::Steam(Who);B.Hear();
    }
    // The same guns from far away, in a hall and under the sky.
    for(const FVector& Far:{FVector(4200,900,96),FVector(2600,-1500,96),FVector(-4800,-1900,96),FVector(9000,3000,96)}){M->SetActorLocation(FVector(-5800,0,96));O->SetActorLocation(Far);B.R.Run(.1);for(int g=0;g<Arsenal::Count;g++){O->Tool=g;for(int k=0;k<8&&O->GunId()!=g;k++)O->Kit=k;Ear::Shot(O,g,Far+FVector(500,0,0),2);B.Hear();}}
    for(const FVector& Mine:{FVector(5000,0,96),FVector(-4000,-1700,96)}){M->SetActorLocation(Mine);O->SetActorLocation(Mine+FVector(1200,0,0));B.R.Run(.1);for(ARunner* Who:{M,O})for(int g=0;g<Arsenal::Count;g++){Who->Tool=g;for(int k=0;k<8&&Who->GunId()!=g;k++)Who->Kit=k;Ear::Shot(Who,g,Mine+FVector(500,0,0),2);B.Hear();}}
    Note=Text("%d of %d takes%s%s",B.Heard(),int(Foundry::Total),B.Mute.empty()?"":", silent:",B.Mute.c_str());EXPECT(B.Mute.empty());
}
// Everything hands, feet, pockets, letters and thrown furniture do.
TEST(heard_hands){
    FBook B("hands");auto* M=B.M;const FVector Home=M->GetActorLocation(),To=M->GetActorLocation()+M->GetActorForwardVector()*700;auto* O=B.R.W->SpawnActor<ARunner>(To+FVector(0,200,0),FRotator::ZeroRotator);
    for(ARunner* Who:{M,O}){
        for(int k=0;k<=int(Ear::Thud);k++)B.Try("move",[&]{Ear::Move(Who,Ear::EMove(k));});for(int k=0;k<6;k++)B.Try("up onto a ledge",[&]{Ear::Move(Who,Ear::Grab,.9f);});for(int k=0;k<=int(Physic::Push);k++)B.Try("satchel",[&]{Ear::Tend(Who,k);});
        for(int k=0;k<3;k++){uint32 Id=0;B.Try("goes on",[&]{Ear::Keep(Who,k,Id,true);});Ear::Keep(Who,k,Id,false);}
        for(int k=0;k<5;k++)B.Try("relay",[&]{Ear::Relay(Who,k,Who->GetActorLocation());});
        for(int k=0;k<=int(Ear::Skip);k++)B.Try("chain",[&]{Ear::Chain(Who,Ear::EChain(k),To);});
        B.Try("bell",[&]{Ear::Rings(Who,Who->GetActorLocation());});for(float Kilos:{3.f,14.f,55.f})B.Try("heave",[&]{Ear::Heaves(Who,Kilos);});B.Try("landing",[&]{Ear::Land(Who,700);});B.Try("landing",[&]{Ear::Land(Who,1300);});
    }
    // Feet on everything one can stand on in the building.
    for(const FVector& At:{FVector(-8000,0,96),FVector(-6000,0,96),FVector(-5600,-1200,96),FVector(-3000,3400,96),FVector(500,3500,96),FVector(5000,0,96),FVector(-4800,4870,696),FVector(-7000,-2400,576),FVector(-5800,3300,696),FVector(8600,-4200,96),FVector(-900,-700,96),FVector(1000,0,96)}){M->SetActorLocation(At);B.R.Run(.1);for(int b=0;b<4;b++){Ear::Step(M,b,b>2);B.Hear(.02);}Ear::Land(M,900);}
    M->SetActorLocation(Home);B.R.Run(.1);
    for(int k=0;k<4;k++){const bool Sky=k&1,Distress=k&2;B.Try("flare",[&]{Ear::Flare(M,To,Sky,Distress,false);});}B.Try("flare",[&]{Ear::Flare(M,To,true,false,true);});
    for(int k:{0,1,2,3,4,5,6,8,10,11,12,13,14,15,16,17,18})B.Try("note",[&]{Ear::Note(M,k);});for(int r=-1;r<5;r++)for(int h=0;h<4;h++)B.Try("find",[&]{Ear::Found(M,r,h);});
    for(int k=0;k<=int(Ear::Bad);k++)B.Try("menu",[&]{Ear::Ui(M,Ear::EUi(k));});
    B.Try("letter",[&]{Ear::Unfold(M);});{const FString Text=TEXT("The bell on the ward rang at nine and nobody came.");for(int i=0;i<Text.Len();i+=2){Ear::Types(M,Text,i,i+2);B.R.Run(.05);B.Hear();}}
    B.R.Run(.2);B.Try("organ",[&]{Ear::Sings(M,true,FVector(-3400,4870,700));});Ear::Sings(M,false,FVector::ZeroVector);{uint32 Id=0;B.Try("red flare",[&]{Ear::Hiss(M,To,Id,true);});Ear::Hiss(M,To,Id,false);}
    for(int i=0;i<Loose::Num();i++){const auto& K=Loose::Kind(i);for(float Hard:{160.f,500.f,1400.f})B.Try("crash",[&]{Ear::Crash(M,K.Stuff,To,Hard,K.Kilos);});B.Try("torn off",[&]{Ear::Torn(M,To,K.Kilos);});if(K.Stuff==Loose::Wood||K.Stuff==Loose::Frail)B.Try("breaks",[&]{Ear::Breaks(M,K.Stuff,To);});}
    for(double L:{800.,4000.,9000.})for(bool Big:{false,true})B.Try("blast",[&]{Ear::Blast(M,M->GetActorLocation()+FVector(L,0,0),Big);});for(bool Gas:{false,true}){uint32 Id=0;B.Try("rolls",[&]{Ear::Moves(M,Gas?Loose::Gas:Loose::Drum,To,Id,300,Gas);});Ear::Moves(M,Loose::Steel,To,Id,0,false);}
    Note=Text("%d takes, %d kinds of loose things%s%s",B.Heard(),Loose::Num(),B.Mute.empty()?"":", silent:",B.Mute.c_str());EXPECT(B.Mute.empty());
}
// Every machine in the building, and her.
TEST(heard_machines){
    FBook B("machines",TEXT("?Bots=1"));auto* M=B.M;const FVector To=M->GetActorLocation()+M->GetActorForwardVector()*900,C=To+FVector(0,0,40),Eye=M->GetActorLocation();
    for(int g:{0,1,2,3,5,6}){
        auto* G=B.R.Mode->Post(To-FVector(0,0,90),0,g,g%4,true);EXPECT(G);if(!G)continue;
        if(g>=5){for(int k:{3,6})B.Try("machine thinks",[&]{Ear::Spark(G,k,C,Eye);});}
        else{for(int k:{0,2,3,4,5,6})B.Try("machine",[&]{Ear::Spark(G,k,C,Eye);});for(int b=0;b<4;b++)B.Try("tread",[&]{Ear::Tread(G,C,b,1);});if(g>=2){B.Try("clank",[&]{Ear::Clank(G,C,2,false);});B.Try("fall",[&]{Ear::Clank(G,C,2,true);});}else{B.Try("hit",[&]{Ear::Struck(G,false);});B.Try("death",[&]{Ear::Struck(G,true);});}}
        if(auto* K=Cast<AKettle>(G)){for(int k=0;k<=int(AKettle::Cold);k++)B.Try("kettle",[&]{Ear::Kettle(K,uint8(k),To,1);});B.Try("tap",[&]{Ear::Kettle(K,64,To,1);});}
        if(auto* D=Cast<ADiapason>(G))for(const FVector& End:{FVector(700,0,0),FVector(3000,0,0),FVector(7000,0,0)})for(int k=0;k<=int(ADiapason::Planted);k++)B.Try("diapason",[&]{Ear::Diapason(D,uint8(k),To,To+End);});
        // It lives for a moment, so that what goes on by itself is heard too: breath, wheels, the drum on the floor, a jet of flame.
        G->Stage=1;for(int i=0;i<40;i++){if(g==1||g==3)G->Plume=.5f;B.R.Run(.1);B.Hear();}G->Destroy();
    }
    for(const FVector& Far:{FVector(5000,-2800,96),FVector(1500,1500,96)}){if(auto* D=Cast<ADiapason>(B.R.Mode->Post(Far-FVector(0,0,90),0,6,0,true))){for(double L:{700.,3000.,7000.}){Ear::Diapason(D,uint8(ADiapason::Note),Far,Far+FVector(L,0,0));B.Hear();}D->Destroy();}}
    AVielle* V=nullptr;for(auto* X:B.R.Find<AVielle>())V=X;EXPECT(V);
    if(V){for(int k=0;k<=int(Ear::HDeath);k++)B.Try("hunter",[&]{Ear::Hunter(V,Ear::EHunter(k),To,1);});V->SetActorLocation(To+FVector(300,0,0));for(int a=0;a<10;a++){V->Act=uint8(a);for(int i=0;i<16;i++){V->SetActorLocation(To+FVector(300,0,0));V->Act=uint8(a);B.R.Run(.1);B.Hear();}}}
    Note=Text("%d takes%s%s",B.Heard(),B.Mute.empty()?"":", silent:",B.Mute.c_str());EXPECT(B.Mute.empty());
}
// All six ways out with somebody on them, a walk through the rooms, and the bells of the last call.
TEST(heard_ways){
    FBook B("ways");auto* M=B.M;auto* S=ARaidState::Of(M);auto* P=B.P;std::string Off;
    for(int N=1;N<=6;N++){
        if(!M->Active){P->Profile->Pockets=0;P->Pick(0);B.R.Run(.5);M=B.R.Man(0);}M->Maximum=M->Hp=100000;M->Invulnerable=1e6;M->TimeLeft=1e6;M->Landed=9;B.R.Mode->SendClock=99;if(S->Age()<ARaidState::Late+10)B.R.W->Time_+=ARaidState::Late+10-S->Age();
        if(N>4&&!M->HasKey()){M->Things.Add(uint8(Haul::Key));M->Cargo++;M->Value+=Haul::Worth(uint8(Haul::Key));}
        if(N>4){const auto H=Site::Hatches[N-5];M->TeleportTo(H.At()+FRotator(0,H.Yaw+180,0).RotateVector(FVector(60,0,0))+FVector(0,0,100),FRotator::ZeroRotator);}else M->TeleportTo(DW::Exit(N)+FVector(0,0,110),FRotator::ZeroRotator);
        B.R.Run(.6,1/60.);const uint32 Was=B.H->Asked();const int Known=B.Heard();B.R.Press(P,EKeys::E);B.R.Run(.1);B.R.Release(P,EKeys::E);
        for(int i=0;i<200&&M->Active;i++){M->Invulnerable=1e6;B.R.Mode->SendClock=99;for(auto* G:B.R.Find<ASentry>())if(G->Grade<3)G->Destroy();B.R.Run(.1);B.Hear();}
        B.R.Run(.5);B.Hear();if(M->Active||B.H->Asked()==Was)Off+=Text(" %d",N);Note+=Text("way %d: %u sounds, %d new; ",N,B.H->Asked()-Was,B.Heard()-Known);
    }
    if(!M->Active){P->Profile->Pockets=0;P->Pick(0);B.R.Run(.5);M=B.R.Man(0);M->Maximum=M->Hp=100000;}
    // Through the rooms: every one of them has its own air, its own drips and its own creaks.
    for(const auto& Q:Site::Rooms){M->Invulnerable=1e6;M->TimeLeft=1e6;B.R.Mode->SendClock=99;M->SetActorLocation(FVector((Q.X0+Q.X1)*.5,(Q.Y0+Q.Y1)*.5,Q.Z0+96));for(int k=0;k<8;k++){B.R.Run(.1);B.Hear(.02);}}
    for(double At:{double(ARaidState::Bells),double(ARaidState::LastCall),double(ARaidState::Span-30)}){B.R.W->Time_+=std::max(0.,At-2-S->Age());M->TimeLeft=1e6;for(int k=0;k<60;k++){M->Invulnerable=1e6;B.R.Run(.1);B.Hear(.02);}}
    Note+=Text("%d takes%s%s",B.Heard(),Off.empty()?"":", did not work:",Off.c_str());EXPECT(Off.empty());
}
// What sounds by itself while somebody lives in there: chain, heart, floors, letters, the hunter's tune, drips, crows, the tubes, and a radio at the gate.
TEST(heard_life){
    FBook B("life",TEXT("?Bots=1"));auto* M=B.M;auto* P=B.P;auto& R=B.R;const auto* Map=UWalkMap::Of(R.Mode);const FVector Home(-6300,0,96);
    auto Live=[&](double S,double D=1/60.){for(double t=0;t<S;t+=D){M->Invulnerable=1e6;M->TimeLeft=1e6;R.Mode->SendClock=99;R.Run(D);B.Hear(.02);}};
    auto Calm=[&]{for(auto* G:R.Find<ASentry>())if(G->Grade!=4)G->Destroy();for(auto* C:R.Find<ACourierMind>())if(auto* W=Cast<ARunner>(C->GetPawn()))W->SetActorLocation(FVector(9000,-3000,96));};
    // every floor there is, by the game's own judgement
    {int Kinds=0;for(int32 i=0;i<Map->Num();i+=3){const int F=int(Ear::Ground(M,Map->Spot(i)));if(Kinds>>F&1)continue;Kinds|=1<<F;M->SetActorLocation(Map->Spot(i)+FVector(0,0,96));R.Run(.05);for(int b=0;b<4;b++){Ear::Step(M,b,false);B.Hear(.02);}Ear::Land(M,900);for(int k=0;k<12;k++){Ear::Shot(M,0,M->GetActorLocation()+FVector(900,0,0),1);B.Hear(.02);}}Note+=Text("floors %x; ",Kinds);}
    // the chain: at a wall far above, and back
    M->SetActorLocation(FVector(1000,0,96));M->Stamina=100;P->SetControlRotation(FRotator(52,0,0));Live(.4);R.Press(P,EKeys::Q);Live(.2);R.Release(P,EKeys::Q);Live(3.5);M->ReelCooldown=0;M->Stamina=100;P->SetControlRotation(FRotator(8,180,0));R.Press(P,EKeys::Q);Live(.2);R.Release(P,EKeys::Q);Live(3);
    // a burst of the RIPSAW-9, and its hand wheel afterwards
    M->SetActorLocation(Home);M->Tool=7;for(int k=0;k<8&&M->GunId()!=7;k++)M->Kit=k;M->Magazine=20;Live(.5);R.Press(P,EKeys::LeftMouseButton);Live(.5);R.Release(P,EKeys::LeftMouseButton);Live(1.2);
    // close to the end, a jar under the arm, and every letter
    M->Maximum=100;M->Hp=14;Live(.6);M->Maximum=M->Hp=100000;M->Carried=1;Live(.5);M->Carried=0;Live(.2);
    for(int Id=Tale::First;Id<Tale::First+12;Id++){M->ContractId=Id;FVector At;if(!M->TaleSpot(At))continue;M->SetActorLocation(At+FVector(60,0,20));M->Reading=.5f;for(int k=0;k<6;k++){M->Reading=.5f;R.Run(1/60.);B.Hear(.02);}M->Reading=0;Live(.1);}M->ContractId=0;
    // she plays her tune, she listens, she hunts
    AVielle* V=nullptr;for(auto* X:R.Find<AVielle>())V=X;EXPECT(V);
    if(V){M->SetActorLocation(Home);for(uint8 As:{uint8(AVielle::Prowl),uint8(AVielle::Listening),uint8(AVielle::Creep),uint8(AVielle::Hunt),uint8(AVielle::Shred)})for(double t=0;t<(As==AVielle::Prowl?9:2);t+=1/60.){V->SetActorLocation(Home+FVector(900,0,60));V->Act=As;V->Known.Reset();V->Prey.Reset();V->Rumour=0;V->Clock=1;V->Drift=FVector::ZeroVector;V->HasMark=false;V->Pause=9;M->Invulnerable=1e6;M->TimeLeft=1e6;R.Run(1/60.);B.Hear(.02);}V->SetActorLocation(FVector(9000,3000,60));}
    // the drum comes, and the pipe is heard from the other end of the hall
    if(auto* K=Cast<AKettle>(R.Mode->Post(Home+FVector(1500,0,-90),180,5,1,true))){for(int i=0;i<40;i++){K->Act=AKettle::Comes;if(K->Body)K->Body->Speed=700;R.Run(1/60.);B.Hear(.02);}K->Destroy();}
    M->SetActorLocation(FVector(3000,0,96));Live(.2);if(auto* D=Cast<ADiapason>(R.Mode->Post(FVector(9800,300,6),180,6,0,true))){for(int k=0;k<4;k++){Ear::Diapason(D,uint8(ADiapason::Note),D->GetActorLocation(),FVector(4000,300,96));B.Hear(.3);}D->Destroy();}
    // half a minute in a wet room, a corridor and the yard, and nobody makes a sound
    Calm();for(const FVector& At:{FVector(-5300,3300,96),FVector(-5200,0,96),FVector(-4800,-1500,96),FVector(-7000,-2400,96),FVector(-3300,-3200,96)}){M->SetActorLocation(At);M->RecentShot=0;P->Intensity=0;for(double t=0;t<130;t+=.1){M->Invulnerable=1e6;M->TimeLeft=1e6;M->RecentShot=0;P->Intensity=0;R.Mode->SendClock=99;if(int(t*10)%50==0)Calm();R.Run(.1);B.Hear(.004);}}
    Note+=Text("%d takes",B.Heard());
}
TEST(heard_gate){
    FBook B("gate",TEXT("?Bots=1?Muster=11"));auto* M=B.M;for(double t=0;t<14;t+=1/60.){B.R.Run(1/60.);B.Hear(.02);if(t>3&&t<3.02)M->Act(20);}
    Note=Text("%d takes",B.Heard());
}
