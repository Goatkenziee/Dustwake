#include "Kettle.h"
#include "ChoirMix.h"
#include "CollisionQueryParams.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SphereComponent.h"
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
#include "Site.h"
#include "Walk.h"

AKettle::AKettle(){Grade=5;Hollow=true;Hull=Full;SetNetUpdateFrequency(30);}
void AKettle::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(AKettle,Act);DOREPLIFETIME(AKettle,Tale);DOREPLIFETIME(AKettle,Torn);
}
void AKettle::BeginPlay(){
    Super::BeginPlay();
    if(HasAuthority()){Hull=Full;Dice.Initialize(GetUniqueID()*7919+Mind);Pause=Dice.FRandRange(.5f,3.f);}
    Body=NewObject<UKettleRig>(this);Body->SetupAttachment(RootComponent);Body->RegisterComponent();Body->Build();
}
void AKettle::Tick(float D){
    AActor::Tick(D);Phase+=D;Clock+=D;                                       // not ASentry's: it has nothing in common with the borrowed
    if(Body)Body->Walk(D);
    if(Hull<=0){if(GetActorEnableCollision())SetActorEnableCollision(false);return;}
    if(HasAuthority())Pursue(D);
}
FVector AKettle::Heart() const{return !Body?GetActorLocation():Act==Swung?Body->Ember():Torn?GetActorLocation()-FVector(0,0,4):Body->Drum();}
float AKettle::Weak(const FHitResult& Hit,const FVector& Ray) const{
    if(!Body)return 1;
    const auto Place=Body->Struck(Hit.GetComponent());
    // The hoops are thin, but they are iron. Whoever takes a moment shoots between them.
    if(Body->Barred(Hit.ImpactPoint,Ray))return .3f;
    switch(Place){
        case UKettleRig::Fire:return Act==Swung?2.4f:2.f;
        case UKettleRig::Skin_:return 1.15f;
        case UKettleRig::Works_:return (GetActorForwardVector()|Ray)>.2?1.5f:.8f;           // the clockwork, for whoever stands behind it
        default:return .75f;
    }
}
void AKettle::Touch(const FHitResult& Hit,float Power){if(Body&&Body->Struck(Hit.GetComponent())==UKettleRig::Skin_)Frayed+=Power;}
void AKettle::Jar(const FVector&,const FVector&,float Force){if(Body)Body->Slam(FMath::Min(Force*.25f,.6f));}
// Whoever stands in its way has as long as it takes to come here. Everybody else can go on with what they are doing.
bool AKettle::Menaces(const ARunner* Who,FVector& Aside) const{
    if(!Who||Hull<=0||(Act!=Comes&&Act!=Lifts))return false;
    const FVector F=GetActorForwardVector().GetSafeNormal2D(),Off=Who->GetActorLocation()-GetActorLocation();
    if(FMath::Abs(Off.Z)>150)return false;
    if(Act==Lifts){Aside=FVector::ZeroVector;return !Torn&&Off.Size2D()<Ring;}                // nowhere to go: jump
    const double Along=Off|F,Over=Off.X*-F.Y+Off.Y*F.X;
    if(Along<0||Along>Sworn+70||FMath::Abs(Over)>125)return false;                 // earlier it would only follow
    Aside=FVector(-F.Y,F.X,0)*((Over<0?-1:1)*FMath::Max(50.,116-FMath::Abs(Over)));return true;     // half of it, half of a courier, and a hand's width
}
// ---------------------------------------------------------------------------------------------- the server's side
void AKettle::Turn(EAct New,float For){
    if(FParse::Param(FCommandLine::Get(),TEXT("HunterLog")))UE_LOG(LogTemp,Display,TEXT("KETTLE act %d after %.2f s, next %d"),int32(Act),Clock,int32(New));
    Act=New;Tale=uint8(Tale+1)&15;Clock=0;Seconds=For;Still=Lost=Blunt=Past=Gone=0;Trail.Forget();
    if(New!=Warns)Charge=0;
    ForceNetUpdate();
}
void AKettle::Face(const FVector& At,double Rate,float D){
    FRotator Pose=GetActorRotation();const double Want=(At-GetActorLocation()).Rotation().Yaw;
    Pose.Yaw+=FMath::Clamp(FMath::FindDeltaAngleDegrees(double(Pose.Yaw),Want),-Rate*D,Rate*D);Pose.Pitch=Pose.Roll=0;SetActorRotation(Pose);
}
double AKettle::Shift(const FVector& Way,float D){
    const FVector Here=Feet();FVector Next=Here;const double All=Way.Size2D();if(All<.01)return 0;
    for(double Left=All;Left>.01;Left-=16)Next=TakeStep(GetWorld(),this,Next,Way/All*FMath::Min(16.,Left),Girth(),Stand()*2);
    if(const auto* Map=UWalkMap::Of(this);Map&&Map->Ready()){const int32 n=Map->At(Next+FVector(0,0,12));if(n<0||FVector::Dist2D(Map->Spot(n),Next)>64)Next=Here;}     // an edge is a wall
    FVector P=Next+FVector(0,0,Stand()+2);P.Z=FMath::Lerp(GetActorLocation().Z,P.Z,1-FMath::Exp(-D*17.));SetActorLocation(P);
    return (Next-Here)|(Way/All);
}
bool AKettle::Clear(const ARunner* Who) const{
    FHitResult Hit;
    return !GetWorld()->LineTraceSingleByChannel(Hit,GetActorLocation()+FVector(0,0,10),Who->GetActorLocation(),ECC_Visibility,FCollisionQueryParams(NAME_None,false,this))||Hit.GetActor()==Who;
}
bool AKettle::Free(const FVector& P) const{
    const auto* Map=UWalkMap::Of(this);const FVector Here=Feet();
    return FMath::Abs(P.Z-Here.Z)<48&&(!Map||!Map->Ready()||Map->Straight(Here,P,Girth()-8));
}
bool AKettle::Go(const FVector& P,double Speed,float D){
    const auto* Map=UWalkMap::Of(this);const FVector Here=Feet();if(!Map||!Map->Ready())return false;
    const FVector Way=Trail.Steer(*Map,Here,P,Girth(),D);
    const bool There=(FVector::Dist2D(Here,P)<60&&FMath::Abs(Here.Z-P.Z)<150)||(Way.IsNearlyZero()&&!Trail.Lost);
    FVector V=FVector::ZeroVector;
    if(!There&&!Way.IsNearlyZero()){
        Face(GetActorLocation()+Way*100,110,D);const FVector F=GetActorForwardVector().GetSafeNormal2D();
        V=F*Speed*FMath::GetMappedRangeValueClamped(FVector2D(.2,.95),FVector2D(0,1),F|Way);                         // it is a wheel: first it turns, then it rolls
    }
    Drift=FMath::Lerp(Drift,V,1-FMath::Exp(-D*2.6));Drift.Z=0;
    const double Went=Shift(Drift*D,D);
    if(!There){if(Went<Speed*D*.15&&!V.IsNearlyZero())Still+=D;else Still=FMath::Max(0.f,Still-D*2);}
    return There;
}
void AKettle::Wander(float D){
    const auto* Map=UWalkMap::Of(this);const FVector Here=Feet();Seek-=D;Pause-=D;
    if(!Map||!Map->Ready()){Drift=FVector::ZeroVector;return;}
    if(!Knows){
        Knows=true;const int32 n=Map->At(Here+FVector(0,0,24),Girth());if(n>=0&&FVector::Dist2D(Map->Spot(n),Here)<400)Home=Map->Spot(n);
        HasMark=false;
    }
    const bool Alert=Seek>0,Round=!Lane[0].Equals(Lane[1],50);
    if(Alert&&Looks==3){
        // Somebody was loud: it rolls there, if there is no stair in between.
        const int32 n=Map->At(NoisePoint,Girth());if(n>=0&&FMath::Abs(Map->Spot(n).Z-Home.Z)<90){Mark=Map->Spot(n);HasMark=true;}else{Looks=2;HasMark=false;}
    }
    if(!HasMark&&Pause<=0){
        if(Alert&&Looks>0)HasMark=Map->Stroll(FMath::Abs(NoisePoint.Z-Here.Z)<150?NoisePoint:Here,760,Girth(),Dice,Mark)&&FMath::Abs(Mark.Z-Home.Z)<90;
        else if(Round){Leg=1-Leg;Mark=Lane[Leg];HasMark=true;}
        else HasMark=Map->Stroll(Home,900,Girth(),Dice,Mark)&&FMath::Abs(Mark.Z-Home.Z)<90;
        if(!HasMark)Pause=.7f;
    }
    if(HasMark){
        if(Go(Mark,Alert?285:128,D)||Trail.Lost||Still>2.4f){
            HasMark=false;Still=0;Trail.Forget();
            if(Alert){Looks--;Pause=Dice.FRandRange(.8f,1.7f);if(Looks<=0)Seek=0;}else Pause=Dice.FRandRange(1.2f,3.f);
        }
    }else{
        Drift=FMath::Lerp(Drift,FVector::ZeroVector,1-FMath::Exp(-D*4.));Shift(Drift*D,D);
        Face(GetActorLocation()+FRotator(0,GetActorRotation().Yaw+50*FMath::Sin(Phase*.8f),0).Vector()*300,Alert?70:26,D);
    }
}
void AKettle::Pursue(float D){
    Wait-=D;Heard-=D;SearchDelay-=D;Ringing(D);
    if(Jam>0){
        // The current runs through the hoops and the clockwork stands still. If it was on its way it goes over.
        Jam=FMath::Max(0.f,Jam-D);if(Act!=Swung){Tell(Crashed,GetActorLocation(),.6f);Drift=FVector::ZeroVector;Turn(Swung,Stunned);}
    }
    ARunner* P=Prey.Get();if(P&&(!P->Active||P->Fading>0)){Prey.Reset();P=nullptr;}
    switch(Act){
        case Rolls:{
            ARunner* Doubtful=nullptr;float Gap=0;ARunner* Victim=LookOut(D,Gap,Doubtful);
            if(Victim){
                Prey=Victim;TargetPoint=Victim->GetActorLocation();HasMark=false;const FVector Floor=TargetPoint-FVector(0,0,90);
                // Somebody in a corner it does not fit into: it stays where it is and beats the floor. A corner is no shelter.
                const bool Close=Gap<340&&FMath::Abs(Floor.Z-Feet().Z)<60;
                if(Wait<=0&&(Close||(Gap<Reach*.92f&&Free(Floor)))){Turn(Warns);Charge=Warning;Rung.Reset();Spark(GetActorLocation(),TargetPoint,2);}
                // Too far, or something is in the way. It comes closer, around it.
                else if(!Close&&(Gap>Reach*.8f||Wait<=0))Go(Floor,Torn?200:245,D);
                else{Face(TargetPoint,120,D);Drift=FMath::Lerp(Drift,FVector::ZeroVector,1-FMath::Exp(-D*4.));Shift(Drift*D,D);}
            }else if(Doubtful){Face(Doubtful->GetActorLocation(),80,D);Drift=FMath::Lerp(Drift,FVector::ZeroVector,1-FMath::Exp(-D*5.));Shift(Drift*D,D);}
            else Wander(D);
            break;}
        case Warns:{
            Drift=FMath::Lerp(Drift,FVector::ZeroVector,1-FMath::Exp(-D*9.));Shift(Drift*D,D);Charge=FMath::Max(.01f,Warning-Clock);
            const bool Sees=P&&Clear(P);Lost=Sees?0:Lost+D;
            // For the last fifth of a second it does not aim any more.
            if(Sees&&Clock<Warning-.2f){TargetPoint=P->GetActorLocation()+P->GetVelocity()*.25;Face(TargetPoint,170,D);}
            if(Lost>.5f&&Clock<Warning*.75f){NoisePoint=TargetPoint;Seek=17;Looks=3;Heard=4;HasMark=false;Turn(Rolls);Wait=.5f;break;}
            if(Clock>=Warning){Fast=240;Turn(Sees&&FVector::Dist2D(P->GetActorLocation(),GetActorLocation())<360&&!Free(P->GetActorLocation()-FVector(0,0,90))?Lifts:Comes);}
            break;}
        case Comes:Run(D);break;
        case Lifts:
            Drift*=FMath::Exp(-D*8.);
            // It is still rolling when it lifts them. A wall counts now as well.
            if(const double Went=Shift(Drift*D,D);Drift.Size2D()>260&&Went<Drift.Size2D()*D*.4){Blunt+=D;if(Blunt>.05f){Bang();break;}}
            if(Clock>=Lifting){
                Drift=FVector::ZeroVector;
                if(Torn){Tell(Clonk,GetActorLocation(),1);Turn(Swung,1.7f);break;}
                Wave=0;WaveAt=GetActorLocation()-FVector(0,0,14);Tell(Blow,GetActorLocation(),1);Loose::Quake(GetWorld(),GetActorLocation(),2600,nullptr);Turn(Swung,Lying);
            }
            break;
        case Swung:Drift=FVector::ZeroVector;if(Clock>=Seconds&&Jam<=0)Turn(Rights);break;
        case Rights:if(Clock>.85f){Wait=Dice.FRandRange(.5f,1.1f);Hunch=FMath::Min(Hunch,.7f);Turn(Rolls);}break;
        default:Turn(Rolls);
    }
}
void AKettle::Run(float D){
    ARunner* P=Prey.Get();const FVector Before=GetActorLocation();
    if(P){
        const FVector Off=P->GetActorLocation()-Before;const double Front=GetActorForwardVector()|Off.GetSafeNormal2D();
        // It leans into the curve a little, no more. The last five metres it goes straight on, and that is the moment to step aside.
        if(Front<=.35)Past+=D;else if(Off.Size2D()>Sworn)Face(P->GetActorLocation(),24,D);
    }else Past+=D*.5f;
    const FVector F=GetActorForwardVector().GetSafeNormal2D();
    Fast=FMath::Min(Quick*(Torn?.88f:1.f),Fast+2500*D);Drift=F*Fast;
    const double Went=Shift(Drift*D,D);Gone+=float(Went);const FVector Now=GetActorLocation();
    // Whoever is in the way is thrown aside, and that is where it stops.
    bool Met=false;
    for(TActorIterator<ARunner> I(GetWorld());I;++I){
        if(!I->Active||I->Fading>0||I->ReelTime>0||(!Stage&&I->Alias)||Rung.Contains(*I))continue;
        const FVector C=I->GetActorLocation(),N=FMath::ClosestPointOnSegment(C,Before,Now+F*14);
        if(FVector::Dist2D(C,N)>Girth()+36||FMath::Abs(C.Z-Now.Z)>118)continue;
        Rung.Add(*I);Met=true;I->TakeHit(Ram,this);I->Jolt=FMath::Max(I->Jolt,.55f);
        const FVector Away=(C-Now).GetSafeNormal2D();I->LaunchCharacter((F*.7+Away*.5).GetSafeNormal2D()*560+FVector(0,0,275),true,true);Tell(Rammed,C,1);
    }
    if(Met){Drift*=.4;Turn(Lifts);return;}
    if(Went<Fast*D*.4)Blunt+=D;else Blunt=FMath::Max(0.f,Blunt-D);
    if(Blunt>.06f){Bang();return;}
    if(Gone>Reach||Clock>2.9f||Past>.2f)Turn(Lifts);
}
void AKettle::Bang(){
    const FVector Now=GetActorLocation();Tell(Crashed,Now+GetActorForwardVector()*48,1);Loose::Quake(GetWorld(),Now,1500,nullptr);Drift=FVector::ZeroVector;
    if(auto* P=Prey.Get())P->Message(TEXT("It runs into the wall. The fire is open."),-1);
    Turn(Swung,Stunned);
}
// The blow runs over the floor like the ring of a stone in water. Whoever jumps, hangs on the chain or stands behind something lets it pass.
void AKettle::Ringing(float D){
    if(Wave<0)return;
    Wave+=D;const double Front=170+1250*Wave;
    for(TActorIterator<ARunner> I(GetWorld());I;++I){
        if(!I->Active||I->Fading>0||(!Stage&&I->Alias)||Rung.Contains(*I))continue;
        const FVector C=I->GetActorLocation();const double Far=FVector::Dist2D(C,WaveAt);
        if(Far>FMath::Min(Front,double(Ring))||FMath::Abs(C.Z-WaveAt.Z)>190)continue;
        Rung.Add(*I);
        const bool Over=I->GetCharacterMovement()->IsFalling()||I->ReelTime>0;
        FHitResult Wall;const bool Cover=GetWorld()->LineTraceSingleByChannel(Wall,WaveAt,C-FVector(0,0,24),ECC_Visibility,FCollisionQueryParams(NAME_None,false,this))&&Wall.GetActor()!=*I;
        if(Over||Cover)continue;
        I->TakeHit(FMath::RoundToInt32(FMath::GetMappedRangeValueClamped(FVector2D(170,Ring),FVector2D(Loud,Loud*.38),Far)),this);
        const FVector Away=(C-WaveAt).GetSafeNormal2D();I->LaunchCharacter(Away*520+FVector(0,0,240),true,true);
    }
    if(Front>Ring)Wave=-1;
}
void AKettle::Strike(ARunner* Source,float HowMuch){
    if(!HasAuthority()||Hull<=0||!Source)return;
    Listen(Source->GetActorLocation(),25000);Hunch=1;Hull=FMath::Max(0.f,Hull-HowMuch);
    if(!Torn&&Frayed>=Hide&&Hull>0){
        Torn=true;Tell(Ripped,Body?Body->Drum():GetActorLocation(),1);Source->Message(TEXT("The hide tears. It can still run, but it cannot strike."),-1);ForceNetUpdate();
    }
    if(Hull<=0)Die(Source);
}
void AKettle::Die(ARunner* Source){
    Source->Kills++;Source->Message(TEXT("The fire is out. It is made of good copper."),-1);
    Charge=Jam=0;Wave=-1;Chasing=false;Drift=FVector::ZeroVector;SetActorEnableCollision(false);ForceNetUpdate();SetLifeSpan(90);Tell(Cold,GetActorLocation(),1);
    UE_LOG(LogTemp,Display,TEXT("KETTLE cold torn=%d"),int32(Torn));
    Wreck({uint8(Haul::Copper),uint8(Dice.FRand()<.5f?Haul::Spring:Haul::Gauge),uint8(Dice.FRand()<.4f?Haul::Gear:Haul::Pad)});
}
// ---------------------------------------------------------------------------------------------- what everybody sees of it
void AKettle::Tell_Implementation(uint8 What,FVector At,float Force){
    if(GetNetMode()==NM_DedicatedServer||!Body)return;
    ADistrict* Town=nullptr;for(TActorIterator<ADistrict> I(GetWorld());I;++I){Town=*I;break;}
    auto Shake=[&](float Much,double Far){
        if(auto* PC=Cast<ARelayPilot>(UGameplayStatics::GetPlayerController(this,0)))if(auto* R=Cast<ARunner>(PC->GetPawn()))if(R->Active)
            R->Feel.Quake=FMath::Max(R->Feel.Quake,Much*float(FMath::Clamp(1-FVector::Dist(R->GetActorLocation(),At)/Far,0.,1.)));
    };
    const FVector F=GetActorForwardVector(),Floor=GetActorLocation()-FVector(0,0,Stand()-16);
    Ear::Kettle(this,What,At,Force);
    switch(What){
        case Blow:
            Body->Slam(1);Shake(1.5f,1700);
            if(Town){Town->Emit(Floor,Floor+F,8,1);Town->LightAt(GetActorLocation(),DW::C(0xFF6A2A),210000,900,.18f);}
            break;
        case Clonk:Body->Slam(.6f);Shake(.3f,600);if(Town)Town->Emit(At-F*20,At,10,0);break;
        case Ripped:Body->Slam(.5f);if(Town)Town->Emit(At,At+FVector(0,0,30),10,2);break;
        case Rammed:Shake(1.1f,900);if(Town)Town->Emit(At-F*40,At,10,2);break;
        case Crashed:Body->Slam(.8f);Shake(.9f*Force,1300);if(Town){Town->Emit(At-F*30,At,10,0);Town->Emit(At,At-F*60,18,3);Town->LightAt(At,DW::C(0xFFB46A),90000,520,.1f);}break;
        case Cold:Body->Slam(1);if(Town){Town->Emit(Body->Ember(),Body->Ember()+FVector(0,0,60),10,0);Town->Emit(At,At,7,0);}break;
        default:break;
    }
}
// ---------------------------------------------------------------------------------------------- the body
void UKettleRig::Build(){
    auto* Me=GetOwner();
    // What a bullet can strike. The hoops are reckoned, not built: they are too thin to be worth a shape each.
    auto Solid=[&](UPrimitiveComponent* Part){
        Part->SetupAttachment(this);Part->SetAbsolute(true,true,true);
        Part->SetCollisionEnabled(ECollisionEnabled::QueryOnly);Part->SetCollisionObjectType(ECC_WorldDynamic);
        Part->SetCollisionResponseToAllChannels(ECR_Ignore);Part->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
        Part->SetGenerateOverlapEvents(false);Part->SetCanEverAffectNavigation(false);Part->RegisterComponent();Hits.Add(Part);
    };
    auto Ball=[&](float Radius){auto* C=NewObject<USphereComponent>(Me);C->InitSphereRadius(Radius);Solid(C);};
    auto Brick=[&](const FVector& Half){auto* C=NewObject<UBoxComponent>(Me);C->InitBoxExtent(Half);Solid(C);};
    Brick(FVector(27,27,10));Ball(20);Brick(FVector(29,29,2.4));Ball(9);Brick(FVector(9,14,9));
    if(!FApp::CanEverRender()||GetNetMode()==NM_DedicatedServer)return;
    auto Hung=[&](const TCHAR* Part){auto* C=Crew::Hang(this,Forged::Piece(TEXT("Kettle"),Part));C->SetAbsolute(true,true,true);return C;};
    Cage=Hung(TEXT("Cage"));Pan=Hung(TEXT("Pot"));Whole=Hung(TEXT("Hide"));Rag=Hung(TEXT("Rag"));Rag->SetVisibility(false);for(auto& S:Stick)S=Hung(TEXT("Beater"));
    Ink=Forged::Skin(Pan);
    auto Glim=[&](float Far,uint32 Colour){
        auto* L=NewObject<UPointLightComponent>(Me);L->SetupAttachment(this);L->SetAbsolute(true,true,true);L->SetCastShadows(false);
        L->SetAttenuationRadius(Far);L->SetLightColor(DW::C(Colour));L->SetIntensity(0);L->RegisterComponent();return L;
    };
    Coal=Glim(330,0xFF5A1E);Bulb=Glim(420,0xFF4A24);
    UE_LOG(LogTemp,Display,TEXT("KETTLE cage=%d pot=%d hide=%d beaters=%d"),int32(Cage->GetStaticMesh()!=nullptr),int32(Pan->GetStaticMesh()!=nullptr),int32(Whole->GetStaticMesh()!=nullptr),int32(Stick[0]->GetStaticMesh()!=nullptr));
}
UKettleRig::EPlace UKettleRig::Struck(const UPrimitiveComponent* Part) const{
    const int32 n=Hits.IndexOfByPredicate([Part](const TObjectPtr<UPrimitiveComponent>& C){return C.Get()==Part;});
    static constexpr EPlace Where[]={Copper,Copper,Skin_,Fire,Works_};
    return n<0?Nowhere:Where[n];
}
// Back along the way of the round to where it came through the cage: was there the tyre, or one of the two side hoops?
bool UKettleRig::Barred(const FVector& At,const FVector& Ray) const{
    const FTransform Own(FRotator(0,GetOwner()->GetActorRotation().Yaw,0),GetOwner()->GetActorLocation());
    const FVector P=Own.InverseTransformPosition(At),V=Own.InverseTransformVectorNoScale(-Ray).GetSafeNormal();
    const double B=P|V,C=P.SizeSquared()-52.*52.,Disc=B*B-C;if(Disc<=0)return false;
    const double Side=FMath::Abs((P+V*(-B+FMath::Sqrt(Disc))).Y);
    return Side<3.3||FMath::Abs(Side-27)<2.3;
}
void UKettleRig::Walk(float Dt){
    auto* Me=CastChecked<AKettle>(GetOwner());if(Dt<=0)return;
    const FVector P=Me->GetActorLocation(),F=Me->GetActorForwardVector().GetSafeNormal2D();const bool Alive=Me->Hull>0;
    if(!Standing){Standing=true;Was=P;Beat=FMath::Frac(P.X*.013)*.6f;}
    if(Seen!=Me->Tale){Seen=Me->Tale;if(!Me->HasAuthority())Me->Clock=0;if(Me->Act==AKettle::Warns)Beat=0;}
    Clock+=Dt;
    const double Gone=FMath::Clamp((P-Was)|F,-60.,60.),Now=Gone/Dt,Push=FMath::Clamp((Now-Speed)/Dt,-6000.,6000.);Was=P;
    Speed=FMath::Lerp(Speed,Now,1-FMath::Exp(-Dt*22.));Rolled=FMath::Fmod(Rolled+FMath::RadiansToDegrees(Gone/Tyre),360.);
    // The pot is a pendulum. It stays behind when the cage starts and swings on when it stops. After the blow it goes right over.
    const bool Down=Me->Act==AKettle::Swung||!Alive,Back=Me->Act==AKettle::Rights;
    const double Aim=Down?(Alive?118:152):Me->Act==AKettle::Warns?-9*FMath::Min(1.f,Me->Clock*2):0;
    for(double Left=FMath::Min(Dt,.1f);Left>1e-5;Left-=.01){
        const double T=FMath::Min(Left,.01);
        TiltRate+=((Aim-Tilt)*(Down?62.:Back?34.:19.6)-TiltRate*(Down?7.:Back?4.2:2.6)-(Down?0.:Push*.34))*T;
        TiltRate=FMath::Clamp(TiltRate,-620.,620.);Tilt+=TiltRate*T;
        // Out of fire it leans over onto the tyre and one of the side hoops, and stays there.
        LeanRate+=(((Alive?0:22.6)-Lean)*(Alive?40.:16.)-LeanRate*(Alive?9.:3.4))*T;Lean+=LeanRate*T;if(!Alive&&Lean>22.6){Lean=22.6;LeanRate*=-.35;}
    }
    if(!Down)Tilt=FMath::Clamp(Tilt,-46.,64.);
    Hit=FMath::Max(0.f,Hit-Dt*3.2f);
    // The beaters. Calm they tap the time, one after the other. Then faster and faster, and all the way it comes. Before the blow both of them go up.
    const float C=Me->Clock;Beat+=Dt;double Up[2]={7,7};
    auto Tap=[&](float Every,double High){
        if(Beat>=Every){Beat=FMath::Fmod(Beat,Every);Beats++;if(Me->Act==AKettle::Rolls&&Alive)Ear::Kettle(Me,64,Drum(),float(High));}
        for(int32 i=0;i<2;i++)if((Beats&1)==i){const double K=Beat/Every;Up[i]=High*FMath::Sin(PI*FMath::Clamp(K,0.,1.))+1;}else Up[i]=High*.35;
    };
    if(!Alive||Me->Act==AKettle::Swung)Up[0]=Up[1]=4+3*FMath::Sin(Clock*5)*FMath::Exp(-C*1.5f);
    else if(Me->Act==AKettle::Warns)Tap(FMath::Lerp(.21f,.058f,FMath::Min(1.f,C/AKettle::Warning)),FMath::Lerp(13.,34.,double(FMath::Min(1.f,C/AKettle::Warning))));
    else if(Me->Act==AKettle::Comes)Tap(.056f,31);
    else if(Me->Act==AKettle::Lifts)Up[0]=Up[1]=FMath::Lerp(18.,62.,FMath::SmoothStep(0.,.75,double(C/AKettle::Lifting)));
    else if(Me->Act==AKettle::Rolls)Tap(Me->Seek>0||Me->Chasing?.42f:.78f,16);
    for(int32 i=0;i<2;i++)Raise[i]=Hit>.5f?0:FMath::Lerp(Raise[i],Up[i],1-FMath::Exp(-Dt*(Me->Act==AKettle::Lifts?16.:46.)));
    // Where everything is. The server needs it too: a round has to find the fire.
    Shove=Hit>0?1.6*Hit*FMath::Sin(Clock*71):0;
    const FQuat Yaw=FRotator(0,Me->GetActorRotation().Yaw,0).Quaternion(),Over(FVector(1,0,0),FMath::DegreesToRadians(Lean));
    Low=Lean/22.6*3.4;const FVector Mid=P-FVector(0,0,2+Low)+Yaw.RotateVector(FVector(Shove,0,0));
    Pot=FTransform(Yaw*Over*FQuat(FVector(0,1,0),FMath::DegreesToRadians(-Tilt)),Mid);
    auto Set=[&](int32 n,const FVector& At){Hits[n]->SetWorldLocationAndRotation(Pot.TransformPosition(At),Pot.GetRotation());};
    Set(0,{0,0,1});Set(1,{0,0,-2});Set(2,{0,0,13.4});Set(3,{0,0,-23});Set(4,{-37.2,0,-7.5});
    if(!Cage)return;
    Cage->SetWorldTransform(FTransform(Yaw*Over*FQuat(FVector(0,1,0),FMath::DegreesToRadians(Rolled)),Mid));
    const float Warm=!Alive?FMath::Max(0.f,1-C*.4f):Me->Act==AKettle::Swung?1.7f:Me->Act==AKettle::Warns||Me->Act==AKettle::Comes?1.5f:.8f;
    Lit=FMath::Lerp(Lit,Warm*(.9f+.1f*FMath::Sin(Clock*17)*FMath::Sin(Clock*5.3f)),1-FMath::Exp(-Dt*7.f));
    Glow=FMath::Lerp(Glow,!Alive?0.f:Me->Act==AKettle::Warns?(FMath::Sin(C*C*34)>0?2.4f:.5f):Me->Act==AKettle::Comes?2.6f:Me->Seek>0||Me->Chasing?1.4f:.8f,1-FMath::Exp(-Dt*24.f));
    Show();
}
void UKettleRig::Show(){
    const auto* Me=CastChecked<AKettle>(GetOwner());
    Pan->SetWorldTransform(Pot);(Me->Torn?Rag:Whole)->SetWorldTransform(Pot);
    if(Whole->IsVisible()==Me->Torn){Whole->SetVisibility(!Me->Torn);Rag->SetVisibility(Me->Torn);}
    for(int32 i=0;i<2;i++){
        const FTransform Seat(FRotator(0,i?-34.91:34.91,0),FVector(-19,i?26:-26,18.6));
        Stick[i]->SetWorldTransform(FTransform(FRotator(Raise[i],0,0))*Seat*Pot);
    }
    if(Ink){Ink->SetScalarParameterValue(TEXT("Power"),.35f+.75f*Lit);Ink->SetScalarParameterValue(TEXT("Heat"),Lit);}
    Coal->SetWorldLocation(Pot.TransformPosition(FVector(0,0,-33)));Coal->SetIntensity(5200*Lit*Site::Glow());
    Bulb->SetWorldLocation(Pot.TransformPosition(FVector(55,-20,-1)));Bulb->SetIntensity(3600*Glow*Site::Glow());
}
