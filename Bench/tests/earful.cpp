// Listens to the game with its own, true bank and writes down what it hears: Saved/Bench/ear/<scene>.wav and how loud each of them is.
// The bank is not in Git (build it with Art/Milestone1/Sound/build.sh all). Without it these tests have nothing to say and pass.
#include "stage.h"
#define private public
#define protected public
#include "Hearing.h"
#undef private
#undef protected
#include "Earshot.h"
#include "Walk.h"
#include "Raid.h"
#include <cmath>
#include <filesystem>
#include <fstream>
#include <map>
#include <algorithm>
using namespace Stage;
namespace {
constexpr int Hz=48000;
bool Here(){return std::filesystem::exists("Content/FieldTakes/Foundry.dwpcm");}
struct Loud{double All=-99,Short=-99,Peak=0;};
// Loudness the way broadcasters measure it (ITU-R BS.1770): what an ear thinks of it, not what a voltmeter says.
Loud Measure(const std::vector<float>& O){
    std::vector<double> Block;const int Hop=Hz/10;std::vector<double> Part;Loud L;double z[2][4]={};double Sum=0;int k=0;
    for(size_t i=0;i*2+1<O.size();i++){
        for(int c=0;c<2;c++){
            const double x=O[i*2+c];L.Peak=std::max(L.Peak,std::fabs(x));auto* s=z[c];
            const double y=1.53512485958697*x+s[0];s[0]=-2.69169618940638*x+1.69065929318241*y+s[1];s[1]=1.19839281085285*x-.73248077421585*y;
            const double w=y+s[2];s[2]=-2*y+1.99004745483398*w+s[3];s[3]=y-.99007225036621*w;Sum+=w*w;
        }
        if(++k==Hop){Part.push_back(Sum/Hop);Sum=0;k=0;}
    }
    auto Db=[](double P){return -.691+10*std::log10(P+1e-12);};
    for(size_t i=3;i<Part.size();i++)Block.push_back((Part[i]+Part[i-1]+Part[i-2]+Part[i-3])/4);
    double A=0;int n=0;for(double b:Block)if(Db(b)>-70){A+=b;n++;}
    if(n){const double Gate=Db(A/n)-10;A=0;n=0;for(double b:Block)if(Db(b)>Gate&&Db(b)>-70){A+=b;n++;}if(n)L.All=Db(A/n);}
    for(double b:Block)L.Short=std::max(L.Short,Db(b));
    return L;
}
void Write(const char* Name,const std::vector<float>& O){
    std::filesystem::create_directories("Saved/Bench/ear");std::ofstream f(std::string("Saved/Bench/ear/")+Name+".wav",std::ios::binary);
    auto U=[&](uint32 v){f.write((char*)&v,4);};auto H=[&](uint16 v){f.write((char*)&v,2);};const uint32 N=uint32(O.size()*2);
    f<<"RIFF";U(36+N);f<<"WAVEfmt ";U(16);H(1);H(2);U(Hz);U(Hz*4);H(4);H(16);f<<"data";U(N);std::vector<int16> S(O.size());for(size_t i=0;i<O.size();i++)S[i]=int16(std::max(-1.f,std::min(1.f,O[i]))*32767);f.write((char*)S.data(),N);
}
// Who shouts? Adds up what every group of takes has brought into a scene.
struct FTally{double E=0,Top=0;int N=0;};std::map<std::string,FTally> Who;UHearing* Bank=nullptr;
const std::vector<std::pair<int,std::string>>& Names(){static std::vector<std::pair<int,std::string>> L;if(L.empty()){std::ifstream f("Source/Dustwake/Takes.h");std::string T;while(std::getline(f,T)){char N[64];int a,b;if(std::sscanf(T.c_str(),"constexpr FSet %63[A-Za-z0-9]{%d,%d}",N,&a,&b)==3)L.push_back({a,N});}}return L;}
void Tell(int32 Take,float Loud,float Pitch,bool Loop){
    if(!Bank)return;std::string N="?";for(const auto& k:Names())if(k.first<=Take)N=k.second;
    static std::map<int,double> Rms;if(!Rms.count(Take))Rms[Take]=Bank->Energy(Take);
    auto& T=Who[N];const double E=Rms[Take]*Loud*Loud/Pitch*(Loop?6:1);T.E+=E;T.N++;T.Top=std::max(T.Top,double(Loud));
}
void Account(){std::vector<std::pair<double,std::string>> L;for(auto& w:Who)L.push_back({w.second.E,w.first});std::sort(L.rbegin(),L.rend());for(size_t i=0;i<L.size()&&i<16;i++)std::printf("  %-14s %4d times  energy %8.4f  loudest gain %.2f\n",L[i].second.c_str(),Who[L[i].second].N,L[i].first,Who[L[i].second].Top);}
struct Scene{
    Raid R;ARelayPilot* P;ARunner* M;std::vector<float> Out;
    explicit Scene(const TCHAR* Options=TEXT("?Bots=0")):R((Bench::Audible=true,NM_ListenServer),true,Options),P(R.Join(true)){R.Run(.6);M=R.Man(0);UWalkMap::Of(R.Mode)->Finish();P->Profile->Music=0;Bank=P->Hearing.Get();UHearing::Spy=Tell;}
    ~Scene(){Account();UHearing::Spy=nullptr;Bank=nullptr;}
    void Go(double Seconds){for(double t=0;t<Seconds;t+=1/30.){R.Run(1/30.);const size_t At=Out.size();Out.resize(At+3200);if(P->Hearing&&P->Hearing->Gen_)P->Hearing->Gen_->OnGenerateAudio(Out.data()+At,3200);}}
    void Key(FKey K,bool Down){P->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),K,Down?IE_Pressed:IE_Released,Down?1:0,false,0));}
    void Tap(FKey K,double Hold=.06){Key(K,true);Go(Hold);Key(K,false);}
    void At(const FVector& W,double Yaw,double Pitch=0){M->SetActorLocation(W);M->SetActorRotation(FRotator(0,Yaw,0));P->SetControlRotation(FRotator(Pitch,Yaw,0));M->GetCharacterMovement()->Velocity=FVector::ZeroVector;}
    void Alone(){for(TActorIterator<ASentry> I(R.W);I;++I)I->Destroy();}
    std::string Done(const char* Name){Write(Name,Out);const auto L=Measure(Out);char T[160];std::snprintf(T,160,"%s: %.1f LUFS, loudest moment %.1f, peak %.2f",Name,L.All,L.Short,L.Peak);return T;}
};
}
TEST(earful_shelf){
    if(!Here()){Note="no bank here";return;}
    Scene S;S.P->Page(9);S.P->Booth=1;Ear::Stand(S.P,1);S.Go(.4);int Quiet=0;const auto L=Ear::Shelf();
    for(int i=0;i<L.Num();i++){S.Out.clear();const float T=Ear::Show(S.P,i);EXPECT(T>.4f);S.Go(T);const auto V=Measure(S.Out);std::string N=Bench::Narrow(L[i].Name);for(char& c:N)if(c==' ')c='_';
        std::printf("  %-10s %5.1f s  %6.1f LUFS  loudest %6.1f  peak %.2f\n",N.c_str(),T,V.All,V.Short,V.Peak);Write(("shelf_"+N).c_str(),S.Out);if(V.Peak<.03||V.Short<-46){Quiet++;std::printf("  %s cannot be heard\n",N.c_str());}}
    Note=Text("%d things on the shelf, %d of them too quiet",L.Num(),Quiet);EXPECT(Quiet==0);
}
TEST(earful_walk){
    if(!Here()){Note="no bank here";return;}
    Scene S;S.M->Enter(0,0,0,1,0,false);S.P->Page(0);S.Alone();S.Go(2);S.At(FVector(-6400,-60,96),0);S.Go(3);S.Key(EKeys::W,true);S.Go(9);S.Key(EKeys::LeftShift,true);S.Go(5);S.Key(EKeys::LeftShift,false);S.Key(EKeys::W,false);S.Go(1);S.Tap(EKeys::L);S.Go(4);
    const auto L=Measure(S.Out);Note=S.Done("walk");EXPECT(L.All>-48);EXPECT(L.All<-20);
}
TEST(earful_fight){
    if(!Here()){Note="no bank here";return;}
    Scene S;auto* M=S.M;M->Enter(0,0,0,1,0,false);S.P->Page(0);S.Alone();S.Go(1);S.At(FVector(-6500,-3180,96),0);M->Maximum=M->Hp=4000;S.R.Mode->Post(FVector(-5000,-3200,0),180,0,0,false);S.R.Mode->Post(FVector(-4700,-2950,0),180,0,0,false);S.R.Mode->Post(FVector(-5200,-3500,0),180,1,0,false);S.Go(2);
    auto Face=[&]{ASentry* B=nullptr;double N=1e18;for(TActorIterator<ASentry> I(S.R.W);I;++I){const double D=FVector::DistSquared(I->GetActorLocation(),M->GetActorLocation());if(I->Hull>0&&D<N){N=D;B=*I;}}if(B)S.P->SetControlRotation((B->GetActorLocation()+FVector(0,0,20)-M->ViewOrigin()).Rotation());};
    const FKey Guns[]={EKeys::Four,EKeys::Two,EKeys::Seven,EKeys::One,EKeys::Three};
    for(const auto& G:Guns){S.Tap(G);S.Go(.9);for(int i=0;i<3;i++){Face();S.Key(EKeys::LeftMouseButton,true);S.Go(.45);S.Key(EKeys::LeftMouseButton,false);S.Go(.5);}S.Tap(EKeys::R);S.Go(2.4);}
    S.Go(3);const auto L=Measure(S.Out);Note=S.Done("fight");EXPECT(L.All>-28);EXPECT(L.All<-9);EXPECT(L.Peak<=.9);
}
TEST(earful_warehouse){
    if(!Here()){Note="no bank here";return;}
    Scene S;S.M->Enter(0,0,0,1,0,false);S.P->Page(0);S.Alone();S.Go(1);S.At(FVector(3200,0,96),0,4);S.Go(5);
    for(const auto& G:{EKeys::Three,EKeys::Seven,EKeys::Two}){S.Tap(G);S.Go(1.2);S.Tap(EKeys::LeftMouseButton);S.Go(5);}
    Note=S.Done("warehouse");EXPECT(Measure(S.Out).Peak<=.9);
}
TEST(earful_night){
    // Alone in a dark room, and something walks past outside.
    if(!Here()){Note="no bank here";return;}
    Scene S;S.M->Enter(0,0,0,1,0,false);S.P->Page(0);S.Go(1);S.Alone();S.At(FVector(-3290,1310,96),135);S.R.Mode->Post(FVector(-3400,3300,0),0,0,0,false);S.R.Mode->Post(FVector(-5300,3300,0),0,1,0,false);S.R.Mode->Post(FVector(-2400,3300,0),0,0,0,false);S.Go(40);
    const auto L=Measure(S.Out);Note=S.Done("night");EXPECT(L.All<-24);EXPECT(L.All>-55);
}
