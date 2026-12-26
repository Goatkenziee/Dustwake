// What the screen remembers from one picture to the next: the name of a room that fades in, the list of a case, the wheel with the medicine.
// Once it was wiped with every picture for the first six minutes of a raid, because an old line still took a raid for twenty minutes long.
#include "stage.h"
#include "Raid.h"
#include "Walk.h"
#include "Site.h"
using namespace Stage;
struct FGlass
{
    Raid R;ARelayPilot* P;ARunner* M=nullptr;UCanvas* K=nullptr;AHUD* U=nullptr;
    FGlass(double Age):R(NM_ListenServer,true,TEXT("?Bots=0?Muster=0?Guns=0")){
        P=R.Join(true);R.Run(.6);P->Pick(0);R.Run(.1);M=R.Man(0);for(auto* G:R.Find<ASentry>())G->Destroy();
        if(Age>0){auto* S=ARaidState::Of(M);R.W->Time_+=Age-S->Age();}
        M->TimeLeft=ARaidState::Of(M)->Left();R.Mode->SendClock=99;M->Invulnerable=1e6;
        U=P->MyHUD.Get();if(!U->Canvas)U->Canvas=NewObject<UCanvas>();K=U->Canvas.Get();Bench::Wide=1600;Bench::High=900;K->ClipX=K->SizeX=1600;K->ClipY=K->SizeY=900;
    }
    void Draw(){R.W->Tick_(1/60.f);K->Ink_.clear();U->DrawHUD();}
    // How bright these words stand there now: 0 = not at all. Words with air between the letters are drawn letter by letter.
    double Of(const std::string& What){
        double Best=0;std::string One;std::vector<double> A;
        for(auto& i:K->Ink_)if(!i.Text.empty()){const std::string T=Bench::Narrow(i.Text);if(T.size()==1){One+=T;A.push_back(i.Tint.A);}else if(T.find(What)!=std::string::npos)Best=std::max(Best,double(i.Tint.A));}
        for(size_t At=One.find(What);At!=std::string::npos;At=One.find(What,At+1)){double Low=1;for(size_t j=At;j<At+What.size();j++)Low=std::min(Low,A[j]);Best=std::max(Best,Low);}
        return Best;
    }
    double Brightest(const std::string& What,double Seconds){double Top=0;for(int f=0;f<Seconds*60;f++){Draw();Top=std::max(Top,Of(What));}return Top;}
};
static std::string Squeezed(std::string S){std::string O;for(char c:S)if(c!=' ')O+=c;return O;}
static void Remembers(double Age){
    FGlass G(Age);auto* M=G.M;
    // The first words of the raid, and then what the keys do.
    const double First=std::max(G.Brightest("ways out",7),G.Brightest("another",.1)),Keys=G.Brightest("SEARCH",0)+G.Brightest("Look around",0);
    // Into another room: its name is typed under the compass.
    M->SetActorLocation(FVector(-5310,1385,96));G.R.Run(.1);const double Room=G.Brightest("heatre",4);
    // A courier's case: the list has to be there at once, and it has to stay.
    ABoxCache* C=nullptr;for(auto* B:G.R.Find<ABoxCache>())if(FVector::Dist2D(B->GetActorLocation(),FVector(-5422,1323,0))<60)C=B;
    EXPECT(C);if(!C)return;
    G.P->SetControlRotation((C->GetActorLocation()-M->GetActorLocation()).Rotation());M->Act(1);EXPECT(M->Digging==C);const std::string Label=Squeezed(Bench::Narrow(*C->Label()));
    for(int f=0;f<18;f++)G.Draw();
    double Low=1;for(int f=0;f<40&&M->Digging;f++){G.Draw();Low=std::min(Low,std::max(G.Of(Label),G.Of(Bench::Narrow(*C->Label()))));}
    M->StopDigging();
    // The wheel with the medicine.
    G.R.Press(G.P,EKeys::F);for(int f=0;f<30;f++)G.Draw();double Wheel=0;EXPECT(G.P->Wheel);for(auto& i:G.K->Ink_)if(i.Text.empty()&&std::hypot(i.A.X-800,i.A.Y-450)<190&&std::hypot(i.A.X-800,i.A.Y-450)>90)Wheel=std::max(Wheel,double(i.Tint.A));
    G.R.Release(G.P,EKeys::F);
    Note=Text("%.0f s into the raid: first words %.2f, room %.2f, list %.2f, wheel %.2f (keys %.2f)",Age,First,Room,Low,Wheel,Keys);
    EXPECT(First>.85);EXPECT(Room>.75);EXPECT(Low>.95);EXPECT(Wheel>.6);
}
TEST(face_remembers_at_the_start){Remembers(0);}
TEST(face_remembers_after_four_minutes){Remembers(240);}
TEST(face_remembers_after_eight_minutes){Remembers(480);}
// And whoever goes in a second time reads the first words again.
TEST(face_a_new_raid_wipes_it){
    FGlass G(0);const double Once=G.Brightest("ways out",7),After=G.Brightest("ways out",3);
    G.M->Act(99);G.R.Run(.8);EXPECT(!G.M->Active);G.P->WaitInput=0;G.P->Pick(0);G.R.Run(.1);G.M=G.R.Man(0);EXPECT(G.M->Active);const double Again=G.Brightest("ways out",7);
    Note=Text("first raid %.2f, later in it %.2f, next raid %.2f",Once,After,Again);EXPECT(Once>.85);EXPECT(After<.05);EXPECT(Again>.85);
}
