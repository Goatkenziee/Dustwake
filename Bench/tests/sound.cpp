// The new ears: is a sound where it should be, as loud as it should be, and in time? Works on a bank made up here, because the real one is not in Git.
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
#include "Raid.h"
#include "Walk.h"
#include "../../Art/Milestone1/Sound/squeeze.h"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <random>
#include <cmath>
using namespace Stage;
namespace {
constexpr int Hz=48000;
// 511 takes. The gun is a click, whatever the table calls a loop is an even hum, the rest is a short burst of noise.
void Fill(){
    TArray<uint8> Raw;auto Word=[&](uint32 V){const int At=Raw.Num();Raw.SetNum(At+4);std::memcpy(&Raw[At],&V,4);};
    Word(0x31594D46u);Word(Hz);Word(Foundry::Total);uint32 Seed=7;
    for(int t=0;t<Foundry::Total;t++){
        const bool Click=t<Foundry::CinderShot.Count,Hum=t==Foundry::Fluoro.First||t==Foundry::LiftRun.First||t==Foundry::Wind.First||t==Foundry::TorchRun.First;
        const int N=Click?960:Hum?Hz:Hz/4;Word(uint32(N));const int At=Raw.Num();Raw.SetNum(At+N*2);auto* S=reinterpret_cast<int16*>(&Raw[At]);
        for(int i=0;i<N;i++){
            Seed=Seed*1664525u+1013904223u;const double Noise=double(int32(Seed))/2147483648.0,T=double(i)/Hz;
            S[i]=int16(32767*(Click?(i<24?.8*std::sin(i*.9):0):Hum?.3*std::sin(2*3.14159265*500*T):.5*Noise*std::min(1.,(N-i)/2400.)));
        }
    }
    UHearing::Offer(MoveTemp(Raw));
}
struct Listener{
    UHearing* H;std::vector<float> Out;
    explicit Listener(ARelayPilot* P){Fill();H=NewObject<UHearing>(P);H->OpenBank();H->Start();P->Hearing=H;}
    void Hear(double Seconds){const int N=int(Seconds*Hz)*2;const size_t At=Out.size();Out.resize(At+size_t(N));H->Gen_->OnGenerateAudio(Out.data()+At,N);}
    void Look(const FVector& Where,double Yaw=0){H->Stand(Where,FRotator(0,Yaw,0));}
    double Rms(int Side,double From,double To)const{double S=0;int n=0;for(size_t i=size_t(From*Hz);i<size_t(To*Hz)&&i*2+1<Out.size();i++,n++)S+=Out[i*2+Side]*Out[i*2+Side];return std::sqrt(S/std::max(1,n));}
    double Peak()const{double M=0;for(float V:Out)M=std::max(M,double(std::fabs(V)));return M;}
    int Onset(int Side,double From=0,double Level=.02)const{for(size_t i=size_t(From*Hz);i*2+1<Out.size();i++)if(std::fabs(Out[i*2+Side])>Level)return int(i);return -1;}
    // how much of it is above about 3 kHz
    double Edge()const{double L=0,Hi=0,All=1e-12;for(size_t i=0;i*2+1<Out.size();i++){const double X=Out[i*2]+Out[i*2+1];L+=(X-L)*.325;Hi+=(X-L)*(X-L);All+=X*X;}return Hi/All;}
};
FTone Dry(float G=1,float R=900,float P=1,float D=0){FTone T(G,R,P,D);T.Wet=0;return T;}
}
// The packed bank has to come out exactly as it went in, and a damaged one has to be refused instead of crashing the game or screaming.
TArray<uint8> Packed(const std::vector<std::vector<int16>>& In){
    TArray<uint8> Raw;auto Word=[&](uint32 V){const int At=Raw.Num();Raw.SetNum(At+4);std::memcpy(&Raw[At],&V,4);};
    std::vector<std::vector<uint8_t>> Small;for(auto& T:In)Small.push_back(ricebank::pack(T.data(),uint32_t(T.size()/2)));
    Word(0x31525744u);Word(Hz);Word(uint32(In.size()));for(size_t i=0;i<In.size();i++){Word(uint32(In[i].size()/2));Word(uint32(Small[i].size()));}
    for(auto& B:Small){const int At=Raw.Num();Raw.SetNum(At+int(B.size()));std::memcpy(&Raw[At],B.data(),B.size());}
    return Raw;
}
TEST(sound_bank_unpacks_exactly){
    std::mt19937 Dice(5);std::vector<std::vector<int16>> In;
    for(int t=0;t<Foundry::Total;t++){
        const int N=1+int(Dice()%3000),Kind=t%7;std::vector<int16> S(size_t(N)*2);double P=0;
        for(int i=0;i<N;i++){
            const double Noise=double(Dice()%65536)-32768;P+=.02+.0001*(t%50);double L=0,Rt=0;
            if(Kind==0){L=Noise;Rt=double(Dice()%65536)-32768;}                          // the worst there is: noise at full scale, both sides different
            else if(Kind==1){L=i%2?32767:-32768;Rt=-L-1;}                                // from end to end with every sample
            else if(Kind==2)L=Rt=0;
            else if(Kind==3){L=20000*std::sin(P);Rt=L*.7;}
            else if(Kind==4){L=Noise*std::exp(-i/300.);Rt=L;}
            else if(Kind==5){L=i==N/2?32767:0;Rt=i==N/2?-32768:0;}
            else{L=9000*std::sin(P)+Noise*.01;Rt=8000*std::sin(P*1.01)+Noise*.02;}
            S[size_t(i)*2]=int16(L);S[size_t(i)*2+1]=int16(Rt);
        }
        In.push_back(S);
    }
    Raid R(NM_Standalone);auto* P=R.Join(true);R.Run(.1);
    auto Read=[&](TArray<uint8>&& Raw){UHearing::Offer(MoveTemp(Raw));auto* H=NewObject<UHearing>(P);return H->OpenBank()?H:nullptr;};
    int Wrong=0;const auto* H=Read(Packed(In));EXPECT(H!=nullptr);if(!H)return;
    for(int t=0;t<Foundry::Total;t++){int32 N=0;const int16* S=H->Samples(t,N);if(!S||size_t(N)*2!=In[size_t(t)].size()||std::memcmp(S,In[size_t(t)].data(),size_t(N)*4))Wrong++;}
    EXPECT_NEAR(Wrong,0,0);
    const auto Good=Packed(In);int Refused=0;for(int Cut:{1,3,500,100000}){auto Raw=Good;Raw.SetNum(Raw.Num()-Cut);Refused+=Read(MoveTemp(Raw))==nullptr;}EXPECT_NEAR(Refused,4,0);
    // bits turned over at random: whatever comes out, it must not read or write outside
    for(int k=0;k<40;k++){auto Raw=Good;for(int j=0;j<30;j++)Raw[int(Dice()%uint32(Raw.Num()))]^=uint8(1<<(Dice()%8));Read(MoveTemp(Raw));}
    double Size=0,Whole=0;const char* Real="Content/FieldTakes/Foundry.dwr";const char* Plain="Saved/Sound/Foundry.dwpcm";int Same=-1;double Took=0;
    if(std::filesystem::exists(Real)&&std::filesystem::exists(Plain)){
        auto Load=[](const char* F){std::ifstream f(F,std::ios::binary);std::string B((std::istreambuf_iterator<char>(f)),{});return B;};
        const std::string A=Load(Real),B=Load(Plain);Size=double(A.size());Whole=double(B.size());TArray<uint8> Raw;Raw.SetNum(int(A.size()));std::memcpy(Raw.GetData(),A.data(),A.size());
        const auto T0=std::chrono::steady_clock::now();const auto* G=Read(MoveTemp(Raw));Took=std::chrono::duration<double>(std::chrono::steady_clock::now()-T0).count();Same=0;size_t At=12;
        for(int t=0;G&&t<Foundry::Total;t++){uint32 N;std::memcpy(&N,&B[At],4);int32 M=0;const int16* S=G->Samples(t,M);Same+=S&&uint32(M)==N&&!std::memcmp(S,&B[At+4],size_t(N)*4);At+=4+size_t(N)*4;}
        EXPECT_NEAR(Same,Foundry::Total,0);
    }
    UHearing::Offer(TArray<uint8>());
    Note=Text("511 made-up takes: %d wrong; %d of 4 cut ones refused; the real bank: %d of 511 the same, %.0f of %.0f MB, %.2f s on one core",Wrong,Refused,Same,Size/1e6,Whole/1e6,Took);
}
TEST(sound_has_a_side){
    Raid R(NM_Standalone);auto* P=R.Join(true);R.Run(.1);Listener A(P);A.Look(FVector(0,0,150));
    const FVector At(0,400,150);A.H->Play(Foundry::StepStone.First,&At,Dry());A.Hear(.4);
    const double L=A.Rms(0,0,.3),Rt=A.Rms(1,0,.3);const int l=A.Onset(0),r=A.Onset(1);
    Listener B(P);B.Look(FVector(0,0,150));const FVector Front(400,0,150);B.H->Play(Foundry::StepStone.First,&Front,Dry());B.Hear(.4);
    Note=Text("right ear %.1f dB louder and %.2f ms earlier; ahead the ears differ by %.2f dB",20*std::log10(Rt/L),(l-r)*1000./Hz,20*std::log10(B.Rms(1,0,.3)/B.Rms(0,0,.3)));
    EXPECT(Rt>L*1.6);EXPECT((l-r)*1000./Hz>.3);EXPECT((l-r)*1000./Hz<1.);EXPECT_NEAR(B.Rms(1,0,.3)/B.Rms(0,0,.3),1,.03);
}
TEST(sound_fades_with_the_way){
    Raid R(NM_Standalone);auto* P=R.Join(true);R.Run(.1);auto Loud=[&](double Far){Listener A(P);A.Look(FVector(0,0,5000));const FVector At(Far,0,5000);A.H->Play(Foundry::StepStone.First,&At,Dry(1,900));A.Hear(.5);return A.Rms(0,0,.45);};
    const double Near=Loud(60),Half=Loud(900),Double=Loud(1800),Long=Loud(6000);
    Note=Text("9 m %.2f, 18 m %.2f, 60 m %.3f of what it is beside the ear",Half/Near,Double/Near,Long/Near);
    EXPECT(Half/Near<.62);EXPECT(Half/Near>.42);EXPECT(Double/Near<.36);EXPECT(Long==0);
}
TEST(sound_burst_keeps_time){
    // The picture comes in uneven steps. The rounds must not. People notice a stumble in a fast beat from about 6 ms.
    Raid R(NM_Standalone);auto* P=R.Join(true);R.Run(.1);Listener A(P);A.Look(FVector(0,0,5000));
    double T=0,Next=0;int Shots=0;FRandomStream Dice(4);while(Shots<16){const double D=Dice.FRandRange(.014f,.0195f);if(T>=Next){FTone F=Dry();F.Bus=FTone::Guns;F.Key=77;F.Gap=.064f;A.H->Any(Foundry::CinderShot,nullptr,F);Shots++;Next+=.064;}A.Hear(D);T+=D;}
    A.Hear(.3);std::vector<int> On;for(int i=0;i<int(A.Out.size()/2);){const int n=A.Onset(0,double(i)/Hz,.12);if(n<0)break;On.push_back(n);i=n+960;}
    double Worst=0,Start=0;for(size_t i=1;i<On.size();i++)(i<4?Start:Worst)=std::max(i<4?Start:Worst,std::fabs((On[i]-On[i-1])*1000./Hz-64));
    Note=Text("%d rounds heard, a gap at the start is at most %.2f ms off, after that %.2f",int(On.size()),Start,Worst);EXPECT(On.size()==16);EXPECT(Start<6.);EXPECT(Worst<6.);
}
TEST(sound_never_hurts){
    Raid R(NM_Standalone);auto* P=R.Join(true);R.Run(.1);Listener A(P);A.Look(FVector(0,0,150));
    for(int i=0;i<70;i++){const FVector At(80+i*3,i*7-200,150);A.H->Any(i%2?Foundry::StepStone:Foundry::CinderShot,&At,Dry(2.4f,900,1,i*.003f));}
    A.Hear(.8);Note=Text("70 sounds at once: loudest sample %.3f",A.Peak());EXPECT(A.Peak()<=.9);EXPECT(A.Peak()>.5);
}
TEST(sound_loops_until_told){
    Raid R(NM_Standalone);auto* P=R.Join(true);R.Run(.1);Listener A(P);A.Look(FVector(0,0,150));
    const FVector At(200,0,150);FTone T=Dry();T.Loop=true;const uint32 Id=A.H->Play(Foundry::Fluoro.First,&At,T);A.Hear(3);const double On=A.Rms(0,2.6,3);EXPECT(A.H->Runs(Id));
    // a loop has no seam: the step from sample to sample never gets bigger than the tone itself makes it
    double Jump=0;for(size_t i=size_t(.5*Hz);i<size_t(2.9*Hz);i++)Jump=std::max(Jump,std::fabs(double(A.Out[i*2]-A.Out[i*2-2])));const double Own=On*std::sqrt(2.)*2*3.14159265*500/Hz;
    A.H->End(Id,.1f);A.Hear(1);Note=Text("hums at %.3f, biggest step %.4f (the tone itself %.4f), %.5f after the end",On,Jump,Own,A.Rms(0,3.4,3.9));
    EXPECT(On>.05);EXPECT(Jump<Own*1.3);EXPECT(A.Rms(0,3.4,3.9)<1e-4);
}
TEST(sound_goes_through_doors){
    Raid R(NM_ListenServer,true,TEXT("?Bots=0"));auto* P=R.Join(true);R.Run(.1);Stage::Paths(UWalkMap::Of(R.Mode));Listener A(P);
    // From the corridor into every room beside it: what stands behind the wall must be louder through the door than through the wall, and seem to stand in the doorway.
    int Doors=0,Walls=0,Bad=0;double Dull=0;const auto& Map=*UWalkMap::Of(R.Mode);
    for(const auto& D:Map.Doorways()){
        const auto *X=&Site::Rooms[D.A],*Y=&Site::Rooms[D.B];const FVector Far=(FVector(X->X0+X->X1,X->Y0+X->Y1,2*X->Z0)/2+FVector(0,0,150)),Near=(FVector(Y->X0+Y->X1,Y->Y0+Y->Y1,2*Y->Z0)/2+FVector(0,0,150));
        if(FVector::Dist(Far,Near)>3000)continue;A.Look(Near);const auto W=A.H->Through(Near,Far,nullptr);
        if(FVector::DistSquared(W.Seems,Far)<1){if(W.Loud<.99f)Walls++;continue;}
        Doors++;Dull+=W.Cut;if(W.Path+1<FVector::Dist(Near,Far))Bad++;
    }
    Note=Text("%d ways through a door (%.0f Hz on average), %d through a wall, %d shorter than the straight line",Doors,Dull/std::max(1,Doors),Walls,Bad);EXPECT(Doors>10);EXPECT(Bad==0);
    // Heard: the same noise in the open and behind a wall
    const auto* Ward=Site::RoomAt(FVector(-4400,-2760,150));EXPECT(Ward!=nullptr);
    A.Look(FVector(-4400,-2700,150));FVector At(-4700,-2700,150);A.H->Play(Foundry::StepStone.First,&At,Dry());A.Hear(.5);const double Free=A.Rms(0,0,.5),Edge=A.Edge();
    Listener B(P);B.Look(FVector(-4400,-2700,150));At=FVector(-4400,-2700,150+480);B.H->Play(Foundry::StepStone.First,&At,Dry());B.Hear(.5);
    Note+=Text("; open %.3f with %.0f%% edge, through the floor above %.4f with %.1f%%",Free,Edge*100,B.Rms(0,0,.5),B.Edge()*100);EXPECT(B.Rms(0,0,.5)<Free*.5);EXPECT(B.Edge()<Edge*.4);
}
TEST(sound_rooms_answer){
    // A clap in the warehouse rings for seconds, in a padded cell it is gone at once.
    auto Tail=[&](const FVector& Where){Raid R(NM_ListenServer,true,TEXT("?Bots=0"));auto* P=R.Join(true);R.Run(.1);Listener A(P);R.Man(0)->Enter(0,0,0,1,0,false);R.Man(0)->SetActorLocation(Where);P->PlayerCameraManager->View_.Location=Where+FVector(0,0,60);
        A.H->Listen(P,.016f);A.Hear(.4);A.Out.clear();const FVector At=Where+FVector(300,0,0);FTone T(1,900);T.Bus=FTone::Guns;A.H->Any(Foundry::CinderShot,&At,T);A.Hear(3);
        const double First=A.Rms(0,0,.1);double Last=0;for(double t=.1;t<2.9;t+=.05)if(A.Rms(0,t,t+.05)>First*.01)Last=t;return Last;};
    const double Nave=Tail(FVector(2700,0,96)),Ward=Tail(FVector(-4400,-2700,96)),Quiet=[&]{for(const auto& Q:Site::Rooms)if(FString(Q.Name)==TEXT("QuietRoom"))return Tail(FVector((Q.X0+Q.X1)/2,(Q.Y0+Q.Y1)/2,Q.Z0+96));return 0.;}();
    Note=Text("40 dB down after: warehouse %.2f s, ward %.2f s, padded room %.2f s",Nave,Ward,Quiet);EXPECT(Nave>Ward);EXPECT(Ward>Quiet);EXPECT(Nave>1.);EXPECT(Quiet<.5);
}
// How much a room adds to a sound that is made in it. In a real corridor of that size the walls give back about as much as arrives straight from two metres away, in a hall much less.
TEST(sound_rooms_do_not_shout){
    Raid R(NM_ListenServer,true,TEXT("?Bots=0"));auto* P=R.Join(true);R.Run(.1);int Bad=0;
    for(const TCHAR* Name:{TEXT("Court"),TEXT("Throat"),TEXT("Ward2"),TEXT("Admissions"),TEXT("Stacks"),TEXT("QuietRoom"),TEXT("Cell4")}){
        const Site::FRoom* Q=nullptr;for(const auto& X:Site::Rooms)if(FString(X.Name)==Name)Q=&X;
        double E[2]={};for(int Wet=0;Wet<2;Wet++){
            Listener A(P);A.H->Pretend(Q);A.H->Listen(P,.016f);A.Hear(.5);A.Out.clear();const FVector At=A.H->Ear()+FVector(150,0,0);FTone T(.6f,900);T.Bus=FTone::Guns;T.Wet=float(Wet);A.H->Play(Foundry::StepStone.First,&At,T);A.Hear(4);
            for(float V:A.Out)E[Wet]+=V*V;
        }
        const double Db=10*std::log10(std::max(1e-9,E[1]-E[0])/E[0]);Note+=Text("%s%s %.1f dB",Note.empty()?"":", ",Bench::Narrow(Name).c_str(),Db);if(Db>-3.5||(Q->Kind&&Db<-22))Bad++;
    }
    EXPECT(Bad==0);
}
TEST(sound_costs_little){
    Raid R(NM_Standalone);auto* P=R.Join(true);R.Run(.1);Listener A(P);A.Look(FVector(0,0,5000));
    for(int i=0;i<48;i++){const FVector At(300+i*20,i*30-700,5000);FTone T(.1f,900);T.Loop=true;A.H->Play(i%2?Foundry::LiftRun.First:Foundry::Fluoro.First,&At,T);}
    A.Hear(.2);const auto T0=std::chrono::steady_clock::now();A.Hear(4);const double Ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-T0).count()/4;
    Note=Text("48 sounds with a place: %.0f ms for a second",Ms);EXPECT(Ms<160);
}
// Every event once, in a real raid with a person in it: nothing may fall over, and each one has to be heard.
TEST(sound_of_everything){
    Raid R(NM_ListenServer,true);auto* P=R.Join(true);R.Run(.2);Stage::Paths(UWalkMap::Of(R.Mode));Listener A(P);auto* M=R.Man(0);M->Enter(0,0,0,1,0,false);M->Maximum=M->Hp=100000;P->Page(0);R.Run(.6);
    std::string Mute;auto Try=[&](const char* What,TFunction<void()> Do){const uint32 Was=A.H->Asked();Do();if(A.H->Asked()==Was)Mute+=std::string(" ")+What;A.Hear(.05);};
    const FVector To=M->GetActorLocation()+M->GetActorForwardVector()*900;
    for(int g=0;g<4;g++){M->Tool=g;for(int s=0;s<5;s++)Try("shot",[&]{Ear::Shot(M,g,To,s);});for(int s=0;s<5;s++)Try("reload",[&]{Ear::Load(M,s);});Try("draw",[&]{Ear::Draw(M);});}
    M->Tool=3;for(int k=1;k<3;k++){M->Kit=k;Try("copper gun",[&]{Ear::Shot(M,3,To,2);});}M->Kit=0;
    Try("dry",[&]{Ear::Dry(M);});Try("step",[&]{Ear::Step(M,1,false);});Try("quiet step",[&]{Ear::Step(M,2,true);});Try("landing",[&]{Ear::Land(M,700);});
    for(int k=0;k<=int(Ear::Thud);k++)Try("move",[&]{Ear::Move(M,Ear::EMove(k));});for(int k=0;k<=int(Physic::Push);k++)Try("satchel",[&]{Ear::Tend(M,k);});for(int k=0;k<3;k++){uint32 Id=0;Try("goes on",[&]{Ear::Keep(M,k,Id,true);});const uint32 First=Id;EXPECT(Id);Ear::Keep(M,k,Id,true);EXPECT(Id==First);Ear::Keep(M,k,Id,false);EXPECT(!Id);}
    {uint32 Id=0;Try("red flare",[&]{Ear::Hiss(M,To,Id,true);});EXPECT(Id);Ear::Hiss(M,To,Id,false);EXPECT(!Id);}
    for(int k=0;k<5;k++)Try("relay",[&]{Ear::Relay(M,k,M->GetActorLocation());});
    for(int k=0;k<8;k++)Try("chain",[&]{Ear::Chain(M,Ear::EChain(k),To);});
    for(int k=0;k<2;k++)Try("flare",[&]{Ear::Flare(M,To,k==1,false,false);});
    for(int k:{0,1,2,3,4,5,6,8,10,11,12,13,14,15,16,17,18})Try("note",[&]{Ear::Note(M,k);});for(int r=-1;r<5;r++)for(int h=0;h<4;h++)Try("find",[&]{Ear::Found(M,r,h);});
    for(int k=0;k<=int(Ear::Bad);k++)Try("menu",[&]{Ear::Ui(M,Ear::EUi(k));});
    if(auto* K=R.Mode->Post(To-FVector(0,0,90),0,5,3,true)){for(int k=0;k<=int(AKettle::Cold);k++)Try("kettle",[&]{Ear::Kettle(K,uint8(k),To,1);});Try("kettle tap",[&]{Ear::Kettle(K,64,To,1);});}
    for(auto* D:R.Find<ADiapason>()){for(int k=0;k<=int(ADiapason::Planted);k++)Try("diapason",[&]{Ear::Diapason(D,uint8(k),To,To+FVector(3000,0,0));});break;}
    int Grades=0;for(auto* G:R.Find<ASentry>()){if(Grades>>G->Grade&1)continue;Grades|=1<<G->Grade;const FVector C=To+FVector(0,0,40);G->SetActorLocation(To);if(G->Grade>=5){for(int k:{3,6})Try("machine thinks",[&]{Ear::Spark(G,k,C,M->GetActorLocation());});continue;}
        for(int k:{0,2,3,4,5})Try("machine",[&]{Ear::Spark(G,k,C,M->GetActorLocation());});Try("tread",[&]{Ear::Tread(G,C,1,1);});if(G->Grade>=2){Try("clank",[&]{Ear::Clank(G,C,2,false);});Try("fall",[&]{Ear::Clank(G,C,2,true);});}else{Try("hit",[&]{Ear::Struck(G,false);});Try("death",[&]{Ear::Struck(G,true);});}}
    for(int i=0;i<900;i++){R.W->Tick_(1/30.f);A.Hear(1/30.);}
    Note=Text("%u sounds, kinds of machines %d, still sounding %d, loudest %.2f%s%s",A.H->Asked(),Grades,A.H->Going(),A.Peak(),Mute.empty()?"":", silent:",Mute.c_str());
    EXPECT(Mute.empty());EXPECT(A.Peak()<=.9);EXPECT(A.H->Going()<60);
}
