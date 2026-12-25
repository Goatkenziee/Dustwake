#include "Diapason.h"
#include "CollisionQueryParams.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SphereComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Crew.h"
#include "Earshot.h"
#include "EngineUtils.h"
#include "Forged.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Haul.h"
#include "Kismet/GameplayStatics.h"
#include "Loose.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"
#include "Palette.h"
#include "Site.h"
#include "Walk.h"

ADiapason::ADiapason(){Grade=6;Hollow=true;Hull=Full;SetNetUpdateFrequency(30);}
void ADiapason::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ADiapason,Act);DOREPLIFETIME(ADiapason,Tale);DOREPLIFETIME(ADiapason,Torn);DOREPLIFETIME(ADiapason,Dark);DOREPLIFETIME(ADiapason,Raised);
}
void ADiapason::BeginPlay(){
    Super::BeginPlay();
    if(HasAuthority()){Hull=Full;Dice.Initialize(GetUniqueID()*6151+Mind);Swept=Dice.FRandRange(0.f,11.f);}
    Body=NewObject<UDiapasonRig>(this);Body->SetupAttachment(RootComponent);Body->RegisterComponent();Body->Build();
}
void ADiapason::Tick(float D){
    AActor::Tick(D);Phase+=D;Clock+=D;
    if(HasAuthority()&&Hull>0)Pursue(D);
    if(Body)Body->Walk(D);
    if(Hull<=0&&GetActorEnableCollision())SetActorEnableCollision(false);
}
FVector ADiapason::Heart() const{return !Body?Pivot():Dark?Body->Bellows():Body->Eye();}
FVector ADiapason::Sight() const{return Pivot()+Bore().Vector()*112;}
float ADiapason::Weak(const FHitResult& Hit,const FVector&) const{
    switch(Body?Body->Struck(Hit.GetComponent()):UDiapasonRig::Nowhere){
        case UDiapasonRig::Lens_:return Dark?.5f:2.6f;
        case UDiapasonRig::Bag_:return Torn?1.f:2.f;
        case UDiapasonRig::Pipe_:return .5f;
        case UDiapasonRig::Hub_:return .7f;
        case UDiapasonRig::Leg_:return .4f;
        default:return 1;
    }
}
void ADiapason::Touch(const FHitResult& Hit,float Power){
    const auto Place=Body?Body->Struck(Hit.GetComponent()):UDiapasonRig::Nowhere;
    if(Place==UDiapasonRig::Lens_)Cracked+=Power;else if(Place==UDiapasonRig::Bag_)Frayed+=Power;
}
void ADiapason::Jar(const FVector&,const FVector&,float Force){if(Body)Body->Kick(FMath::Min(Force*.2f,.5f));}
// Something heavy against three thin legs. It stays up, but it has to begin again.
void ADiapason::Topple(float Weight){if(Hull>0&&Weight>95&&Act!=Spent){if(Body)Body->Kick(1);Turn(Spent,Torn?Leak:Empty);}}
// Everybody on the line, and whoever is about to run into it.
bool ADiapason::Menaces(const ARunner* Who,FVector& Aside) const{
    if(!Who||Hull<=0||Act!=Holds||Clock<.08f)return false;
    const FVector From=Sight(),Way=Bore().Vector(),At=Who->GetActorLocation()+Who->GetVelocity()*.22;const double Along=(At-From)|Way;
    if(Along<0||Along>Far)return false;
    const FVector Off=At-(From+Way*Along);if(Off.Size2D()>135||FMath::Abs(Off.Z)>150)return false;
    const FVector Across=FVector(-Way.Y,Way.X,0).GetSafeNormal2D();const double Over=Off|Across;Aside=Across*((Over<0?-1:1)*FMath::Max(60.,130-FMath::Abs(Over)));return true;
}
// Its light lies on somebody, and it has taken its breath for them.
bool ADiapason::Lights(const ARunner* Who) const{
    if(!Who||Hull<=0||(Act!=Draws&&Act!=Holds))return false;
    const FVector To=Who->GetActorLocation()-Sight();const double L=To.Size();return L<Far&&(To|Bore().Vector())>L*.992&&Plain(Who);
}
// A place that it looks over from where it stands: nobody searches a cupboard there who knows about it.
bool ADiapason::Commands(const FVector& Place) const{
    if(Hull<=0||Dark)return false;
    const FVector To=Place-Sight();FVector Rest=Lane[0].IsNearlyZero()?GetActorForwardVector():Lane[0]-GetActorLocation();Rest.Z=0;const double L=To.Size2D();
    if(L>See||(To.GetSafeNormal2D()|Rest.GetSafeNormal2D())<.47)return false;
    FHitResult Hit;return !GetWorld()->LineTraceSingleByObjectType(Hit,Sight(),Place+FVector(0,0,70),FCollisionObjectQueryParams(ECC_WorldStatic),FCollisionQueryParams(NAME_None,false,this));
}
// ---------------------------------------------------------------------------------------------- the server's side
void ADiapason::Turn(EAct New,float For){
    if(FParse::Param(FCommandLine::Get(),TEXT("HunterLog")))UE_LOG(LogTemp,Display,TEXT("DIAPASON act %d after %.2f s, next %d"),int32(Act),Clock,int32(New));
    Act=New;Tale=uint8(Tale+1)&15;Clock=0;Seconds=For;Lost=0;if(New==Sweeps||New==Spent)Charge=0;ForceNetUpdate();
}
bool ADiapason::Plain(const ARunner* Who) const{
    FHitResult Hit;
    return !GetWorld()->LineTraceSingleByChannel(Hit,Sight(),Who->GetActorLocation(),ECC_Visibility,FCollisionQueryParams(NAME_None,false,this))||Hit.GetActor()==Who;
}
// Whoever stands in the light is found, sooner when they carry a lamp or run, later when they are far away or keep low. Darkness does not help: it brings its own light.
ARunner* ADiapason::Spy(float D,float& Gap,ARunner*& Doubtful){
    Doubtful=nullptr;Gap=See;if(Dark){Hunch=0;Sure=0;return nullptr;}
    LookClock-=D;
    if(LookClock<=0){
        LookClock=FMath::Max(0.f,LookClock+.1f);
        const FVector From=Sight(),Way=Bore().Vector();const double Wide=Chasing||Heard>0?28:Cone;ARunner* Best=nullptr;double Least=1e18;
        for(TActorIterator<ARunner> I(GetWorld());I;++I){
            if(!I->Active||I->Fading>0||(!Stage&&I->Alias)||I->Waits())continue;
            const FVector To=I->GetActorLocation()-From;const double L=To.Size();if(L>See)continue;
            const double Off=FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(Way|(To/FMath::Max(1.,L)),-1.,1.)));
            if(Off>(L<900?64:Wide))continue;
            const double Worth=(*I==Prey.Get()?.6:1.)*(L+Off*60);if(Worth>=Least||!Plain(*I))continue;
            Least=Worth;Best=*I;
        }
        Eyed=Best;
    }
    ARunner* V=Eyed.Get();if(V&&(!V->Active||V->Fading>0))V=nullptr;
    if(V){
        Gap=float(FVector::Dist(GetActorLocation(),V->GetActorLocation()));Glimpse=V->GetActorLocation();
        if(Hunch<1){
            float Needs=(.35f+Gap*.00016f)*(V->bIsCrouched?1.8f:1.f);if(V->LampOn||V->GetVelocity().Size2D()>450)Needs*=.55f;
            Hunch=FMath::Min(1.f,Hunch+D/Needs);if(!Wondered&&Hunch>.2f){Wondered=true;Spark(Sight(),Glimpse,6);}
            if(Hunch<1){Doubtful=V;V=nullptr;}
        }
    }else{Hunch=FMath::Max(0.f,Hunch-D*.3f);if(Hunch<=0)Wondered=false;}
    if(const uint8 Now=uint8(FMath::CeilToInt32(Hunch*20)*10);Now!=Sure)Sure=Now;
    return V;
}
double ADiapason::Steer(const FVector& At,double Quick,float D){
    const FRotator Want=(At-Pivot()).Rotation();FRotator Pose=GetActorRotation();
    const double A=FMath::FindDeltaAngleDegrees(double(Pose.Yaw),double(Want.Yaw)),B=FMath::Clamp(double(Want.Pitch),-52.,46.)-Raised,All=FMath::Sqrt(A*A+B*B);
    const double Part=All>1e-4?FMath::Min(1.,Quick*D/All):0;
    Pose.Yaw+=A*Part;Pose.Pitch=Pose.Roll=0;SetActorRotation(Pose);Raised+=float(B*Part);return All*(1-Part);
}
void ADiapason::Pursue(float D){
    Wait-=D;Heard-=D;Seek-=D;
    if(!Settled){Settled=true;const FRotator R=Lane[0].IsNearlyZero()?GetActorRotation():(Lane[0]-Pivot()).Rotation();Facing=float(R.Yaw);Level=float(FMath::Clamp(R.Pitch,-40.,10.));Home=Feet();}
    Shuffle(D);
    if(Jam>0){Jam=FMath::Max(0.f,Jam-D);if(Act!=Spent)Turn(Spent,Torn?Leak:Empty);Clock=FMath::Min(Clock,.3f);return;}      // the current runs through the lamp, and the flap stands open
    float Gap=0;ARunner* Doubtful=nullptr;ARunner* V=Spy(D,Gap,Doubtful);
    ARunner* P=Prey.Get();if(P&&(!P->Active||P->Fading>0)){Prey.Reset();P=nullptr;}
    const float Long=Inhale();
    switch(Act){
        case Sweeps:{
            if(V){
                if(!Chasing){Chasing=true;Wait=FMath::Max(Wait,.3f);Spark(Sight(),V->GetActorLocation(),3);}
                Prey=V;Seek=9;NoisePoint=V->GetActorLocation();TargetPoint=NoisePoint;
                if(Steer(V->GetActorLocation(),Rate*1.7,D)<5&&Wait<=0)Turn(Draws);
            }else if(Doubtful)Steer(Doubtful->GetActorLocation(),19,D);
            else if(Seek>0||Heard>0){
                // Somebody was loud, or was there a moment ago. With its glass it looks around there. Without, it breathes in and tries its luck, once for every noise.
                const FVector Near=NoisePoint+FVector(0,0,40)+FRotator(0,GetActorRotation().Yaw+90,0).Vector()*(Dark?0.:150*FMath::Sin(Phase*1.1));
                const double Off=Steer(Near,Heard>0?Rate*1.5:17,D);
                if(Dark&&Heard>0&&!Answered_&&Off<4&&Wait<=0&&FVector::Dist(Near,Pivot())<See){
                    Answered_=true;Prey.Reset();const float Err=FMath::Min(260.f,60+.05f*float(FVector::Dist(Near,Pivot())));
                    TargetPoint=NoisePoint+FVector(Dice.FRandRange(-Err,Err),Dice.FRandRange(-Err,Err),Dice.FRandRange(-20.f,50.f));Turn(Draws);
                }
            }else{
                Chasing=false;Prey.Reset();Swept+=D;const double S=FMath::Sin(Swept*2*PI/11.5);
                const FRotator Way(Level+2.5*FMath::Sin(Swept*.9),Facing+50*S,0);Steer(Pivot()+Way.Vector()*1000,30,D);
            }
            if(Heard<=0)Answered_=false;
            break;}
        case Draws:{
            Charge=FMath::Max(.01f,Long-Clock+Holding);
            const bool Sees=!Dark&&P&&(V==P||Plain(P));Lost=Sees?0:Lost+D;
            // A little ahead of whoever runs: to where they will be if they go on like this.
            if(Sees){const FVector At=P->GetActorLocation();TargetPoint=At+P->GetVelocity()*(Holding*.9)*FMath::Min(1.,Clock*1.6/Long);NoisePoint=At;}
            Steer(TargetPoint,Rate*(Torn?.8:1.),D);
            if(!Dark&&Lost>.35f&&Clock<Long-.08f){Seek=11;Heard=3;Turn(Sweeps);Wait=.6f;break;}
            if(Clock>=Long){
                // From now on it stands still. What it will hit is on this line, as far away as the one it means.
                const FVector Way=Bore().Vector(),From=Sight();TargetPoint=From+Way*FMath::Max(200.,(TargetPoint-From)|Way);Charge=Holding;Turn(Holds);
            }
            break;}
        case Holds:
            Charge=FMath::Max(.01f,Holding-Clock);
            if(Clock>=Holding){Sing();Turn(Spent,Torn?Leak:Empty);}
            break;
        case Spent:
            if(V)Steer(V->GetActorLocation(),11,D);
            if(Clock>=Seconds){Wait=Dice.FRandRange(.15f,.6f);Turn(Sweeps);}
            break;
        default:Turn(Sweeps);
    }
}
// One note. A column of air as thick as an arm goes along the line until something stands in its way. It pushes more than it cuts.
void ADiapason::Sing(){
    const FVector From=Sight(),Way=Bore().Vector();FVector End=From+Way*Far;FHitResult Hit;Shots++;
    if(GetWorld()->SweepSingleByChannel(Hit,From,End,FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(15),FCollisionQueryParams(NAME_None,false,this))){
        End=Hit.ImpactPoint;
        if(auto* R=Cast<ARunner>(Hit.GetActor())){
            R->TakeHit(Blow,this);R->Jolt=FMath::Max(R->Jolt,.7f);R->LaunchCharacter(Way.GetSafeNormal2D()*390+FVector(0,0,130),true,true);
        }else if(Loose::Can(Hit))Loose::Hit(Hit,Way,4.5f,nullptr);
    }
    UE_LOG(LogTemp,Display,TEXT("DIAPASON note at=%.0f %.0f %.0f cm=%.0f hit=%s"),End.X,End.Y,End.Z,FVector::Dist(From,End),Hit.GetActor()?*Hit.GetActor()->GetClass()->GetName():TEXT("nothing"));
    Loose::Quake(GetWorld(),From,900,nullptr);Tell(Note,From,End);
}
void ADiapason::Shuffle(float D){
    const auto* Map=UWalkMap::Of(this);const FVector Here=Feet();FVector Want=FVector::ZeroVector;
    if(Map&&Map->Ready()&&Act!=Holds&&Jam<=0){
        const ARunner* Near=nullptr;double Least=Shy;
        for(TActorIterator<ARunner> I(GetWorld());I;++I){
            if(!I->Active||I->Fading>0||(!Stage&&I->Alias)||FMath::Abs(I->GetActorLocation().Z-GetActorLocation().Z)>190)continue;
            const double L=FVector::Dist2D(I->GetActorLocation(),Here);if(L<Least){Least=L;Near=*I;}
        }
        if(Near){
            // Straight away from them, or else as far to one side as the room allows.
            const FVector Off=(Here-Near->GetActorLocation()).GetSafeNormal2D();double Top=-1e9;
            for(const double Turned:{0.,35.,-35.,75.,-75.}){
                const FVector Way=FRotator(0,Turned,0).RotateVector(Off),To=Here+Way*110;
                if(FVector::Dist2D(To,Home)>Leash||!Map->Straight(Here,To,Girth()-4))continue;
                const double Worth=FMath::Cos(FMath::DegreesToRadians(Turned))+.4*(Way|Drift.GetSafeNormal2D());if(Worth>Top){Top=Worth;Want=Way*118;}
            }
        }else if(FVector::Dist2D(Here,Home)>70&&Act==Sweeps&&!Chasing&&Map->Straight(Here,Home,Girth()-4))Want=(Home-Here).GetSafeNormal2D()*64;
    }
    Drift=FMath::Lerp(Drift,Want,1-FMath::Exp(-D*6.));Drift.Z=0;if(Drift.Size2D()<3){Drift=FVector::ZeroVector;return;}
    FVector Next=TakeStep(GetWorld(),this,Here,Drift*D,Girth(),Stand()*2);
    if(Map&&Map->Ready()){const int32 n=Map->At(Next+FVector(0,0,12));if(n<0||FVector::Dist2D(Map->Spot(n),Next)>64)Next=Here;}
    FVector P=Next+FVector(0,0,Stand()+2);P.Z=FMath::Lerp(GetActorLocation().Z,P.Z,1-FMath::Exp(-D*14.));SetActorLocation(P);
}
void ADiapason::Strike(ARunner* Source,float HowMuch){
    if(!HasAuthority()||Hull<=0||!Source)return;
    Listen(Source->GetActorLocation(),25000);Answered_=false;Hull=FMath::Max(0.f,Hull-HowMuch);if(!Dark)Hunch=FMath::Max(Hunch,.7f);
    const bool Loses=!Dark&&Cracked>=Glass,Tears=!Torn&&Frayed>=Bag;
    if(Hull>0&&(Loses||Tears)){
        if(Loses){Dark=true;Chasing=false;Prey.Reset();Tell(Blinded,Sight(),Sight());Source->Message(TEXT("Its glass is gone. From now on it aims at what it hears."),-1);}
        if(Tears){Torn=true;Tell(Ripped,Body?Body->Bellows():GetActorLocation(),GetActorLocation());Source->Message(TEXT("The bellows tear. The next note will take it much longer."),-1);}
        if(Act==Draws||Act==Holds)Turn(Spent,Torn?Leak:Empty);
        ForceNetUpdate();
    }
    if(Hull<=0)Die(Source);
}
void ADiapason::Die(ARunner* Source){
    Source->Kills++;Source->Message(TEXT("It falls over its own legs. The reed in it is still whole."),-1);
    Charge=Jam=0;Chasing=false;Drift=FVector::ZeroVector;SetActorEnableCollision(false);ForceNetUpdate();SetLifeSpan(90);Tell(Cold,GetActorLocation(),GetActorLocation());
    UE_LOG(LogTemp,Display,TEXT("DIAPASON cold torn=%d dark=%d notes=%.0f"),int32(Torn),int32(Dark),Shots);
    Wreck({uint8(Haul::Reed),uint8(Dice.FRand()<.5f?Haul::Gauge:Haul::Copper),uint8(Dice.FRand()<.4f?Haul::Gear:Haul::Pad)});
}
// ---------------------------------------------------------------------------------------------- what everybody sees of it
void ADiapason::Tell_Implementation(uint8 What,FVector From,FVector To){
    if(GetNetMode()==NM_DedicatedServer||!Body)return;
    ADistrict* Town=nullptr;for(TActorIterator<ADistrict> I(GetWorld());I;++I){Town=*I;break;}
    ARunner* Me=nullptr;if(auto* PC=Cast<ARelayPilot>(UGameplayStatics::GetPlayerController(this,0)))Me=Cast<ARunner>(PC->GetPawn());
    auto Shake=[&](float Much,const FVector& At,double Reach){if(Me&&Me->Active)Me->Feel.Quake=FMath::Max(Me->Feel.Quake,Much*float(FMath::Clamp(1-FVector::Dist(Me->GetActorLocation(),At)/Reach,0.,1.)));};
    Ear::Diapason(this,What,From,To);
    switch(What){
        case Note:{
            Body->Snap();
            if(Town){Town->Emit(From,To,19,0);Town->LightAt(From+(To-From).GetSafeNormal()*30,DW::C(0xFFE9C8),240000,1100,.10f);}
            // It passes: whoever stands beside the line feels it in the chest.
            if(Me){const FVector Close=FMath::ClosestPointOnSegment(Me->GetActorLocation(),From,To);Shake(1.7f,Close,430);Shake(.9f,From,1500);Shake(1.f,To,900);}
            break;}
        case Ripped:Body->Kick(.7f);if(Town){Town->Emit(From,From-FVector(0,0,20),10,2);Town->Emit(From,From,7,0);}break;
        case Blinded:Body->Kick(1);if(Town){Town->Emit(From,From+Bore().Vector()*40,18,2);Town->LightAt(From,DW::C(0xBFD8FF),120000,700,.12f);}break;
        case Cold:Body->Kick(1);if(Town)Town->Emit(From,From,7,0);break;
        default:break;
    }
}
// ---------------------------------------------------------------------------------------------- the body
void UDiapasonRig::Build(){
    auto* Me=GetOwner();
    auto Solid=[&](UPrimitiveComponent* Part){
        Part->SetupAttachment(this);Part->SetAbsolute(true,true,true);
        Part->SetCollisionEnabled(ECollisionEnabled::QueryOnly);Part->SetCollisionObjectType(ECC_WorldDynamic);
        Part->SetCollisionResponseToAllChannels(ECR_Ignore);Part->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
        Part->SetGenerateOverlapEvents(false);Part->SetCanEverAffectNavigation(false);Part->RegisterComponent();Hits.Add(Part);
    };
    auto Ball=[&](float Radius){auto* C=NewObject<USphereComponent>(Me);C->InitSphereRadius(Radius);Solid(C);};
    auto Brick=[&](const FVector& Half){auto* C=NewObject<UBoxComponent>(Me);C->InitBoxExtent(Half);Solid(C);};
    Ball(11);Brick(FVector(48,8.2,8.2));Brick(FVector(36,8.2,8.2));Brick(FVector(23,12,8));Brick(FVector(12,12,15));
    for(int32 i=0;i<3;i++)Brick(FVector(Thigh*.5,5,3));
    for(int32 i=0;i<3;i++)Brick(FVector(Shin*.5,2.6,2.6));
    if(!FApp::CanEverRender()||GetNetMode()==NM_DedicatedServer)return;
    auto Hung=[&](const TCHAR* Part){auto* C=Crew::Hang(this,Forged::Piece(TEXT("Diapason"),Part));C->SetAbsolute(true,true,true);return C;};
    Pipe_M=Hung(TEXT("Pipe"));Whole=Hung(TEXT("Lens"));Shards=Hung(TEXT("Shards"));Shards->SetVisibility(false);Folds=Hung(TEXT("Folds"));Board=Hung(TEXT("Board"));Fork=Hung(TEXT("Fork"));Hub=Hung(TEXT("Hub"));
    for(auto& C:Upper)C=Hung(TEXT("Thigh"));
    for(auto& C:Lower)C=Hung(TEXT("Shin"));
    Ink=Forged::Skin(Pipe_M);
    Hair=DW::Bit(this,1,FVector::ZeroVector,FVector(1,1,1),0xFFC070,true);Hair->SetAbsolute(true,true,true);Hair->SetVisibility(false);Line=Cast<UMaterialInstanceDynamic>(Hair->GetMaterial(0));
    Search=NewObject<USpotLightComponent>(Me);Search->SetupAttachment(this);Search->SetAbsolute(true,true,true);Search->SetIntensityUnits(ELightUnits::Candelas);
    Search->SetInnerConeAngle(1);Search->SetOuterConeAngle(9);Search->SetAttenuationRadius(ADiapason::See);Search->SetCastShadows(true);Search->SetSourceRadius(5);
    Search->SetVolumetricScatteringIntensity(1.6f);Search->SetLightColor(DW::C(0xFFD9A0));Search->SetIntensity(0);Search->RegisterComponent();
    Arc=NewObject<UPointLightComponent>(Me);Arc->SetupAttachment(this);Arc->SetAbsolute(true,true,true);Arc->SetCastShadows(false);Arc->SetAttenuationRadius(380);Arc->SetLightColor(DW::C(0xFFD9A0));Arc->SetIntensity(0);Arc->RegisterComponent();
    UE_LOG(LogTemp,Display,TEXT("DIAPASON pipe=%d lens=%d folds=%d legs=%d"),int32(Pipe_M->GetStaticMesh()!=nullptr),int32(Whole->GetStaticMesh()!=nullptr),int32(Folds->GetStaticMesh()!=nullptr),int32(Upper[0]->GetStaticMesh()!=nullptr));
}
UDiapasonRig::EPlace UDiapasonRig::Struck(const UPrimitiveComponent* Part) const{
    const int32 n=Hits.IndexOfByPredicate([Part](const TObjectPtr<UPrimitiveComponent>& C){return C.Get()==Part;});
    static constexpr EPlace Where[]={Lens_,Pipe_,Pipe_,Bag_,Hub_};
    return n<0?Nowhere:n<5?Where[n]:Leg_;
}
FVector UDiapasonRig::Rest(int32 i,double Out) const{
    const double A=FMath::DegreesToRadians(Hubs+60+120*i);const FVector P=GetOwner()->GetActorLocation();return FVector(P.X+FMath::Cos(A)*Out,P.Y+FMath::Sin(A)*Out,Floor);
}
FVector UDiapasonRig::Ground(const FVector& P) const{
    FHitResult Hit;const FCollisionQueryParams Q(NAME_None,false,GetOwner());
    if(GetWorld()->LineTraceSingleByObjectType(Hit,P+FVector(0,0,46),P-FVector(0,0,60),FCollisionObjectQueryParams(ECC_WorldStatic),Q)&&Hit.ImpactNormal.Z>.5)return FVector(P.X,P.Y,Hit.ImpactPoint.Z);
    return P;
}
void UDiapasonRig::Walk(float Dt){
    auto* Me=CastChecked<ADiapason>(GetOwner());if(Dt<=0)return;
    const FVector P=Me->GetActorLocation();const bool Alive=Me->Hull>0;const double Bearing=Me->GetActorRotation().Yaw;
    Clock+=Dt;Floor=P.Z-Me->Stand()-2;
    if(!Standing){
        Standing=true;Was=P;Hubs=Yaw=Bearing;Pitch=Me->Raised;Glint=FMath::Frac(P.X*.017f)*.1f;
        for(int32 i=0;i<3;i++){Feet[i].At=Ground(Rest(i,Spread));Feet[i].T=1;}
    }
    if(Seen!=Me->Tale){Seen=Me->Tale;if(!Me->HasAuthority())Me->Clock=0;}
    const float C=Me->Clock;const FVector Now=(P-Was)/Dt;Was=P;Speed=FMath::Lerp(Speed,Now.GetClampedToMaxSize(400),1-FMath::Exp(-Dt*12.));
    // The pipe. The server's is where it says; on the others' screens it glides from one message to the next.
    const double Follow=Me->HasAuthority()?1:1-FMath::Exp(-Dt*20.);
    Yaw+=FMath::FindDeltaAngleDegrees(Yaw,Bearing)*Follow;if(Alive)Pitch=FMath::Lerp(Pitch,double(Me->Raised),Follow);
    Knock=FMath::Max(0.f,Knock-Dt*3.4f);Flash=FMath::Max(0.f,Flash-Dt*6.f);
    // ---- the legs. One foot at a time, quick and small, the one first that is farthest from where it ought to be.
    const double Going=Speed.Size2D();int32 Up=-1;for(int32 i=0;i<3;i++)if(Feet[i].T<1)Up=i;
    if(Alive&&(Up<0||(Going>60&&Feet[Up].T>.88f))){
        int32 Worst=-1;double Most=Going>8?9:15;for(int32 i=0;i<3;i++)if(i!=Up){const double Off=FVector::Dist2D(Feet[i].At,Rest(i,Spread));if(Off>Most){Most=Off;Worst=i;}}
        if(Worst>=0){auto& F=Feet[Worst];F.From=F.At;F.Long=Going>60?.17f:.27f;F.T=0;F.To=Ground(Rest(Worst,Spread)+FVector(Speed.X,Speed.Y,0)*(F.Long*1.45));}
    }
    for(auto& F:Feet)if(F.T<1){
        F.T=FMath::Min(1.f,F.T+Dt/F.Long);const double K=FMath::SmoothStep(0.f,1.f,F.T);F.At=FMath::Lerp(F.From,F.To,K)+FVector(0,0,(Going>60?13:9)*FMath::Sin(PI*F.T));
        if(F.T>=1){F.At=F.To;Ear::Diapason(Me,ADiapason::Planted,F.At,F.At);}
    }
    // It draws itself up while it sweeps, sinks a little when it moves, and when it is done its knees go outwards.
    if(Alive){Low=FMath::Lerp(Low,Going>40?9.:Me->Act==ADiapason::Holds?3.:0.,1-FMath::Exp(-Dt*7.));Fall=0;}
    else{
        FallRate+=880*Dt;Fall=FMath::Min(Fall+FallRate*Dt,100.);if(Fall>=100&&FallRate>0)FallRate=FallRate>160?-FallRate*.24:0;
        Pitch=FMath::Lerp(Pitch,-19.,1-FMath::Exp(-Dt*(Fall>40?9.:2.)));Roll=FMath::Lerp(Roll,17.,1-FMath::Exp(-Dt*(Fall>40?7.:1.5)));
        for(int32 i=0;i<3;i++)Feet[i].At=FMath::Lerp(Feet[i].At,Rest(i,112),1-FMath::Exp(-Dt*(Fall>12?8.:1.)));
    }
    const FVector Mid=P+FVector(0,0,70-Low-Fall);
    const double Buck=Knock*2.4*FMath::Sin(Clock*47);
    Tube=FTransform(FRotator(Pitch+Buck,Yaw+Knock*FMath::Sin(Clock*39),Roll),Mid-FRotator(Pitch,Yaw,0).Vector()*(9*Flash));
    // ---- the bellows: open while it draws breath, shut in one blow, and then they hang
    const float In=Me->Inhale();
    const double Aim=!Alive?.08:Me->Act==ADiapason::Draws?(Me->Torn?.72:1.)*FMath::SmoothStep(0.f,1.f,FMath::Clamp(C/In*1.06f,0.f,1.f)):Me->Act==ADiapason::Holds?(Me->Torn?.72:1.):Me->Act==ADiapason::Spent?.10+.24*FMath::Clamp(C/2.f,0.f,1.f):.34+.05*FMath::Sin(Clock*1.7);
    for(double Left=FMath::Min(Dt,.1f);Left>1e-5;Left-=.01){const double T=FMath::Min(Left,.01);WideRate+=((Aim-Wide)*(Me->Act==ADiapason::Draws?260.:120.)-WideRate*(Me->Act==ADiapason::Draws?26.:9.))*T;Wide=FMath::Clamp(Wide+WideRate*T,0.,1.06);}
    // ---- where a round can go in
    const double Drop=FMath::Lerp(2.6,24.,Wide);const FQuat Turned=Tube.GetRotation();const FQuat Stands(FVector(0,0,1),FMath::DegreesToRadians(Hubs));
    auto Set=[&](int32 n,const FVector& At,const FQuat& Q){Hits[n]->SetWorldLocationAndRotation(At,Q);};
    Set(0,Tube.TransformPosition(FVector(106,0,0)),Turned);Set(1,Tube.TransformPosition(FVector(50,0,0)),Turned);Set(2,Tube.TransformPosition(FVector(-38,0,0)),Turned);
    const double Half=FMath::DegreesToRadians(Drop*.5);Set(3,Tube.TransformPosition(FVector(-30-24*FMath::Cos(Half),0,-13-24*FMath::Sin(Half))),Turned*FQuat(FVector(0,1,0),-Half));
    const FQuat Lean=FQuat(FVector(FMath::Cos(FMath::DegreesToRadians(Yaw)),FMath::Sin(FMath::DegreesToRadians(Yaw)),0),FMath::DegreesToRadians(Roll*.6));
    const FTransform Root(Lean*Stands,Mid);Set(4,Root.TransformPosition(FVector(0,0,-Hang-6)),Root.GetRotation());
    for(int32 i=0;i<3;i++){
        const double A=FMath::DegreesToRadians(60+120*i);const FVector Out(FMath::Cos(A),FMath::Sin(A),0),H=Root.TransformPosition(FVector(Out.X*Hips,Out.Y*Hips,-Hang)),Away=Root.TransformVectorNoScale(Out);
        const FVector To=Feet[i].At-H,Dir=To.GetSafeNormal();const double L=FMath::Clamp(To.Size(),Shin-Thigh+6,Thigh+Shin-.4),Along=(Thigh*Thigh+L*L-Shin*Shin)/(2*L),Bow=FMath::Sqrt(FMath::Max(0.,Thigh*Thigh-Along*Along));
        const FVector Side=(Away+FVector(0,0,.5)-Dir*((Away+FVector(0,0,.5))|Dir)).GetSafeNormal(),Knee=H+Dir*Along+Side*Bow,Foot_=H+Dir*L;
        auto Pose=[&](const FVector& X){const FVector Y=(Side^X).GetSafeNormal();return FMatrix(X,Y,X^Y,FVector::ZeroVector).ToQuat();};
        const FQuat Q1=Pose((Knee-H).GetSafeNormal()),Q2=Pose((Foot_-Knee).GetSafeNormal());
        Set(5+i,(H+Knee)*.5,Q1);Set(8+i,(Knee+Foot_)*.5,Q2);
        if(Pipe_M){Upper[i]->SetWorldTransform(FTransform(Q1,H));Lower[i]->SetWorldTransform(FTransform(Q2,Knee));}
    }
    if(!Pipe_M)return;
    Fork->SetWorldTransform(FTransform(Lean*FQuat(FVector(0,0,1),FMath::DegreesToRadians(Yaw)),Mid));Hub->SetWorldTransform(Root);
    Pipe_M->SetWorldTransform(Tube);Whole->SetWorldTransform(Tube);Shards->SetWorldTransform(Tube);
    const FVector Hinge=Tube.TransformPosition(FVector(-30,0,-13.2));
    Folds->SetWorldTransform(FTransform(Turned,Hinge,FVector(1,1,FMath::Tan(FMath::DegreesToRadians(Drop))/FMath::Tan(FMath::DegreesToRadians(24.)))));
    Board->SetWorldTransform(FTransform(Turned*FQuat(FVector(0,1,0),FMath::DegreesToRadians(24-Drop)),Hinge));
    if(Whole->IsVisible()==Me->Dark){Whole->SetVisibility(!Me->Dark);Shards->SetVisibility(Me->Dark);}
    // ---- the light. Wide and dim while it looks around, thin and strong while it draws breath, white when it is decided
    const bool Draws=Alive&&Me->Act==ADiapason::Draws,Holds=Alive&&Me->Act==ADiapason::Holds,Dead=!Alive||Me->Jam>0;
    const float K=Draws?FMath::Clamp(C/In,0.f,1.f):Holds?1.f:0.f;
    const float Flick=Me->Dark?(FMath::Frac(FMath::Sin(FMath::FloorToFloat(Clock*23)*12.9f)*4375.f)>.45f?.35f:.05f):1.f;
    const float Want=Dead?(FMath::Sin(Clock*61)>.4f&&C<1.4f?.5f:0.f):Holds?3.f:Draws?FMath::Lerp(1.f,2.f,K):Me->Act==ADiapason::Spent?.35f:Me->Sure>40?1.4f:1.f;
    Glow=FMath::Lerp(Glow,Want*Flick,1-FMath::Exp(-Dt*(Holds?40.f:14.f)));Beam_=FMath::Lerp(Beam_,Holds?.16:Draws?FMath::Lerp(.85,.20,double(FMath::Sqrt(K))):1.,1-FMath::Exp(-Dt*(Holds?30.:12.)));
    Show();
}
void UDiapasonRig::Show(){
    const auto* Me=CastChecked<ADiapason>(GetOwner());const FVector From=Eye(),Way=Tube.GetUnitAxis(EAxis::X);const bool Alive=Me->Hull>0,Holds=Alive&&Me->Act==ADiapason::Holds,Draws=Alive&&Me->Act==ADiapason::Draws;
    const FLinearColor Tone=Holds?DW::C(0xFFF6E6):Draws?DW::C(0xFFC478):Me->Sure>40?DW::C(0xFFCB88):DW::C(0xFFDDA8);
    if(Ink){Ink->SetScalarParameterValue(TEXT("Power"),.15f+1.1f*Glow);Ink->SetVectorParameterValue(TEXT("Core"),Tone);}
    Search->SetWorldLocationAndRotation(From,Way.Rotation());Search->SetOuterConeAngle(float(FMath::Max(1.1,9.5*Beam_)));Search->SetInnerConeAngle(float(FMath::Max(.5,4*Beam_)));
    Search->SetLightColor(Tone);Search->SetIntensity(float(5200*Glow/FMath::Max(.3,Beam_))*Site::Glow());
    Arc->SetWorldLocation(From+Way*14);Arc->SetLightColor(Tone);Arc->SetIntensity(5200*Glow*Site::Glow());
    // The hair of light: only while it draws breath, and white for as long as it holds it.
    const float K=Holds?1.f:Draws?FMath::Clamp((Me->Clock/Me->Inhale()-.25f)/.75f,0.f,1.f):0.f;const bool Shown=K>.02f&&!(Me->Dark&&Glow<.2f);
    if(Hair->IsVisible()!=Shown)Hair->SetVisibility(Shown);
    if(Shown){
        FHitResult Hit;const FVector End=GetWorld()->LineTraceSingleByChannel(Hit,From,From+Way*ADiapason::Far,ECC_Visibility,FCollisionQueryParams(NAME_None,false,GetOwner()))?Hit.ImpactPoint:From+Way*ADiapason::Far;
        const double L=FMath::Max(1.,FVector::Dist(From,End)),R=(Holds?1.5:.35+.5*K)*2;
        Hair->SetWorldTransform(FTransform(FRotationMatrix::MakeFromZ(Way).ToQuat(),(From+End)*.5,FVector(R*.01,R*.01,L*.01)));
        if(Line)Line->SetVectorParameterValue(TEXT("Tint"),(Holds?DW::C(0xFFFFFF)*9.f:DW::C(0xFFB050)*(1.2f+2.6f*K)));
    }
    // Whoever looks into it is dazzled: the closer they are to its axis, the larger the star.
    Glint-=GetWorld()->GetDeltaSeconds();
    if(Glint<=0&&Glow>.2f){
        Glint=.045f;const auto* PC=UGameplayStatics::GetPlayerController(this,0);if(!PC||!PC->PlayerCameraManager)return;
        const FVector Cam=PC->PlayerCameraManager->GetCameraLocation(),Off=Cam-From;const double L=Off.Size(),On=L>1?(Off/L)|Way:0;
        if(On<.94||L>9000||L<120)return;
        const float Size=float(FMath::Pow((On-.94)/.06,1.6)*L*(.030+.022*Glow));
        if(Size>4)for(TActorIterator<ADistrict> I(GetWorld());I;++I){I->Emit(From+Way*6,From+Way*(6+Size),19,1);break;}
    }
}
