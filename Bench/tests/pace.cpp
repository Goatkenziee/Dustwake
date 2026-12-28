#include "stage.h"
using namespace Stage;
// The line about the speed of the game: every twenty seconds, with the right numbers in it.
TEST(pace_is_written_down){
    Raid R(NM_ListenServer);R.Join(true);R.Run(.6);
    Bench::Logs.clear();R.Run(45,1/50.);
    int Lines=0;std::wstring Last;for(auto& L:Bench::Logs)if(L.find(L"PACE fps=")!=std::wstring::npos){Lines++;Last=L;}
    Note=Bench::Narrow(Last.c_str());
    EXPECT(Lines==2);EXPECT(Last.find(L"fps=50 middle=20.0ms")!=std::wstring::npos);
}
