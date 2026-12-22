#include "Foundry.h"
#include "Crew.h"
#include "Carry.h"
#include "Carillon.h"
#include "ChoirMix.h"
#include "Components/CapsuleComponent.h"
#include "Reclaim.h"
#include "Animation/AnimSequence.h"

ABoxCache::ABoxCache(){
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
    bReplicates=true;bAlwaysRelevant=true;
}
void ABoxCache::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);DOREPLIFETIME(ABoxCache,Tier);
}
int32 ABoxCache::Price()const{if(Tier>=6)return 95;const int V[]={30,35,60,95,135,260};return V[FMath::Clamp(Tier,0,5)];}
FString ABoxCache::Label()const{
    if(Tier>=6)return FString::Printf(TEXT("Rescue %s"),Reclaim::Identity(Tier-6));
    const TCHAR* Labels[]={TEXT("Circuit"),TEXT("Copper spool"),TEXT("Signal tape"),TEXT("Ion cell"),TEXT("Prism"),TEXT("Black archive")};
    return Labels[FMath::Clamp(Tier,0,5)];
}
void ABoxCache::BeginPlay(){
    using namespace DW;
    Super::BeginPlay();
    auto* B=GetRootComponent();
    if(Tier>=6){
        Foundry::Mount(B,TEXT("Case"),{0,0,0},FRotator(0,90,0),FVector(.48));
        for(int i=-1;i<=1;i++)Bit(B,1,{0.,i*6.,27.},{3,3,26.-FMath::Abs(i)*12.},0x63FFC5,true);
        return;
    }
    Foundry::Mount(B,TEXT("Salvage"),{0,0,-3},FRotator(0,90,0),FVector(1.55));
    Bit(B,0,{0,0,45},{19,4,2},Tier==5?0xF64128:Sun,true);
}
ASentry::ASentry(){
    auto* Core=CreateDefaultSubobject<UCapsuleComponent>(TEXT("Resonator"));
    SetRootComponent(Core);Core->InitCapsuleSize(35,92);
    Core->SetCollisionProfileName(TEXT("BlockAllDynamic"));
    Core->SetCollisionResponseToChannel(ECC_Camera,ECR_Ignore);
    bReplicates=true;SetReplicateMovement(true);bAlwaysRelevant=true;SetNetUpdateFrequency(25);
    PrimaryActorTick.bCanEverTick=true;
}
void ASentry::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ASentry,Mind);
    DOREPLIFETIME(ASentry,Plume);DOREPLIFETIME(ASentry,Chasing);DOREPLIFETIME(ASentry,TargetPoint);
    DOREPLIFETIME(ASentry,Grade);DOREPLIFETIME(ASentry,Hull);DOREPLIFETIME(ASentry,Charge);DOREPLIFETIME(ASentry,Jam);
    DOREPLIFETIME(ASentry,Mode);DOREPLIFETIME(ASentry,Volley);
}
void ASentry::BeginPlay(){
    using namespace DW;
    Super::BeginPlay();Home=GetActorLocation();Phase=FMath::FRandRange(1.f,17.f);
    if(HasAuthority())Hull=Grade==3?1080:Grade==2?610:Grade==1?165:78;
    Ground();
    if(Grade>=2){
        Rig=NewObject<UCarillonRig>(this);Rig->SetupAttachment(RootComponent);Rig->RegisterComponent();
        Rig->Build(Grade==3?1.25f:.80f,Grade==3);
    }else Dress();
}
#include "HostArt.inl"
#include "Host.inl"
void ASentry::Listen(FVector At,float Radius){
    if(Hull>0&&DW::Flat(this,At)<Radius){NoisePoint=At;Heard=8;}
}
void ASentry::Strike(ARunner* Source,float HowMuch){
    if(!HasAuthority()||Hull<=0)return;
    Listen(Source->GetActorLocation(),25000);Hull=FMath::Max(0.f,Hull-HowMuch);
    if(Hull>0)Drift*=.63;
    if(Grade==3&&Hull>0&&Hull<=540&&!Rage){
        Rage=true;Spark(GetActorLocation(),Source->GetActorLocation(),3);
        Source->Message(TEXT("Bellmother    /    Second call"),-1);
        Wait=FMath::Max(.31f,Wait*.45f);
        for(TActorIterator<ASentry> It(GetWorld());It;++It)if(*It!=this)It->Listen(Source->GetActorLocation(),4300);
    }
    if(Hull<=0){
        for(TActorIterator<ADistrict> It(GetWorld());It;++It){It->GreenSignal(GetActorLocation(),Grade==3);break;}
        Source->Kills++;
        Source->Boss|=Grade==3||(Grade==2&&Source->ContractId!=6);
        Source->Message(FString::Printf(TEXT("Green flare   /   Recover %s"),Reclaim::Identity(Mind)),-1);
        Charge=Plume=Jam=0;Volley=0;Wave=-1;Chasing=false;Drift=FVector::ZeroVector;
        SetActorEnableCollision(false);ForceNetUpdate();SetLifeSpan(Rig?34.f:3.2f);
        FVector P=GetActorLocation();
        if(Rig){
            // The jar rolls clear of the wreck, toward whoever brought it down.
            const FVector Clear=(Source->GetActorLocation()-P).GetSafeNormal2D()*(Grade==3?330.:235.);
            FHitResult Wall;
            P+=GetWorld()->LineTraceSingleByChannel(Wall,P,P+Clear,ECC_Visibility,FCollisionQueryParams(NAME_None,false,this))?Clear*FMath::Max(0.,Wall.Time-.2):Clear;
        }
        P.Z=6;
        if(Grade==3)Source->Value+=175;
        // Broadcast and open the capsule together, even on a dedicated server.
        FTimerHandle Signal;
        GetWorldTimerManager().SetTimer(Signal,FTimerDelegate::CreateWeakLambda(this,[this,P](){
            for(TActorIterator<ASentry> It(GetWorld());It;++It)if(*It!=this)It->Listen(P,3950);
            auto* Drop=GetWorld()->SpawnActorDeferred<ABoxCache>(ABoxCache::StaticClass(),FTransform(P));
            if(Drop){Drop->Tier=6+Mind;Drop->FinishSpawning(FTransform(P));}
            UE_LOG(LogTemp,Display,TEXT("RECLAIM flare opened mind=%d"),Mind);
        }),1.27f,false);
    }
}
void ASentry::Spark_Implementation(FVector From,FVector End,int32 Type){
    if(GetNetMode()==NM_DedicatedServer)return;
    const bool Queen=Grade==3;
    if(Type==5){
        // The ground toll: a ring of street dust that leaves at the speed of the blow.
        if(Rig)Rig->Toll(17);
        for(TActorIterator<ADistrict> It(GetWorld());It;++It){
            FVector Low=From;Low.Z-=Stand()-22;
            It->Emit(Low,End,8,0);It->LightAt(From,DW::C(0xFF8A3A),Queen?420000.f:230000.f,Queen?1500.f:1050.f,.22f);break;
        }
        ChoirMix::FieldCue(this,From,194,Queen?5600:4200,Queen?.86f:.64f);ChoirMix::FieldCue(this,From,175+StepCount++%4,Queen?4800:3600,.8f);
        if(auto* PC=Cast<ARelayPilot>(UGameplayStatics::GetPlayerController(this,0)))if(auto* R=Cast<ARunner>(PC->GetPawn()))
            R->Feel.Quake=FMath::Max(R->Feel.Quake,float(1.6*FMath::Clamp(1-FVector::Dist(R->GetActorLocation(),From)/2600.,0.,1.)));
        return;
    }
    if(Type==0){RecoilTime=.153f;if(Rig){Rig->Toll(StepCount++%2?-13:13);ChoirMix::FieldCue(this,From,195,4200,.42f);}}
    if(Type==2&&Queen&&ChoirMix::FieldCue(this,From,196,2920,.556f))return;
    if(Type==3&&ChoirMix::FieldCue(this,From,Queen?194:195,Queen?4750:2360,Queen?.565f:.36f))return;
    if(Type==4&&Queen&&ChoirMix::FieldCue(this,From,197,3600,.58f))return;
    if(Type==2&&!Queen&&ChoirMix::FieldCue(this,From,440+(Grade+int(2.3*GetWorld()->GetTimeSeconds()))%4,3200,.201f))return;
    if(Type==2)DW::At(this,Grade==1||Queen?TEXT("Ignition"):TEXT("Alert"),From,1.06f,Queen?.79f:1.05f);
    else if(Type==3)DW::At(this,Queen?TEXT("Bellmother"):TEXT("Scent"),From,Queen?2.12f:1.15f,Queen?.89f:Grade==2?.71f:1.0f);
    else if(Type==4)DW::At(this,TEXT("Burn"),From,Queen?2.24f:1.62f,Queen?.84f:1.03f);
    else{
        for(TActorIterator<ADistrict> It(GetWorld());It;++It){It->Emit(From,End,2,0);It->LightAt(End,DW::C(0xFF6428),90000,349,.085f);break;}
        if(!ChoirMix::FieldCue(this,From,447,3390,.45f))DW::At(this,TEXT("Arc"),From,.55f);
    }
}
FVector ASentry::SweepPoint() const{
    if(Plume<=0)return TargetPoint;
    const float Width=Grade==3?317.f:110.f,Span=Grade==3?1.42f:1.04f;
    const FVector Axis=(TargetPoint-GetActorLocation()).GetSafeNormal2D(),Across(-Axis.Y,Axis.X,0);
    return TargetPoint+Across*Width*(2.*FMath::Clamp(1.f-Plume/Span,0.f,1.f)-1.);
}
FVector ASentry::Heart() const{return Rig?Rig->Core():GetActorLocation()+FVector(0,0,30*Height());}
float ASentry::Weak(const FHitResult& Hit,const FVector& Ray) const{
    if(Rig)return Rig->Weak(Hit.GetComponent(),Hit.ImpactPoint,Ray);
    return Hit.ImpactPoint.Z>GetActorLocation().Z+57.*Height()?1.75f:1.f;
}
void ASentry::Bolt(int32 Points){
    // Once the warning freezes, sidestepping or finding cover really avoids the hit.
    FHitResult Contact;
    const FVector Tip=Socket();
    const FVector End=Tip+(TargetPoint-Tip).GetSafeNormal()*FMath::Min(5200.,FVector::Distance(Tip,TargetPoint)+360);
    const bool Block=GetWorld()->SweepSingleByChannel(Contact,Tip,End,FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(12),FCollisionQueryParams(NAME_None,false,this));
    Spark(Tip,Block?Contact.ImpactPoint:End,0);
    if(ARunner* R=Cast<ARunner>(Contact.GetActor()))if(!R->Dodging())R->TakeHit(Points,nullptr);
}
// The toll travels along the street. Being off the ground, in a roll or behind something solid lets it pass.
void ASentry::Waves(float D){
    if(Wave<0)return;
    Wave+=D;
    const double Front=170+1250*Wave;
    for(TActorIterator<ARunner> I(GetWorld());I;++I){
        if(!I->Active||I->Fading>0||Rung.Contains(*I))continue;
        const double Far=FVector::Dist2D(I->GetActorLocation(),WaveAt);
        if(Far>Front)continue;
        Rung.Add(*I);
        const bool Over=I->GetCharacterMovement()->IsFalling()||I->Dodging()||I->ReelTime>0;
        FHitResult Wall;
        const bool Cover=GetWorld()->LineTraceSingleByChannel(Wall,WaveAt,I->GetActorLocation(),ECC_Visibility,FCollisionQueryParams(NAME_None,false,this))&&Wall.GetActor()!=*I;
        if(Over||Cover)continue;
        I->TakeHit(Grade==3?31:23,nullptr);
        const FVector Away=(I->GetActorLocation()-WaveAt).GetSafeNormal2D();
        I->LaunchCharacter(Away*610+FVector(0,0,265),true,true);
    }
    if(Front>(Grade==3?1240:960))Wave=-1;
}
void ASentry::CastJet(float D)
{
    const bool Queen=Grade==3;
    FVector Centre=SweepPoint();
    const FVector Tip=Socket();
    const FVector Forward=(Centre-Tip).GetSafeNormal();
    const float Range=FMath::Min(float((Centre-Tip).Size()+175.),Queen?3230.f:1810.f);
    FCollisionQueryParams Q(NAME_None,false,this);
    for(TActorIterator<ARunner> I(GetWorld());I;++I)Q.AddIgnoredActor(*I);
    FHitResult Hit;
    const FVector Finish=GetWorld()->LineTraceSingleByChannel(Hit,Tip,Tip+Forward*Range,ECC_Visibility,Q)?Hit.ImpactPoint:Tip+Forward*Range;
    FireTick-=D;FlightBeat-=D;
    if(HasAuthority()&&FireTick<=0){
        FireTick=.145f;
        for(TActorIterator<ARunner> I(GetWorld());I;++I){
            if(!I->Active||I->Fading||I->Dodging())continue;
            const FVector Body=I->GetActorLocation();
            const FVector Near=FMath::ClosestPointOnSegment(Body,Tip,Finish);
            if(FVector::Dist(Body,Near)>(Queen?131.f:107.f))continue;
            if(GetWorld()->LineTraceTestByChannel(Near,Body,ECC_Visibility,Q))continue;
            I->TakeHit(Queen?8:5,nullptr);
        }
    }
    if(GetNetMode()!=NM_DedicatedServer&&FlightBeat<=0){
        FlightBeat=.018f;
        for(TActorIterator<ADistrict> It(GetWorld());It;++It){
            if(Queen){
                for(int i:{-1,1})It->Emit(Tip+GetActorRightVector()*i*17.,Finish,5,0);
            }else It->Emit(Tip,Finish,5,0);
            if(GlowTime<=0){
                It->LightAt(Finish,DW::C(0xFF7B17),171000,721,.205f);
                It->LightAt(Tip,DW::C(0xFF9D26),141000,610,.179f);
                GlowTime=.087f;
            }
            break;
        }
    }
}
void ASentry::Tick(float D)
{
    Super::Tick(D);Phase+=D;GlowTime-=D;VoiceClock-=D;
    const bool Queen=Grade==3;
    if(Rig)Rig->Walk(D);
    if(GetNetMode()!=NM_DedicatedServer)BodyTick(D);
    if(HasAuthority())Waves(D);
    if(Hull<=0){if(GetActorEnableCollision())SetActorEnableCollision(false);return;}
    if(GetNetMode()!=NM_DedicatedServer){
        if(Chasing&&!Jam&&VoiceClock<=0){
            ChoirMix::FieldCue(this,GetActorLocation(),440+(Mind%4),Queen?3120:1720,Queen?.31f:.154f);
            VoiceClock=Queen?2.76f:FMath::FRandRange(3.4f,5.4f);
        }
        if(Charge>0&&Charge<.49f&&GlowTime<=0&&!Mode){
            for(TActorIterator<ADistrict> It(GetWorld());It;++It){
                It->Emit(GetActorLocation(),TargetPoint+FVector(0,0,17),6,0);break;
            }
            GlowTime=.079f;
        }
    }
    if(Plume>0&&!Jam)CastJet(D);
    if(HasAuthority())Pursue(D);
}

void ASentry::Pursue(float D)
{
    Wait-=D;TollWait-=D;Heard-=D;TurnHold-=D;SearchDelay-=D;
    if(Jam>0){Jam=FMath::Max(0.f,Jam-D);Charge=Plume=0;Volley=0;Wait=.42f;Drift*=FMath::Exp(-D*7.);return;}
    const bool Queen=Grade==3;
    const auto P=GetActorLocation();
    const FVector Lookout=Rig?Rig->Core():P;
    ARunner* Victim=nullptr;float Best=Queen?5400:4700;
    for(TActorIterator<ARunner> I(GetWorld());I;++I){
        if(!I->Active||I->Fading>0)continue;
        float Gap=DW::Flat(this,I->GetActorLocation());
        if(I->FastRun&&Gap<2510)Listen(I->GetActorLocation(),2510);
        const float Reach=Queen?4200.f:Heard>0?4100.f:I->bIsCrouched?1150.f:2150.f+Grade*490.f;
        if(Gap>Best||Gap>Reach)continue;
        FHitResult H;
        if(GetWorld()->LineTraceSingleByChannel(H,Lookout,I->GetActorLocation(),ECC_Visibility,FCollisionQueryParams(NAME_None,false,this))&&H.GetActor()!=*I)continue;
        Best=Gap;Victim=*I;
    }
    if(Victim){
        if(!Chasing&&SearchDelay<=0){
            Spark(P,Victim->GetActorLocation(),3);
            SearchDelay=Queen?9.f:5.f;Wait=FMath::Max(Wait,Queen?1.95f:.43f);
            if(FParse::Param(FCommandLine::Get(),TEXT("CrownTest")))UE_LOG(LogTemp,Display,TEXT("CROWN pursuit grade=%d"),Grade);
        }
        Chasing=true;NoisePoint=Victim->GetActorLocation();Heard=6.f;
    }else if(Heard<3.5f)Chasing=false;
    const bool Torch=Queen||Grade==1;
    if(Plume>0){
        Plume=FMath::Max(0.f,Plume-D);
        if(Plume==0)Wait=Rage?1.05f:1.8f;
    }else if(Volley>0){
        // Three strokes. Each one follows you a little, so standing still after the first is a mistake.
        VolleyClock-=D;
        if(VolleyClock<=0){
            VolleyClock=.235f;Volley--;
            if(Victim)TargetPoint=FMath::Lerp(TargetPoint,Victim->GetActorLocation(),.46);
            Bolt(13);ForceNetUpdate();
        }
    }else if(Rig&&Victim&&Charge<=0&&TollWait<=0&&Wait<.9f&&Best<(Queen?820:640)){
        // Too close. It lifts itself and brings the whole bell down on the street.
        Mode=1;Charge=Queen?(Rage?.86f:1.08f):.98f;
        TargetPoint=Victim->GetActorLocation();
        Spark(P,TargetPoint,2);ForceNetUpdate();
    }else if(Victim&&Charge<=0&&Wait<=0&&(!Torch||Best<(Queen?2930:1550))){
        Mode=0;
        Charge=Queen?(Rage?.94f:1.34f):Grade==1?1.09f:1.16f-Grade*.12f;
        TargetPoint=Victim->GetActorLocation();
        Spark(P,TargetPoint,2);ForceNetUpdate();
    }
    if(Charge>0){
        if(Charge>.49f){
            if(!Victim){Charge=0;Wait=.58f;}
            else TargetPoint=Victim->GetActorLocation();
        }
        if(Charge>0){
            Charge=FMath::Max(0.f,Charge-D);
            if(Charge<=0){
                if(Mode==1){
                    Wave=0;WaveAt=P;Rung.Reset();TollWait=Queen?(Rage?3.6f:5.2f):4.6f;Wait=FMath::Max(Wait,1.15f);
                    Spark(P,P,5);ForceNetUpdate();
                    if(FParse::Param(FCommandLine::Get(),TEXT("CrownTest")))UE_LOG(LogTemp,Display,TEXT("CROWN ground toll grade=%d"),Grade);
                    Mode=0;
                }else if(Torch){
                    Plume=Queen?1.42f:1.04f;
                    FireTick=0;FlightBeat=0;Spark(P,TargetPoint,4);ForceNetUpdate();
                    if(FParse::Param(FCommandLine::Get(),TEXT("CrownTest")))UE_LOG(LogTemp,Display,TEXT("CROWN fire sweep grade=%d"),Grade);
                }else if(Rig){
                    Volley=3;VolleyClock=0;Wait=FMath::FRandRange(1.9f,2.6f);ForceNetUpdate();
                }else{
                    Bolt(9+Grade*5);
                    Wait=FMath::FRandRange(1.57f,2.64f)-Grade*.34f;
                }
            }
        }
    }
    const FVector Goal=(Heard>0?NoisePoint:Home+FVector(FMath::Cos(Phase*.27)*525,FMath::Sin(Phase*.27)*548,0));
    const FVector To=(Goal-P).GetSafeNormal2D(),Side(-To.Y,To.X,0);
    FVector Wish=To*FMath::Clamp(FVector::Dist2D(Goal,P)/430.,0.,1.);
    if(Victim){
        const double Standoff=Queen?1230.:Grade==1?680.:Grade==2?880.:335.;
        Wish=To*FMath::Clamp((Best-Standoff)/469.,-.75,1.)+Side*FMath::Sin(Phase*.82)*.19;
    }
    if(Plume>0||Charge>0||Volley>0)Wish*=.12;
    FVector V=Wish.GetClampedToMaxSize(1)*(Queen?259.:Victim?394.:Heard>0?306.:137.);
    V.Z=0;
    // Probe ahead, then commit to a side to avoid twitching against cover.
    SteerClock-=D;
    if(V.Size2D()>75&&SteerClock<=0){
        FHitResult Ahead;
        auto Query=FCollisionQueryParams(NAME_None,false,this);
        const FVector Aim=V.GetSafeNormal2D();
        const FVector Flank(-Aim.Y,Aim.X,0);
        auto Room=[&](const FVector& T){
            return GetWorld()->SweepSingleByChannel(Ahead,P,P+T*(Rig?360.:218.),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(Girth()*.97f),Query)?Ahead.Time:1.f;
        };
        SteerClock=.115f;
        if(Room(Aim)<.87f){
            if(TurnHold<=0){
                const float L=Room((Aim-Flank*1.45).GetSafeNormal()),R=Room((Aim+Flank*1.45).GetSafeNormal());
                if(FMath::Abs(L-R)>.02f)Turn=R>L?1.f:-1.f;
                TurnHold=.82f;
            }
            LockLife=.285f;AimArc=Flank*Turn;
        }
    }
    LockLife-=D;
    if(LockLife>0&&V.Size2D()>75)V=(AimArc+V.GetSafeNormal2D()*.35).GetSafeNormal2D()*V.Size2D();
    Drift=FMath::Lerp(Drift,V,1.-FMath::Exp(-D*(Queen?3.2:6.6)));
    FHitResult Block;
    AddActorWorldOffset(Drift*D,true,&Block);
    if(Block.bBlockingHit){
        const FVector Normal=Block.Normal;
        FVector Glide=FVector::VectorPlaneProject(Drift,Normal);
        if(Glide.Size2D()<91)Glide=FVector::CrossProduct(Normal,FVector::UpVector).GetSafeNormal()*Turn*217.;
        Glide.Z=0;Drift=Glide;
        AddActorWorldOffset(Glide*D*(1.-Block.Time),true,&Block);
        if(Block.bBlockingHit&&TurnHold<=0){Turn*=-1;TurnHold=.66f;}
    }
    FVector Front=Plume>0||Charge>0||Volley>0?TargetPoint-P:Goal-P;
    auto Pose=Front.Rotation();
    Pose.Pitch=Pose.Roll=0;
    if(Front.Size2D()>21)SetActorRotation(FMath::RInterpTo(GetActorRotation(),Pose,D,Queen?3.15f:6.f));
}
