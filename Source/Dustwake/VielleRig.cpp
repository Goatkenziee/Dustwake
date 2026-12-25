#include "VielleRig.h"
#include "Vielle.h"
#include "Crew.h"
#include "Forged.h"
#include "Earshot.h"
#include "ChoirMix.h"
#include "CollisionQueryParams.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SphereComponent.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
using namespace Vielle;

namespace {
double Near(double X,double Goal,double Speed,double Dt){return FMath::Lerp(X,Goal,1-FMath::Exp(-Speed*Dt));}
double Wrap(double X){return X-FMath::FloorToDouble(X);}
constexpr int32 Threads=20;                                    // six strings in three runs, and the two rods the hands slide out on
// Every single piece has its own place in the list. Strings and pegs are drawn as many of one.
int32 Slot(const FPlaced& P){
    static constexpr int32 First[Parts]={0,1,2,3,4,7,5,6,20,22,24,26,27,31,35,-1,-1};
    const int32 F=First[P.Part];return F<0?-1:F+(P.Part==Palm?0:P.Id);
}
constexpr int32 Single=39;
FQuat Up(const FVector& Way){return FRotationMatrix::MakeFromZ(Way.GetSafeNormal()).ToQuat();}
}
void UVielleRig::Build(){
    auto* Me=GetOwner();
    // What a bullet can strike. Nothing else may touch these: people run past the legs, cameras look through them.
    auto Hard=[&](UPrimitiveComponent* Part){
        Part->SetupAttachment(this);Part->SetAbsolute(true,true,true);
        Part->SetCollisionEnabled(ECollisionEnabled::QueryOnly);Part->SetCollisionObjectType(ECC_WorldDynamic);
        Part->SetCollisionResponseToAllChannels(ECR_Ignore);Part->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
        Part->SetGenerateOverlapEvents(false);Part->SetCanEverAffectNavigation(false);Part->RegisterComponent();Hits.Add(Part);
    };
    auto Rod=[&](float Radius,float Half){auto* C=NewObject<UCapsuleComponent>(Me);C->InitCapsuleSize(Radius,Half);Hard(C);};
    auto Ball=[&](float Radius){auto* C=NewObject<USphereComponent>(Me);C->InitSphereRadius(Radius);Hard(C);};
    auto Brick=[&](const FVector& Half){auto* C=NewObject<UBoxComponent>(Me);C->InitBoxExtent(Half);Hard(C);};
    Brick(FVector(46,23,38));Brick(FVector(36,22,26));Rod(13,56);Ball(12);Ball(15);Brick(FVector(44,5,44));
    for(int32 i=0;i<4;i++)Rod(8,43);
    for(int32 i=0;i<4;i++)Rod(6.5f,88);
    if(!FApp::CanEverRender()||GetNetMode()==NM_DedicatedServer)return;
    Pieces.SetNum(Single);Place(Creeping(),63,FVector::ZeroVector,Placed);
    auto Hung=[&](EPart Part,bool Left){auto* C=Crew::Hang(this,Forged::Piece(TEXT("Vielle"),Names[Part],Left));C->SetAbsolute(true,true,true);return C;};
    for(const auto& P:Placed)if(const int32 n=Slot(P);n>=0)Pieces[n]=Hung(P.Part,P.Left);
    Pieces[26]=Hung(Palm,true);Pieces[26]->SetVisibility(false);
    auto Lots=[&](EPart Part,bool Left,int32 Count){
        auto* C=NewObject<UInstancedStaticMeshComponent>(Me);C->SetupAttachment(this);C->SetAbsolute(true,true,true);C->SetStaticMesh(Forged::Piece(TEXT("Vielle"),Names[Part],Left));
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetGenerateOverlapEvents(false);C->SetCanEverAffectNavigation(false);C->SetCastShadow(Part!=String);C->RegisterComponent();
        for(int32 i=0;i<Count;i++)C->AddInstance(FTransform(FQuat::Identity,GetComponentLocation(),FVector(.01)),true);
        Many.Add(C);
    };
    Lots(String,false,Threads);Lots(Peg,false,5);Lots(Peg,true,5);
    for(int32 n:{0,5})if(auto* Own=Forged::Skin(Pieces[n]))Skins.Add(Own);            // the copper in her chest, and the wire behind her eye
    auto Glim=[&](float Reach,uint32 Colour){
        auto* L=NewObject<UPointLightComponent>(Me);L->SetupAttachment(this);L->SetAbsolute(true,true,true);L->SetCastShadows(false);
        L->SetAttenuationRadius(Reach);L->SetLightColor(DW::C(Colour));L->SetIntensity(0);L->RegisterComponent();return L;
    };
    Wire=Glim(260,0xFF2A14);Heat=Glim(340,0x5BFFC0);
    UE_LOG(LogTemp,Display,TEXT("VIELLE pieces=%d skins=%d"),Pieces.FilterByPredicate([](const auto& C){return C&&C->GetStaticMesh();}).Num(),Skins.Num());
}
UVielleRig::EPlace UVielleRig::Struck(const UPrimitiveComponent* Part) const{
    const int32 n=Hits.IndexOfByPredicate([Part](const TObjectPtr<UPrimitiveComponent>& C){return C.Get()==Part;});
    return n<0?Nowhere:n<2?Case:n==2?Neck:n==3?Skull:n==4?Hub:n==5?Saw:Leg;
}
// Where a foot may stand: never beyond a wall, and on whatever is there.
FVector UVielleRig::Floor(const FVector& At) const{
    const FCollisionObjectQueryParams Still(ECC_WorldStatic);const FCollisionQueryParams Q(NAME_None,false,GetOwner());
    FHitResult Hit;FVector P=At;const FVector A(Mid.X,Mid.Y,Base+46),B(At.X,At.Y,Base+46);
    if(GetWorld()->LineTraceSingleByObjectType(Hit,A,B,Still,Q)&&!Hit.bStartPenetrating)P=Hit.ImpactPoint-(B-A).GetSafeNormal()*7;
    P.Z=Base;
    if(GetWorld()->LineTraceSingleByObjectType(Hit,P+FVector(0,0,64),P-FVector(0,0,130),Still,Q)&&!Hit.bStartPenetrating&&Hit.ImpactNormal.Z>.4)P.Z=Hit.ImpactPoint.Z;
    return P;
}
void UVielleRig::Plant(int32 i,double Force){
    FStep& F=Feet[i];F.At=F.To;F.Clock=-1;BobRate-=26*Force;Steps++;
    if(GetNetMode()==NM_DedicatedServer)return;
    auto* Me=CastChecked<AVielle>(GetOwner());
    if(!Ear::Hunter(Me,Force>.8?Ear::HGallop:Ear::HStep,F.At,float(Force)))ChoirMix::FieldCue(Me,F.At,175+Steps%4,Force>.8?2600:1300,.18f+.34f*float(Force));
    if(Force>.8)for(TActorIterator<ADistrict> I(GetWorld());I;++I){I->Emit(F.At+FVector(0,0,3),F.At+FVector(0,0,30),7,1);break;}
    if(auto* PC=Cast<ARelayPilot>(UGameplayStatics::GetPlayerController(this,0)))if(auto* R=Cast<ARunner>(PC->GetPawn())){
        const double Far=FVector::Dist(R->GetActorLocation(),F.At),Reach=300+800*Force;
        if(R->Active&&Far<Reach)R->Feel.Quake=FMath::Max(R->Feel.Quake,float(.55*Force*FMath::Square(1-Far/Reach)));
    }
}
// One needle after the other: lifted slowly, held, and put down hard.
void UVielleRig::March(float Dt,const FStance& Rest){
    const double Pace=Speed.Size2D();int32 Air=0;
    auto Spot=[&](int32 i){return Ground.TransformPosition(Rest.Foot[i])+(Speed*.34).GetClampedToMaxSize(74);};
    for(int32 i=0;i<4;i++){
        FStep& F=Feet[i];if(F.Clock<0)continue;
        Air++;F.Clock+=Dt/F.Span;if(F.Clock<.6f)F.To=FMath::Lerp(F.To,Floor(Spot(i)),1-FMath::Exp(-Dt*13.));
        const double T=FMath::Clamp(double(F.Clock),0.,1.),High=T<.74?FMath::SmoothStep(0.,.40,T):1-FMath::Square((T-.74)/.26);
        F.At=FMath::Lerp(F.From,F.To,FMath::SmoothStep(.10,.78,T))+FVector(0,0,F.High*High);
        if(F.Clock>=1)Plant(i,FMath::Clamp(.28+Pace/700,.28,.74));
    }
    if(Air>=(Pace>215?2:1))return;
    static constexpr int32 Order[]={3,1,2,0};const double Brisk=FMath::Min(1.,Pace/330.),Limit=FMath::Lerp(12.,44.,Brisk);
    for(int32 k=0;k<4;k++){
        const int32 i=Order[(Next+k)%4];FStep& F=Feet[i];
        if(F.Clock>=0||Feet[i^1].Clock>=0||Raise[i]>.05)continue;
        if(FVector::Dist2D(F.At,Spot(i))<Limit*(k?1.45:1.))continue;
        F.From=F.At;F.To=Floor(Spot(i));F.Clock=0;F.Span=float(FMath::Lerp(.46,.21,Brisk));F.High=FMath::Lerp(24.,34.,Brisk);Next=(Next+k+1)%4;break;
    }
}
// At a run the hind legs throw her forward, the front ones catch her.
void UVielleRig::Gallop(float Dt,const FStance& Rest){
    static constexpr double Off[]={.46,.58,0,.12},Duty=.34;
    const double Pace=Speed.Size2D(),Stride=FMath::Lerp(190.,330.,FMath::Min(1.,Pace/700)),Old=Phase;const FVector Way=Speed.GetSafeNormal2D();
    Phase+=Pace*Dt/Stride;
    for(int32 i=0;i<4;i++){
        const double A=Wrap(Old+Off[i]),B=Wrap(Phase+Off[i]);FStep& F=Feet[i];
        if(B<Duty){if(A>=Duty||F.Clock>=0){F.To=Floor(F.To);Plant(i,1);}continue;}
        if(F.Clock<0){F.From=F.At;F.High=30;}
        const double T=(B-Duty)/(1-Duty);F.Clock=float(FMath::Clamp(T,.001,.99));F.Span=.20f;
        F.To=Floor(Ground.TransformPosition(Rest.Foot[i])+Way*((1-B)*Stride+Stride*Duty*.5));
        F.At=FMath::Lerp(F.From,F.To,FMath::SmoothStep(0.,1.,T))+FVector(0,0,F.High*FMath::Sin(PI*T));
    }
}
FStance UVielleRig::Want(float Dt){
    auto* Me=CastChecked<AVielle>(GetOwner());const double T=Beat,Pace=Speed.Size2D();const bool Alive=Me->Hull>0;
    const uint8 Act=Me->Jam>0?uint8(AVielle::Broken):Me->Act;FStance S;
    for(double& R:Raise)R=FMath::Max(0.,R-Dt*4.2);
    auto Lift=[&](int32 i,const FVector& To,double Quick){Raise[i]=FMath::Min(1.,Raise[i]+Dt*(4.2+Quick));Lifted[i]=To;};
    // Her head does not turn. It ticks from one place to the next, like something wound up.
    if((Tick-=Dt)<=0){
        const bool Hot=Act>=AVielle::Wind;Tick=Hot?FMath::FRandRange(.10f,.34f):FMath::FRandRange(.35f,1.5f);
        TiltTo=FMath::FRandRange(8.f,Hot?40.f:34.f)*(FMath::FRand()<.5f?-1:1);
        if(Alive&&(Act==AVielle::Creep||Act==AVielle::Listening))Ear::Hunter(Me,Ear::HCreak,Eyes(),.4f);
    }
    double Turn=0,Spin=0,Grab=9,Hand=9;                                   // where crank and wheel want to be, and how firmly
    switch(Alive?Act:uint8(255)){
        case AVielle::Asleep:{
            const double U=Me->Unrest,In=FMath::Sin(T*.85);S=Asleep();S.At.Z+=2.4*In+18*U;S.Crown+=FVector(16*U,-8*U,2.2*FMath::Sin(T*.85-.6)+52*U*U);S.Nod+=34*U;S.Face-=26*U;S.Tilt-=20*U;S.Lid+=2*In+5*U;
            Turn=U>.35?FMath::Max(0.,FMath::Sin(T*2.3))*46*U:0;break;}
        case AVielle::Waking:{
            const double K=FMath::SmoothStep(.5,2.6,T),H=FMath::SmoothStep(0.,.7,T);S=Asleep();const FStance Up=Listening();
            S.Ease(Up,K,H);S.Tilt=TiltTo*1.2;S.Crown.Z=FMath::Lerp(74.,204.,FMath::SmoothStep(.2,1.9,T));S.Jaw=T>1.4&&T<2.5?30:4;S.Lid=6+20*FMath::SmoothStep(1.2,1.6,T);
            Turn=T>1.0?-240:0;Spin=T>1.4?900:0;Hand=3;break;}
        case AVielle::Prowl:{
            const double B=T/1.6*2*PI;S=Creeping();S.At.Z=84+2*FMath::Sin(B);S.Crown=FVector(108+5*FMath::Sin(B),25*FMath::Sin(B*.5),136+6*FMath::Sin(B+1));S.Face=30*FMath::Sin(B*.25);S.Tilt=16*FMath::Sin(B*.5);S.Nod=2+5*FMath::Sin(B);
            Turn=225;Spin=170;break;}
        case AVielle::Listening:{
            S=Listening();S.Tilt=T<.35?6:TiltTo*1.1;S.Crown.Z=T<.18?150:200;Grab=26;Hand=20;Lift(1,FVector(62,-50,52),0);break;}
        case AVielle::Creep:{
            S=Creeping();S.At.Z=66;S.Pitch=2;S.Crown=FVector(118,0,96+10*FMath::Sin(T*.7));S.Tilt=TiltTo;S.Hood=-.05;S.Jaw=2;break;}
        case AVielle::Wind:{
            const double K=FMath::Min(1.,T/1.9);S=Winding();S.Tilt=TiltTo;S.Crown+=FVector(0,0,8)*FMath::Sin(T*31)*K;S.At.Z+=2.5*FMath::Sin(T*24)*K;S.Jaw=8+22*K;S.Lid=10+26*K;
            Turn=FMath::Lerp(620.,1650.,K);Spin=2700*K*K;Hand=22;Grab=14;break;}
        case AVielle::Hunt:{
            S=Charging();S.Tilt=TiltTo*.4;const double C=2*PI*Phase,Run=FMath::Clamp((Pace-200)/320,0.,1.);
            S.At.Z+=13*Run*FMath::Sin(C+.6);S.Pitch+=8*Run*FMath::Sin(C+2.2);S.Flex-=15*Run*FMath::Sin(C+1.4);S.Crown+=FVector(8*FMath::Sin(C+.9),0,-10*FMath::Sin(C+.4))*Run;Spin=2700;Grab=6;break;}
        case AVielle::Shred:{
            S=Shredding();Spin=3000;Grab=10;
            if(T<.36){S.At.Z=128;S.Pitch=24;S.Crown.Z=226;}else if(T<1.3){S.At.Z=96;S.Pitch=-7;S.Crown=FVector(128,8*FMath::Sin(T*40),176+6*FMath::Sin(T*33));S.Nod=-34;S.Lid=52;S.Jaw=34;}else{S=Creeping();S.At.Z=92;}
            if(T<1.15){Lift(0,FVector(124+16*FMath::Sin(T*17),58,(T<.36?112:70)+10*FMath::Sin(T*23)),8);Lift(1,FVector(118+16*FMath::Sin(T*19+2),-60,(T<.36?100:58)+10*FMath::Sin(T*21)),8);}
            break;}
        case AVielle::Spit:{
            S=Winding();S.Out=0;S.At.Z=112;const bool Gone=T>.6;S.Pitch=Gone?-6:22;S.Crown=Gone?FVector(128,0,168):FVector(66,0,206);S.Jaw=Gone?36:10;S.Lid=Gone?50:14;Spin=Gone?1500:3200;Grab=9;break;}
        case AVielle::Broken:{
            S=Hanging();S.At.Z+=3*FMath::Sin(T*7);S.Tilt+=12*FMath::Sin(T*11)*FMath::Exp(-T);Turn=-1500*FMath::Exp(-T*1.7);Grab=5;Hand=12;break;}
        default:{
            S=Fallen();Turn=-900*FMath::Exp(-Fall*1.1);Grab=.9;Hand=10;break;}
    }
    CrankRate=Near(CrankRate,Turn,Hand,Dt);Rate=Near(Rate,Spin,Grab,Dt);
    // Where she looks. In the dark that is all one sees of her: a red point that turns round.
    const bool Eyeing=Alive&&Act>=AVielle::Listening&&Act<AVielle::Broken;
    if(Eyeing){
        const FVector To=Ground.InverseTransformPosition(Me->TargetPoint)-S.Crown;
        const double Yaw=FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(To.Y,To.X)),-84.,84.),Pitch=FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(To.Z,FMath::Max(40.,To.Size2D()))),-46.,34.);
        S.Face=Yaw;if(Act!=AVielle::Shred)S.Nod=Pitch;S.Crown.Y+=24*FMath::Sin(Yaw*PI/180);S.Crown.X-=16*(1-FMath::Cos(Yaw*PI/180));
    }
    S.Jaw+=17*Gape;
    // Doors and low ceilings: she ducks before she gets there.
    const FCollisionObjectQueryParams Still(ECC_WorldStatic);const FCollisionQueryParams Q(NAME_None,false,Me);double Top=330;
    for(double Ahead:{0.,S.Crown.X,S.Crown.X+60}){
        FHitResult Hit;const FVector From=Ground.TransformPosition(FVector(Ahead,0,60));
        if(GetWorld()->LineTraceSingleByObjectType(Hit,From,From+FVector(0,0,270),Still,Q)&&!Hit.bStartPenetrating)Top=FMath::Min(Top,Hit.ImpactPoint.Z-Base);
    }
    Roof=Top<Roof?Near(Roof,Top,24,Dt):Near(Roof,Top,3,Dt);
    S.Crown.Z=FMath::Min(S.Crown.Z,Roof-15);S.At.Z=FMath::Min(S.At.Z,Roof-62);
    return S;
}
void UVielleRig::Walk(float Dt){
    auto* Me=CastChecked<AVielle>(GetOwner());
    Dt=FMath::Clamp(Dt,.001f,.05f);
    const bool Alive=Me->Hull>0;const FVector P=Me->GetActorLocation();const double Low=P.Z-Me->Stand()-2;
    const uint8 Now=uint8(Me->Tale*16+Me->Act+(Me->Jam>0?8:0));if(Now!=Seen){Seen=Now;Beat=0;}
    Beat+=Dt;Gape=FMath::Max(0.f,Gape-Dt*5.5f);Shock=FMath::Max(0.f,Shock-Dt*2.6f);if(!Alive)Fall+=Dt;
    if(!Standing||FVector::Dist2D(P,Mid)>600||FMath::Abs(Low-Base)>280){
        Standing=true;Mid=FVector(P.X,P.Y,0);Base=Low;Heading=Me->GetActorRotation().Yaw;Speed=FVector::ZeroVector;Bob=BobRate=0;
        Stance=Me->Act==AVielle::Asleep?Asleep():Creeping();Ground=FTransform(FRotator(0,Heading,0),FVector(Mid.X,Mid.Y,Base));
        for(int32 i=0;i<4;i++){Feet[i]=FStep();Feet[i].At=Feet[i].From=Feet[i].To=Floor(Ground.TransformPosition(Stance.Foot[i]));Raise[i]=0;Lifted[i]=Stance.Foot[i];}
    }
    const FVector Old=Mid,Pull=Speed;
    Mid.X=Near(Mid.X,P.X,22,Dt);Mid.Y=Near(Mid.Y,P.Y,22,Dt);Base=Near(Base,Low,10,Dt);
    Speed=FMath::Lerp(Speed,((Mid-Old)/Dt).GetClampedToMaxSize(950),1-FMath::Exp(-Dt*11.));
    Heading+=FMath::FindDeltaAngleDegrees(Heading,double(Me->GetActorRotation().Yaw))*(1-FMath::Exp(-Dt*10.));
    Ground=FTransform(FRotator(0,Heading,0),FVector(Mid.X,Mid.Y,Base));
    const FStance Goal=Want(Dt);
    if(Alive){if(Speed.Size2D()>265&&Me->Act==AVielle::Hunt&&Me->Jam<=0)Gallop(Dt,Goal);else March(Dt,Goal);}
    else for(int32 i=0;i<4;i++){Feet[i].Clock=-1;const FVector To=Floor(Ground.TransformPosition(Goal.Foot[i]));Feet[i].At=FMath::Lerp(Feet[i].At,To,1-FMath::Exp(-Dt*(2.2+i)));Raise[i]=Near(Raise[i],0,5,Dt);}
    // How quickly she takes a new shape says as much about her mood as the shape itself.
    static constexpr double Slow[]={2.4,3.4,4.6,10,3.6,7,9,15,9,5},Fast[]={2.6,9,5,24,12,15,13,17,13,4.2};
    const int32 A=FMath::Min<int32>(Me->Jam>0?AVielle::Broken:Me->Act,9);
    Stance.Ease(Goal,1-FMath::Exp(-Dt*(Alive?Slow[A]:3.4)),1-FMath::Exp(-Dt*(Alive?Fast[A]:2.6)));
    // The case rides on whatever is standing.
    double Under=0,Front=0,Rear=0;
    for(int32 i=0;i<4;i++){const double Z=(Feet[i].Clock<0?Feet[i].At.Z:FMath::Min(Feet[i].From.Z,Feet[i].To.Z))-Base;Under+=Z*.25;(i<2?Front:Rear)+=Z*.5;}
    BobRate+=(-Bob*170-BobRate*15)*Dt;Bob+=BobRate*Dt;Ripple+=Dt*(26+Shock*30);
    // The torn ends swing with every move of the jaw.
    SwayRate+=(-Sway*70-SwayRate*5-Ground.InverseTransformVectorNoScale(Speed-Pull)*.055/FMath::Max(Dt,.004f)*Dt*8+FVector(FMath::Sin(Ripple*.21),FMath::Sin(Ripple*.17+1),0)*2*Dt)*Dt;Sway=(Sway+SwayRate*Dt).GetClampedToMaxSize(1.4);
    FStance S=Stance;S.At.Z+=Bob+Under;S.Crown.Z+=Bob*.7+Under;S.Pitch+=FMath::RadiansToDegrees(FMath::Atan2(Front-Rear,150.))*.75;
    if(Shock>0){S.Roll+=7*Shock*FMath::Sin(Ripple*1.7);S.Tilt+=26*Shock*FMath::Sin(Ripple*2.3);S.Crown+=FVector(-14,10*FMath::Sin(Ripple*1.9),-9)*double(Shock);S.Jaw+=22*Shock;}
    for(int32 i=0;i<4;i++){
        const FVector On=Ground.InverseTransformPosition(Feet[i].At);const double K=FMath::SmoothStep(0.,1.,Raise[i]);
        S.Foot[i]=K>0?FMath::Lerp(On,Lifted[i],K):On;
        if(K>.02&&Raise[i]<.98&&Feet[i].Clock<0){Feet[i].From=Feet[i].To=Feet[i].At=Floor(Ground.TransformPosition(Goal.Foot[i]));}      // it comes down where it belongs, not where it left
    }
    Stance.Crank=S.Crank=FMath::Fmod(Stance.Crank+CrankRate*Dt,360.);Stance.Wheel=S.Wheel=FMath::Fmod(Stance.Wheel+Rate*Dt,360.);
    Bare=Me->Jam>0||Me->Act==AVielle::Wind;Holding=Me->Holding;
    Place(S,Holding,Sway,Placed);
    // The shapes a bullet meets, and the point where the crank goes in.
    FVector Hips[4],Knees[4];FPose Trunk,Tail,Saws,Skull_,Nape_;
    for(const auto& Q:Placed)switch(Q.Part){
        case Box:Trunk=Q.At;break;case Rump:Tail=Q.At;break;case Wheel:Saws=Q.At;break;case Head:Skull_=Q.At;break;case Crank:HubIn=Q.At.Out(FVector(0,15,0));break;
        case Vielle::Neck:if(!Q.Id)Nape_=Q.At;break;case Thigh:Hips[Q.Id]=Q.At.T;break;case Shin:Knees[Q.Id]=Q.At.T;break;default:break;
    }
    auto Hit=[&](int32 n,const FQuat& Q,const FVector& At){Hits[n]->SetWorldLocationAndRotation(Ground.TransformPosition(At),Ground.GetRotation()*Q);};
    Hit(0,Trunk.Turn(),Trunk.Out(FVector(4,0,6)));Hit(1,Tail.Turn(),Tail.Out(FVector(-38,0,-12)));Hit(2,Up(S.Crown-Nape_.T),(S.Crown+Nape_.T)*.5);
    Hit(3,FQuat::Identity,Skull_.T);Hit(4,FQuat::Identity,HubIn);Hit(5,Trunk.Turn(),Saws.T);
    for(int32 i=0;i<4;i++){Hit(6+i,Up(Knees[i]-Hips[i]),(Hips[i]+Knees[i])*.5);Hit(10+i,Up(S.Foot[i]-Knees[i]),(S.Foot[i]+Knees[i])*.5);}
    if(Pieces.Num())Show(Dt);
}
void UVielleRig::Show(float Dt){
    auto* Me=CastChecked<AVielle>(GetOwner());const FQuat Q0=Ground.GetRotation();const bool Alive=Me->Hull>0;
    auto Whereabouts=[&](const FPlaced& P){return FTransform(Q0*P.At.Turn(),Ground.TransformPosition(P.At.T),P.Grow);};
    int32 Used[3]={};bool Hand=false;
    for(const auto& P:Placed){
        if(P.Part==String||P.Part==Peg){
            const int32 w=P.Part==String?0:P.Left?2:1;if(Used[w]<Many[w]->GetInstanceCount())Many[w]->UpdateInstanceTransform(Used[w]++,Whereabouts(P),true,false,true);continue;
        }
        const int32 n=Slot(P);if(!Pieces.IsValidIndex(n)||!Pieces[n])continue;
        Hand|=P.Part==Palm;Pieces[n]->SetWorldTransform(Whereabouts(P));
    }
    for(;Used[0]<Many[0]->GetInstanceCount();Used[0]++)Many[0]->UpdateInstanceTransform(Used[0],FTransform(FQuat::Identity,Ground.TransformPosition(Stance.At),FVector(.001)),true,false,true);
    for(auto& C:Many)C->MarkRenderStateDirty();
    if(Pieces[26]->IsVisible()!=Hand){Pieces[26]->SetVisibility(Hand);Pieces[25]->SetVisibility(!Hand);}
    // One red wire behind one eye. And the copper round the crank, green while it is bare: that is where it hurts.
    const float Awake=!Alive?FMath::Max(0.f,1-float(Fall)*.55f)*(FMath::Sin(float(Fall)*47)>-.2f?1.f:.2f):Me->Act==AVielle::Asleep?.10f+.5f*Me->Unrest:Me->Act<=AVielle::Prowl?.75f:Me->Wound()?1.9f:1.25f;
    Look_=FMath::Lerp(Look_,Me->Jam>0?.25f+.25f*FMath::Sin(Beat*39):Awake,1-FMath::Exp(-Dt*8.f));
    Grit=FMath::Lerp(Grit,Alive&&Open()?1.f:0.f,1-FMath::Exp(-Dt*10.f));
    if(Skins.IsValidIndex(1))Skins[1]->SetScalarParameterValue(TEXT("Power"),Look_);
    if(Skins.IsValidIndex(0))Skins[0]->SetScalarParameterValue(TEXT("Heat"),Grit*(.8f+.2f*FMath::Sin(Beat*21)));
    Wire->SetWorldLocation(Eyes()+Look()*15-FVector(0,0,6));Wire->SetIntensity(1500*Look_*Site::Glow());
    Heat->SetWorldLocation(HubAt()+Ground.TransformVectorNoScale(FVector(0,14,0)));Heat->SetIntensity(9500*Grit*(.8f+.2f*FMath::Sin(Beat*21))*Site::Glow());
}
