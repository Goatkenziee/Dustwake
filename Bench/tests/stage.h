// Bench: sets up a raid the way the engine would and moves the clock. See main.cpp.
#pragma once
#include "bench.h"
#include "Relay.h"
#include "Palette.h"
#include "Site.h"
class UWalkMap;
namespace Stage{
int32 Paths(UWalkMap* Map);                              // the finished walk map, read from a file if this program has measured it before

struct Case{const char* Name;void(*Run)();}; std::vector<Case>& All(); inline std::vector<std::string> Fails; inline std::string Note;
struct Add{Add(const char* n,void(*f)()){All().push_back({n,f});}};
#define TEST(N) static void N();static Stage::Add Add_##N(#N,&N);static void N()
#define EXPECT(x) do{if(!(x))Stage::Fails.push_back(std::string(#x)+"   "+std::string(__FILE__).substr(std::string(__FILE__).rfind('/')+1)+":"+std::to_string(__LINE__));}while(0)
#define EXPECT_NEAR(a,b,e) do{const double A_=double(a),B_=double(b);if(!(std::fabs(A_-B_)<=(e)))Stage::Fails.push_back(std::string(#a)+" is "+std::to_string(A_)+", wanted "+std::to_string(B_)+"   line "+std::to_string(__LINE__));}while(0)
inline std::string Text(const char* f,...){char b[600];va_list a;va_start(a,f);std::vsnprintf(b,600,f,a);va_end(a);return b;}
// A world with the game's own mode in it. Players join with Join(), the clock moves with Run().
struct Raid{
    UWorld* W=nullptr;ARelayMode* Mode=nullptr;std::vector<ARelayPilot*> Pilots;
    explicit Raid(ENetMode Net=NM_ListenServer,bool Hospital=false,const TCHAR* Options=TEXT(""),const TCHAR* Line=TEXT(""));
    ~Raid();
    ARelayPilot* Join(bool Local=false);
    ARunner* Man(int i)const{return Cast<ARunner>(Pilots[size_t(i)]->GetPawn());}
    void Run(double Seconds,double Step=1/30.);
    void Press(ARelayPilot* P,const FKey& K);void Release(ARelayPilot* P,const FKey& K);
    template<class F> bool Until(double Seconds,F&& f,double Step=1/30.){for(double t=0;t<Seconds;t+=Step){W->Tick_(float(Step));if(f())return true;}return false;}
    template<class T> std::vector<T*> Find()const{std::vector<T*> L;for(TActorIterator<T> i(W);i;++i)L.push_back(*i);return L;}
};
ARunner* Observer(Raid& R);                              // the one person a raid needs to keep going, where nobody can come, see or hear them. greybox.cpp
}
