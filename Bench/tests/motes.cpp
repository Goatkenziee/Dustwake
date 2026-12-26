// Dust in the beam of one's own lamp: there while the lamp is on, only inside its cone, standing still in the room while one walks, gone with the light.
#define private public
#define protected public
#include "stage.h"
#undef private
#undef protected
#include "Components/InstancedStaticMeshComponent.h"
using namespace Stage;
struct FMotes{
    struct FScreen{bool Was=Bench::Set.Screen;FScreen(){Bench::Set.Screen=true;}~FScreen(){Bench::Set.Screen=Was;}} Screen;      // somebody looks: without a screen nothing is drawn
    Raid R{NM_ListenServer,true,TEXT("?Bots=0")};ARelayPilot* P=nullptr;ARunner* M=nullptr;ADistrict* D=nullptr;
    explicit FMotes(FVector At,float Yaw){P=R.Join(true);R.Run(.6);P->Pick(0);R.Run(.8);M=R.Man(0);for(auto* S:R.Find<ASentry>())S->Destroy();for(TActorIterator<ADistrict> I(R.W);I;++I)D=*I;M->SetActorLocation(At);P->SetControlRotation(FRotator(-2,Yaw,0));M->Invulnerable=1e6;R.Mode->SendClock=99;R.Run(1.2);}
    std::vector<FVector> See(){std::vector<FVector> O;auto* S=D?D->Shards[20]:nullptr;if(S)for(int32 i=0;i<S->GetInstanceCount();i++){FTransform T;S->GetInstanceTransform(i,T,true);O.push_back(T.GetLocation());}return O;}
    void Frame(int N=1){for(int i=0;i<N;i++)R.W->Tick_(1/60.f);}
};
TEST(motes_only_in_the_beam){
    FMotes F(FVector(-6560,35,96),1);auto* M=F.M;EXPECT(M&&F.D);if(!M||!F.D)return;
    if(!M->LampOn)M->Act(6);F.Frame(30);EXPECT(M->Beam!=nullptr);if(!M->Beam)return;auto A=F.See();const FVector L=M->Beam->GetComponentLocation(),W=M->Beam->GetForwardVector();int Off=0;double Near=1e9,Far=0;
    for(auto& P:A){const FVector T=P-L;const double D=T|W;Near=std::min(Near,D);Far=std::max(Far,D);if(D<20||std::sqrt(std::max(0.,T.SizeSquared()-D*D))/D>.46)Off++;}
    // one step aside: what is still in the light hangs where it hung, but for the breath of air
    const FVector Was=M->GetActorLocation();M->SetActorLocation(Was+FVector(12,0,0));F.Frame(2);auto B=F.See();double Moved=0;int Same=0;for(auto& P:A){double Best=1e9;for(auto& Q:B)Best=std::min(Best,double(FVector::Dist(P,Q)));if(Best<3){Same++;Moved=std::max(Moved,Best);}}
    M->Act(6);F.Frame(40);const size_t Dark=F.See().size();
    Note=Text("%d specks from %.0f to %.0f cm, %d beside the beam; after a step of 12 cm %d of them where they were, moved %.2f cm at most; lamp off: %d",int(A.size()),Near,Far,Off,Same,Moved,int(Dark));
    EXPECT(A.size()>25);EXPECT(A.size()<260);EXPECT(Off==0);EXPECT(Same>int(A.size())/2);EXPECT(Moved<1);EXPECT(Dark==0);EXPECT(!F.D->IsActorTickEnabled()||F.D->Cinders.Num()>0);
}
