// The ways out, and what the screen says about them. Whoever stands in a lift that runs must not read that it is shut.
#include "stage.h"
#include "Raid.h"
#include "Walk.h"
using namespace Stage;
// Every word on the screen of a pilot.
static std::vector<std::string> Words(ARelayPilot* P){
    auto* U=P->MyHUD.Get();if(!U)return {};if(!U->Canvas)U->Canvas=NewObject<UCanvas>();auto* C=U->Canvas.Get();Bench::Wide=1600;Bench::High=900;C->ClipX=C->SizeX=1600;C->ClipY=C->SizeY=900;
    C->Ink_.clear();U->DrawHUD();std::vector<std::string> O;std::string One;for(auto& i:C->Ink_)if(!i.Text.empty()&&i.Tint.A>.05f){const std::string T=Bench::Narrow(i.Text);if(T.size()==1)One+=T;else O.push_back(T);}O.push_back(One);return O;      // spaced words are written letter by letter
}
static bool Says(const std::vector<std::string>& All,const char* What){for(auto& s:All)if(s.find(What)!=std::string::npos)return true;return false;}
TEST(ways_the_screen_tells_the_truth){
    std::string All;
    for(double Age:{100.,340.,400.,700.,900.,1100.}){
        Raid R(NM_ListenServer,true,TEXT("?Bots=0"));auto* P=R.Join(true);R.Run(.4);Stage::Paths(UWalkMap::Of(R.Mode));P->Pick(0);R.Run(.5);auto* M=R.Man(0);for(auto* G:R.Find<ASentry>())G->Destroy();auto* S=ARaidState::Of(M);
        R.W->Time_+=Age-S->Age();M->TimeLeft=1e6;M->Landed=9;for(auto* G:R.Find<ASentry>())G->Destroy();
        for(int N:{1,2,3,4}){
            M->SetActorLocation(DW::Exit(N)+FVector(0,0,100));M->Invulnerable=99;R.Run(.4,1/60.);Words(P);const auto W=Words(P);const bool Runs=S->Open(N);
            if(M->LiftHere()!=N)All+=Text("not at lift %d; ",N);
            EXPECT(M->LiftHere()==N);EXPECT(Says(W,"ten seconds, and loud")==Runs);EXPECT(!Says(W,"SHUT"));EXPECT(!Says(W,"Nobody gets out"));EXPECT(Says(W,"OPEN")==(S->Open(1)||S->Open(2)));EXPECT(Says(W,"TWO MORE")==(S->Open(1)!=S->Open(2)));
            if(Runs){M->Act(1);EXPECT(M->Lift>9);M->Lift=0;}
        }
        All+=Text("%.0f s: %d %d; ",Age,int(S->Open(1)),int(S->Open(2)));
    }
    Note=All;
}
