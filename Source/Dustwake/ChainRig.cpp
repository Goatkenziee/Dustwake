// What the live chain looks like: the winch on the arm, the claw on its way, every link between them, and the current that runs over all of it.
#include "Loose.h"
#include "Chain.h"
#include "Rounds.h"
#include "Relay.h"
#include "Site.h"
#include "Crew.h"
#include "Forged.h"
#include "Foundry.h"
#include "Earshot.h"
#include "ChoirMix.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"

namespace {
// In the frame of the winch, in centimetres. The forged winch brings its own numbers (Art/Milestone1/Atelier/crew_wear.inl). These are of the first one,
// chain.cpp, which stands in for as long as the forged one has not been brought into the project.
struct FHoist{FVector Mouth=FVector(19.4,9.35,0),Cradle=FVector(16.2,9.35,0),Axle=FVector(9.4,10.1,0);double Hinge=4.1,Out=2.15,Long=6.6;bool Fine=false;};
const FHoist& Hoist(){
    static const FHoist H=[]{
        FHoist N;const auto* S=Forged::Of(TEXT("Arms"));const auto *D=S?S->Find(TEXT("Drum")):nullptr,*C=S?S->Find(TEXT("Claw")):nullptr,*T=S?S->Find(TEXT("Talon")):nullptr;
        if(!D||!C||!T)return N;
        for(const TCHAR* Name:{TEXT("Winch"),TEXT("Drum"),TEXT("Claw"),TEXT("Talon")})if(!Forged::Piece(TEXT("Arms"),Name))return N;
        N.Mouth=S->Eject;N.Axle=D->At;N.Cradle=C->At;N.Hinge=T->At.X;N.Out=FVector2D(T->At.Y,T->At.Z).Size();N.Long=4.4;N.Fine=true;return N;
    }();
    return H;
}
UStaticMesh* Made(const TCHAR* Name){return Hoist().Fine?Forged::Piece(TEXT("Arms"),Name):Crew::Piece(*FString::Printf(TEXT("Chain%s"),Name));}
const FLinearColor Core(1.f,.07f,.03f),Rim(.5f,.012f,.006f);
// On the back of the forearm, turned a little towards the thumb. In one's own eyes it sits lower and is smaller: the gun has to stay in view.
FTransform Seated(bool Own){const bool Fine=Hoist().Fine;return FTransform(FQuat(FVector::ForwardVector,FMath::DegreesToRadians(Own?(Fine?0.:6.):-24.)),FVector::ZeroVector,FVector(Own&&!Fine?.8:1.));}
// How bright the red in it is: the fuse on the winch, the heart of the claw.
void Burn(UStaticMeshComponent* On,const TCHAR* Old,float Power){
    if(!On)return;
    if(!Hoist().Fine){Crew::Glow(On,Old,Core,Rim,Power);return;}
    if(auto* M=Forged::Skin(On)){M->SetVectorParameterValue(TEXT("Core"),Core);M->SetScalarParameterValue(TEXT("Power"),Power);}
}
// Where one of the three talons turns, seen from the eye of the claw, and how it lies when it is opened that far.
FTransform Fluke(int32 Which,double Open){
    const double A=2*PI*Which/3;const FVector Out(0,FMath::Cos(A),FMath::Sin(A)),X=FVector::ForwardVector*FMath::Cos(Open)+Out*FMath::Sin(Open),Y=Out*FMath::Cos(Open)-FVector::ForwardVector*FMath::Sin(Open);
    return FTransform(FRotationMatrix::MakeFromXY(X,Y).ToQuat(),FVector(Hoist().Hinge,0,0)+Out*Hoist().Out);
}
// Its own sounds. Whoever went back to the old recordings hears what the hook made before.
void Heard(ARunner* R,Ear::EChain What,const FVector& At){
    if(Ear::Chain(R,What,At))return;
    if(What==Ear::Throw){ChoirMix::FieldCue(R,At,407,1550,.57f);DW::At(R,TEXT("DrawWren"),At,.33f,1.32f);}
    else if(What==Ear::Home){ChoirMix::FieldCue(R,At,386,1550,.35f);DW::At(R,TEXT("Seat0"),At,.33f,.78f);}
    else if(What==Ear::Shock||What==Ear::Bite||What==Ear::Clang)ChoirMix::FieldCue(R,At,202,What==Ear::Shock?2600:1800,What==Ear::Shock?.5f:.3f);
}
FVector Between(const FVector& A,const FVector& B,const FVector& C,const FVector& E,double T){
    return (B*2+(C-A)*T+(A*2-B*5+C*4-E)*(T*T)+(B*3-A-C*3+E)*(T*T*T))*.5;
}
FTransform Rod(const FVector& A,const FVector& B,double Radius){                    // a basic cylinder from one point to another
    const FVector Way=B-A;const double Far=FMath::Max(.01,Way.Length());
    return FTransform(FQuat::FindBetweenNormals(FVector::UpVector,Way/Far),(A+B)*.5,FVector(Radius*.02,Radius*.02,(Far+Radius)*.01));
}
}
FChainRig::FChainRig(ARunner* R){
    for(int v=0;v<2;v++){
        auto* W=Crew::Hang(v?R->GetRootComponent():static_cast<USceneComponent*>(R->GetMesh()),Made(TEXT("Winch")),v?FTransform::Identity:Seated(false),v?FName(NAME_None):FName(TEXT("lowerarm_l")));
        auto* Reel=Crew::Hang(W,Made(TEXT("Drum")),FTransform(Hoist().Axle));auto* Home=Crew::Hang(W,Made(Hoist().Fine?TEXT("Claw"):TEXT("Seat")),FTransform(Hoist().Cradle));
        Burn(Home,TEXT("Ember"),.35f);
        TArray<UStaticMeshComponent*,TInlineAllocator<6>> All={W,Reel,Home};if(Hoist().Fine)for(int32 i=0;i<3;i++)All.Add(Crew::Hang(Home,Made(TEXT("Talon")),Fluke(i,-.05)));
        if(v){
            W->SetAbsolute(true,true,true);
            for(auto* M:All){M->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);M->SetCastShadow(false);M->SetForcedLodModel(1);}
        }else{for(auto* M:All)M->SetCullDistance(3400);W->SetCullDistance(7000);Reel->SetCullDistance(2600);}
        W->SetVisibility(false,true);Winch[v]=W;Drum[v]=Reel;Seat[v]=Home;
        // The bell on its strap round the cuff. It is made in the space of the forearm and needs no seat.
        if(auto* Cup=Forged::Of(TEXT("Meds"))?Forged::Piece(TEXT("Meds"),TEXT("Bell")):nullptr){
            auto* Bell=Crew::Hang(v?R->GetRootComponent():static_cast<USceneComponent*>(R->GetMesh()),Cup,FTransform::Identity,v?FName(NAME_None):FName(TEXT("lowerarm_l")));
            if(v){Bell->SetAbsolute(true,true,true);Bell->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);Bell->SetCastShadow(false);Bell->SetForcedLodModel(1);}else Bell->SetCullDistance(1800);
            Bell->SetVisibility(false);Chime[v]=Bell;
        }
    }
    for(int32 i=0;i<Knots;i++)P[i]=Q[i]=V[i]=FVector::ZeroVector;
    Dice.Initialize(int32(R->GetUniqueID()*7919));
}
void FChainRig::Ready(ARunner* R){
    if(Hook.IsValid())return;
    auto Loose=[&](UStaticMesh* Mesh){auto* M=Crew::Hang(R->GetRootComponent(),Mesh);M->SetAbsolute(true,true,true);M->SetCastShadow(false);M->SetVisibility(false);return M;};
    Hook=Loose(Made(TEXT("Claw")));Burn(Hook.Get(),TEXT("Ember"),1.4f);
    for(auto& T:Talon)T=Loose(Made(TEXT("Talon")));
    Pack=Loose(DW::Shape(0));Pack->SetMaterial(0,DW::Surface(Pack.Get(),0x5E4528,0));Cord=Loose(DW::Shape(0));Cord->SetMaterial(0,DW::Surface(Cord.Get(),0x9A2A1C,0));
    Halo=Loose(DW::Shape(4));Halo->SetMaterial(0,Foundry::Film(Halo.Get(),TEXT("Sunburst"),0xFF2008,1,5.f));
    for(int32 k=0;k<Swarms;k++){
        auto* M=NewObject<UInstancedStaticMeshComponent>(R);M->SetupAttachment(R->GetRootComponent());M->SetAbsolute(true,true,true);
        M->SetStaticMesh(k<3?Kitbag::Piece(TEXT("ChainLink"),k):DW::Shape(k==5?4:1));
        if(k==5)M->SetMaterial(0,Foundry::Film(M,TEXT("Sunburst"),0xFF2408,1,4.f));else if(k>2)M->SetMaterial(0,DW::Surface(M,k==3?0xFF2410:0xFF9A78,1));
        M->SetCollisionEnabled(ECollisionEnabled::NoCollision);M->SetGenerateOverlapEvents(false);M->SetCanEverAffectNavigation(false);M->SetCastShadow(false);
        M->RegisterComponent();M->SetVisibility(false);Swarm[k]=M;
    }
    auto* L=NewObject<UPointLightComponent>(R);L->SetupAttachment(R->GetRootComponent());L->SetAbsolute(true,true,true);
    L->SetLightColor(DW::C(0xFF3010));L->SetAttenuationRadius(560);L->SetIntensity(0);L->SetCastShadows(false);L->RegisterComponent();L->SetVisibility(false);Glow=L;
}
void FChainRig::Go(EAct To,ARunner* R){
    const EAct Was=Act;Act=To;Age=0;
    if(To==Rest){
        Poses.Reset();for(auto& H:Heap)H.Reset();for(int32 k=0;k<Swarms;k++)Many(k,Heap[k]);Live=Flash=0;Arcs.Reset();
        for(auto* M:{Hook.Get(),Talon[0].Get(),Talon[1].Get(),Talon[2].Get(),Halo.Get(),Pack.Get(),Cord.Get()})if(M)M->SetVisibility(false);
        if(auto* L=Glow.Get()){L->SetIntensity(0);L->SetVisibility(false);}
        if(Was==Back&&R->Active)Heard(R,Ear::Home,Mouth);
        return;
    }
    const FCollisionQueryParams Query(NAME_None,false,R);
    if(To==Fly){
        Ready(R);Kind=R->ChainKind;Left=Wind=Roll=Open=0;Charged=Brings=false;
        for(int32 i=0;i<Knots;i++)P[i]=V[i]=FVector::ZeroVector;
        Tip=Mouth;Line=(R->ChainSpot(Mouth)-Mouth).GetSafeNormal();if(Line.IsNearlyZero())Line=R->GetActorForwardVector();
        Line.FindBestAxisVectors(Lift,Side);Ahead=Line;Flat=Side;
        const double Far=FVector::Dist(Mouth,R->ChainSpot(Mouth));Span=Claw::Way(Far);Bow=FMath::Min(Far*Far*1.05e-5,46.);Dice.Initialize(int32(R->GetUniqueID()*7919+Count*104729));
        // A kilo of iron leaves the arm at the speed of an arrow. Arm and head go the other way.
        auto& F=R->Feel;F.ShoveRate-=330;if(R->Mine()){F.ImpulseRate+=21;F.YawRate-=26;F.Quake=FMath::Max(F.Quake,.16f);}
        for(TActorIterator<ADistrict> I(R->GetWorld());I;++I){I->Emit(Mouth,Mouth+Line*40,18,8);break;}
        Heard(R,Ear::Throw,Mouth);
        return;
    }
    // Something hard at the other end: the claw strikes it, and the blow runs back along the chain.
    if(Was==Fly){
        const bool Air=Kind==Claw::Nothing&&!R->GetWorld()->LineTraceTestByChannel(Tip-Line*30,Tip+Line*24,ECC_Visibility,Query);
        Heard(R,Air?Ear::Loose:Kind==Claw::Nothing?Ear::Clang:Kind==Claw::Machine||Kind==Claw::Stranger?Ear::Shock:Ear::Bite,Tip);if(Kind==Claw::Goods)Brings=true;
        if(!Air){
            Flash=1;auto& F=R->Feel;F.ShoveRate+=Kind==Claw::Friend?70:190;if(R->Mine()){F.ImpulseRate-=11;F.YawRate+=9;F.Quake=FMath::Max(F.Quake,.12f);}
            const FVector Up=(Lift*Dice.FRandRange(-1,1)+Side*Dice.FRandRange(-1,1)).GetSafeNormal();
            for(int32 i=1;i<Knots-1;i++)V[i]+=Up*(FMath::Sin(PI*i/(Knots-1))*260)+Dice.VRand()*70;
            for(TActorIterator<ADistrict> I(R->GetWorld());I;++I){
                I->Emit(Tip-Line*60,Tip,9,Claw::Alive(Kind)?0:1);
                I->LightAt(Tip-Line*20,DW::C(0xFF3A18),190000,640,.11f);
                // It leaves a hole where it went into a wall.
                if(Kind==Claw::Wall||Kind==Claw::Ledge||Kind==Claw::Nothing){
                    FHitResult Hole;if(R->GetWorld()->LineTraceSingleByChannel(Hole,Tip-Line*40,Tip+Line*30,ECC_Visibility,Query)&&!Cast<APawn>(Hole.GetActor())){const int32 Of=SurfaceOf(Hole);I->Scar(Hole.ImpactPoint,Hole.ImpactNormal,Of);I->Emit(Hole.ImpactPoint,FVector(Hole.ImpactPoint)+FVector(Hole.ImpactNormal)*26,18,Of==2?3:0);}
                }
                break;
            }
        }else{
            // The end of its length, in the empty air: the drum locks, and all of that iron pulls once.
            auto& F=R->Feel;F.ShoveRate+=150;if(R->Mine()){F.ImpulseRate-=9;F.YawRate+=7;}
        }
    }
    if(To==Back){
        // From here on the knots are places. The claw is torn loose and everything behind it follows.
        Length=0;const FVector Kick=Dice.VRand()*190+FVector(0,0,150)-Line*(Was==Fly?460:900);Scrape=.05f;
        for(int32 i=0;i<Knots;i++){
            const double S=double(i)/(Knots-1);const FVector Here=FMath::Lerp(Mouth,Tip,S)+P[i];
            const FVector Speed=V[i]*.6+Kick*(S*S)+Side*(FMath::Sin(S*9.4+Age)*210*S);P[i]=Here;Q[i]=Here-Speed/240.;if(i)Length+=FVector::Dist(P[i],P[i-1]);
        }
        Span=.24f+float(Length)*.00013f;Left=0;
        FHitResult Under;const double Feet=R->GetActorLocation().Z-92;Floor=Feet;
        if(R->GetWorld()->LineTraceSingleByChannel(Under,Tip-Line*20,Tip-Line*20-FVector(0,0,900),ECC_Visibility,Query))Floor=FMath::Min(Feet,double(Under.ImpactPoint.Z));
        if(Was!=Fly)Heard(R,Ear::Slack,Mouth);
    }
}
void FChainRig::Wave(float D){
    // The winch throws the chain out in a spiral. Once the claw holds, the same chain is as tight as a string.
    const bool Taut=Act==Grip;const double Tight=Taut?FMath::SmoothStep(0.,.075,double(Age)):0,H=Taut?1/600.:1/240.,K=FMath::Lerp(6400.,313600.,Tight),Loss=Taut?8.5:3.1,Far=FVector::Dist(Mouth,Tip);   // the slack goes out of it first
    for(Left+=FMath::Min(D,.12f);Left>=H;Left-=float(H)){
        Wind+=float(H);
        if(!Taut){const double A=2*PI*13*Wind,G=(2.3+.0036*Far)*FMath::Min(1.,Wind/.025);P[1]=(Side*FMath::Cos(A)+Lift*FMath::Sin(A))*G;V[1]=FVector::ZeroVector;}
        for(int32 i=Taut?1:2;i<Knots-1;i++)V[i]+=((P[i-1]-P[i]*2+P[i+1])*K-V[i]*Loss-FVector(0,0,980))*H;
        for(int32 i=Taut?1:2;i<Knots-1;i++)P[i]+=V[i]*H;
    }
    for(int32 i=1;i<Knots-1;i++){P[i]-=Line*(P[i]|Line);V[i]-=Line*(V[i]|Line);P[i]=P[i].GetClampedToMaxSize(FMath::Min(150.,Far*.2));}
}
void FChainRig::Whip(float D,double Long){
    const double H=1/240.,Most=Long/(Knots-1);
    for(Left+=FMath::Min(D,.12f);Left>=H;Left-=float(H)){
        for(int32 i=1;i<Knots;i++){const FVector Was=P[i];P[i]+=(P[i]-Q[i])*.996-FVector(0,0,980*H*H);Q[i]=Was;}
        for(int32 Pass=0;Pass<6;Pass++)for(int32 i=1;i<Knots;i++){
            const FVector Off=P[i]-P[i-1];const double L=Off.Length();if(L<=Most||L<1e-6)continue;
            const FVector Fix=Off*((L-Most)/L);if(i==1)P[1]-=Fix;else{const double Heavy=i==Knots-1?.8:.5;P[i-1]+=Fix*Heavy;P[i]-=Fix*(1-Heavy);}
        }
    }
    // Whatever is left over: nothing is ever farther from the winch than there is chain.
    P[0]=Mouth;for(int32 i=1;i<Knots;i++){const FVector Off=P[i]-P[i-1];const double L=Off.Length();if(L>Most)P[i]=P[i-1]+Off*(Most/L);if(P[i].Z<Floor+2){P[i].Z=Floor+2;Q[i].Z=P[i].Z;Q[i].X=FMath::Lerp(Q[i].X,P[i].X,.05);Q[i].Y=FMath::Lerp(Q[i].Y,P[i].Y,.05);}}
}
void FChainRig::Lay(){
    // A smooth line through the knots, then one link after another from the claw on, each exactly one pitch from the last.
    auto Knot=[&](int32 i){i=FMath::Clamp(i,0,Knots-1);return Act==Back?P[i]:FMath::Lerp(Mouth,Tip,double(i)/(Knots-1))+P[i];};
    Fine.Reset();FVector A=Knot(Knots),B=Knot(Knots-1),C=Knot(Knots-2);
    for(int32 i=Knots-1;i>0;i--){const FVector E=Knot(i-2);for(int s=0;s<4;s++)Fine.Add(Between(A,B,C,E,s*.25));A=B;B=C;C=E;}
    Fine.Add(Knot(0));
    TArray<FVector,TInlineAllocator<1100>> Spots;FVector Last=Fine[0];double Want=1.4;
    for(int32 n=1;n<Fine.Num()&&Spots.Num()<1100;){
        const FVector& To=Fine[n];if(FVector::DistSquared(To,Last)<Want*Want){n++;continue;}
        const FVector Way=To-Fine[n-1],Off=Fine[n-1]-Last;const double W=Way.SizeSquared(),Half=Off|Way;
        const double T=W>1e-9?(-Half+FMath::Sqrt(FMath::Max(0.,Half*Half-W*(Off.SizeSquared()-Want*Want))))/W:1;
        Last=Fine[n-1]+Way*FMath::Clamp(T,0.,1.);Spots.Add(Last);Want=Pitch;
    }
    // Every second link stands on edge. What the claw does to the first one runs through to the last.
    Poses.SetNum(Spots.Num());FVector Edge=Flat;
    for(int32 i=0;i<Spots.Num();i++){
        FVector Way=(i?Spots[i-1]:Tip)-(i+1<Spots.Num()?Spots[i+1]:i?Spots[i]:Mouth);if(!Way.Normalize())Way=Ahead;
        Edge-=Way*(Edge|Way);if(!Edge.Normalize())Way.FindBestAxisVectors(Edge,A);
        Poses[i]=FTransform(FRotationMatrix::MakeFromXY(Way,i%2?FVector(Way^Edge):Edge).ToQuat(),Spots[i]);
    }
}
void FChainRig::Many(int32 Which,const TArray<FTransform>& Where){
    auto* M=Swarm[Which].Get();if(!M)return;
    const int32 Old=M->GetInstanceCount(),Now=Where.Num();if(!Old&&!Now)return;
    for(int32 i=Old;i<Now;i++)M->AddInstance(Where[i],true);
    if(Old>Now){TArray<int32> Drop;for(int32 i=Old-1;i>=Now;i--)Drop.Add(i);M->RemoveInstances(Drop,true);}
    if(Now)M->BatchUpdateInstancesTransforms(0,Where,true,true,true);
    if(M->IsVisible()!=(Now>0))M->SetVisibility(Now>0);
}
void FChainRig::Show(ARunner* R,const FVector& Eye){
    for(int32 k=0;k<3;k++)Heap[k].Reset();
    for(const auto& L:Poses){const double Far=FVector::DistSquared(L.GetLocation(),Eye);Heap[Far<90000?0:Far<810000?1:2].Add(L);}
    for(int32 k=0;k<3;k++)Many(k,Heap[k]);
    const FTransform Eyed(FRotationMatrix::MakeFromXY(Ahead,Flat).ToQuat(),Tip);
    Hook->SetWorldTransform(Eyed);if(!Hook->IsVisible())Hook->SetVisibility(true);
    for(int32 i=0;i<3;i++){Talon[i]->SetWorldTransform(Fluke(i,Open)*Eyed);if(!Talon[i]->IsVisible())Talon[i]->SetVisibility(true);}
    // What it brings: brown paper and a red string.
    const bool Has=Brings&&Act!=Fly;for(int32 v=0;v<2;v++)if(auto* M=(v?Cord:Pack).Get()){
        if(M->IsVisible()!=Has)M->SetVisibility(Has);
        if(Has)M->SetWorldTransform(FTransform(Eyed.GetRotation()*FQuat(FVector(.3,.5,.8).GetSafeNormal(),.7),Tip+Ahead*13,v?FVector(.020,.166,.106):FVector(.215,.160,.100)));
    }
    // The light around the claw: a glare to look at, and a lamp that colours whatever it flies past.
    const FVector Heart=Tip+Ahead*6,To=(Eye-Heart).GetSafeNormal();const double Off=FVector::Dist(Eye,Heart);
    const float Beats=.82f+.18f*FMath::Sin(R->GetWorld()->GetTimeSeconds()*71)*FMath::Sin(R->GetWorld()->GetTimeSeconds()*23),Bright=Live*Beats+2.2f*Flash;
    const bool Star=Bright>.04f&&Off>45;if(Halo->IsVisible()!=Star)Halo->SetVisibility(Star);
    if(Star){const double Size=(26+Off*.012)*FMath::Sqrt(double(Bright));Halo->SetWorldLocationAndRotation(Heart+To*9,FRotationMatrix::MakeFromZ(To).Rotator());Halo->SetWorldScale3D(FVector(Size,Size,1)*.01);}
    Glow->SetWorldLocation(Heart-Ahead*16);Glow->SetIntensity(Bright*(Site::Hospital?900.f:40000.f)*float(FMath::Clamp(Off/220,.25,1.)));if(!Glow->IsVisible())Glow->SetVisibility(true);
}
void FChainRig::Sparks(ARunner* R,const FVector& Eye,float D){
    auto& Bolts=Heap[3];auto& Hot=Heap[4];auto& Stars=Heap[5];Bolts.Reset();Hot.Reset();Stars.Reset();const int32 N=Poses.Num();
    if(Live<.03f||N<6){Many(3,Bolts);Many(4,Hot);Many(5,Stars);Reroll=0;return;}
    // Fine as a hair up close. Far away it is drawn wider, or it would vanish between two pixels.
    // Lightning has no straight lines: every piece is broken in the middle, and its halves again, until they look smaller than two degrees from here.
    auto Bolt=[&](const FVector& A,const FVector& B,double Radius,bool White){
        const double Off=FVector::Dist(A,Eye),Long=FVector::Dist(A,B),Thick=Radius*FMath::Clamp(Off/170,.45,14.);auto& In=White?Hot:Bolts;
        int32 Many_=1;if(In.Num()<1300)while(Many_<16&&Long>Many_*FMath::Max(.9,Off*.030))Many_*=2;
        FVector Way_[17];Way_[0]=A;Way_[Many_]=B;
        for(int32 Hop=Many_;Hop>1;Hop/=2)for(int32 i=0;i<Many_;i+=Hop){const FVector L=Way_[i],N_=Way_[i+Hop];Way_[i+Hop/2]=(L+N_)*.5+Dice.VRand()*(FVector::Dist(L,N_)*.23);}
        for(int32 i=0;i<Many_;i++)In.Add(Rod(Way_[i],Way_[i+1],Thick*(Many_>1&&(i==0||i==Many_-1)?.7:1.)));
    };
    // The current jumps from link to link, never twice the same way, and most of it near the claw.
    if((Reroll-=D)<=0){
        Reroll=Dice.FRandRange(.022f,.045f);Arcs.SetNum(FMath::Clamp(FMath::RoundToInt((9+N*.015f)*Live),2,26));
        for(auto& A:Arcs){
            const float Near=Dice.FRand();A.Hop=Dice.RandRange(5,22);A.At=int32((Near<.55f?Near*Near*N*.6f:Near*N));A.At=FMath::Clamp(A.At,0,FMath::Max(0,N-A.Hop-1));
            A.Size=Dice.FRandRange(1.4f,6.2f);A.Wide=Dice.FRandRange(.045f,.115f);A.Turn=Dice.FRandRange(0,2*PI);A.Hot=Dice.FRand()<.4f;A.Fork=Dice.FRand()<.45f?Dice.RandRange(2,7):0;A.Out=Dice.VRand();
            for(float& J:A.Jag)J=Dice.FRandRange(-1,1);
        }
    }
    auto Round=[&](float At,double Turn,double Out){const int32 i=FMath::Clamp(int32(At),0,N-1),j=FMath::Min(i+1,N-1);const FTransform& L=Poses[i&~1];
        return FMath::Lerp(Poses[i].GetLocation(),Poses[j].GetLocation(),FMath::Clamp(double(At)-i,0.,1.))+L.TransformVectorNoScale(FVector(0,FMath::Cos(Turn),FMath::Sin(Turn)))*Out;};
    for(const auto& A:Arcs){
        FVector Last=Round(A.At,A.Turn,1.2);double Bend=A.Turn;
        for(int s=1;s<=9;s++){
            const float T=s/9.f,J=s<9?A.Jag[s-1]:0;Bend+=J*.85;const FVector Next=Round(A.At+A.Hop*(T+(s<9?.05f*A.Jag[(s+3)&7]:0)),s<9?Bend:A.Turn,1.2+A.Size*FMath::Sin(PI*T)*(1+.55*J));
            Bolt(Last,Next,A.Wide*(1.25-.5*FMath::Abs(T-.5)),A.Hot);
            if(s==A.Fork){FVector From=Next,Way=A.Out;for(int f=0;f<4;f++){const FVector To=From+Way*(A.Size*(.42-.08*f));Bolt(From,To,A.Wide*(.55-.1*f),false);From=To;Way=(Way+FVector(A.Jag[f],A.Jag[f+2],A.Jag[f+4])*.9).GetSafeNormal();}}
            Last=Next;
        }
    }
    // From talon to talon, and into whatever they have bitten.
    FVector Ends[3];const FVector Up=Ahead^Flat;
    for(int32 i=0;i<3;i++){const double A=2*PI*i/3,Reach=Hoist().Long;const FVector Out=Flat*FMath::Cos(A)+Up*FMath::Sin(A);Ends[i]=Tip+Ahead*(Hoist().Hinge+Reach*FMath::Cos(Open))+Out*(Hoist().Out+.2+Reach*FMath::Sin(Open));}
    for(int32 i=0;i<3;i++){
        const FVector A=Ends[i],B=i<2&&Act!=Grip?Ends[i+1]:Tip+Ahead*6.5;FVector Last=A;
        for(int s=1;s<=5;s++){const FVector Next=s==5?B:FMath::Lerp(A,B,s/5.)+Dice.VRand()*2.1;Bolt(Last,Next,.075,i==0);Last=Next;}
    }
    const auto* M=Cast<ASentry>(R->ChainPrey);const auto* Who=Cast<ARunner>(R->ChainPrey);
    if(Act==Grip&&(M||(Kind==Claw::Stranger&&Who))){
        const FVector C=M?M->GetActorLocation():Who->GetActorLocation();const double Wide=M?M->Girth()*.62:21,High=M?M->Stand()*.86:76;
        for(int k=0;k<(M&&M->Grade>1?9:6);k++){
            double A=Dice.FRandRange(0,2*PI),Z=Dice.FRandRange(-.8f,.8f)*High;auto On=[&]{return C+FVector(FMath::Cos(A)*Wide,FMath::Sin(A)*Wide,Z);};
            FVector Last=k<2?Tip+Ahead*6:On();
            for(int s=0;s<10;s++){A+=Dice.FRandRange(-.42f,.42f);Z=FMath::Clamp(Z+Dice.FRandRange(-.15f,.15f)*High,-High,High);const FVector Next=On()+Dice.VRand()*(Wide*.09);Bolt(Last,Next,Dice.FRandRange(.06f,.15f),k%3==0);Last=Next;}
        }
    }
    // The current holds it: it runs over the whole thing, along its edges, and jumps back to the claw.
    if(const auto* L=Act==Grip?Cast<ALoose>(R->ChainPrey):nullptr;L&&L->Shape){
        const FVector Half=L->Body.Half+FVector(1.2);const FTransform T(L->GetActorQuat(),L->GetActorLocation());const double Big=FMath::Clamp(L->Wide()/45,.6,1.8);
        for(int k=0;k<FMath::RoundToInt32(5*Big);k++){
            FVector Spot_(Dice.FRandRange(-1,1),Dice.FRandRange(-1,1),Dice.FRandRange(-1,1));const int32 Flat_=Dice.RandRange(0,2);Spot_[Flat_]=Dice.FRand()<.5f?-1:1;
            FVector Last=k<2?Tip+Ahead*6:T.TransformPosition(Spot_*Half);
            for(int s=0;s<8;s++){for(int32 a=0;a<3;a++)if(a!=Flat_)Spot_[a]=FMath::Clamp(Spot_[a]+Dice.FRandRange(-.34f,.34f),-1.,1.);const FVector Next=T.TransformPosition(Spot_*Half)+Dice.VRand()*(1.6*Big);Bolt(Last,Next,Dice.FRandRange(.05f,.12f),k%3==0);Last=Next;}
        }
    }
    // Pulses of it run from the winch to the claw, each with a small light of its own.
    if(Act!=Back)for(double At=FMath::Fmod(R->GetWorld()->GetTimeSeconds()*4000,350.);At<N*Pitch;At+=350){
        const int32 i=N-1-int32(At/Pitch);if(i<1)break;
        const FVector Here=Poses[i].GetLocation(),To=(Eye-Here).GetSafeNormal();const double Off=FVector::Dist(Here,Eye),Much=FMath::Min(1.f,Live);if(Off<70)continue;
        Bolt(Here-Poses[i].GetUnitAxis(EAxis::X)*9,Here+Poses[i].GetUnitAxis(EAxis::X)*9,.42*Much,true);
        Stars.Add(FTransform(FRotationMatrix::MakeFromZ(To).ToQuat(),Here+To*4,FVector((17+Off*.012)*Much*.01,(17+Off*.012)*Much*.01,.01)));
    }
    Many(3,Bolts);Many(4,Hot);Many(5,Stars);
}
void FChainRig::Tick(ARunner* R,float D){
    // The winch goes where the arm goes: on the body for everybody, in front of the lens for its owner.
    const bool Body=R->Active&&R->GetMesh()->IsVisible(),Own=R->Active&&!Body&&R->Arms&&R->Arms->IsVisible();
    if(!Winch[0].IsValid()||!Winch[1].IsValid())return;
    for(int v=0;v<2;v++){const bool On=v?Own:Body;if(Winch[v]->IsVisible()!=On){Winch[v]->SetVisibility(On);Drum[v]->SetVisibility(On);}const bool In=On&&Act==Rest;if(Seat[v]->IsVisible()!=In)Seat[v]->SetVisibility(In,true);}
    for(int v=0;v<2;v++)if(Chime[v].IsValid()&&Chime[v]->IsVisible()!=(v?Own:Body))Chime[v]->SetVisibility(v?Own:Body);
    if(Own){Winch[1]->SetWorldTransform(Seated(true)*R->Feel.Forearm);if(Chime[1].IsValid())Chime[1]->SetWorldTransform(R->Feel.Forearm);}
    const FTransform W=Winch[Own?1:0]->GetComponentTransform();Mouth=W.TransformPosition(Hoist().Mouth);if(Own)Mouth=R->Seen(Mouth);
    if(!Tuned){Tuned=true;Count=R->ChainCount;}
    if(!R->Active){if(Act!=Rest)Go(Rest,R);Count=R->ChainCount;return;}
    if(Count!=R->ChainCount){Count=R->ChainCount;if(R->ChainKind)Go(Fly,R);}
    Age+=D;Flash=FMath::Max(0.f,Flash-D*6.5f);float Speed=0;
    for(float Rest_=FMath::Min(D,.1f);Rest_>0;Rest_-=.008f){const float H=FMath::Min(Rest_,.008f);auto& F=R->Feel;F.ShoveRate+=(-F.Shove*(15.f*15.f)-F.ShoveRate*17.f)*H;F.Shove=FMath::Clamp(F.Shove+F.ShoveRate*H,-22.f,6.f);}
    if(Act==Fly){
        const FVector To=R->ChainSpot(Mouth);const double T=FMath::Clamp(double(Age/Span),0.,1.);Tip=FMath::Lerp(Mouth,To,1-FMath::Pow(1-T,1.3));Tip.Z+=Bow*4*T*(1-T);
        Live=FMath::Min(1.f,Live+D*14);Open=.66f*FMath::Min(1.f,Age/.05f);Roll+=D*8;Speed=45;
        if(T>=1)Go(Kind==Claw::Nothing||!R->ChainKind?Back:Grip,R);else if(!R->ChainKind)Go(Back,R);
    }else if(Act==Grip){
        Tip=R->ChainSpot(Mouth);Open=FMath::FInterpTo(Open,.17f,D,30);Roll=0;Speed=R->ReelTime>0||Kind==Claw::Friend||Kind==Claw::Machine?-30.f:0.f;
        // A friend gets the claw, not the current.
        Live=FMath::FInterpTo(Live,Kind==Claw::Friend?.10f:Kind==Claw::Ledge||Kind==Claw::Wall?.75f:1.f+.5f*FMath::Sin(Age*55),D,Kind==Claw::Friend?26.f:18.f);
        // Somebody hangs on it: the current goes down to a glow and the links work under the weight.
        if(R->Clings()){Live=FMath::Min(Live,.26f+.12f*FMath::Sin(Age*9));if((Scrape-=D)<=0){if(Age>.5f)Heard(R,Ear::Slack,Mouth);Scrape=Dice.FRandRange(1.2f,2.6f);}}
        if(!R->ChainKind)Go(Back,R);
    }
    if(Act==Back){
        Scrape=FMath::Min(Scrape,.12f);
        const double T=FMath::Clamp(double(Age/Span),0.,1.);Live=FMath::Max(0.f,Live-D*4.2f);Open=FMath::FInterpTo(Open,.30f*(1-float(T)),D,14);Speed=-30;
        if(T>=1)Go(Rest,R);else{
            Whip(D,Length*(1-FMath::Pow(T,1.35))+3);Tip=P[Knots-1];
            // Iron over stone: it hops, and every hop strikes a spark.
            const FVector Went=(Tip-LastTip)/FMath::Max(D,.004f);
            if((Scrape-=D)<=0&&Tip.Z<Floor+5&&Went.SizeSquared()>FMath::Square(260.)&&T<.86){
                Scrape=Dice.FRandRange(.05f,.10f);P[Knots-1].Z+=3;Q[Knots-1].Z=P[Knots-1].Z-Dice.FRandRange(.25f,.8f);
                for(TActorIterator<ADistrict> I(R->GetWorld());I;++I){I->Emit(Tip,Tip+(FVector(0,0,.6)-Went.GetSafeNormal()*.6)*20,18,3);break;}
                Heard(R,Ear::Skip,Tip);
            }
        }
    }
    Spin=FMath::Fmod(Spin+Speed*D*57.3f,360.f);for(auto& X:Drum)if(X.IsValid()&&X->IsVisible())X->SetRelativeRotation(FQuat(FVector::UpVector,FMath::DegreesToRadians(double(Spin))));
    // The fuse burns when the chain is ready, goes out with the throw and fills again from below.
    const float Full=Act!=Rest?.04f:R->ReelCooldown>0?.05f+.30f*FMath::Clamp(1-R->ReelCooldown/3.f,0.f,1.f):1.25f;
    if(FMath::Abs(Full-Fuse)>.02f){Fuse=Full;for(auto& X:Winch)Burn(X.Get(),TEXT("Lamp"),Fuse);}
    if(!Charged&&Act==Rest&&R->ReelCooldown<=0){Charged=true;if(R->Mine())Heard(R,Ear::Charged,Mouth);}
    if(Act==Rest)return;
    const auto* Cam=UGameplayStatics::GetPlayerCameraManager(R,0);const FVector Eye=Cam?Cam->GetCameraLocation():R->GetActorLocation();
    if(Act!=Back){
        FVector Now=Tip-Mouth;if(Now.Normalize())Line=Now;
        Side-=Line*(Side|Line);if(!Side.Normalize())Line.FindBestAxisVectors(Lift,Side);Lift=Line^Side;
        Wave(D);Ahead=(Line+FVector(0,0,Act==Fly?Bow*4*(1-2*FMath::Clamp(double(Age/Span),0.,1.))/FMath::Max(120.,Claw::Reach*.5):0)+(P[Knots-2]-P[Knots-1])*(Act==Fly?-.004:0)).GetSafeNormal();
        Flat=FQuat(Line,Roll).RotateVector(Side);
    }else{
        // On the way home it trails behind the chain, and turns into its seat at the end.
        FVector Trail=P[Knots-1]-P[Knots-3];if(!Trail.Normalize())Trail=Ahead;
        const FVector Nose=W.GetUnitAxis(EAxis::X);Ahead=FMath::Lerp(Trail,Nose,FMath::Clamp(double(Age/Span-.8f)*5,0.,1.)).GetSafeNormal();if(Ahead.IsNearlyZero())Ahead=Nose;
    }
    Flat-=Ahead*(Flat|Ahead);if(!Flat.Normalize())Ahead.FindBestAxisVectors(Flat,Lift);
    Lay();Show(R,Eye);Sparks(R,Eye,D);LastTip=Tip;
}
