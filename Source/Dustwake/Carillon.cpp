#include "Carillon.h"
#include "Foundry.h"
#include "Crew.h"
#include "ChoirMix.h"
#include "Earshot.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SphereComponent.h"
#include "Components/SpotLightComponent.h"

// Lengths of the sculpt in Art/Milestone1/Atelier/mother.cpp, centimetres at size 1. Model space: x left, y ahead, z up, origin on the axle.
namespace {
constexpr double Upper=190,Lower=345,Tall=292,Rim=168;
double Left(int Leg){return Leg&1?-1:1;}
double Ahead(int Leg){return Leg>>1?-1:1;}
FVector Hip(int Leg){return FVector(80*Left(Leg),50*Ahead(Leg),2);}
FVector Rest(int Leg){return FVector(205*Left(Leg),175*Ahead(Leg),0);}
double Toward(double X,double Goal,double Rate,double Dt){return FMath::Lerp(X,Goal,1-FMath::Exp(-Rate*Dt));}
}
void UCarillonRig::Build(float Scale,bool Royal){
    Size=Scale;
    auto* Me=GetOwner();
    // What a bullet can strike. Nothing else may touch these: people run between the legs, cameras look through them.
    auto Hard=[&](UPrimitiveComponent* Part){
        Part->SetupAttachment(this);Part->SetAbsolute(true,true,true);
        Part->SetCollisionEnabled(ECollisionEnabled::QueryOnly);Part->SetCollisionObjectType(ECC_WorldDynamic);
        Part->SetCollisionResponseToAllChannels(ECR_Ignore);Part->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
        Part->SetGenerateOverlapEvents(false);Part->SetCanEverAffectNavigation(false);Part->RegisterComponent();
        return Part;
    };
    auto Rod=[&](double Radius,double Half){auto* C=NewObject<UCapsuleComponent>(Me);C->InitCapsuleSize(Radius*Size,Half*Size);return Hard(C);};
    auto Ball=[&](double Radius){auto* C=NewObject<USphereComponent>(Me);C->InitSphereRadius(Radius*Size);return Hard(C);};
    BellHit=Rod(66,92);LampHit=Ball(17);JarHit=Ball(20);
    auto* Box=NewObject<UBoxComponent>(Me);Box->InitBoxExtent(FVector(92,44,27)*Size);StockHit=Hard(Box);
    for(int i=0;i<4;i++){ThighHit[i]=Rod(17,Upper*.5);ShinHit[i]=Rod(13,Lower*.5);}
    if(!FApp::CanEverRender()||GetNetMode()==NM_DedicatedServer)return;
    auto Part=[&](const TCHAR* Name){
        auto* C=Crew::Hang(this,Crew::Piece(Name));
        C->SetAbsolute(true,true,true);C->SetWorldScale3D(FVector(Size));
        if(auto* Coal=Crew::Skin(C,TEXT("Ember")))Coals.Add(Coal);
        return C;
    };
    Stock=Part(TEXT("MotherStock"));Bell=Part(TEXT("MotherBell"));Clapper=Part(TEXT("MotherClapper"));
    for(int i=0;i<4;i++){Thigh[i]=Part(TEXT("MotherThigh"));Shin[i]=Part(TEXT("MotherShin"));}
    if(Royal)for(int i=0;i<6;i++)Chimes.Add(Part(TEXT("MotherSmall")));
    Lamp=Crew::Skin(Stock,TEXT("Lamp"));Jar=Crew::Skin(Stock,TEXT("Jar"));
    Throat=NewObject<UPointLightComponent>(Me);Throat->SetupAttachment(this);Throat->SetAbsolute(true,true,true);
    Throat->SetCastShadows(false);Throat->SetAttenuationRadius(520*Size);Throat->SetIntensity(0);Throat->RegisterComponent();
    Search=NewObject<USpotLightComponent>(Me);Search->SetupAttachment(this);Search->SetAbsolute(true,true,true);
    Search->SetInnerConeAngle(5);Search->SetOuterConeAngle(13);Search->SetAttenuationRadius(2600);Search->SetCastShadows(false);
    Search->SetVolumetricScatteringIntensity(3.4f);Search->SetLightColor(DW::C(0xFFD9A0));Search->SetIntensity(0);Search->RegisterComponent();
    UE_LOG(LogTemp,Display,TEXT("CARILLON size=%.2f parts=%d coals=%d lamp=%d jar=%d"),Size,11+Chimes.Num(),Coals.Num(),int(Lamp!=nullptr),int(Jar!=nullptr));
}
FVector UCarillonRig::Voice() const{return Frame.RotateVector(FVector(0,FMath::Sin(Swing),-FMath::Cos(Swing)));}
FVector UCarillonRig::Mouth() const{return Hub+Voice()*Rim*Size;}
void UCarillonRig::Toll(float Force){TongueRate+=Force;Flash=1;}
FVector UCarillonRig::Floor(FVector At) const{
    FHitResult Hit;
    At.Z=Base;
    FCollisionQueryParams Q(NAME_None,false,GetOwner());
    if(GetWorld()->LineTraceSingleByChannel(Hit,At+FVector(0,0,118*Size),At-FVector(0,0,150*Size),ECC_Visibility,Q)
        &&Hit.ImpactNormal.Z>.6&&!Cast<APawn>(Hit.GetActor())&&!Cast<ASentry>(Hit.GetActor()))At.Z=Hit.ImpactPoint.Z;
    return At;
}
FVector UCarillonRig::Spot(int Leg) const{
    const auto* Me=CastChecked<ASentry>(GetOwner());
    const double Wide=Me->Charge>0||Me->Plume>0?1.10:1.;
    return Last+Face.RotateVector(Rest(Leg)*Size*Wide)+(Speed*.27).GetClampedToMaxSize(125*Size);
}
void UCarillonRig::Plant(int Leg){
    FStand& F=Feet[Leg];
    F.At=F.To;F.Clock=-1;HubRate-=21*Size;Steps++;
    if(GetNetMode()==NM_DedicatedServer)return;
    const int Id=Steps%4;
    Ear::Tread(Cast<ASentry>(GetOwner()),F.At,Steps,float(Size));
    ChoirMix::FieldCue(GetOwner(),F.At,175+Id,2500+900*Size,.36f+.2f*Size);
    ChoirMix::FieldCue(GetOwner(),F.At,384+(Id*3)%4,1900,.14f);
    for(TActorIterator<ADistrict> I(GetWorld());I;++I){I->Emit(F.At+FVector(0,0,4),F.At+FVector(0,0,46*Size),7,1);break;}
    // Its weight comes through the street and into the camera.
    if(auto* PC=Cast<ARelayPilot>(UGameplayStatics::GetPlayerController(this,0)))if(auto* R=Cast<ARunner>(PC->GetPawn())){
        const double Far=FVector::Dist(R->GetActorLocation(),F.At);
        if(R->Active&&Far<1100*Size)R->Feel.Quake=FMath::Max(R->Feel.Quake,float(.8*Size*FMath::Square(1-Far/(1100*Size))));
    }
}
void UCarillonRig::Walk(float Dt){
    auto* Me=CastChecked<ASentry>(GetOwner());
    Dt=FMath::Clamp(Dt,.001f,.05f);
    const FVector P=Me->GetActorLocation();
    const bool Facing=Me->Hull>0&&!Me->Mode&&(Me->Charge>0||Me->Plume>0||Me->Volley>0);
    const FVector Shout=Me->SweepPoint();
    const FQuat Want=(Facing?FRotator(0,(Shout-P).Rotation().Yaw,0).Quaternion():Me->GetActorQuat())*FQuat(FVector::UpVector,-HALF_PI);
    Base=P.Z-Me->GetSimpleCollisionHalfHeight();
    if(!Standing||FVector::Dist2D(P,Last)>420*Size){
        Standing=true;Last=P;Face=Want;Speed=Push=FVector::ZeroVector;
        for(int i=0;i<4;i++){Feet[i].At=Feet[i].To=Feet[i].From=Floor(Spot(i));Feet[i].Clock=-1;}
        Hub=FVector(P.X,P.Y,Base+Tall*Size);HubRate=0;
    }
    const bool Alive=Me->Hull>0,Aiming=Facing,Cut=Alive&&Me->Jam>0,Rearing=Alive&&Me->Mode==1&&Me->Charge>0;
    const FVector Was=Speed;
    Speed=FMath::Lerp(Speed,((P-Last)/Dt).GetClampedToMaxSize(650),1-FMath::Exp(-Dt*8.));Last=P;
    Push=FMath::Lerp(Push,(Speed-Was)/Dt,1-FMath::Exp(-Dt*7.));
    Face=FQuat::Slerp(Face,Want,1-FMath::Exp(-Dt*6.));
    if(Alive){
        for(int i=0;i<4;i++){
            FStand& F=Feet[i];
            if(F.Clock<0)continue;
            F.Clock+=Dt/F.Span;
            if(F.Clock<.6f)F.To=FMath::Lerp(F.To,Floor(Spot(i)),1-FMath::Exp(-Dt*11.));
            const double T=FMath::Clamp(double(F.Clock),0.,1.);
            // Up quickly, over, and down hard.
            const double High=FMath::Sin(PI*FMath::Pow(T,.72));
            F.At=FMath::Lerp(F.From,F.To,FMath::SmoothStep(.04,.93,T))+FVector(0,0,(34+.10*Speed.Size2D())*Size*High);
            if(F.Clock>=1)Plant(i);
        }
        auto Lifted=[&](int Pair){return Feet[Pair].Clock>=0||Feet[3-Pair].Clock>=0;};
        if(!Lifted(0)&&!Lifted(1)){
            const double Pace=FMath::Clamp(Speed.Size2D()/300.,0.,1.),Limit=FMath::Lerp(26.,58.,Pace)*Size;
            double Off[2];
            for(int k=0;k<2;k++)Off[k]=FMath::Max(FVector::Dist2D(Feet[k].At,Spot(k)),FVector::Dist2D(Feet[3-k].At,Spot(3-k)));
            const int Pair=Off[1-LastPair]>Limit?1-LastPair:Off[LastPair]>Limit*1.35?LastPair:-1;
            if(Pair>=0){
                LastPair=Pair;
                for(int Leg:{Pair,3-Pair}){
                    FStand& F=Feet[Leg];
                    F.From=F.At;F.To=Floor(Spot(Leg));F.Span=float(FMath::Lerp(.50,.27,Pace)*FMath::Sqrt(Size));
                    F.Clock=Leg>>1?0.f:.10f; // the front foot leads
                }
            }
        }
    }
    // The body rides on whatever is standing and answers late, because it is heavy.
    double Under=0;
    for(const auto& F:Feet)Under+=(F.Clock<0?F.At.Z:FMath::Min(F.From.Z,F.To.Z))*.25;
    if(!Alive)Fall+=Dt;
    const double Goal=Alive?Under+Tall*Size*(Rearing?1.22:Me->Wave>=0&&Me->Wave<.3f?.72:Aiming?.90:Cut?.86:1.)+2.2*Size*FMath::Sin(Me->Phase*1.3):Under+88*Size;
    if(Alive)HubRate+=((Goal-Hub.Z)*88-HubRate*12.5)*Dt;
    else HubRate-=980*Dt*FMath::SmoothStep(0.,.35,Fall);
    Hub.Z+=HubRate*Dt;
    if(!Alive&&Hub.Z<Goal){
        Hub.Z=Goal;
        if(HubRate<-190&&GetNetMode()!=NM_DedicatedServer){
            Ear::Clank(Me,Hub,1,true);ChoirMix::FieldCue(Me,Hub,194,5200,.62f);ChoirMix::FieldCue(Me,Hub,175+(Steps++%4),4200,.7f);
            for(TActorIterator<ADistrict> I(GetWorld());I;++I){
                for(int i=0;i<4;i++)I->Emit(Hub-FVector(0,0,70*Size),Hub+Face.RotateVector(FVector(90*Left(i),90*Ahead(i),-30))*Size,7,1);
                break;
            }
        }
        HubRate*=-.22;
    }
    const FVector Lean=Feet[LastPair].Clock>=0?Face.RotateVector(FVector(-7*Left(LastPair)*Ahead(LastPair),0,0))*Size:FVector::ZeroVector;
    const FVector Middle(P.X+Lean.X,P.Y+Lean.Y,0);
    Hub.X=Toward(Hub.X,Middle.X,14,Dt);Hub.Y=Toward(Hub.Y,Middle.Y,14,Dt);
    auto Level=[&](int A,int B){return (Feet[A].At.Z+Feet[B].At.Z)*.5;};
    const FVector Shove=Face.UnrotateVector(Push);
    const double Pitch=FMath::Clamp(FMath::Atan2(Level(0,1)-Level(2,3),350.*Size)*.8+Shove.Y*.00013,-.24,.24)+(Alive?0:.10*FMath::SmoothStep(.2,.8,Fall));
    const double Roll=FMath::Clamp(FMath::Atan2(Level(1,3)-Level(0,2),410.*Size)*.8+Shove.X*-.00013,-.24,.24)+(Alive?(Cut?.05*FMath::Sin(Me->Phase*31):0):.17*FMath::SmoothStep(.15,.9,Fall));
    Frame=FQuat::Slerp(Frame,Face*FQuat(FVector::ForwardVector,Pitch)*FQuat(FVector::RightVector,Roll),1-FMath::Exp(-Dt*(Alive?9.:13.)));

    // Bell and clapper: two pendulums on one axle. To shout, the motor in the headstock turns the mouth at you.
    const double Long=112*Size,Drag=-Frame.UnrotateVector(Push).Y;
    double Turn=-980/Long*FMath::Sin(Swing)-.5*SwingRate+Drag*FMath::Cos(Swing)/Long*.55;
    if(Aiming||!Alive){
        const FVector To=Shout-Hub;
        const double Look=Alive?HALF_PI+FMath::Clamp(FMath::Atan2(To.Z,To.Size2D()),-.75,.5)-Pitch:1.45;
        const double Stiff=Alive?74:30;
        Turn=(Look-Swing)*Stiff-SwingRate*(Alive?14.5:6.);
    }
    SwingRate+=Turn*Dt;Swing+=SwingRate*Dt;
    TongueRate+=(-980/(96*Size)*FMath::Sin(Tongue)-.35*TongueRate+Drag*FMath::Cos(Tongue)/(96*Size)*.55)*Dt;
    Tongue+=TongueRate*Dt;
    Clank-=Dt;
    const double Free=.35,Off=Tongue-Swing;
    if(FMath::Abs(Off)>Free){
        const double Hit=TongueRate-SwingRate;
        Tongue=Swing+FMath::Sign(Off)*Free;
        if(Hit*Off>0){
            TongueRate=SwingRate-.38*Hit;
            if(FMath::Abs(Hit)>1.5&&Clank<=0&&GetNetMode()!=NM_DedicatedServer){
                Clank=.24f;
                Ear::Clank(Me,Hub,float(FMath::Min(5.,FMath::Abs(Hit)*Size)),false);
                ChoirMix::FieldCue(Me,Hub,194+int(Size<1),1500+900*FMath::Min(4.,FMath::Abs(Hit)),float(FMath::Min(.5,.05*FMath::Abs(Hit)*Size)));
            }
        }
    }
    Limbs();
    if(Stock)Lights(Dt);
}
void UCarillonRig::Limbs(){
    const FVector Scale(Size);
    const FTransform Body(Frame,Hub,Scale);
    auto Put=[&](USceneComponent* C,const FQuat& Q,const FVector& At){if(C)C->SetWorldTransform(FTransform(Q,At,Scale));};
    auto Hit=[&](USceneComponent* C,const FQuat& Q,const FVector& At){C->SetWorldLocationAndRotation(At,Q);};
    const FQuat Tilt=Frame*FQuat(FVector::ForwardVector,Swing);
    Put(Stock,Frame,Hub);Put(Bell,Tilt,Hub);Put(Clapper,Frame*FQuat(FVector::ForwardVector,Tongue),Hub);
    Hit(BellHit,Tilt,Hub+Tilt.RotateVector(FVector(0,0,-88*Size)));
    Hit(StockHit,Frame,Body.TransformPosition(FVector(0,0,30)));
    Hit(LampHit,Frame,Body.TransformPosition(FVector(42,24,48)));Hit(JarHit,Frame,Body.TransformPosition(FVector(0,20,62)));
    for(int i=0;i<Chimes.Num();i++){
        const FVector At(34*(i%3-1),i<3?59:-59,8);
        const double A=.75*Swing*(i<3?.4:-.4)+.10*FMath::Sin(Hub.X*.02+i*1.7)+.05*SwingRate;
        Put(Chimes[i],Frame*FQuat(FVector::ForwardVector,FMath::Clamp(A,-.7,.7)),Body.TransformPosition(At));
    }
    for(int i=0;i<4;i++){
        const FVector H=Body.TransformPosition(Hip(i)),Foot=Feet[i].At;
        const double U=Upper*Size,L=Lower*Size;
        const FVector Z=(Foot-H).GetSafeNormal();
        const double D=FMath::Clamp((Foot-H).Length(),L-U+2,U+L-2);
        FVector Up=Frame.RotateVector(FVector(.25*Left(i),.25*Ahead(i),1));
        Up=(Up-Z*(Z|Up)).GetSafeNormal();
        const double A=(U*U+D*D-L*L)/(2*D),E=FMath::Sqrt(FMath::Max(0.,U*U-A*A));
        const FVector Knee=H+Z*A+Up*E,X=(Up^Z).GetSafeNormal();
        auto Along=[&](const FVector& W){return FMatrix(X,(W^X).GetSafeNormal(),W,FVector::ZeroVector).ToQuat();};
        const FVector T=(Knee-H).GetSafeNormal(),S=(Foot-Knee).GetSafeNormal();
        const FQuat Q1=Along(T),Q2=Along(S);
        Put(Thigh[i],Q1,H);Put(Shin[i],Q2,Knee);
        Hit(ThighHit[i],Q1,(H+Knee)*.5);Hit(ShinHit[i],Q2,Knee+S*L*.5);
    }
}
void UCarillonRig::Lights(float Dt){
    auto* Me=CastChecked<ASentry>(GetOwner());
    const bool Alive=Me->Hull>0,Cut=Alive&&Me->Jam>0,Loud=Alive&&(Me->Plume>0||Me->Volley>0);
    // It breathes in light before it shouts.
    const double Goal=!Alive?0:Loud?1.35:Me->Charge>0?FMath::Clamp(1.15-.72*Me->Charge,.25,1.1):Cut?.32:.12;
    Glow=Toward(Glow,Goal,Goal>Glow?9:4,Dt);Flash=FMath::Max(0.f,Flash-Dt*5.5f);
    const double Heat=FMath::Max(0.,Glow+.9*Flash+.05*Glow*FMath::Sin(Me->Phase*37));
    const FLinearColor Core=Cut?FLinearColor(.20f,.92f,.78f):FLinearColor(1,.40f,.09f),Rims=Cut?FLinearColor(.01f,.11f,.09f):FLinearColor(.60f,.045f,.010f);
    for(auto& Coal:Coals){
        Coal->SetVectorParameterValue(TEXT("Core"),Core);Coal->SetVectorParameterValue(TEXT("Rim"),Rims);
        Coal->SetScalarParameterValue(TEXT("Power"),float(.18+2.1*Heat));
    }
    Throat->SetWorldLocation(Hub+Voice()*(Rim-34)*Size);Throat->SetLightColor(Cut?DW::C(0x6BF9D4):DW::C(0xFF7A2A));
    Throat->SetIntensity(float(26000*Heat*Heat*Size)*Site::Glow());
    if(Jar)Jar->SetScalarParameterValue(TEXT("Power"),Alive?.9f+.25f*FMath::Sin(Me->Phase*2.1f):.9f);
    const float Beam=!Alive?FMath::Max(0.f,.5f-float(Fall))*(FMath::Sin(Me->Phase*60)>0?1.f:0.f):Cut?.25f:1.f;
    if(Lamp)Lamp->SetScalarParameterValue(TEXT("Power"),.05f+1.3f*Beam);
    const FTransform Body(Frame,Hub,FVector(Size));
    const FVector From=Body.TransformPosition(FVector(42,34,48));
    Sweep+=Dt;
    const FVector Idle=Frame.RotateVector(FRotator(-19+5*FMath::Sin(Sweep*.53),90+46*FMath::Sin(Sweep*.41),0).Vector());
    const FVector Way=Alive&&(Me->Chasing||Me->Charge>0)?(Me->TargetPoint-From).GetSafeNormal():Idle;
    Search->SetWorldLocationAndRotation(From,FMath::RInterpTo(Search->GetComponentRotation(),Way.Rotation(),Dt,5.f));
    Search->SetIntensity(210000*Beam*Site::Glow());Search->SetLightColor(Cut?DW::C(0x8FFFE4):DW::C(Me->Chasing?0xFFB46A:0xFFD9A0));
}
// Shout back into the throat or put out its eye. The shell of the bell only rings, and the jar holds somebody.
float UCarillonRig::Weak(const UPrimitiveComponent* Part,FVector At,FVector Ray) const{
    if(Part==BellHit)return (Ray|Voice())<-.42&&((At-Hub)|Voice())>118*Size?2.5f:.35f;
    if(Part==LampHit)return 2.f;
    if(Part==JarHit)return .25f;
    return Part==StockHit?.8f:.6f;
}
