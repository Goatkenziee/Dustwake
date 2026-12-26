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
bool Here(){return std::filesystem::exists("Content/FieldTakes/Foundry.dwr");}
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
    const char* Env=std::getenv("EAR");const std::string Dir=Env?Env:"Saved/Bench/ear";std::filesystem::create_directories(Dir);std::ofstream f(Dir+"/"+Name+".wav",std::ios::binary);
    auto U=[&](uint32 v){f.write((char*)&v,4);};auto H=[&](uint16 v){f.write((char*)&v,2);};const uint32 N=uint32(O.size()*2);
    f<<"RIFF";U(36+N);f<<"WAVEfmt ";U(16);H(1);H(2);U(Hz);U(Hz*4);H(4);H(16);f<<"data";U(N);std::vector<int16> S(O.size());for(size_t i=0;i<O.size();i++)S[i]=int16(std::max(-1.f,std::min(1.f,O[i]))*32767);f.write((char*)S.data(),N);
}
// Who shouts? Adds up what every group of takes has brought into a scene.
struct FTally{double E=0,Top=0;int N=0;};std::map<std::string,FTally> Who;UHearing* Bank=nullptr;
const std::vector<std::pair<int,std::string>>& Names(){static std::vector<std::pair<int,std::string>> L;if(L.empty()){std::ifstream f("Source/Dustwake/Takes.h");std::string T;while(std::getline(f,T)){char N[64];int a,b;if(std::sscanf(T.c_str(),"constexpr FSet %63[A-Za-z0-9]{%d,%d}",N,&a,&b)==3)L.push_back({a,N});}}return L;}
void Tell(int32 Take,float Loud,float Pitch,bool Loop,const FVector*,float){
    if(!Bank)return;std::string N="?";for(const auto& k:Names())if(k.first<=Take)N=k.second;
    static std::map<int,double> Rms;if(!Rms.count(Take))Rms[Take]=Bank->Energy(Take);
    auto& T=Who[N];const double E=Rms[Take]*Loud*Loud/Pitch*(Loop?6:1);T.E+=E;T.N++;T.Top=std::max(T.Top,double(Loud));
}
void Account(){std::vector<std::pair<double,std::string>> L;for(auto& w:Who)L.push_back({w.second.E,w.first});std::sort(L.rbegin(),L.rend());for(size_t i=0;i<L.size()&&i<16;i++)std::printf("  %-14s %4d times  energy %8.4f  loudest gain %.2f\n",L[i].second.c_str(),Who[L[i].second].N,L[i].first,Who[L[i].second].Top);}
struct Scene{
    Raid R;ARelayPilot* P;ARunner* M;std::vector<float> Out;
    explicit Scene(const TCHAR* Options=TEXT("?Bots=0")):R((Bench::Audible=true,NM_ListenServer),true,Options),P(R.Join(true)){R.Run(.6);M=R.Man(0);Stage::Paths(UWalkMap::Of(R.Mode));P->Profile->Music=0;Bank=P->Hearing.Get();UHearing::Spy=Tell;}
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
    Scene S;S.P->Page(9);S.P->Booth=1;Ear::Stand(S.P,1);S.Go(.4);int Quiet=0;const auto L=Ear::Shelf();static int Began_;UHearing::Spy=[](int32,float,float,bool,const FVector*,float){Began_++;};
    for(int i=0;i<L.Num();i++){S.Out.clear();Began_=0;const float T=Ear::Show(S.P,i);EXPECT(T>.4f);EXPECT(Began_>0);S.Go(T);const auto V=Measure(S.Out);std::string N=Bench::Narrow(L[i].Name);for(char& c:N)if(c==' ')c='_';
        std::printf("  %-10s %5.1f s  %6.1f LUFS  loudest %6.1f  peak %.2f\n",N.c_str(),T,V.All,V.Short,V.Peak);Write(("shelf_"+N).c_str(),S.Out);if(V.Peak<.03||V.Short<-40){Quiet++;std::printf("  %s cannot be heard\n",N.c_str());}}
    UHearing::Spy=nullptr;Note=Text("%d things on the shelf, %d of them too quiet",L.Num(),Quiet);EXPECT(Quiet==0);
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
// Every gun, one round at a time, in a corridor, in the great hall and under the open sky. Art/Milestone1/Sound/judge.py --each says whether they are guns.
static void Range(const FKey& Gun,const char* Name,std::string& Note){
    if(!Here()){Note="no bank here";return;}
    Scene S;auto* M=S.M;M->Enter(0,0,0,1,0,false);S.P->Page(0);S.Alone();S.Go(1);double Low=0;
    const struct{const char* Name;FVector At;double Yaw;}Places[]={{"corridor",FVector(-6400,-60,96),0},{"hall",FVector(3200,0,96),0},{"yard",FVector(-3300,-500,96),180}};
    for(const auto& W:Places){
        S.At(W.At,W.Yaw,2);S.Tap(Gun);S.Go(1.6);M->Magazine=M->MagSize();S.Out.clear();for(int i=0;i<4;i++){S.Tap(EKeys::LeftMouseButton,.05);S.Go(1.95);}
        const auto L=Measure(S.Out);Low=FMath::Min(Low,L.Short);EXPECT(L.Peak<=.9);if(Gun==EKeys::Backslash){EXPECT(L.Short>-26);EXPECT(L.Short<-15);}else EXPECT(L.Short>-18);Write((std::string("gun_")+Name+"_"+W.Name).c_str(),S.Out);
    }
    Note=Text("the quietest place reaches %.1f LUFS",Low);
}
TEST(earful_gun_cinder){Range(EKeys::Four,"cinder",Note);}
TEST(earful_gun_vespers){Range(EKeys::Two,"vespers",Note);}
TEST(earful_gun_knell){Range(EKeys::Three,"knell",Note);}
TEST(earful_gun_timmy){Range(EKeys::One,"timmy",Note);}
TEST(earful_gun_wren){Range(EKeys::Five,"wren",Note);}
TEST(earful_gun_rush){Range(EKeys::Six,"rush",Note);}
TEST(earful_gun_oxide){Range(EKeys::Seven,"oxide",Note);}
TEST(earful_gun_shrike){Range(EKeys::Eight,"shrike",Note);}
TEST(earful_gun_tocsin){Range(EKeys::Nine,"tocsin",Note);}
TEST(earful_gun_litany){Range(EKeys::Zero,"litany",Note);}
TEST(earful_gun_vigil){Range(EKeys::Equals,"vigil",Note);}
TEST(earful_gun_harrow){Range(EKeys::BackSpace,"harrow",Note);}
TEST(earful_gun_compline){Range(EKeys::Backslash,"compline",Note);}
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
// ---- A player goes along with the crew for three minutes, and whatever jumps out of the quiet is written down with its cause.
namespace {
struct FStart{double T;std::string Name;double Level,Far;bool Own,Seen;};
struct FJump{double T,Rise,Level;std::string Why;double Far;bool Own,Seen;};
std::vector<FStart> Started;const std::vector<float>* Tape=nullptr;ARunner* Me=nullptr;ARelayPilot* Mine=nullptr;
void Note_(int32 Take,float Loud,float Pitch,bool Loop,const FVector* At,float Delay){
    Tell(Take,Loud,Pitch,Loop,At,Delay);if(!Bank||!Tape||!Me)return;std::string N="?";for(const auto& k:Names())if(k.first<=Take)N=k.second;
    static std::map<int,double> Rms;if(!Rms.count(Take))Rms[Take]=Bank->Energy(Take);
    const FVector Eye=Me->ViewOrigin();const double Far=At?FVector::Dist(*At,Eye):0;bool Seen=false;
    if(At&&Far>1){const FVector Dir=(*At-Eye)/Far;if((Dir|Mine->GetControlRotation().Vector())>.55){FHitResult H;FCollisionQueryParams Q(NAME_None,false,Me);Seen=!Me->GetWorld()->LineTraceSingleByChannel(H,Eye,*At+FVector(0,0,30),ECC_Visibility,Q)||H.Distance>Far-90;}}
    Started.push_back({double(Tape->size()/2)/Hz+Delay,N,10*std::log10(Rms[Take]*Loud*Loud+1e-12),Far,!At||Far<150,Seen});
}
void Listen(const char* Name,int32 Seed,double Seconds,bool Fights,double Late=0){
    Scene S(TEXT("?Bots=1?Vielle=0"));UHearing::Spy=Note_;Started.clear();Tape=&S.Out;Me=S.M;Mine=S.P;FMath::RandInit(Seed);
    S.M->Enter(0,0,0,1,0,false);S.P->Page(0);S.Go(1);S.R.W->Time_+=Late;S.M->Maximum=S.M->Hp=9000;double Fire=0,Rest=0;bool Down=false,Walk=false,Run=false;int Shots=0,Stops=0;
    // Where to: from one place with something in it to the next, like somebody who is looking for things.
    const auto* Map=UWalkMap::Of(S.R.Mode);FTrail Way;std::vector<FVector> Tour;for(const auto& C:Site::Caches)if(C.Z<60)Tour.push_back(FVector(C.X,C.Y,C.Z));std::sort(Tour.begin(),Tour.end(),[&](const FVector& a,const FVector& b){const FVector O=S.M->GetActorLocation();return FVector::DistSquared(a,O)<FVector::DistSquared(b,O);});
    size_t Leg=0;const size_t Stride=5+Seed%4;double Since=0;
    for(double t=0;t<Seconds;t+=1/30.){
        const FVector Feet=S.M->GetActorLocation()-FVector(0,0,S.M->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());const FVector To=Tour.empty()?Feet:Tour[(Leg*Stride)%Tour.size()];Since+=1/30.;
        FVector Go=Map?Way.Steer(*Map,Feet,To,34,1/30.f):FVector::ZeroVector;if(FVector::Dist2D(Feet,To)<170||Go.IsNearlyZero()||Way.Lost||Since>40){if(FVector::Dist2D(Feet,To)<240)Stops++;Leg++;Since=0;Way.Forget();Go=FVector::ZeroVector;}
        const FVector Eye=S.M->ViewOrigin();ASentry* Foe=nullptr;double Near=2600*2600.;if(Fights&&S.R.W->GetTimeSeconds()>25)for(TActorIterator<ASentry> I(S.R.W);I;++I)if(I->Hull>0){const FVector To=I->GetActorLocation()+FVector(0,0,20);const double D=FVector::DistSquared(To,Eye);if(D<Near){FHitResult H;FCollisionQueryParams Q(NAME_None,false,S.M);if(!S.R.W->LineTraceSingleByChannel(H,Eye,To,ECC_Visibility,Q)||H.GetActor()==*I){Near=D;Foe=*I;}}}
        FRotator Look=S.P->GetControlRotation();if(Foe)Look=(Foe->GetActorLocation()+FVector(0,0,25)-Eye).Rotation();else if(!Go.IsNearlyZero())Look=FRotator(0,Go.Rotation().Yaw,0);
        FRotator Now=S.P->GetControlRotation();Now.Yaw+=FMath::Clamp(FMath::FindDeltaAngleDegrees(Now.Yaw,Look.Yaw),-9.,9.);Now.Pitch+=FMath::Clamp(FMath::FindDeltaAngleDegrees(Now.Pitch,Look.Pitch),-5.,5.);S.P->SetControlRotation(Now);
        const bool W=!Foe&&!Go.IsNearlyZero()&&FMath::Abs(FMath::FindDeltaAngleDegrees(Now.Yaw,Look.Yaw))<40,Q=W&&FVector::Dist2D(Feet,To)>1500;if(W!=Walk){Walk=W;S.Key(EKeys::W,W);}if(Q!=Run){Run=Q;S.Key(EKeys::LeftShift,Q);}
        const bool F=Foe&&FMath::Abs(FMath::FindDeltaAngleDegrees(Now.Yaw,Look.Yaw))<3&&t>Rest;if(F!=Down){Down=F;S.Key(EKeys::LeftMouseButton,F);if(F){Fire=t;Shots++;}}if(Down&&t-Fire>.7){Down=false;S.Key(EKeys::LeftMouseButton,false);Rest=t+.55;}
        if(S.M->Magazine<4&&S.M->Reload<=0&&!Down)S.Tap(EKeys::R);
        S.Go(1/30.);
    }
    // ---- where does the level jump?
    const int B=Hz/20;std::vector<double> E;{double z[2][4]={},Sum=0;int k=0;for(size_t i=0;i*2+1<S.Out.size();i++){for(int c=0;c<2;c++){const double x=S.Out[i*2+c];auto* q=z[c];const double y=1.53512485958697*x+q[0];q[0]=-2.69169618940638*x+1.69065929318241*y+q[1];q[1]=1.19839281085285*x-.73248077421585*y;const double w=y+q[2];q[2]=-2*y+1.99004745483398*w+q[3];q[3]=y-.99007225036621*w;Sum+=w*w;}if(++k==B){E.push_back(Sum/B);Sum=0;k=0;}}}
    auto Db=[](double P){return -.691+10*std::log10(P+1e-12);};double Avg=E.empty()?0:E[0];std::vector<FJump> J;double Last=-9;std::vector<double> Sorted;
    for(size_t i=1;i<E.size();i++){const double T=i*.05,L=Db(E[i]),Was=Db(Avg);Sorted.push_back(L);
        if(i>60&&L>-32&&L-Was>15&&T-Last>.35){Last=T;const FStart* W=nullptr;for(const auto& s:Started)if(s.T>T-.16&&s.T<T+.06&&(!W||s.Level>W->Level))W=&s;J.push_back({T,L-Was,L,W?W->Name:"?",W?W->Far/100:0,W&&W->Own,W&&W->Seen});}
        Avg+=(E[i]-Avg)*(E[i]>Avg?.10:.03);}
    std::sort(Sorted.begin(),Sorted.end());auto At=[&](double q){return Sorted.empty()?-99.:Sorted[size_t(q*(Sorted.size()-1))];};
    std::map<std::string,std::vector<const FJump*>> By;int Blind=0;for(const auto& j:J){By[j.Why].push_back(&j);if(!j.Own&&!j.Seen)Blind++;}
    std::vector<std::pair<int,std::string>> Order;for(auto& b:By)Order.push_back({int(b.second.size()),b.first});std::sort(Order.rbegin(),Order.rend());
    std::printf("  level: quiet tenth %.1f, middle %.1f, loud tenth %.1f, loudest %.1f LUFS; %d places reached, %d bursts fired\n",At(.1),At(.5),At(.9),At(1),Stops,Shots);
    for(auto& o:Order){double Up=0,Lv=-99,Fr=0;int Un=0,Ow=0;for(auto* j:By[o.second]){Up=std::max(Up,j->Rise);Lv=std::max(Lv,j->Level);Fr+=j->Far/o.first;Un+=!j->Own&&!j->Seen;Ow+=j->Own;}std::printf("  jump %-13s %3d times  up to +%4.1f dB  loudest %6.1f  mean distance %5.1f m  own %d  unseen %d\n",o.second.c_str(),o.first,Up,Lv,Fr,Ow,Un);}
    std::vector<const FJump*> Worst;for(const auto& j:J)if(!j.Own&&!j.Seen)Worst.push_back(&j);std::sort(Worst.begin(),Worst.end(),[](auto* a,auto* b){return a->Level>b->Level;});for(size_t i=0;i<Worst.size()&&i<14;i++)std::printf("  unseen: %6.1f s  %-13s %6.1f LUFS  +%.1f dB  %.1f m away\n",Worst[i]->T,Worst[i]->Why.c_str(),Worst[i]->Level,Worst[i]->Rise,Worst[i]->Far);
    Tape=nullptr;Me=nullptr;Mine=nullptr;Note=S.Done(Name)+Text("; %d jumps, %d of them unseen",int(J.size()),Blind);EXPECT(Blind==0);
}
}
TEST(earful_raid_a){if(!Here()){Note="no bank here";return;}Listen("raid_a",11,150,true,60);}
TEST(earful_raid_b){if(!Here()){Note="no bank here";return;}Listen("raid_b",12,150,true,300);}
TEST(earful_raid_c){if(!Here()){Note="no bank here";return;}Listen("raid_c",13,150,false,200);}
