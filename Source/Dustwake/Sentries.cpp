#include "Foundry.h"
#include "Crew.h"
#include "Forged.h"
#include "Carry.h"
#include "Carillon.h"
#include "ChoirMix.h"
#include "Earshot.h"
#include "Haul.h"
#include "Site.h"
#include "CollisionQueryParams.h"
#include "Components/CapsuleComponent.h"
#include "Reclaim.h"
#include "Animation/AnimSequence.h"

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
    DOREPLIFETIME(ASentry,Mind);DOREPLIFETIME(ASentry,Crest);DOREPLIFETIME(ASentry,Hollow);
    DOREPLIFETIME(ASentry,Plume);DOREPLIFETIME(ASentry,Chasing);DOREPLIFETIME(ASentry,TargetPoint);
    DOREPLIFETIME(ASentry,Grade);DOREPLIFETIME(ASentry,Hull);DOREPLIFETIME(ASentry,Charge);DOREPLIFETIME(ASentry,Jam);
    DOREPLIFETIME(ASentry,Mode);DOREPLIFETIME(ASentry,Volley);DOREPLIFETIME(ASentry,Sure);
}
void ASentry::BeginPlay(){
    using namespace DW;
    Super::BeginPlay();Home=GetActorLocation();Phase=FMath::FRandRange(1.f,17.f);LookClock=FMath::Frac(Phase)*.1f;
    if(HasAuthority())Hull=Grade==3?1080:Grade==2?610:Grade==1?165:78;
    Ground();
    if(Grade>=4)return;                                     // they build themselves
    if(Grade>=2){
        Rig=NewObject<UCarillonRig>(this);Rig->SetupAttachment(RootComponent);Rig->RegisterComponent();
        Rig->Build(Grade==3?1.25f:.80f,Grade==3);
    }else Dress();
}
#include "HostArt.inl"
#include "Host.inl"
void ASentry::Listen(FVector At,float Radius){
    if(Hull<=0||Dummy||DW::Flat(this,At)>=Radius)return;
    if(const auto* Map=UWalkMap::Of(this))if(Map->Heard(At,GetActorLocation())>=Radius)return;
    NoisePoint=At;Heard=8;Seek=34;Looks=3;Pause=0;
}
void ASentry::Strike(ARunner* Source,float HowMuch){
    if(!HasAuthority()||Hull<=0)return;
    Listen(Source->GetActorLocation(),25000);Hunch=1;const float Had=Hull;Hull=FMath::Max(0.f,Hull-HowMuch);if(Dummy)Source->Counted(this,HowMuch);
    if(Hull>0&&!Rig){
        // Every round shoves it. A heavy one, or the one that takes the second half of it, costs it its feet and whatever it was about to do.
        const float Force=FMath::Min(HowMuch/28,3.2f);Drift=Drift*.6+(GetActorLocation()-Source->GetActorLocation()).GetSafeNormal2D()*(105*Force);
        if(HowMuch>=.42f*Whole()||(Had>.5f*Whole()&&Hull<=.5f*Whole())){Reels=Grade==1?.5f:.68f;Charge=Plume=0;Volley=0;Wait=FMath::Max(Wait,.55f);}
    }else if(Hull>0)Drift*=.63;
    if(Grade==3&&Hull>0&&Hull<=540&&!Rage){
        Rage=true;Spark(GetActorLocation(),Source->GetActorLocation(),3);
        Source->Message(TEXT("The Bellmother calls again."),-1);
        Wait=FMath::Max(.31f,Wait*.45f);
        for(TActorIterator<ASentry> It(GetWorld());It;++It)if(*It!=this)It->Listen(Source->GetActorLocation(),4300);
    }
    if(Hull<=0){
        if(!Hollow)for(TActorIterator<ADistrict> It(GetWorld());It;++It){It->GreenSignal(GetActorLocation(),Grade==3);break;}
        Source->Kills++;
        Source->Boss|=Grade==3||(Grade==2&&Source->ContractId!=6);
        if(!Hollow)Source->Message(FString::Printf(TEXT("Green light. %s is still in there."),Reclaim::Identity(Mind)),-1);
        Charge=Plume=Jam=0;Volley=0;Wave=-1;Chasing=false;Drift=FVector::ZeroVector;
        SetActorEnableCollision(false);ForceNetUpdate();SetLifeSpan(Rig?34.f:45.f);Sheds();
        if(Hollow){if(Grade==3)Source->Value+=175;return;}
        FVector P=GetActorLocation();
        if(Rig){
            // The jar rolls clear of the wreck, toward whoever brought it down.
            const FVector Clear=(Source->GetActorLocation()-P).GetSafeNormal2D()*(Grade==3?330.:235.);
            FHitResult Wall;
            P+=GetWorld()->LineTraceSingleByChannel(Wall,P,P+Clear,ECC_Visibility,FCollisionQueryParams(NAME_None,false,this))?Clear*FMath::Max(0.,Wall.Time-.2):Clear;
        }
        FHitResult Floor;
        P.Z=GetWorld()->LineTraceSingleByObjectType(Floor,P,P-FVector(0,0,900),FCollisionObjectQueryParams(ECC_WorldStatic),FCollisionQueryParams(NAME_None,false,this))?Floor.ImpactPoint.Z+6:Feet().Z+6;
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
    const bool Queen=Grade==3,Told=Ear::Spark(this,Type,From,End);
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
    if(Told&&Type!=0)return;
    if(Type==2&&Queen&&ChoirMix::FieldCue(this,From,196,2920,.556f))return;
    if(Type==3&&ChoirMix::FieldCue(this,From,Queen?194:195,Queen?4750:2360,Queen?.565f:.36f))return;
    if(Type==4&&Queen&&ChoirMix::FieldCue(this,From,197,3600,.58f))return;
    if(Type==2&&!Queen&&ChoirMix::FieldCue(this,From,440+(Grade+int(2.3*GetWorld()->GetTimeSeconds()))%4,3200,.201f))return;
    if(Type==2)DW::At(this,Grade==1||Queen?TEXT("Ignition"):TEXT("Alert"),From,1.06f,Queen?.79f:1.05f);
    else if(Type==3)DW::At(this,Queen?TEXT("Bellmother"):TEXT("Scent"),From,Queen?2.12f:1.15f,Queen?.89f:Grade==2?.71f:1.0f);
    else if(Type==4)DW::At(this,TEXT("Burn"),From,Queen?2.24f:1.62f,Queen?.84f:1.03f);
    else{
        for(TActorIterator<ADistrict> It(GetWorld());It;++It){It->Emit(From,End,2,0);It->LightAt(End,DW::C(0xFF6428),90000,349,.085f);break;}
        if(!Told&&!ChoirMix::FieldCue(this,From,447,3390,.45f))DW::At(this,TEXT("Arc"),From,.55f);
    }
}
FVector ASentry::SweepPoint() const{
    if(Plume<=0)return TargetPoint;
    const float Width=Grade==3?317.f:110.f,Span=Grade==3?1.42f:1.04f;
    const FVector Axis=(TargetPoint-GetActorLocation()).GetSafeNormal2D(),Across(-Axis.Y,Axis.X,0);
    return TargetPoint+Across*Width*(2.*FMath::Clamp(1.f-Plume/Span,0.f,1.f)-1.);
}
FVector ASentry::Heart() const{return Rig?Rig->Core():GetActorLocation()+FVector(0,0,30*Height());}
FVector ASentry::Sight() const{return Rig?Rig->Core():GetActorLocation();}
void ASentry::Topple(float Weight){if(Hull>0&&Grade<2&&Weight>95){Reels=FMath::Max(Reels,Weight>260?1.25f:.85f);Charge=Plume=0;Volley=0;}}
// It lies where it broke. Whoever has a moment and no fear of the noise takes out what still works.
void ASentry::Wreck(TArray<uint8> Parts){
    const FTransform At(FRotator(0,GetActorRotation().Yaw,0),Feet());
    if(auto* Drop=GetWorld()->SpawnActorDeferred<ABoxCache>(ABoxCache::StaticClass(),At,nullptr,nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn)){
        Drop->Kind=Haul::Wreck;Drop->Tier=3;Drop->Open=MoveTemp(Parts);Drop->Rounds=1;Drop->FinishSpawning(At);
    }
}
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
    if(ARunner* R=Cast<ARunner>(Contact.GetActor()))R->TakeHit(Points,this);                                 // no roll protects. It takes one out of the way, or it does not
}
// The toll travels along the street. Being off the ground or behind something solid lets it pass.
void ASentry::Waves(float D){
    if(Wave<0)return;
    Wave+=D;
    const double Front=170+1250*Wave;
    for(TActorIterator<ARunner> I(GetWorld());I;++I){
        if(!I->Active||I->Fading>0||Rung.Contains(*I))continue;
        const double Far=FVector::Dist2D(I->GetActorLocation(),WaveAt);
        if(Far>Front)continue;
        Rung.Add(*I);
        const bool Over=I->GetCharacterMovement()->IsFalling()||I->ReelTime>0;
        FHitResult Wall;
        const bool Cover=GetWorld()->LineTraceSingleByChannel(Wall,WaveAt,I->GetActorLocation(),ECC_Visibility,FCollisionQueryParams(NAME_None,false,this))&&Wall.GetActor()!=*I;
        if(Over||Cover)continue;
        I->TakeHit(Grade==3?31:23,this);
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
            if(!I->Active||I->Fading)continue;
            const FVector Body=I->GetActorLocation();
            const FVector Near=FMath::ClosestPointOnSegment(Body,Tip,Finish);
            if(FVector::Dist(Body,Near)>(Queen?131.f:107.f))continue;
            if(GetWorld()->LineTraceTestByChannel(Near,Body,ECC_Visibility,Q))continue;
            I->TakeHit(Queen?8:5,this);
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
    if(GetNetMode()!=NM_DedicatedServer){BodyTick(D);PinTick(D);}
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
    if(HasAuthority()){if(Dummy)Parade(D);else Pursue(D);}
}

// One at the beginning of a run, nothing any more after two and a half minutes.
float ASentry::Drowsy() const{const auto* S=Site::Hospital?ARaidState::Of(this):nullptr;return S&&S->Running()?1-FMath::SmoothStep(60.f,150.f,S->Age()):0.f;}
// Far away it takes longer. Whoever runs, shoots or carries a lamp is recognised sooner, whoever ducks or stands behind its back much later. After a noise it is awake.
float ASentry::Takes(const ARunner* Who,float Gap) const{
    if(const auto* Mode_=GetWorld()->GetAuthGameMode<ARelayMode>();Mode_&&Mode_->Keen)return .001f;
    float T=.16f+Gap*.00062f;const double Fast=Who->GetVelocity().Size2D();
    if(Fast>430)T*=.5f;else if(Fast<60)T*=1.3f;
    if(Who->RecentShot>0)T*=.3f;
    if(Who->bIsCrouched)T*=1.8f;
    if(Who->LampOn)T*=.7f;
    if(Gap>280&&(GetActorForwardVector()|(Who->GetActorLocation()-GetActorLocation()).GetSafeNormal2D())<-.15)T*=2.4f;
    if(Seek>0||Heard>0)T*=.36f;
    // The building wakes slowly. What the computer's couriers do meanwhile hardly disturbs it.
    T*=1+.8f*Drowsy()*(Who->Somebody()?1:3);
    return FMath::Max(.12f,Grade>=2?T*.8f:T);
}
ARunner* ASentry::LookOut(float D,float& Best,ARunner*& Doubtful)
{
    const bool Queen=Grade==3;
    const auto P=GetActorLocation();
    const FVector Lookout=Sight();
    ARunner* Victim=nullptr;Best=Queen?5400:4700;Doubtful=nullptr;
    // Ten looks around in a second are enough for anybody. In between it keeps its eyes on whom it saw last.
    LookClock-=D;const bool Look_=LookClock<=0;const float Slow_=Look_?Drowsy():0;
    if(Look_)LookClock=FMath::Max(0.f,LookClock+.1f);
    else if(auto* R=Eyed.Get();R&&R->Active&&R->Fading<=0){Victim=R;Best=FVector::Dist(P,R->GetActorLocation());}
    if(Look_)for(TActorIterator<ARunner> I(GetWorld());I;++I){
        if(!I->Active||I->Fading>0||(!Stage&&I->Alias)||I->Bound())continue;
        float Gap=FVector::Dist(P,I->GetActorLocation());
        const float Keen=Grade>=5?0.f:float(Grade);
        float Reach=Queen?4200.f:Heard>0?3000.f+Keen*300.f:I->bIsCrouched?1150.f:2150.f+Keen*490.f;
        // A lamp is seen from far away. Without one a dark room hides whoever stands in it.
        if(I->LampOn)Reach=FMath::Max(Reach*1.34f,I->bIsCrouched?2150.f:0.f);
        else if(const auto* In=Site::Hospital&&Heard<=0?Site::RoomAt(I->GetActorLocation()):nullptr;In&&In->Dark)Reach*=.58f;
        if(!Queen&&Heard<=0)Reach*=1-.25f*Slow_;
        if(Gap>Best||Gap>Reach)continue;
        FHitResult H;
        if(GetWorld()->LineTraceSingleByChannel(H,Lookout,I->GetActorLocation(),ECC_Visibility,FCollisionQueryParams(NAME_None,false,this))&&H.GetActor()!=*I)continue;
        Best=Gap;Victim=*I;
    }
    if(Look_)Eyed=Victim;
    if(Victim&&!Chasing&&Hunch<1){
        Hunch=FMath::Min(1.f,Hunch+D/Takes(Victim,Best));Glimpse=Victim->GetActorLocation();
        if(!Wondered&&Hunch>.22f&&Hunch<.8f){Wondered=true;Spark(P,Glimpse,6);}
        if(Hunch<1){if(Hunch>.22f)Doubtful=Victim;Victim=nullptr;}
    }else if(!Victim){
        // Gone again. If it was half sure it walks over and looks.
        if(Hunch>.5f&&Hunch<1&&Seek<=0&&!Chasing){NoisePoint=Glimpse;Seek=17;Looks=2+(Hunch>.75f);Pause=.8f;HasMark=false;}
        Hunch=FMath::Max(0.f,(Chasing?FMath::Min(Hunch,.9f):Hunch)-D*.2f);if(Hunch<=0)Wondered=false;
    }
    if(const uint8 Now=uint8(FMath::CeilToInt32(Hunch*20)*10);Now!=Sure)Sure=Now;
    if(Victim){
        if(!Chasing&&SearchDelay<=0){
            Spark(P,Victim->GetActorLocation(),3);
            SearchDelay=Queen?9.f:5.f;Wait=FMath::Max(Wait,Queen?1.95f:.43f);
            if(FParse::Param(FCommandLine::Get(),TEXT("CrownTest")))UE_LOG(LogTemp,Display,TEXT("CROWN pursuit grade=%d"),Grade);
        }
        Chasing=true;NoisePoint=Victim->GetActorLocation();Heard=6.f;Seek=34;Looks=3;Pause=0;
    }else if(Heard<3.5f)Chasing=false;
    return Victim;
}
void ASentry::Pursue(float D)
{
    Wait-=D;TollWait-=D;Heard-=D;SearchDelay-=D;
    if(Jam>0){Jam=FMath::Max(0.f,Jam-D);Charge=Plume=0;Volley=0;Wait=.42f;Drift*=FMath::Exp(-D*7.);return;}
    if(Reels>0){
        Reels-=D;Charge=Plume=0;Drift*=FMath::Exp(-D*5.);
        if(Drift.SizeSquared2D()>4)SetActorLocation(TakeStep(GetWorld(),this,Feet(),Drift*D,Girth(),Stand()*2)+FVector(0,0,Stand()+2));
        return;
    }
    const bool Queen=Grade==3;const auto P=GetActorLocation();
    float Best=0;ARunner* Doubtful=nullptr;ARunner* Victim=LookOut(D,Best,Doubtful);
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
    Move(D,Victim,Best,Doubtful);
}
void ASentry::Move(float D,ARunner* Victim,float Gap,const ARunner* Doubtful)
{
    const bool Queen=Grade==3,Busy=Plume>0||Charge>0||Volley>0;
    const FVector Here=Feet();
    const auto* Map=UWalkMap::Of(this);
    Seek-=D;Pause-=D;
    FVector V=FVector::ZeroVector,Look=GetActorForwardVector();
    if(Map&&Map->Ready()){
        const double Wide=Grade>=2?Girth():34.;   // a host fits wherever a person does
        if(!Knows){
            // The place has been measured: stand on it properly and call this home.
            Knows=true;const int32 n=Map->At(Here+FVector(0,0,24),Wide);
            if(n>=0&&FVector::Dist2D(Map->Spot(n),Here)<400)Home=Map->Spot(n);
            if(!Beat.IsZero())Home=Beat;
            Dice.Initialize(GetUniqueID()*7919+Mind);Mark=Home;HasMark=false;Pause=Dice.FRandRange(0.f,3.f);
        }
        const FVector Prey=Victim?Victim->GetActorLocation()-FVector(0,0,90):FVector::ZeroVector;
        if(Victim){
            HasMark=false;
            const double Standoff=Queen?1230.:Grade==1?680.:Grade==2?880.:335.,Speed=Queen?259.:394.;
            const FVector To=(Prey-Here).GetSafeNormal2D(),Side(-To.Y,To.X,0);
            const double Push=FMath::Clamp((Gap-Standoff)/469.,-.75,1.);
            // Close enough it circles and gives ground, but never through a wall and never off an edge.
            V=Push>0?Trail.Steer(*Map,Here,Prey,Wide,D)*Push:To*Push;
            const FVector Drifting=Side*FMath::Sin(Phase*.82)*.19;
            if(Map->Straight(Here,Here+(V+Drifting).GetSafeNormal2D()*(Wide+60),Wide))V+=Drifting;
            else if(Push<=0)V=FVector::ZeroVector;
            V=V.GetClampedToMaxSize(1)*Speed;Look=Prey-Here;
        }else{
            // Follow the noise, look around where it came from, then go home and wander.
            const bool Alert=Seek>0;
            if(Alert&&Looks==3){const int32 n=Map->At(NoisePoint,Wide);Mark=n>=0?Map->Spot(n):NoisePoint-FVector(0,0,90);HasMark=true;}
            if(!HasMark&&Pause<=0){
                if(Alert&&Looks>0)HasMark=Map->Stroll(NoisePoint,760,Wide,Dice,Mark);
                else HasMark=Map->Stroll(Home,Grade>=2?1500:820,Wide,Dice,Mark);
                if(!HasMark)Pause=1.5f;
            }
            if(HasMark){
                const FVector Way=Trail.Steer(*Map,Here,Mark,Wide,D);
                V=Way*(Queen?Alert?259.:137.:Alert?306.:137.);
                if(!Way.IsNearlyZero())Look=Way;
                const bool There=FVector::Dist2D(Here,Mark)<(Alert&&Looks==3?170:46)&&FMath::Abs(Here.Z-Mark.Z)<150;
                if(There||Trail.Lost){
                    HasMark=false;Trail.Forget();V=FVector::ZeroVector;
                    if(Alert){Looks--;Pause=Dice.FRandRange(.8f,1.7f);if(Looks<=0)Seek=0;}
                    else Pause=Dice.FRandRange(2.f,6.5f);
                }
            }
            // Standing still it lets its head go round.
            if(V.IsNearlyZero())Look=FRotator(0,GetActorRotation().Yaw+FMath::Sin(Phase*.61)*(Alert?70:24),0).Vector();
            // Is there somebody? It stands and stares.
            if(Doubtful){Look=Doubtful->GetActorLocation()-FVector(0,0,90)-Here;V*=Alert?.45:0;}
        }
        if(Busy)V*=.12;
        if(Lame())V*=.62;
        // Nobody stands inside anybody.
        FVector Room=FVector::ZeroVector;
        auto Apart=[&](const FVector& O,double R){
            const FVector Off=Here-O;const double L=Off.Size2D();
            if(FMath::Abs(Off.Z)>220||L>=R)return;
            Room+=(L>1?Off.GetSafeNormal2D():FVector(FMath::Cos(Phase),FMath::Sin(Phase),0))*(1-L/R);
        };
        for(TActorIterator<ASentry> I(GetWorld());I;++I)if(*I!=this&&I->Hull>0)Apart(I->Feet(),Girth()+I->Girth()+26);
        for(TActorIterator<ARunner> I(GetWorld());I;++I)if(I->Active)Apart(I->GetActorLocation()-FVector(0,0,90),Girth()+44);
        V+=Room*260;
    }
    Drift=FMath::Lerp(Drift,V,1.-FMath::Exp(-D*(Queen?3.2:6.6)));Drift.Z=0;
    if(Drift.SizeSquared2D()>4){
        FVector Next=TakeStep(GetWorld(),this,Here,Drift*D,Girth(),Stand()*2);
        if(Map&&Map->Ready()){
            // It keeps to places it can get back from.
            const int32 n=Map->At(Next+FVector(0,0,12));
            if(n>=0&&FVector::Dist2D(Map->Spot(n),Next)>58){const FVector Back=(Map->Spot(n)-Here).GetSafeNormal2D();Next=TakeStep(GetWorld(),this,Here,Back*120*D,Girth(),Stand()*2);Drift=Back*120;}
        }
        // The body eases over a step, it does not jump up it.
        FVector P=Next+FVector(0,0,Stand()+2);P.Z=FMath::Lerp(GetActorLocation().Z,P.Z,1.-FMath::Exp(-D*17.));
        SetActorLocation(P);
    }
    if(Busy)Look=TargetPoint-GetActorLocation();
    FRotator Pose=Look.Rotation();Pose.Pitch=Pose.Roll=0;
    if(Look.Size2D()>.05)SetActorRotation(FMath::RInterpTo(GetActorRotation(),Pose,D,Queen?3.15f:6.f));
}
