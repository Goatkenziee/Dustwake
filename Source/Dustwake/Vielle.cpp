#include "Vielle.h"
#include "VielleRig.h"
#include "ChoirMix.h"
#include "Earshot.h"
#include "Haul.h"
#include "Physic.h"
#include "Raid.h"
#include "Site.h"
#include "Walk.h"
#include "CollisionQueryParams.h"
#include "Components/CapsuleComponent.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"

AVielle::AVielle(){Grade=4;Hollow=true;Hull=Whole;SetNetUpdateFrequency(30);}
void AVielle::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(AVielle,Act);DOREPLIFETIME(AVielle,Tale);DOREPLIFETIME(AVielle,Holding);DOREPLIFETIME(AVielle,Unrest);
}
AVielle* AVielle::Of(const UObject* Any){
    if(const UWorld* World=Any?Any->GetWorld():nullptr)for(TActorIterator<AVielle> I(World);I;++I)return *I;
    return nullptr;
}
void AVielle::BeginPlay(){
    Super::BeginPlay();
    if(HasAuthority()){Hull=Whole;Dice.Initialize(FMath::Rand());NoisePoint=TargetPoint=GetActorLocation()+GetActorForwardVector()*600;}
    Body=NewObject<UVielleRig>(this);Body->SetupAttachment(RootComponent);Body->RegisterComponent();Body->Build();
}
void AVielle::Tick(float D){
    AActor::Tick(D);Phase+=D;Clock+=D;                                       // not ASentry's: she has nothing in common with the borrowed
    if(Body)Body->Walk(D);
    if(Hull<=0){if(GetActorEnableCollision())SetActorEnableCollision(false);return;}
    if(HasAuthority())Pursue(D);
}
float AVielle::Gloom() const{return Hull<=0?0:Act==Asleep?500+1500*Unrest:Act==Waking?4200:Act==Prowl?2900:Wound()?5200:3600;}
FVector AVielle::Heart() const{return !Body?GetActorLocation():Body->Open()?Body->HubAt():Body->Chest();}
float AVielle::Weak(const FHitResult& Hit,const FVector& Ray) const{
    const float Down=Jam>0?1.45f:Act==Asleep?1.6f:1.f;
    switch(Body?Body->Struck(Hit.GetComponent()):UVielleRig::Nowhere){
        case UVielleRig::Hub:return (Body->Open()?2.6f:.7f)*Down;
        case UVielleRig::Skull:return 1.5f*Down;
        case UVielleRig::Neck:return .9f*Down;
        case UVielleRig::Saw:return .15f;
        case UVielleRig::Leg:return .35f;
        default:return .5f*Down;
    }
}
void AVielle::Touch(const FHitResult& Hit,float Power){
    if(!Body)return;
    const auto Place=Body->Struck(Hit.GetComponent());
    if(Place==UVielleRig::Neck)Fray+=Power;
    if(Place==UVielleRig::Hub&&Body->Open())Sore+=Power;
}
// ---------------------------------------------------------------------------------------------- the server's side
void AVielle::Turn(EAct New,float For){
    if(FParse::Param(FCommandLine::Get(),TEXT("HunterLog")))UE_LOG(LogTemp,Display,TEXT("VIELLE act %d after %.1f s, next %d"),int32(Act),Clock,int32(New));
    Act=New;Tale=uint8(Tale+1)&15;Clock=0;Seconds=For;Cutting=false;Still=0;Trail.Forget();
    if(New!=Wind)Charge=0;
    if(New==Prowl){HasMark=false;Rumour=0;}
    if(New==Creep){Looks=3;HasMark=true;Pause=0;Mark=NoisePoint;}
    Chasing=New==Wind||New==Hunt||New==Shred||New==Spit;ForceNetUpdate();
}
void AVielle::Wake(const FVector& Why,bool Called){
    if(Act!=Asleep||Hull<=0||!HasAuthority())return;
    Call=Why;Unrest=1;Turn(Waking);
    auto* S=ARaidState::Of(this);
    // Whoever wakes her early brings the bells over the whole house, for everybody to hear. The ways out keep their time: nobody gets away faster for it.
    if(!Called&&S&&S->Running()&&Site::Hospital&&!S->Tolling()){S->Woken=FMath::Max(.1f,S->Age());S->ForceNetUpdate();}
    UE_LOG(LogTemp,Display,TEXT("VIELLE awake called=%d age=%.0f"),int(Called),S?S->Age():0.f);
}
void AVielle::Listen(FVector At,float Radius){
    if(Hull<=0||!HasAuthority())return;
    const auto* Map=UWalkMap::Of(this);const double L=Map&&Map->Ready()?Map->Heard(At,GetActorLocation()):FVector::Dist(At,GetActorLocation());
    if(L>=Radius)return;
    const float Much=float(1-L/Radius);
    if(Act==Asleep){
        // Two crews of the computer may shoot each other next door. She only wakes for people, or while people are about.
        bool Somebody=false;for(TActorIterator<ARunner> I(GetWorld());I&&!Somebody;++I)Somebody=I->Active&&I->Person()&&FVector::Dist(I->GetActorLocation(),At)<2600;
        if(!Somebody)return;
        // One crew sets out next door to her. In the first minutes she turns over in her sleep, and only somebody in her own room wakes her.
        const auto* S=ARaidState::Of(this);const auto* Hers=Site::RoomAt(GetActorLocation());const bool Deep=Site::Hospital&&S&&S->Running()&&S->Age()<ARaidState::Own&&Hers&&Site::RoomAt(At)!=Hers;
        Unrest=FMath::Min(Deep?.7f:9.f,Unrest+(.06f+.43f*Much)*FMath::Clamp(Radius/3600.f,.1f,1.3f)*(Deep?.2f:1.f));
        if(Unrest>=1)Wake(At,false);
        return;
    }
    if(Wound()||Act==Waking||(Shy>0&&Much<.55f))return;
    NoisePoint=At;Rumour=FMath::Max(Rumour,.30f+.8f*Much);
}
// Ten times a second: whose feet does she hear, whom does she see.
void AVielle::Sense(){
    constexpr float D=.1f;
    const auto* Map=UWalkMap::Of(this);const bool Sleeps=Act==Asleep,Hot=Wound();
    const FVector Here=GetActorLocation(),Seeing=Body?Body->Eyes():Here,View=Body?Body->Look():GetActorForwardVector();
    double Close=1e9;
    for(auto& K:Known){K.Gone+=D;if(K.Gone>.15f)K.Sure=FMath::Max(0.f,K.Sure-D*(Hot?.10f:.24f));}
    auto Meet=[&](ARunner* R)->FKnown&{for(auto& K:Known)if(K.Who.Get()==R)return K;auto& K=Known.AddDefaulted_GetRef();K.Who=R;return K;};
    for(TActorIterator<ARunner> I(GetWorld());I;++I){
        if(!I->Active||I->Fading>0||(!Stage&&I->Alias))continue;
        const FVector P=I->GetActorLocation();const double L=FVector::Dist(Here,P),Walk=Map&&Map->Ready()?Map->Heard(P,Here):L;
        if(I->Person())Close=FMath::Min(Close,Walk);
        const double V=I->GetVelocity().Size2D(),Far=I->FastRun?2300:I->bIsCrouched||V<70?0:V>300?900:560;
        if(Far>0&&Walk<Far){
            const float Much=float(1-Walk/Far)*(I->FastRun?1.5f:.8f);
            if(Sleeps)Unrest+=D*.42f*Much;
            else if(Hot||Rumour>.5f){auto& K=Meet(*I);K.At=P;K.Gone=FMath::Min(K.Gone,.3f);K.Sure=FMath::Min(1.6f,K.Sure+D*2.4f*Much);}
            else if(Shy<=0){Rumour=FMath::Min(1.4f,Rumour+D*1.1f*Much);if(Rumour>.2f)NoisePoint=P;}
        }
        double Reach=I->bIsCrouched?900:1900;
        const auto* Room=Site::Hospital?Site::RoomAt(P):nullptr;
        if(I->LampOn)Reach=FMath::Max(Reach*1.35,1600.);else if(Room&&Room->Dark)Reach*=.55;
        if(I->RecentShot>0)Reach=FMath::Max(Reach,3200.);
        const FVector To=(P+FVector(0,0,24)-Seeing).GetSafeNormal();
        if(Sleeps){
            // Do not shine into her face.
            if(!I->LampOn||L>850||(I->GetControlRotation().Vector()|-To)<.86)continue;
        }else if(L>Reach*(Hot?1.5:1.))continue;
        FHitResult Hit;
        if(GetWorld()->LineTraceSingleByChannel(Hit,Seeing,P+FVector(0,0,24),ECC_Visibility,FCollisionQueryParams(NAME_None,false,this))&&Hit.GetActor()!=*I)continue;
        if(Sleeps){Unrest+=D*.17f;continue;}
        const double Front=View|To,Clear=Hot?1:Front>.5?1:Front>-.1?.55:L<330?.6:.12;
        auto& K=Meet(*I);K.At=P;K.Gone=0;K.Sure=FMath::Min(1.6f,K.Sure+D*float(FMath::Lerp(3.6,.62,FMath::Min(1.,L/Reach))*Clear*(Hot?3:1)*(V>120?1.25:1)));
    }
    Known.RemoveAll([](const FKnown& K){return !K.Who.IsValid()||!K.Who->Active||K.Who->Fading>0||(K.Sure<=0&&K.Gone>4);});
    if(Sleeps||Act==Waking)return;
    // Nobody can be afraid for twenty minutes without a break. When she has been around for a while she goes somewhere else.
    if(Close<2400)Menace+=D/58;else Menace=FMath::Max(0.f,Menace-D/90);
    if(Menace>=1&&Act==Prowl){Menace=0;Shy=Dice.FRandRange(28.f,46.f);HasMark=false;}
}
void AVielle::Choose(){
    const FKnown* Best=nullptr;double Top=-1e9;
    for(const auto& K:Known){
        const bool Old=K.Who==Prey&&Wound();if(K.Sure<(Old?.12f:1.f))continue;
        const double Score=-FVector::Dist(K.At,GetActorLocation())-K.Gone*300+(Old?420:0);if(Score>Top){Top=Score;Best=&K;}
    }
    if(!Best){if(!Wound())Prey.Reset();PreyGone+=GetWorld()->GetDeltaSeconds();return;}
    Prey=Best->Who;PreyAt=Best->At;PreyGone=Best->Gone;
}
void AVielle::Face(const FVector& At,double Rate,float D,double Aside){
    FRotator Pose=GetActorRotation();const double Want=(At-GetActorLocation()).Rotation().Yaw+Aside;
    Pose.Yaw+=FMath::Clamp(FMath::FindDeltaAngleDegrees(double(Pose.Yaw),Want),-Rate*D,Rate*D);Pose.Pitch=Pose.Roll=0;SetActorRotation(Pose);
}
bool AVielle::Go(const FVector& To,double Speed,double Turning,float D){
    const auto* Map=UWalkMap::Of(this);const FVector Here=Feet();if(!Map||!Map->Ready())return false;
    const FVector Way=Trail.Steer(*Map,Here,To,Girth(),D);
    const bool There=(FVector::Dist2D(Here,To)<70&&FMath::Abs(Here.Z-To.Z)<150)||(Way.IsNearlyZero()&&!Trail.Lost);
    FVector V=FVector::ZeroVector;
    if(!There&&!Way.IsNearlyZero()){
        Face(GetActorLocation()+Way*100,Turning,D);
        const double Along=GetActorForwardVector()|Way;if(Along<.5)Quick=FMath::Max(0.f,Quick-D*1.7f);
        V=Way*Speed*FMath::GetMappedRangeValueClamped(FVector2D(-.2,.9),FVector2D(.16,1),Along);
    }
    Drift=FMath::Lerp(Drift,V,1-FMath::Exp(-D*(Speed>300?5.:7.)));Drift.Z=0;
    if(Drift.SizeSquared2D()>4){
        ARunner* Touched=nullptr;FVector Next=ShoveStep(GetWorld(),this,Here,Drift*D,Girth(),Stand()*2,&Touched);
        const int32 n=Map->At(Next+FVector(0,0,12));                            // she keeps to places she can get back from
        if(n>=0&&FVector::Dist2D(Map->Spot(n),Next)>58){const FVector Back=(Map->Spot(n)-Here).GetSafeNormal2D();Next=ShoveStep(GetWorld(),this,Here,Back*140*D,Girth(),Stand()*2,&Touched);Drift=Back*140;}
        // What she brushes against she has found, however quiet it is.
        if(Touched&&Shy<=0&&(Stage||!Touched->Alias)&&Touched->Fading<=0){Rumour=1.2f;NoisePoint=Touched->GetActorLocation();
            FKnown* K=Known.FindByPredicate([&](const FKnown& O){return O.Who.Get()==Touched;});if(!K){K=&Known.AddDefaulted_GetRef();K->Who=Touched;}K->At=NoisePoint;K->Sure=1.2f;K->Gone=0;}
        FVector P=Next+FVector(0,0,Stand()+2);P.Z=FMath::Lerp(GetActorLocation().Z,P.Z,1-FMath::Exp(-D*17.));SetActorLocation(P);
    }
    if(!There){if(FVector::Dist2D(Feet(),Here)<Speed*D*.2)Still+=D;else Still=FMath::Max(0.f,Still-D*2);}
    return There;
}
void AVielle::Roam(){
    const auto* Map=UWalkMap::Of(this);const FVector Here=Feet();if(!Map||!Map->Ready())return;
    const ARunner* Next=nullptr;double Best=1e9;
    for(TActorIterator<ARunner> I(GetWorld());I;++I)if(I->Active&&I->Fading<=0&&I->Person()){const double L=Map->Far(Here,I->GetActorLocation()-FVector(0,0,90));if(L<Best){Best=L;Next=*I;}}
    HasMark=false;
    if(!Next){HasMark=Map->Stroll(Here,2200,Girth(),Dice,Mark);return;}
    // Calm she goes to the next room, not into their arms. Shy she goes away, and they hear the tune getting quieter.
    const FVector Them=Next->GetActorLocation()-FVector(0,0,90);double Top=-1e9;
    for(int32 i=0;i<10;i++){
        FVector P;if(!Map->Stroll(Shy>0?Here:Them,Shy>0?4600:2600,Girth(),Dice,P))continue;
        const double Off=Map->Far(P,Them),Walk=Map->Far(Here,P),Score=Shy>0?FMath::Min(Off,6500.)-Walk*.15:-FMath::Abs(Off-1150)-Walk*.12-(FVector::Dist(P,Here)<500?700:0);
        if(Score>Top){Top=Score;Mark=P;HasMark=true;}
    }
}
void AVielle::Pursue(float D){
    if((Think-=D)<=0){Think+=.1f;if(Think<0)Think=.1f;Sense();}
    if(!Settled)if(const auto* Map=UWalkMap::Of(this);Map&&Map->Ready()){
        // The place has been measured: she lies on firm ground from now on.
        Settled=true;const int32 n=Map->At(Feet()+FVector(0,0,24),Girth());
        if(n>=0&&FVector::Dist2D(Map->Spot(n),Feet())<500&&FMath::Abs(Map->Spot(n).Z-Feet().Z)<150)SetActorLocation(Map->Spot(n)+FVector(0,0,Stand()+2));
        Home=Feet();
    }
    if(Act==Asleep){
        Unrest=FMath::Clamp(Unrest-D*.03f,0.f,1.f);
        if(Unrest>=1)Wake(FVector::ZeroVector,false);
        else if(const auto* S=ARaidState::Of(this);S&&S->Tolling())Wake(FVector::ZeroVector,true);
        return;
    }
    Bitter=FMath::Max(0.f,Bitter-D);Shy=FMath::Max(0.f,Shy-D);Rumour=FMath::Max(0.f,Rumour-D*.13f);
    if(Jam>0){
        // The crank is out, or somebody cut the current: she hangs in her own legs until it catches again.
        Jam=FMath::Max(0.f,Jam-D);Charge=0;Spring=0;Drift=FVector::ZeroVector;Cutting=false;if(Act!=Broken)Turn(Broken);
        return;
    }
    if(Act==Broken){Sore=0;Rumour=1;if(!Prey.IsValid())NoisePoint=PreyAt;Turn(Listening,.9f);}
    Choose();
    ARunner* P=Prey.Get();const FVector Mine=GetActorLocation();const double L=P?FVector::Dist(PreyAt,Mine):1e9;
    const bool Sees=P&&PreyGone<.25f,Level=FMath::Abs(PreyAt.Z-Mine.Z)<115;
    for(const auto& K:Known)if(K.Sure>.3f&&!Wound()){Rumour=FMath::Max(Rumour,K.Sure*.9f);NoisePoint=K.At;}
    switch(Act){
        case Waking:
            Drift=FVector::ZeroVector;
            if(Clock>3.1f){if(Call.IsZero())Turn(Prowl);else{NoisePoint=Call;Rumour=1;Turn(Listening,1.3f);}}
            break;
        case Prowl:
            if(Rumour>(Shy>0?.75f:.28f)){Turn(Listening,Dice.FRandRange(1.6f,2.5f));break;}
            Pause-=D;TargetPoint=Mine+GetActorForwardVector()*600;
            if(!HasMark&&Pause<=0)Roam();
            if(HasMark){if(Go(Mark,(Shy>0?235:168)*Legs(),95,D)||Trail.Lost||Still>2.5f){HasMark=false;Still=0;Trail.Forget();Pause=Dice.FRandRange(0.f,1.6f);}}
            else Drift=FVector::ZeroVector;
            break;
        case Listening:
            // Nothing. Only her head goes round.
            Drift=FVector::ZeroVector;TargetPoint=P?PreyAt+FVector(0,0,20):NoisePoint;if(Clock>.35f)Face(TargetPoint,75,D);
            if(P&&Clock>.7f){if(L<370&&Level&&Sees)Turn(Shred);else Turn(Wind,1.9f);}
            else if(Clock>Seconds)Turn(Creep);
            break;
        case Creep:
            if(P){if(L<370&&Level&&Sees)Turn(Shred);else Turn(Wind,1.7f);break;}
            // Something new over there: she changes her mind, but the tune does not come back.
            if(Rumour>.55f&&FVector::Dist(NoisePoint,Mark)>420&&Looks<3){Looks=3;HasMark=true;Mark=NoisePoint;}
            else if(Rumour>.3f&&Looks==3)Mark=NoisePoint;
            TargetPoint=HasMark&&Looks==3?NoisePoint:Mine+FRotator(0,GetActorRotation().Yaw+70*FMath::Sin(Clock*.9f),0).Vector()*500+FVector(0,0,20);Pause-=D;
            if(HasMark){
                if(Go(Mark,136*Legs(),110,D)||Trail.Lost||Still>2.2f){HasMark=false;Still=0;Trail.Forget();Looks--;Pause=Dice.FRandRange(.9f,2.1f);}
            }else{
                Drift=FVector::ZeroVector;
                if(Pause<=0){const auto* Map=UWalkMap::Of(this);if(Looks<=0){Turn(Prowl);break;}HasMark=Map&&Map->Stroll(Feet(),800,Girth(),Dice,Mark);if(!HasMark)Looks--;}
            }
            break;
        case Wind:
            // She turns her side to them while she winds. The head stays where it was.
            Drift=FVector::ZeroVector;Charge=FMath::Max(.01f,Seconds-Clock);TargetPoint=PreyAt+FVector(0,0,20);Face(TargetPoint,170,D,-38);
            if(Clock>=Seconds){Charge=0;Spring=1;Sore=0;Quick=0;Turn(Hunt);}
            break;
        case Hunt:{
            Spring-=D/Lasts;TargetPoint=PreyAt+FVector(0,0,22);
            if(!P||PreyGone>3.4f){NoisePoint=PreyAt;Rumour=1;Prey.Reset();Turn(Listening,1.4f);break;}
            Quick=FMath::Min(1.f,Quick+D*.62f);
            const bool There=Go(PreyAt-FVector(0,0,90),FMath::Lerp(420.,712.,double(Quick))*Legs(),240,D);
            const double Front=GetActorForwardVector()|(PreyAt-Mine).GetSafeNormal2D();
            if(Sees&&Level&&L<250&&Front>.45)Turn(Shred);
            else if(Sees&&Bitter<=0&&L>430&&L<1250&&Front>.3&&(Trail.Lost||Still>1.f||!Level||Dice.FRand()<D*.20f))Turn(Spit);
            else if(Spring<=0)Turn(Wind,2.3f);
            else if((There||Trail.Lost)&&!Sees){NoisePoint=PreyAt;Rumour=1;Turn(Listening,1.2f);}
            break;}
        case Shred:Rip(D);break;
        case Spit:
            Drift*=FMath::Exp(-D*6.);if(P&&Clock<.44f){TargetPoint=P->GetActorLocation()+FVector(0,0,14);Face(TargetPoint,260,D);}
            if(Clock>=.62f&&!Cutting){Cutting=true;Throw();}
            if(Clock>1.05f){Bitter=Dice.FRandRange(5.f,8.f);Spring-=.1f;if(Spring>.15f)Turn(Hunt);else Turn(Wind,2.2f);}
            break;
        default:Turn(Prowl);
    }
}
// She rears up, a third of a second in which one can still roll away, and then drives the wheel into whatever is in front of her.
void AVielle::Rip(float D){
    ARunner* P=Prey.Get();
    if(P&&PreyGone<1)TargetPoint=PreyAt+FVector(0,0,20);
    // For the last blink she does not aim any more, and once she drives she can hardly turn. That is the gap.
    if(Clock<.36f){Drift=FVector::ZeroVector;if(P&&Clock<.27f)Face(TargetPoint,250,D);Blunt=0;return;}
    if(Clock<1.28f){
        if(P)Face(TargetPoint,30,D);
        const FVector F=GetActorForwardVector(),Here=Feet();Drift=F*440*Legs();
        const FVector Next=ShoveStep(GetWorld(),this,Here,Drift*D,Girth(),Stand()*2);FVector At=Next+FVector(0,0,Stand()+2);At.Z=FMath::Lerp(GetActorLocation().Z,At.Z,1-FMath::Exp(-D*17.));SetActorLocation(At);
        if((Blunt-=D)>0)return;
        Blunt=.11f;const FVector A=Here+F*24+FVector(0,0,84),B=Here+F*152+FVector(0,0,84);bool Bit=false,Fell=false;
        for(TActorIterator<ARunner> I(GetWorld());I;++I){
            if(!I->Active||I->Fading>0||I->ReelTime>0||(!Stage&&I->Alias))continue;
            const FVector C=I->GetActorLocation(),N=FMath::ClosestPointOnSegment(C,A,B);if(FVector::Dist2D(C,N)>64||FMath::Abs(C.Z-A.Z)>125)continue;
            FHitResult Wall;if(GetWorld()->LineTraceSingleByObjectType(Wall,Here+FVector(0,0,90),C,FCollisionObjectQueryParams(ECC_WorldStatic),FCollisionQueryParams(NAME_None,false,this)))continue;
            I->TakeHit(17,this);I->Jolt=FMath::Max(I->Jolt,.20f);Bit=true;Tell(Bitten,FMath::Lerp(C,N,.4)+FVector(0,0,18));
            if(I->Fading>0||!I->Active){Fell=true;I->Message(TEXT("She lets go. She has time."),-1);}
        }
        FHitResult Wall;
        if(!Bit&&GetWorld()->LineTraceSingleByObjectType(Wall,A,B,FCollisionObjectQueryParams(ECC_WorldStatic),FCollisionQueryParams(NAME_None,false,this)))Tell(Scrape,Wall.ImpactPoint);
        // Whoever is down is left to their friends. She turns to the others, or she goes away for a while.
        if(Fell){Shy=Dice.FRandRange(24.f,38.f);Menace=0;NoisePoint=B;Clock=1.28f;}
        return;
    }
    Drift*=FMath::Exp(-D*8.);
    if(Clock<1.8f)return;
    Spring-=.12f;
    if(P&&PreyGone<1.5f){if(Spring>.22f)Turn(Hunt);else Turn(Wind,2.3f);}
    else{Prey.Reset();Rumour=0;Turn(Listening,2.6f);}
}
void AVielle::Fan(FVector* Ends) const{
    const FVector Tip=Body?Body->Teeth():GetActorLocation();const FRotator Aim=(TargetPoint-Tip).Rotation();
    for(int32 i=0;i<5;i++){
        const FVector End=Tip+FRotator(Aim.Pitch+(i&1?1.7:-.5),Aim.Yaw+(i-2)*6.2,0).Vector()*1600;FHitResult Hit;
        Ends[i]=GetWorld()->SweepSingleByChannel(Hit,Tip,End,FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(7),FCollisionQueryParams(NAME_None,false,this))?FVector(Hit.ImpactPoint):End;
    }
}
void AVielle::Throw(){
    FVector Ends[5];Fan(Ends);const FVector Tip=Body?Body->Teeth():GetActorLocation();
    for(const FVector& End:Ends)for(TActorIterator<ARunner> I(GetWorld());I;++I){
        if(!I->Active||I->Fading>0||(!Stage&&I->Alias))continue;
        const FVector C=I->GetActorLocation(),N=FMath::ClosestPointOnSegment(C,Tip,End+(End-Tip).GetSafeNormal()*20);if(FVector::Dist2D(C,N)>40||FMath::Abs(C.Z-N.Z)>92)continue;
        I->TakeHit(12,this);
    }
    Tell(Teeth,TargetPoint);
}
void AVielle::Strike(ARunner* Source,float HowMuch){
    if(!HasAuthority()||Hull<=0||!Source)return;
    const FVector From=Source->GetActorLocation();
    if(Act==Asleep){Wake(From,false);}
    Hull=FMath::Max(0.f,Hull-HowMuch);
    // Pain tells her where it came from.
    if(FVector::Dist(From,GetActorLocation())<5200){
        FKnown* K=Known.FindByPredicate([&](const FKnown& O){return O.Who.Get()==Source;});if(!K){K=&Known.AddDefaulted_GetRef();K->Who=Source;}
        K->Sure=FMath::Max(K->Sure,1.05f);K->At=From;K->Gone=0;Shy=0;
    }
    while(Fray>=Holds&&Holding&63&&Hull>0){
        Fray-=Holds;int32 i=FMath::RandRange(0,5);while(!(Holding>>i&1))i=(i+1)%6;
        Holding&=~uint8(1<<i);Spring=FMath::Max(0.f,Spring-.10f);Tell(Torn,Body?Body->Eyes():GetActorLocation());ForceNetUpdate();
        Source->Message(Holding&63?FString::Printf(TEXT("A string snaps. %d to go."),6-Torn_()):FString(TEXT("She has no voice left.")),-1);
    }
    if(Sore>=Hinge&&Act==Wind&&Hull>0){
        Sore=0;Jam=3.4f;Charge=0;Spring=0;Tell(Unhinged,Heart());Source->Message(TEXT("The crank tears out of her hands."),-1);ForceNetUpdate();
    }
    if(Hull<=0)Die(Source);
}
void AVielle::Die(ARunner* Source){
    Source->Kills++;Source->Message(TEXT("The wheel stops. See what she kept."),-1);
    Charge=Jam=0;Chasing=Cutting=false;Drift=FVector::ZeroVector;SetActorEnableCollision(false);ForceNetUpdate();SetLifeSpan(75);Tell(Over,GetActorLocation());
    UE_LOG(LogTemp,Display,TEXT("VIELLE dead strings=%d"),6-Torn_());
    // It lies beside her, on the side of whoever brought her down.
    FVector P=Feet()+FVector(0,0,60);const FVector Clear=(Source->GetActorLocation()-GetActorLocation()).GetSafeNormal2D()*165;FHitResult Hit;const FCollisionQueryParams Q(NAME_None,false,this);
    P+=GetWorld()->LineTraceSingleByObjectType(Hit,P,P+Clear,FCollisionObjectQueryParams(ECC_WorldStatic),Q)?Clear*FMath::Max(0.,Hit.Time-.25):Clear;
    if(GetWorld()->LineTraceSingleByObjectType(Hit,P,P-FVector(0,0,400),FCollisionObjectQueryParams(ECC_WorldStatic),Q))P.Z=Hit.ImpactPoint.Z;
    const FTransform At(FRotator(0,GetActorRotation().Yaw+40,0),P);
    if(auto* Drop=GetWorld()->SpawnActorDeferred<ABoxCache>(ABoxCache::StaticClass(),At,nullptr,nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn)){
        Drop->Kind=Haul::Hoard;Drop->Tier=4;Drop->Open={uint8(Haul::Tooth),uint8(Haul::Tooth),uint8(Dice.FRand()<.35f?Haul::Face:Haul::Roll)};Drop->Rounds=1;Drop->Meds={uint8(Physic::Field),uint8(Physic::Cell),uint8(Physic::Spike)};Drop->FinishSpawning(At);
    }
}
// ---------------------------------------------------------------------------------------------- what everybody sees of it
void AVielle::Tell_Implementation(uint8 What,FVector At){
    if(GetNetMode()==NM_DedicatedServer||!Body)return;
    ADistrict* Town=nullptr;for(TActorIterator<ADistrict> I(GetWorld());I;++I){Town=*I;break;}
    auto Shake=[&](float Much,double Reach){
        if(auto* PC=Cast<ARelayPilot>(UGameplayStatics::GetPlayerController(this,0)))if(auto* R=Cast<ARunner>(PC->GetPawn()))if(R->Active)
            R->Feel.Quake=FMath::Max(R->Feel.Quake,Much*float(FMath::Clamp(1-FVector::Dist(R->GetActorLocation(),At)/Reach,0.,1.)));
    };
    auto Say=[&](Ear::EHunter Sound,int32 Old,float Gain){if(!Ear::Hunter(this,Sound,At))ChoirMix::FieldCue(this,At,Old,3200,Gain);};
    const FVector Ahead=GetActorForwardVector();
    switch(What){
        case Torn:Body->Flinch(1);Say(Ear::HSnap,195,.4f);if(Town)Town->Emit(At-Ahead*40,At,10,0);break;
        case Unhinged:Body->Flinch(1);Say(Ear::HJam,194,.6f);if(Town){Town->Emit(At-GetActorRightVector()*30,At,10,1);Town->LightAt(At,DW::C(0x6BF9D4),190000,700,.35f);}Shake(.5f,900);break;
        case Teeth:{
            FVector Ends[5];Fan(Ends);const FVector Tip=Body->Teeth();Say(Ear::HSpit,447,.5f);
            if(Town){for(const FVector& End:Ends)Town->Emit(Tip,End,11,0);Town->LightAt(Tip,DW::C(0xFFB46A),90000,420,.08f);}
            break;}
        case Bitten:if(Town)Town->Emit(Body->Chest(),At,10,2);Shake(1.f,420);Ear::Hunter(this,Ear::HBite,At);break;
        case Scrape:if(Town){Town->Emit(Body->Chest(),At,10,0);Town->LightAt(At,DW::C(0xFFB46A),70000,360,.09f);}Shake(.4f,600);Ear::Hunter(this,Ear::HScrape,At);break;
        case Over:Body->Flinch(1);Say(Ear::HDeath,194,.62f);if(Town)Town->Emit(At,At+FVector(0,0,40),10,1);break;
    }
}
