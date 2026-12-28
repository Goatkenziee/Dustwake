// The three scripted runs that check.ps1 starts on the PC, played here with the same command lines and the same wanted line.
// On the PC they prove the packaged game. Here they catch the day a change breaks one of them, long before anybody packages anything.
#include "stage.h"
using namespace Stage;
static bool Says(const char* Want,std::string* Last=nullptr){
    bool Hit=false;const std::string w(Want);
    for(const auto& L:Bench::Logs){const std::string s=Bench::Narrow(L);if(s.find(w)!=std::string::npos){Hit=true;if(Last)*Last=s;}}
    return Hit;
}
static void Play(const TCHAR* Line,const char* Want,double Longest,double Step){
    Raid R(NM_Standalone,false,TEXT(""),Line);R.Join(true);
    double t=0;for(;t<Longest&&!Bench::Set.Quit;t+=Step)R.W->Tick_(float(Step));
    std::string Last;const bool Hit=Says(Want,&Last);
    if(!Hit)for(const auto& L:Bench::Logs){const std::string s=Bench::Narrow(L);if(s.find("RECLAIM")!=std::string::npos||s.find("PROOF")!=std::string::npos||s.find("result")!=std::string::npos||s.find("WIRE")!=std::string::npos||s.find("route")!=std::string::npos||s.find("DUSTWAKE")!=std::string::npos)std::printf("        %s\n",s.substr(0,200).c_str());}
    Note=Text("%.1f s, %s",t,Last.substr(0,560).c_str());
    EXPECT(Hit);EXPECT(Bench::Set.Quit);
}
TEST(script_route){Play(TEXT("-DustwakeTest -Courier=Check -DustwakeRoute"),"route completed success=1",150,1/30.);}
TEST(script_rescue){Play(TEXT("-DustwakeTest -Courier=Check -MindReview -CrownTest -CrownMove -DistrictLine -RescueTest"),"RECLAIM test carry=1 roundtrip=1",150,1/60.);}
TEST(script_proof){Play(TEXT("-DustwakeTest -Courier=Check -WireProof"),"PROOF lost bank=3",60,1/60.);}
