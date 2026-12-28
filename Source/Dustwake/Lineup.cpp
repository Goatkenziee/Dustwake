#include "Lineup.h"
#include "Raid.h"
#include "Relay.h"
#include "Site.h"
#include "Palette.h"
#include "Walk.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "CollisionQueryParams.h"
#include "Components/SpotLightComponent.h"

// The six corners of the old street where a crew steps out. The walk map moves each of them to firm ground nearby.
static const FVector4 Corners[ARaidState::Crews]={FVector4(-10400,0,0,0),FVector4(-7600,-9700,0,60),FVector4(1500,-9900,0,95),FVector4(9800,-1500,0,180),FVector4(7700,9500,0,-120),FVector4(-6900,9600,0,-60)};
// Along the line, and a little behind whoever stands in the middle.
static constexpr float Aside[]={0,92,-94,182},Behind[]={0,-16,-26,-34};

namespace {
struct FRow{Lineup::FPlace At;FVector M[4];int32 Key=-1;};
// The people of a crew stand where there is room for all of them: near the middle of their gate, but not half behind an open door or in a bed.
const FRow& Row(const UObject* Asker,int32 Crew){
    static FRow Kept[ARaidState::Crews];static const UWorld* In=nullptr;
    const auto* S=ARaidState::Of(Asker);const auto* Map=UWalkMap::Of(Asker);const bool Known=Map&&Map->Ready();const int32 i=FMath::Clamp(Crew-1,0,ARaidState::Crews-1);
    if(In!=Asker->GetWorld()){In=Asker->GetWorld();for(auto& K:Kept)K.Key=-1;}
    FRow& R=Kept[i];const int32 Now=(S?S->Shift:0)*4+int32(Site::Hospital)*2+int32(Known);if(R.Key==Now)return R;
    R.Key=Now;R.At=Lineup::FPlace();
    if(Site::Hospital){
        const int32 Which=(i+(S?S->Shift:0))%Site::Gates;FVector Way=FVector::ZeroVector;int32 N=0;
        for(const auto& M:Site::Starts)if(M.A==Which){R.At.Floor+=M.At();Way+=M.Turn().Vector();N++;}
        R.At.Floor/=double(FMath::Max(1,N));R.At.Yaw=float(Way.Rotation().Yaw);
    }else{R.At.Floor=FVector(Corners[i].X,Corners[i].Y,Corners[i].Z);R.At.Yaw=float(Corners[i].W);}
    const FVector Middle=R.At.Floor;R.At.Look=R.At.Yaw;const UWorld* World=Asker->GetWorld();
    for(int32 k=0;k<4;k++)R.M[k]=Middle+FRotator(0,R.At.Look,0).RotateVector(FVector(Behind[k],Aside[k],0));
    if(!Known)return R;
    // Four ways to look. There has to be room for a camera in front, and behind them a wall, a door or a hall, not the empty sky.
    double Best=-1e9;const FVector Chest=Middle+FVector(0,0,130);
    auto Reach=[&](float Yaw,double Most){FHitResult H;const FVector Way=FRotator(0,Yaw,0).Vector();return World->SweepSingleByObjectType(H,Chest,Chest+Way*Most,FQuat::Identity,FCollisionObjectQueryParams(ECC_WorldStatic),FCollisionShape::MakeSphere(14),FCollisionQueryParams(NAME_None,false))?double(H.Distance):Most;};
    for(const float Side:{0.f,180.f,90.f,-90.f}){
        const float Look=FRotator::NormalizeAxis(R.At.Yaw+Side);const FRotator Turn(0,Look,0);const double Front=Reach(Look,520),Back=Reach(Look+180,4200);
        const double Seen=(Front<250?-600:FMath::Min(Front,470.)*.5)+(Back>=4200?-420:120-FMath::Abs(FMath::Min(Back,2400.)-650)*.06)-(Side==0?0:FMath::Abs(Side)>100?25:60);
        for(const double Ahead:{0.,40.,80.,-40.,120.,-80.,160.})for(const double Over:{0.,40.,-40.,80.,-80.}){
            FVector M[4];double Score=Seen-.35*FMath::Abs(Ahead)-.3*FMath::Abs(Over);
            for(int32 k=0;k<4;k++){
                M[k]=Middle+Turn.RotateVector(FVector(Behind[k]+Ahead,Aside[k]+Over,0));const int32 n=Map->At(M[k],34);
                const bool Fits=n>=0&&FVector::Dist2D(Map->Spot(n),M[k])<52&&Map->Straight(M[0],M[k],34);
                Score+=(k<3?1.:.4)*(Fits?FMath::Min(90.,Map->Gap(n)):-200);if(n>=0)M[k].Z=Map->Spot(n).Z;
                if(!Fits&&n>=0)M[k]=Map->Spot(n);
            }
            if(Score>Best){Best=Score;for(int32 k=0;k<4;k++)R.M[k]=M[k];R.At.Floor=M[0];R.At.Look=Look;}
        }
    }
    return R;
}
}
Lineup::FPlace Lineup::Gate(const UObject* Asker,int32 Crew){return Row(Asker,Crew).At;}
FVector Lineup::Mark(const UObject* Asker,int32 Crew,int32 Place){return Row(Asker,Crew).M[FMath::Clamp(Place,0,3)];}
float Lineup::Left(const ARunner* Who){
    const auto* S=Who&&Who->Active?ARaidState::Of(Who):nullptr;return S?S->ToGo(Who->CrewId):0;
}
namespace {
struct FView{FVector Eye=FVector::ZeroVector,At=FVector::ZeroVector;float Half=170;};
bool Free(const UWorld* World,const FVector& A,const FVector& B){
    return !World->LineTraceTestByObjectType(A,B,FCollisionObjectQueryParams(ECC_WorldStatic),FCollisionQueryParams(NAME_None,false));
}
// Seven places in front of the line are tried. The best is far enough away for whole people, sees every one of them, and stands a little to the side.
const FView& Booth(const UObject* Asker,int32 Crew,int32 Many){
    static FView Kept;static const UWorld* In=nullptr;static int32 Key=-1;
    const UWorld* World=Asker->GetWorld();const auto* S=ARaidState::Of(Asker);const auto* Map=UWalkMap::Of(Asker);
    const int32 Now=Crew+16*(S?S->Shift:0)+256*Many+4096*int32(Site::Hospital)+8192*int32(Map&&Map->Ready());
    if(World==In&&Key==Now)return Kept;
    In=World;Key=Now;
    const auto G=Lineup::Gate(Asker,Crew);FVector M[4];for(int32 i=0;i<4;i++)M[i]=Lineup::Mark(Asker,Crew,i);
    FVector Low=M[0],High=M[0];for(int32 i=1;i<Many;i++){Low=Low.ComponentMin(M[i]);High=High.ComponentMax(M[i]);}
    Kept.At=(Low+High)*.5+FVector(0,0,100);Kept.Half=FMath::Max(212.f,float((High-Low).Size2D())*.5f+76);       // whole people, from the cap to the boots
    double Best=-1e9;
    for(const float Turn:{14.f,-14.f,28.f,-28.f,3.f,42.f,-42.f}){
        const FVector Way=FRotator(3,G.Look+Turn,0).Vector();FHitResult H;
        const bool Hit=World->SweepSingleByObjectType(H,Kept.At+Way*60,Kept.At+Way*440,FQuat::Identity,FCollisionObjectQueryParams(ECC_WorldStatic),FCollisionShape::MakeSphere(16),FCollisionQueryParams(NAME_None,false));
        const double Far=Hit?60+FMath::Max(0.f,H.Distance-4.f):440;const FVector Eye=Kept.At+Way*Far;
        double Score=Far-FMath::Abs(Turn)*1.5;for(int32 i=0;i<Many;i++)for(const double Up:{45.,115.,170.})Score-=Free(World,Eye,M[i]+FVector(0,0,Up))?0:260;
        if(Score>Best){Best=Score;Kept.Eye=Eye;}
    }
    return Kept;
}
int32 Head(const ARunner* Who){int32 N=0;for(TActorIterator<ARunner> I(Who->GetWorld());I;++I)N+=I->Active&&I->CrewId==Who->CrewId;return FMath::Clamp(N,3,4);}
void Frame(const FView& V,float Go,FVector& Eye,FRotator& Turn,float& Lens){
    // It comes a hand's breadth nearer while they gather, the way one walks up to people one knows.
    const FVector Way=V.Eye-V.At;const double Far=Way.Size();
    Eye=V.At+Way*(1-.07*FMath::SmoothStep(0.f,1.f,Go));Turn=(V.At-Eye).Rotation();
    Lens=FMath::Clamp(2*FMath::RadiansToDegrees(FMath::Atan(V.Half/float(FMath::Max(90.,Far-26)))),34.f,96.f);
}
}
void Lineup::Shot(const ARunner* Who,FVector& Eye,FRotator& Turn,float& Lens){
    Frame(Booth(Who,Who->CrewId,Head(Who)),1-FMath::Clamp(Left(Who)/Takes,0.f,1.f),Eye,Turn,Lens);
    const double T=Who->GetWorld()->GetTimeSeconds();Turn.Yaw+=.28*FMath::Sin(T*.61);Turn.Pitch+=.20*FMath::Sin(T*.83+1);      // somebody holds it
}
// Some gates are a cellar, others a bright yard. One soft lamp from the side, and every crew can be seen.
void Lineup::Light(ARunner* Who){
    const bool On=Who->Waits();
    if(!On){if(Who->Portrait&&Who->Portrait->IsVisible())Who->Portrait->SetVisibility(false);return;}
    if(!Who->Portrait){
        auto* L=NewObject<USpotLightComponent>(Who);Who->Portrait=L;L->SetupAttachment(Who->GetRootComponent());L->SetAbsolute(true,true,true);
        L->SetIntensityUnits(ELightUnits::Candelas);L->SetLightColor(DW::C(0xFFE3BE));L->SetAttenuationRadius(1100);L->SetInnerConeAngle(24);L->SetOuterConeAngle(52);
        L->SetSourceRadius(22);L->SetVolumetricScatteringIntensity(0);L->SetIntensity(95*Site::Glow());L->RegisterComponent();
    }
    FVector Eye;FRotator Turn;float Lens;Shot(Who,Eye,Turn,Lens);
    const FVector To=Mark(Who,Who->CrewId,0)+FVector(0,0,120),From=Eye+Turn.RotateVector(FVector(30,-150,0))+FVector(0,0,95);
    Who->Portrait->SetWorldLocationAndRotation(From,(To-From).Rotation());if(!Who->Portrait->IsVisible())Who->Portrait->SetVisibility(true);
}
bool Lineup::Wing(const UObject* Asker,int32 Crew,int32 Place,FVector& Out){
    const auto* Map=UWalkMap::Of(Asker);if(!Map||!Map->Ready())return false;
    const UWorld* World=Asker->GetWorld();const auto& V=Booth(Asker,Crew,3);FVector Eye;FRotator Turn;float Lens;Frame(V,0,Eye,Turn,Lens);
    const FVector To=Mark(Asker,Crew,Place);const double Half=FMath::Tan(FMath::DegreesToRadians(Lens*.5));
    auto Shows=[&](const FVector& P){
        for(const double Up:{12.,70.,125.,178.}){
            const FVector W=Turn.UnrotateVector(P+FVector(0,0,Up)-Eye);if(W.X<8||(FMath::Abs(W.Y)-42)/W.X>Half*1.06||(FMath::Abs(W.Z)-8)/W.X>Half*.62)continue;
            for(const double Side:{-26.,0.,26.})if(Free(World,Eye,P+Turn.RotateVector(FVector(0,Side,0))+FVector(0,0,Up)))return true;
        }
        return false;
    };
    FRandomStream Dice(Crew*977+Place*131+7);TArray<FVector4> Tries;const FVector Right=FRotator(0,Gate(Asker,Crew).Look,0).RotateVector(FVector::RightVector);
    for(int32 i=0;i<90;i++){
        FVector P;if(!Map->Stroll(To,820,38,Dice,P)||FMath::Abs(P.Z-To.Z)>90)continue;
        const double L=Map->Far(To,P);if(L<190||L>860||FVector::Dist2D(P,Eye)<95||Shows(P))continue;
        // From one's own side if there is a way, so that nobody walks through the others.
        const double Score=FMath::Abs(L-360)+(((P-To)|Right)*Aside[Place]<0?220:0)+FMath::Max(0.,240-FVector::Dist2D(P,Eye));
        Tries.Add(FVector4(P.X,P.Y,P.Z,Score));
    }
    // The map's quick distance looks through a fence, and behind it somebody would walk round the whole block. So the way itself is measured, the best place first.
    Tries.Sort([](const FVector4& A,const FVector4& B){return A.W<B.W;});
    for(int32 i=0;i<FMath::Min(Tries.Num(),14);i++){
        const FVector P(Tries[i].X,Tries[i].Y,Tries[i].Z);TArray<FVector> Way;if(!Map->Route(P,To,34,Way))continue;
        double L=0;FVector Was=P;for(const FVector& W:Way){L+=FVector::Dist2D(Was,W);Was=W;}
        if(L<930){Out=P;return true;}
    }
    return false;
}
