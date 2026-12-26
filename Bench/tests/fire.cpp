// Fire is made of tongues: cards that look at the eye, lie along their flight, widen and tear while they age, and are gone when they have burnt out.
#define private public
#define protected public
#include "stage.h"
#undef private
#undef protected
#include "Components/InstancedStaticMeshComponent.h"
using namespace Stage;
struct FBlaze{
    struct FScreen{bool Was=Bench::Set.Screen;FScreen(){Bench::Set.Screen=true;}~FScreen(){Bench::Set.Screen=Was;}} Screen;
    Raid R{NM_ListenServer,true,TEXT("?Bots=0")};ARelayPilot* P=nullptr;ARunner* M=nullptr;ADistrict* D=nullptr;
    int Most=0;double Least=1,Along=1,Thin=1e9,Wide=0,Long=0,Young=1,Old=0;bool Named=true;
    explicit FBlaze(FVector At){P=R.Join(true);R.Run(.6);P->Pick(0);R.Run(.8);M=R.Man(0);for(auto* S:R.Find<ASentry>())S->Destroy();for(TActorIterator<ADistrict> I(R.W);I;++I)D=*I;M->Invulnerable=1e6;M->SetActorLocation(At);R.Run(.1);}
    int Count(){auto* S=D->Shards[22];return S?S->GetInstanceCount():0;}
    // One picture: every tongue is looked at.
    void Frame(const FVector& Way){
        R.W->Tick_(1/60.f);FVector Eye;FRotator Look;P->GetPlayerViewPoint(Eye,Look);auto* S=D->Shards[22];if(!S)return;Most=std::max(Most,int(S->GetInstanceCount()));
        for(int32 i=0;i<S->GetInstanceCount();i++){
            FTransform T;S->GetInstanceTransform(i,T,true);const FVector At=T.GetLocation(),To=(Eye-At).GetSafeNormal(),Size=T.GetScale3D();
            Least=std::min(Least,std::abs(T.GetRotation().GetAxisZ()|To));const FVector Flat=(Way-To*(Way|To)).GetSafeNormal();if(Size.X>Size.Y*1.9)Along=std::min(Along,std::abs(T.GetRotation().GetAxisX()|Flat));
            Thin=std::min(Thin,Size.Y*100);Wide=std::max(Wide,Size.Y*100);Long=std::max(Long,Size.X/Size.Y);const double Which=std::floor(Size.Z),Age=(Size.Z-Which-.05)/.9;Named=Named&&Which>=1&&Which<=9&&Age>-.01&&Age<1.01;Young=std::min(Young,Age);Old=std::max(Old,Age);
        }
    }
};
TEST(fire_tongues_look_at_the_eye_and_lie_along_their_flight){
    FBlaze F(FVector(-6300,0,96));EXPECT(F.D);if(!F.D)return;const FVector A(-5560,-190,150),B(-5560,190,150);
    for(int i=0;i<30;i++){F.D->Emit(A,B,5,0);F.Frame(B-A);}
    const int During=F.Most;for(int i=0;i<60;i++)F.Frame(B-A);
    Note=Text("%d tongues at once; facing the eye %.3f, along the flight %.3f; %.0f to %.0f cm wide, up to %.1f times as long; age %.2f to %.2f; left after a second: %d",During,F.Least,F.Along,F.Thin,F.Wide,F.Long,F.Young,F.Old,F.Count());
    EXPECT(During>=12);EXPECT(F.Least>.995);EXPECT(F.Along>.95);EXPECT(F.Thin<16);EXPECT(F.Wide>50&&F.Wide<160);EXPECT(F.Long>2);EXPECT(F.Named);EXPECT(F.Young<.15&&F.Old>.7);EXPECT(F.Count()==0);
}
TEST(fire_does_not_blind_whoever_stands_in_it){
    // The jet comes straight at the eye: no tongue may cover it, and seen from the front they are round.
    FBlaze F(FVector(-6300,0,96));if(!F.D)return;FVector Eye;FRotator Look;F.P->GetPlayerViewPoint(Eye,Look);const FVector A(-5300,0,150),B=Eye+FVector(10,0,-8);double Cover=0;int Most=0;
    for(int i=0;i<40;i++){
        F.D->Emit(A,B,5,0);F.Frame(B-A);F.P->GetPlayerViewPoint(Eye,Look);int Over=0;auto* S=F.D->Shards[22];
        for(int32 k=0;k<S->GetInstanceCount();k++){FTransform T;S->GetInstanceTransform(k,T,true);const double Off=FVector::Dist(Eye,T.GetLocation());if(Off<130){Cover=std::max(Cover,T.GetScale3D().Y*100/std::max(1.,Off));Over++;}}Most=std::max(Most,Over);
    }
    Note=Text("closer than 1.3 m: at most %d tongues, the largest %.2f times as wide as it is far away; longest %.1f",Most,Cover,F.Long);
    EXPECT(Cover<1.5);EXPECT(F.Least>.99);
}
