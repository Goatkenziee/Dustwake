// Is a sound heard at the moment one sees its cause? Picture and sound are asked separately and compared, 240 times a second.
#include "stage.h"
#define private public
#define protected public
#include "Hearing.h"
#undef private
#undef protected
#include "Earshot.h"
#include "Works.h"
#include "Arsenal.h"
#include "Components/StaticMeshComponent.h"
#include <map>
#include <vector>
using namespace Stage;
namespace {
struct FHeard{int Take;double At,Loud,Start;};                      // At: where the take is loudest. Start: where it begins
std::vector<FHeard> Said;UWorld* Clock=nullptr;
void Write(int32 Take,float Loud,float Pitch,bool Loop,const FVector*,float Delay){if(Clock&&!Loop)Said.push_back({Take,Clock->Time_+Delay+Foundry::Lands[Take]*.001/Pitch,Loud,Clock->Time_+Delay});}
double When(const Foundry::FSet& Set,double From){double T=-1;for(const auto& s:Said)if(s.Take>=Set.First&&s.Take<Set.First+Set.Count&&s.At>From&&(T<0||s.At<T))T=s.At;return T;}
double Starts(const Foundry::FSet& Set){double T=-1;for(const auto& s:Said)if(s.Take>=Set.First&&s.Take<Set.First+Set.Count&&(T<0||s.Start<T))T=s.Start;return T;}
double Loudest(const Foundry::FSet& Set){double T=0;for(const auto& s:Said)if(s.Take>=Set.First&&s.Take<Set.First+Set.Count)T=std::max(T,s.Loud);return T;}
struct Bench_{
    Raid R;ARelayPilot* P;ARunner* M;
    explicit Bench_(int Slot,const TCHAR* Options=TEXT("?Bots=0")):R((Bench::Audible=true,NM_ListenServer),true,Options),P(R.Join(true)){
        R.Run(.6);P->Pick(0);R.Run(.8);M=R.Man(0);for(TActorIterator<ASentry> I(R.W);I;++I)I->Hull=0;M->Tool=Slot<5?Slot:0;M->Kit=Slot>=5?Slot-4:0;M->Magazine=M->MagSize();M->Reserve=200;R.Run(1.2);
        Said.clear();Clock=R.W;UHearing::Spy=Write;
    }
    ~Bench_(){UHearing::Spy=nullptr;Clock=nullptr;}
};
bool Bank(ARelayPilot* P){return P->Hearing&&P->Hearing->Works();}
}
// The long rifle and the shotgun: the hand works the next round in, and one hears it do that.
TEST(clock_bolt_and_pump){
    for(int Slot:{2,1}){
        Bench_ B(Slot);if(!Bank(B.P)){Note="no bank here";return;}auto* M=B.M;const double Shot=B.R.W->Time_;const FRotator Aim=B.P->GetControlRotation();M->Trigger(Aim,false,false);
        double Top=0,Backed=0,Homed=0,Up=0,Down=0,UpMost=0;
        for(int i=0;i<300;i++){B.R.W->Tick_(1/240.f);const double T=B.R.W->Time_-Shot,S=Slot==2?M->Works->Slide(*M):M->Works->Pumped(*M),U=M->Works->Turned(*M);if(S>Top+.002){Top=S;Backed=T;}if(S>.02)Homed=T;if(U>UpMost+.0005){UpMost=U;Up=T;}if(U>.01)Down=T;}
        const double Back=When(Slot==2?Foundry::RifleBack:Foundry::PumpBack,Shot)-Shot,Home=When(Slot==2?Foundry::RifleHome:Foundry::PumpHome,Shot)-Shot;
        Note+=Text("%s: seen back %.3f heard %.3f, seen home %.3f heard %.3f. ",Slot==2?"KNELL":"VESPERS",Backed,Back,Homed,Home);EXPECT(Top>3);EXPECT_NEAR(Back,Backed,.03);EXPECT_NEAR(Home,Homed,.03);
        if(Slot==2){const double U=When(Foundry::RifleUp,Shot)-Shot,D=When(Foundry::RifleDown,Shot)-Shot;Note+=Text("handle seen up to %.3f heard %.3f, seen down %.3f heard %.3f. ",Up,U,Down,D);EXPECT(U>Up-.12&&U<Up+.02);EXPECT_NEAR(D,Down,.03);}
    }
}
// Magazine out, magazine home, the knob: for every gun, whatever its reload takes.
TEST(clock_reload){
    for(int Slot=0;Slot<Arsenal::Count;Slot++){
        Bench_ B(Slot);if(!Bank(B.P)){Note="no bank here";return;}auto* M=B.M;M->Magazine=3;M->Act(4);EXPECT(M->Reload>0);
        const auto* Set=M->Works->View[1].Set;const auto* Mag=Set?Set->Find(TEXT("Mag")):nullptr;double Left=-1,In=-1,Back=-1,Shut=-1,Began=-1,Falls=-1,Top=0;bool Away=false;
        for(int i=0;i<240*4&&(M->Reload>0||i<20);i++){
            B.R.W->Tick_(1/240.f);const double T=B.R.W->Time_,Off=Mag?FVector::Dist(M->MagPart[1]->GetRelativeLocation(),Mag->At):0,S=M->Works->Slide(*M);
            if(Off>1.5&&Left<0)Left=T;if(Off>4)Away=true;if(Away&&Off<.3&&In<0)In=T;if(In>0&&S>Top+.002){Top=S;Back=T;}if(In>0&&Top>2&&S>.05)Shut=T;
            if(In>0&&S>.05&&Began<0)Began=T;if(In>0&&M->Works->Clear>.05&&Falls<0)Falls=T;}
        // The PRISM takes a glass cell instead of a magazine. The VIGIL has a lever instead of a bolt, one take for the way down and up again, and a green arm that falls when all is ready.
        const bool Lever=Slot==Arsenal::Box;if(Lever){Back=Began;Shut=Falls;}const double Out=When(Foundry::MagOut,0),Home=When(Slot==Arsenal::Lamp?Foundry::PrismCell:Foundry::MagIn,0),Pulled=Lever?Starts(Foundry::VigilLever):When(Foundry::BoltBack,0),Closed=Lever?Starts(Foundry::VigilGreen):When(Foundry::BoltHome,0);   // the lever's take goes on for a quarter of a second, the green one swells
        Note+=Text("%s out %+.0f in %+.0f",Bench::Narrow(Arsenal::Set(Slot)).c_str(),(Out-Left)*1000,(Home-In)*1000);
        EXPECT(Left>0&&In>0);EXPECT_NEAR(Out,Left,.07);EXPECT_NEAR(Home,In,.05);
        if(Top>2&&Slot!=1){Note+=Text(" back %+.0f shut %+.0f",(Pulled-Back)*1000,(Closed-Shut)*1000);EXPECT_NEAR(Pulled,Back,.06);EXPECT_NEAR(Closed,Shut,.06);}
        Note+=" ms. ";
    }
}
// A boot of one's own crew, a boot of a stranger, one's own: the stranger is the one to be heard.
TEST(clock_whose_boots){
    Bench_ B(3,TEXT("?Bots=1"));if(!Bank(B.P)){Note="no bank here";return;}auto* M=B.M;B.R.Run(6);ARunner *Mate=nullptr,*Other=nullptr;for(TActorIterator<ARunner> I(B.R.W);I;++I)if(*I!=M&&I->Active){if(I->CrewId==M->CrewId)Mate=*I;else Other=*I;}
    EXPECT(Mate&&Other);if(!Mate||!Other)return;auto Try=[&](ARunner* Who,double Away){Said.clear();const FVector Was=Who->GetActorLocation();Who->SetActorLocation(M->GetActorLocation()+M->GetActorForwardVector()*Away);Who->GetCharacterMovement()->Velocity=FVector(420,0,0);Ear::Step(Who,2,false);Who->SetActorLocation(Was);double T=0;for(const auto& s:Said)T=std::max(T,s.Loud);return T;};
    M->GetCharacterMovement()->Velocity=FVector(420,0,0);Said.clear();Ear::Step(M,2,false);double Own=0;for(const auto& s:Said)Own=std::max(Own,s.Loud);
    const double Friend=Try(Mate,220),Near=Try(Other,220),Far=Try(Other,1600);auto Db=[](double A,double B2){return 20*std::log10(std::max(1e-6,A)/std::max(1e-6,B2));};
    Note=Text("against one's own boots: a mate two metres away %+.1f dB, a stranger there %+.1f dB, a stranger at 16 m %+.1f dB",Db(Friend,Own),Db(Near,Own),Db(Far,Own));
    EXPECT(Friend<Near*.7);EXPECT(Db(Friend,Own)<0);EXPECT(Db(Near,Own)<4);EXPECT(Db(Far,Own)>-9);
}
// Somebody of the crew fires beside the listener, the listener fires: the own gun leads.
TEST(clock_own_gun_leads){
    Bench_ B(3,TEXT("?Bots=1"));if(!Bank(B.P)){Note="no bank here";return;}auto* M=B.M;B.R.Run(6);ARunner* Mate=nullptr;for(TActorIterator<ARunner> I(B.R.W);I;++I)if(*I!=M&&I->Active&&I->CrewId==M->CrewId)Mate=*I;EXPECT(Mate!=nullptr);if(!Mate)return;
    Mate->Tool=M->Tool=0;Mate->Kit=M->Kit=0;Mate->SetActorLocation(M->GetActorLocation()+M->GetActorRightVector()*220);const FVector To=M->GetActorLocation()+M->GetActorForwardVector()*900;
    Said.clear();Ear::Shot(M,0,To,1);const double Own=Loudest(Foundry::CinderShot);Said.clear();Ear::Shot(Mate,0,To,1);const double Other=Loudest(Foundry::CinderShot);
    Note=Text("own %.2f, the mate's beside one %.2f",Own,Other);EXPECT(Own>.5);EXPECT(Other<Own*.75);EXPECT(Other>Own*.3);
}
// The crack of the copper gun belongs to its flash.
TEST(clock_every_gun_fires_at_once){
    const Foundry::FSet Shots[]={Foundry::CinderShot,Foundry::VespersShot,Foundry::KnellShot,Foundry::TimmyShot,Foundry::WrenShot,Foundry::RushShot,Foundry::OxideShot,Foundry::ShrikeShot,Foundry::TocsinShot,Foundry::LitanyShot,Foundry::PrismShot,Foundry::VigilShot,Foundry::HarrowShot,Foundry::ComplineShot};
    static_assert(UE_ARRAY_COUNT(Shots)==Arsenal::Count,"a new gun belongs in this list");
    // The first crack comes within five milliseconds, the workshop sees to that. This is where it is loudest: with the big ones a little later, but never two pictures after the flash.
    for(const auto& S:Shots)for(int i=0;i<S.Count;i++){EXPECT(Foundry::Lands[S.First+i]<=30);}
    for(int Slot=0;Slot<Arsenal::Count;Slot++){Bench_ B(Slot);if(!Bank(B.P)){Note="no bank here";return;}const double T=B.R.W->Time_;const FRotator Aim=B.P->GetControlRotation();B.M->Trigger(Aim,false,false);B.R.W->Tick_(1/240.f);double At=When(Shots[Slot],0);Note+=Text("%s %+.0f ms ",Bench::Narrow(Arsenal::Set(Slot)).c_str(),(At-T)*1000);EXPECT(At>0);EXPECT(At-T<.03);}
}
