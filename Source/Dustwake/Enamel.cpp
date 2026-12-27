// The badge as a thing: struck metal with enamel in it. Couriers wear it three times: as a brooch on the hood, on the leather patch of the left shoulder and as
// a plate on the pack, so that one sees from every side who that is. Whatever took one has hung it on the pipe across its chest.
// Every look is a small mesh of its own. It is made when somebody comes near with it, and forgotten when nobody wears it any more.
#include "Badge.h"
#include "Relay.h"
#include "Crew.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInterface.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"
#include "StaticMeshResources.h"
#include "UObject/Package.h"

namespace {
struct FCarrier{const TCHAR* Bone;float Share;FVector At,Out,Up;};
struct FSeat{const TCHAR* Name;float Radius;int32 Num;FCarrier On[4];};
#include "BadgeSeats.inl"
enum ESeat{AtHood,AtShoulder,AtPack,AtPipe,OnCoat=3};
constexpr float Seen=2600;                              // farther away it is smaller than two points on the screen
constexpr float Skirt=.33f;                             // how far its edge reaches down into the cloth, in radii: cloth is never flat

struct FSpot{FVector3f P,N;FLinearColor C;int32 Kind;};     // a corner of a face, still as the drawing has it: x to the right, y up, z towards whoever looks
// The thing looks along x and stands upright. A corner that several faces see the same way is there once.
void Cast(FMeshDescription& Out,const TArray<FSpot>& Of){
    FStaticMeshAttributes A(Out);A.Register();
    auto Pos=A.GetVertexPositions();auto Nor=A.GetVertexInstanceNormals();auto Tan=A.GetVertexInstanceTangents();auto Sign=A.GetVertexInstanceBinormalSigns();
    auto Col=A.GetVertexInstanceColors();auto UV=A.GetVertexInstanceUVs();auto Slot=A.GetPolygonGroupMaterialSlotNames();
    UV.SetNumChannels(1);const FPolygonGroupID Group=Out.CreatePolygonGroup();Slot[Group]=FName(TEXT("Badge"));
    TMap<uint64,int32> Known;TArray<FVertexInstanceID> Id;Known.Reserve(Of.Num()/3);
    auto Step=[](float V,float Span,int32 Most){return uint64(FMath::Clamp(FMath::RoundToInt32((V+Span)/(2*Span)*Most),0,Most));};
    auto Point=[&](const FSpot& S){
        const uint64 Key=Step(S.P.X,1.6f,4095)|Step(S.P.Y,1.6f,4095)<<12|Step(S.P.Z,1.6f,4095)<<24|Step(S.N.X,1,127)<<36|Step(S.N.Y,1,127)<<43|Step(S.N.Z,1,127)<<50|uint64(S.Kind)<<57;
        if(const int32* Old=Known.Find(Key))return *Old;
        const FVector3f To=FVector3f(S.N.Z,-S.N.X,S.N.Y).GetSafeNormal();const FVertexID V=Out.CreateVertex();Pos[V]=FVector3f(S.P.Z,-S.P.X,S.P.Y)*Badge::WornRadius;
        const FVertexInstanceID W=Out.CreateVertexInstance(V);Nor[W]=To;Tan[W]=FVector3f::CrossProduct(FMath::Abs(To.Z)<.8f?FVector3f(0,0,1):FVector3f(1,0,0),To).GetSafeNormal();Sign[W]=1.f;
        Col[W]=FVector4f(S.C.R,S.C.G,S.C.B,S.C.A);UV.Set(W,0,FVector2f(S.P.X*.5f+.5f,.5f-S.P.Y*.5f));
        const int32 New=Id.Add(W);Known.Add(Key,New);return New;
    };
    for(int32 i=0;i+2<Of.Num();i+=3){
        // The engine shows the side from which the corners go round clockwise: against the way they look.
        const FSpot& A_=Of[i];const FVector3f Turn=FVector3f::CrossProduct(Of[i+1].P-A_.P,Of[i+2].P-A_.P);const bool Swap=FVector3f::DotProduct(Turn,A_.N+Of[i+1].N+Of[i+2].N)<0;
        const int32 a=Point(A_),b=Point(Of[i+(Swap?2:1)]),c=Point(Of[i+(Swap?1:2)]);if(a==b||b==c||a==c)continue;
        const FVertexInstanceID C[3]={Id[a],Id[b],Id[c]};Out.CreateTriangle(Group,C);
    }
}
TArray<FSpot> Corners(const Badge::FLook* L,bool Fine){
    const auto Of=L?Badge::Relief(*L,Fine):Badge::Disc();const bool Flat=L&&!Fine;TArray<FSpot> All;All.Reserve((Of->Faces.Num()+Of->Rim.Num()*2)*3);
    // On a page a colour is as bright as the page. On a coat it has to be a thing among things: old enamel gives back half of the light at most, or it glows in the sun.
    auto Aged=[](const FLinearColor& C,float K){return FLinearColor(C.R*K,C.G*K,C.B*K);};
    const FLinearColor Iron=Aged(Badge::Metal(L?L->Metal:2),.62f);
    const FLinearColor Tone[4]={Iron,L?Aged(Badge::Paint(L->Ground),.45f):FLinearColor(.01f,.01f,.01f),L?Aged(Badge::Paint(L->Second),.45f):Iron,L&&L->Figure!=Badge::Bare?Aged(Badge::Paint(L->Figure),.45f):Iron};
    for(const Badge::FFace& F:Of->Faces)for(int32 k=0;k<3;k++){
        FVector3f P=F.C[k].At;FLinearColor C=Tone[F.Part&3];
        // What was struck deep has gone dark, and only the high edges are rubbed bright by the coat.
        if(!F.Part&&!Flat){const float K=.34f+.66f*FMath::Clamp((P.Z-Badge::Low)/(Badge::High-Badge::Low),0.f,1.f);C=FLinearColor(C.R*K,C.G*K,C.B*K);}
        C.A=F.Part?0.f:1.f;if(Flat)P.Z=Badge::Low+(P.Z-Badge::Low)*4;       // seen from afar the layers have to lie farther apart, or they flicker
        All.Add(FSpot{P,F.C[k].Normal,C,F.Part});
    }
    const float Top=Flat?Badge::Low:.070f;const FLinearColor Edge(Iron.R*.5f,Iron.G*.5f,Iron.B*.5f,1);
    for(const Badge::FBevel& e:Of->Rim){
        auto Spot=[&](const FVector2D& P,const FVector2D& N,float Z){return FSpot{FVector3f(float(P.X),float(P.Y),Z),FVector3f(float(N.X),float(N.Y),0),Edge,4};};
        const FSpot a=Spot(e.P,e.NP,Top),b=Spot(e.Q,e.NQ,Top),c=Spot(e.Q,e.NQ,-Skirt),d=Spot(e.P,e.NP,-Skirt);
        for(const FSpot& s:{a,b,c,a,c,d})All.Add(s);
    }
    return All;
}
// A loop of wire that goes round the pipe and through the top of the badge: seen from the side it is a ring.
TArray<FSpot> Wire(float Radius,float Thick){
    TArray<FSpot> All;constexpr int32 N=22,K=6;
    auto At=[&](int32 i,int32 k){
        const float a=i*2*PI/N,b=k*2*PI/K;const FVector3f Way(0,FMath::Sin(a),FMath::Cos(a)),Off=Way*FMath::Cos(b)+FVector3f(FMath::Sin(b),0,0);
        return FSpot{(Way*Radius+Off*Thick)/Badge::WornRadius,Off,FLinearColor(.12f,.10f,.085f,1),5};
    };
    for(int32 i=0;i<N;i++)for(int32 k=0;k<K;k++){const FSpot a=At(i,k),b=At(i+1,k),c=At(i+1,k+1),d=At(i,k+1);for(const FSpot& s:{a,b,c,a,c,d})All.Add(s);}
    return All;
}
UStaticMesh* Make(const FString& Title,const TArray<TArray<FSpot>>& Levels){
    if(!FApp::CanEverRender())return nullptr;
    TArray<FMeshDescription> Shapes;Shapes.SetNum(Levels.Num());TArray<const FMeshDescription*> Each;for(int32 l=0;l<Levels.Num();l++){Cast(Shapes[l],Levels[l]);Each.Add(&Shapes[l]);}
    auto* New=NewObject<UStaticMesh>(GetTransientPackage(),MakeUniqueObjectName(GetTransientPackage(),UStaticMesh::StaticClass(),FName(*Title)),RF_Public|RF_Transient);
    FStaticMaterial M(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/World/Forge/M_Badge.M_Badge"),nullptr,LOAD_NoWarn|LOAD_Quiet),FName(TEXT("Badge")));M.UVChannelData=FMeshUVChannelInfo(100.f);
#if WITH_EDITORONLY_DATA
    M.ImportedMaterialSlotName=M.MaterialSlotName;
#endif
    TArray<FStaticMaterial> One;One.Add(M);New->SetStaticMaterials(One);
    UStaticMesh::FBuildMeshDescriptionsParams How;How.bFastBuild=true;How.bMarkPackageDirty=false;How.bBuildSimpleCollision=false;
    if(!New->BuildFromMeshDescriptions(Each,How)||!New->GetRenderData()){UE_LOG(LogTemp,Warning,TEXT("ENAMEL cannot build %s"),*Title);return nullptr;}
    for(int32 l=1;l<Each.Num();l++)New->GetRenderData()->ScreenSize[l].Default=.030f;           // thirty points across at 1080 lines: from there on nobody sees that it is struck
    return New;
}
UStaticMesh* Loop(){
    static TWeakObjectPtr<UStaticMesh> Ring;if(!Ring.IsValid()){TArray<TArray<FSpot>> One;One.Add(Wire(1.75f,.13f));Ring=Make(TEXT("SM_BadgeLoop"),One);}
    return Ring.Get();
}
// Where it is now. Skin and cloth follow several bones at once, and so does what is pinned to them.
FTransform Where(const USkeletalMeshComponent* Body,int32 Which){
    static TArray<FName> Names;if(!Names.Num())for(const FSeat& s:Seats)for(int32 k=0;k<4;k++)Names.Add(k<s.Num?FName(s.On[k].Bone):FName(NAME_None));
    const FSeat& S=Seats[Which];const auto& Pose=Body->GetComponentSpaceTransforms();FVector At(0,0,0),Out(0,0,0),Up(0,0,0);double Sum=0;
    for(int32 k=0;k<S.Num;k++){
        const FCarrier& C=S.On[k];const int32 i=Body->GetBoneIndex(Names[Which*4+k]);if(!Pose.IsValidIndex(i))continue;
        const FTransform& B=Pose[i];At+=B.TransformPosition(C.At)*C.Share;Out+=B.TransformVectorNoScale(C.Out)*C.Share;Up+=B.TransformVectorNoScale(C.Up)*C.Share;Sum+=C.Share;
    }
    if(Sum<.05||Out.IsNearlyZero())return FTransform(FQuat::Identity,FVector::ZeroVector,FVector::ZeroVector);
    return FTransform(FRotationMatrix::MakeFromXZ(Out,Up).ToQuat(),At/Sum,FVector(S.Radius/Badge::WornRadius));
}
// Is anybody close enough to see what is on it?
bool Close(const AActor* Whom){
    const APlayerController* Eye=Whom->GetWorld()->GetFirstPlayerController();if(!Eye||Whom->GetNetMode()==NM_DedicatedServer)return false;
    FVector From;FRotator Way;Eye->GetPlayerViewPoint(From,Way);return FVector::DistSquared(From,Whom->GetActorLocation())<double(Seen)*Seen;
}
UStaticMeshComponent* Hung(USceneComponent* On,UStaticMesh* Mesh){
    auto* Part=Crew::Hang(On,Mesh);Part->SetCastShadow(false);Part->SetCullDistance(Seen-100);Part->SetVisibility(false);
    if(!Mesh||!Mesh->GetMaterial(0))Part->SetMaterial(0,DW::Surface(Part,0x9A7B45));                       // an older set of materials
    return Part;
}
}

UStaticMesh* Badge::Minted(const FLook* L,bool Now){
    static TMap<int64,TWeakObjectPtr<UStaticMesh>> Made;static uint64 Last=0;
    const int64 Key=L?int64(L->Code()):-1;if(const auto* Old=Made.Find(Key))if(auto* Mesh=Old->Get())return Mesh;
    if(!FApp::CanEverRender()||(!Now&&Last==GFrameCounter))return nullptr;               // without a screen Unreal does not let us build a mesh
    Last=GFrameCounter;if(Made.Num()>200)Made.Reset();
    TArray<TArray<FSpot>> Levels;Levels.Add(Corners(L,true));if(L)Levels.Add(Corners(L,false));
    auto* Mesh=Make(L?FString::Printf(TEXT("SM_Badge_%08x"),L->Code()):FString(TEXT("SM_Badge_Tin")),Levels);Made.Add(Key,Mesh);return Mesh;
}
UStaticMeshComponent* Badge::Pinned(USceneComponent* On,const FLook* L,const FTransform& At){
    auto* Part=Hung(On,Minted(L,true));Part->SetRelativeTransform(At);Part->SetVisibility(true);return Part;
}

// ---------------------------------------------------------------- on a coat
void ARunner::OnRep_Crest(){Emblem=Badge::FBadge::Of(Crest);}
void ARunner::PinShow(bool On){for(int32 i=0;i<Pins.Num();i++)if(auto* P=Pins[i].Get())if(const bool Has=On&&(PinMask>>i&1);P->IsVisible()!=Has)P->SetVisibility(Has);}
void ARunner::PinTick(){
    if(!GetMesh()->IsVisible()){PinShow(false);return;}
    // Whoever lost theirs has nothing on hood and pack any more, and on the patch a disc of tin that says: somebody has mine.
    Badge::FLook Look=Emblem.Look;bool Has=Emblem.Real(),Lost=Tin||(Active&&CrewId>0&&Crest.IsEmpty());
    if(const auto* Pilot=Cast<ARelayPilot>(Controller);Pilot&&!Active&&Pilot->Screen&&Pilot->Profile){          // in front of the mirror: the one they would go in with
        const auto Ours=Pilot->Profile->Own();Has=Ours.Real()&&!Pilot->Profile->TakenBy;Lost=Ours.Real()&&!Has;Look=Ours.Look;
    }
    const int64 Want=Has?int64(Look.Code()):-1;PinMask=Has?7:Lost?1<<AtShoulder:0;
    if(PinMask&&(Minted!=Want||!Pins.Num())){
        auto* Struck=Close(this)?Badge::Minted(Has?&Look:nullptr):nullptr;
        if(Struck){
            while(Pins.Num()<OnCoat)Pins.Add(Hung(GetMesh(),Struck));
            for(auto& P:Pins)P->SetStaticMesh(Struck);
            Minted=Want;PinPlace();
        }else PinMask=0;
    }
    PinShow(true);
}
void ARunner::PinPlace(){for(int32 i=0;i<Pins.Num()&&i<OnCoat;i++)if(auto* P=Pins[i].Get();P&&(PinMask>>i&1))P->SetRelativeTransform(Where(GetMesh(),i));}

// ---------------------------------------------------------------- on whatever took it
void ASentry::OnRep_Crest(){Emblem=Badge::FBadge::Of(Crest);}
void ASentry::PinTick(float D){
    if(!Emblem.Real()||!HostBody||!HostBody->IsVisible()){if(Pin&&Pin->IsVisible())Pin->SetVisibility(false,true);return;}
    if(const int64 Want=int64(Emblem.Look.Code());Minted!=Want||!Pin){
        auto* Mesh=Close(this)?Badge::Minted(&Emblem.Look):nullptr;if(!Mesh)return;
        if(!Pin){Pin=Hung(HostBody,Mesh);auto* Round=Hung(Pin,Loop());Round->SetRelativeTransform(FTransform(FQuat::Identity,FVector(-1.15/.55,0,Badge::WornRadius+1.0),FVector(1/.55,1,1)));}
        Pin->SetStaticMesh(Mesh);Minted=Want;PipeWas=FVector::ZeroVector;
    }
    // A pendulum of four and a half centimetres: every step of the thing swings it, and its chest is in the way.
    D=FMath::Clamp(D,.001f,.033f);const FTransform At=Where(HostBody,AtPipe)*HostBody->GetComponentTransform();const FVector Now=At.GetLocation();
    const FVector Rate=PipeWas.IsZero()?FVector::ZeroVector:(Now-PipeWas)/D;const double Push=FMath::Clamp(FVector::DotProduct((Rate-PipeRate)/D,At.GetUnitAxis(EAxis::X)),-900.,900.);PipeWas=Now;PipeRate=Rate;
    DangleRate+=D*float(-218*FMath::Sin(Dangle)-3.2f*DangleRate-Push/4.5);Dangle+=DangleRate*D;
    if(Dangle<-.06f){Dangle=-.06f;DangleRate=FMath::Abs(DangleRate)*.35f;}
    Dangle=FMath::Min(Dangle,.7f);PinPlace();if(!Pin->IsVisible())Pin->SetVisibility(true,true);
}
void ASentry::PinPlace(){
    if(!Pin||!Emblem.Real())return;
    // The loop lies round the pipe, the badge hangs in front of it. Both turn about the pipe.
    FTransform At=Where(HostBody,AtPipe);const FQuat Swing=At.GetRotation()*FQuat(FVector(0,1,0),-Dangle);
    At.SetLocation(At.GetLocation()+Swing.RotateVector(FVector(1.15,0,-(Badge::WornRadius+1.0))));At.SetRotation(Swing);At.SetScale3D(FVector(.55,1,1)*At.GetScale3D());Pin->SetRelativeTransform(At);
}
