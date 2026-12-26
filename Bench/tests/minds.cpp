// How computer couriers fight a person: dangerous, but never instantly.
#include "stage.h"
#include "Raid.h"
#include "Mind.h"
#include "Walk.h"
#include "Arsenal.h"
using namespace Stage;
// Seconds until a person in the open goes down. The person stands or runs from side to side and never shoots back.
static double Fall(int Seed,int Men,double Range,bool Moving){
    Raid R(NM_ListenServer,false);FMath::RandInit(Seed*131+7);
    Stage::Paths(R.W->GetSubsystem<UWalkMap>());for(auto* G:R.Find<ASentry>())G->Destroy();
    R.Join(true);auto* P=R.Man(0);P->Enter(0,0,0,1,0,false);
    // A place with nothing between the two sides.
    FVector At;bool Open=false;
    for(int k=0;k<400&&!Open;k++){
        At=FVector(FMath::FRandRange(-9000.f,6000.f),FMath::FRandRange(-6000.f,6000.f),100);Open=true;
        for(int u=-2;u<=2&&Open;u++)for(int v=-2;v<=2&&Open;v++){const FVector A=At+FVector(0,u*170,0),B=At+FVector(Range,v*170,0);
            Open=!R.W->SweepTestByObjectType(A,B,FQuat::Identity,FCollisionObjectQueryParams(ECC_WorldStatic),FCollisionShape::MakeSphere(40),FCollisionQueryParams());}
    }
    if(!Open)return -1;
    P->SetActorLocation(At);R.Pilots[0]->SetControlRotation(FRotator::ZeroRotator);
    for(int i=0;i<Men;i++){auto* M=ACourierMind::Send(R.W,3,i);if(!M)return -1;auto* B=Cast<ARunner>(M->GetPawn());B->SetActorLocation(At+FVector(Range,i*220-220,0));M->SetControlRotation(FRotator(0,180,0));M->Watch=B->GetActorLocation()-FVector(900,0,0);B->TimeLeft=250;}
    R.Mode->Plans[2].Temper=1;R.Mode->Plans[2].Patience=9999;     // people who came to fight, and the quiet first minutes are over
    int Fired=0,Mag=-1,Gun=-1;auto* First=[&]()->ARunner*{for(auto* Q:R.Find<ARunner>())if(Q->Alias)return Q;return nullptr;}();
    double t=0;for(;t<40&&P->Active&&P->Fading<=0;t+=1/30.){if(Moving)P->AddMovementInput(FVector(0,std::fmod(t,2.6)<1.3?1:-1,0));R.Run(1/30.-1e-4);if(First){if(First->Magazine<Mag)Fired+=Mag-First->Magazine;Mag=First->Magazine;Gun=First->GunId();}}
    if(auto* Mind=First?Cast<ACourierMind>(First->GetController()):nullptr)std::printf("      seed %d gun %d %.1f s, %d rounds, skill %.2f job %d at %.0f away, hp %d\n",Seed,Gun,t,Fired,Mind->Skill,int(Mind->Job),FVector::Dist(First->GetActorLocation(),P->GetActorLocation()),P->Hp);
    return t;
}
static void Fair(const char* Name,int Men,double Range,bool Moving,double Low,double High){
    const int Many=Men>1?24:40;                         // ten were not enough: the average moved by a second with the draw
    std::vector<double> L;for(int s=1;s<=Many;s++)L.push_back(Fall(s,Men,Range,Moving));
    std::sort(L.begin(),L.end());double Sum=0;for(double v:L)Sum+=v;const double Mean=Sum/L.size();
    Note+=Text("%s: %.1f s (%.1f to %.1f)  ",Name,Mean,L.front(),L.back());
    EXPECT(Mean>=Low);EXPECT(Mean<=High);EXPECT(L.front()>.9);
}
// Both guns are empty and somebody stands in front of them. Nobody stays there and dances: they get out of sight.
TEST(minds_without_a_round){
    double Shown=0,Stood=0,Swaps=0;int Men=0;std::string Tale;
    for(int s=1;s<=12;s++){
        Raid R(NM_ListenServer,true,TEXT("?Bots=0"));FMath::RandInit(s*131+7);R.Run(.1);Stage::Paths(UWalkMap::Of(R.Mode));for(auto* G:R.Find<ASentry>())G->Destroy();
        R.Join(true);auto* P=R.Man(0);P->Enter(0,0,0,1,0,false);P->Maximum=P->Hp=2000000000;const FVector At(-6300,0,96);
        auto* M=ACourierMind::Send(R.W,3,0);if(!M)continue;auto* B=Cast<ARunner>(M->GetPawn());P->SetActorLocation(At);B->SetActorLocation(At+FVector(1100,0,0));B->TimeLeft=250;
        R.Pilots[0]->SetControlRotation(FRotator::ZeroRotator);M->SetControlRotation(FRotator(0,180,0));M->Watch=At;R.Mode->Plans[2].Temper=1;R.Mode->Plans[2].Patience=9999;
        double In=0,Still=0;int Gun=-1,Swap=0;Men++;std::string Jobs;int Was=-1;
        for(double t=0;t<14;t+=1/30.){
            B->Magazine=B->Reserve=0;for(int32 i=0;i<Arsenal::Count;i++)B->Rounds[i]=B->Stock[i]=0;R.Run(1/30.-1e-4);
            FHitResult H;const bool Sees=!R.W->LineTraceSingleByChannel(H,P->ViewOrigin(),B->GetActorLocation(),ECC_Visibility,FCollisionQueryParams(NAME_None,false,P))||H.GetActor()==B;
            if(t>5&&Sees&&FVector::Dist(B->GetActorLocation(),P->GetActorLocation())<3000){In+=1/30.;if(B->GetVelocity().Size2D()<150)Still+=1/30.;}
            if(int(M->Job)!=Was&&Jobs.size()<40){Was=int(M->Job);Jobs+=Text("%d@%.0f ",Was,t);}
            if(B->GunId()!=Gun){Swap+=Gun>=0;Gun=B->GunId();}
        }
        Shown+=In;Stood+=Still;Swaps+=Swap;Tale+=Text("\n         seen %.1f s, standing %.1f of them, %.0f away at the end, %d swaps, jobs %s",In,Still,FVector::Dist(B->GetActorLocation(),P->GetActorLocation()),Swap,Jobs.c_str());
    }
    std::printf("%s\n",Tale.c_str());Note=Text("of the last nine seconds %.1f in plain sight, %.1f of them standing, %.1f times to the other empty gun",Shown/FMath::Max(1,Men),Stood/FMath::Max(1,Men),Swaps/FMath::Max(1,Men));
    EXPECT(Men==12);EXPECT(Shown/Men<4.5);EXPECT(Stood/Men<1);EXPECT(Swaps/Men<3);
}
TEST(minds_one_against_a_standing_person){Fair("one, 15 m, standing",1,1500,false,4,16);}
TEST(minds_one_close){Fair("one, 6 m, standing",1,600,false,2.2,9);}
TEST(minds_three_against_a_standing_person){Fair("three, 15 m, standing",3,1500,false,2.4,8);}
TEST(minds_three_against_a_moving_person){Fair("three, 15 m, moving",3,1500,true,3.5,12);}
TEST(minds_one_far){Fair("one, 35 m, moving",1,3500,true,9,41);}

