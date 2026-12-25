// Guards do not know at once what they see, and nobody is received by one.
#include "stage.h"
#include <map>
#include <set>
#include "Raid.h"
#include "Mind.h"
#include "Walk.h"
#include "Lineup.h"
#include "GameFramework/CharacterMovementComponent.h"
using namespace Stage;
namespace {
// One guard in a long, lit corridor, and somebody in front of it.
struct FWatch{
    Raid R;ARelayPilot* P;ARunner* M;ASentry* G=nullptr;double Y=0;          // Y: the line along the corridor on which no furniture stands between the two
    FWatch(double Gap,double Facing=180,int Grade=0,double Age=200):R(NM_ListenServer,true,TEXT("?Bots=0")){
        P=R.Join(true);R.Run(.6);Stage::Paths(UWalkMap::Of(R.Mode));P->Pick(0);R.Run(.5);M=R.Man(0);for(auto* S:R.Find<ASentry>())S->Destroy();
        for(double y:{0.,40.,-40.,80.,-80.,120.,-120.}){bool Free=true;for(double z:{60.,100.,160.})Free&=!R.W->LineTraceTestByChannel(FVector(-6300,y,z),FVector(-6300+2600,y,z),ECC_Visibility,FCollisionQueryParams(NAME_None,false,M));if(Free){Y=y;break;}}
        Put(FVector(-6300,Y,96),0);M->Invulnerable=0;G=R.Mode->Post(FVector(-6300+Gap,Y,0),float(Facing),Grade,0,false);G->Stage=true;R.W->Time_+=Age;
    }
    void Put(const FVector& At,double Yaw){M->SetActorLocation(At);M->SetActorRotation(FRotator(0,Yaw,0));P->SetControlRotation(FRotator(0,Yaw,0));M->GetCharacterMovement()->Velocity=FVector::ZeroVector;}
    double Until(double Most=12){double t=0;while(t<Most&&!G->Chasing){G->Pause=9;G->HasMark=false;R.Run(1/30.);t+=1/30.;}return G->Chasing?t:99;}
};
}
// Seconds until it is sure of somebody who only stands there, ten metres off, in the light, when the building is long awake.
static double Plain(){return FWatch(1000).Until();}
TEST(notice_far_takes_longer){
    const double Near=FWatch(300).Until(),Far=FWatch(2000).Until();Note=Text("3 m %.1f s, 20 m %.1f s",Near,Far);EXPECT(Near<.75);EXPECT(Far>1.2&&Far<2.6);
}
TEST(notice_ducked_takes_longer){
    const double Usual=Plain();FWatch Low(1000);Low.G->SetActorLocation(FVector(4000,3000,96));Low.R.Press(Low.P,EKeys::C);Low.R.Run(.4);EXPECT(bool(Low.M->bIsCrouched));Low.G->SetActorLocation(FVector(-5300,Low.Y,96));Low.G->Hunch=0;const double Ducked=Low.Until();
    Note=Text("10 m %.1f s, ducked %.1f s",Usual,Ducked);EXPECT(Ducked>Usual*1.4&&Ducked<9);
}
TEST(notice_behind_its_back){
    const double Usual=Plain();FWatch Back(1000,0);const double Behind=Back.Until();Note=Text("10 m %.1f s, behind its back %.1f s",Usual,Behind);EXPECT(Behind>Usual*1.2);
}
TEST(notice_awake_after_a_noise){
    const double Usual=Plain();FWatch Woken(1000);Woken.G->Listen(FVector(-6300,0,96),9000);const double Awake=Woken.Until();Note=Text("10 m %.1f s, after a noise %.1f s",Usual,Awake);EXPECT(Awake<Usual*.6);
}
TEST(notice_the_building_wakes_slowly){
    const double Usual=Plain(),Early=FWatch(1000,180,0,1).Until(),Far=FWatch(2000,180,0,1).Until(5);Note=Text("10 m %.1f s, in the first minute %.1f s, and nobody is seen over 20 m (%.0f)",Usual,Early,Far);EXPECT(Early>Usual*1.5&&Early<4);EXPECT(Far>90);
}
TEST(notice_one_can_step_back){
    // Half a second in its sight, and gone again. It does not scream, but it comes and looks.
    FWatch W(1900);const FVector At=W.G->GetActorLocation();W.R.Run(1.05);EXPECT(!W.G->Chasing);EXPECT(W.G->Hunch>.5f);EXPECT(W.G->Drift.Size2D()<30);const float Top=W.G->Hunch;
    W.Put(FVector(-6300,-2400,96),0);double t=0;bool Screamed=false;for(;t<9;t+=1/30.){W.R.Run(1/30.);Screamed|=W.G->Chasing;}
    Note=Text("%.0f of 100 sure, then it went %.0f cm to look",Top*100,FVector::Dist2D(At,W.G->GetActorLocation()));EXPECT(!Screamed);EXPECT(FVector::Dist2D(At,W.G->GetActorLocation())>500);
}
TEST(notice_a_hit_is_no_doubt){
    FWatch W(2600);W.R.Run(.1);EXPECT(!W.G->Chasing);W.G->Strike(W.M,5);W.R.Run(.3);EXPECT(W.G->Chasing);
}
// The first minute of a run, for somebody who stays where the crew has set off.
static void Minute(int Gate,std::string& Note){
    Raid R(NM_ListenServer,true,*FString::Printf(TEXT("?Bots=1?Muster=11?Gate=%d"),Gate));auto* P=R.Join(true);Stage::Paths(UWalkMap::Of(R.Mode));R.Run(.6);P->Pick(0);R.Run(.2);auto* M=R.Man(0);
    M->Act(20);while(M->Waits())R.Run(.2);
    const auto* Map=UWalkMap::Of(R.Mode);const int Hp=M->Hp;int Alarms=0,Shots=0;double Close=1e9,First=99;std::set<const ASentry*> Up;std::map<const ARunner*,float> Was;
    for(double t=0;t<60;t+=1/15.){
        R.Run(1/15.,1/15.);
        for(auto* S:R.Find<ASentry>())if(S->Hull>0){const double L=FVector::Dist(S->GetActorLocation(),M->GetActorLocation());if(S->Stage)Close=std::min(Close,L);if(S->Chasing&&L<3500&&!Up.count(S)){Up.insert(S);Alarms++;First=std::min(First,t);}}
        for(auto* C:R.Find<ARunner>())if(C->Active){const float Now=C->RecentShot;if(Now>Was[C]+.05f&&Map->Heard(C->GetActorLocation(),M->GetActorLocation())<4500){Shots++;First=std::min(First,t);}Was[C]=Now;}
    }
    Note=Text("nearest guard %.0f m, %d alarms within 35 m, %d shots within 45 m, first after %.0f s, health %d of %d",Close/100,Alarms,Shots,First,M->Hp,Hp);
    EXPECT(M->Hp==Hp);EXPECT(Alarms<=1);EXPECT(First>18);
}
TEST(notice_quiet_minute_a){Minute(0,Note);}
TEST(notice_quiet_minute_b){Minute(1,Note);}
TEST(notice_quiet_minute_c){Minute(2,Note);}
TEST(notice_quiet_minute_d){Minute(3,Note);}
TEST(notice_quiet_minute_e){Minute(4,Note);}
TEST(notice_quiet_minute_f){Minute(5,Note);}
