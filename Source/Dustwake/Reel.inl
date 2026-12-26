#include "Airwave.h"
#include "Chain.h"
#include "Flow.h"
int32 ARunner::MagSize() const { return Full(GunId()); }
int32 ARunner::PostHere() const {
    for(int i=0;i<3;i++){
        const FVector Diff=GetActorLocation()-Airwave::Tower(i);
        if(!(Stations&(1<<i))&&Diff.Size2D()<185&&Diff.Z>48&&Diff.Z<141&&GetCharacterMovement()->IsMovingOnGround())return i;
    }
    return -1;
}
// How far the body gets on its way before something is in it. Last: the last place where it was free.
bool ARunner::WireWay(const FVector& End,uint8 Kind,double Hop,FVector& Last) const {
    const FVector A=Last;const FCollisionQueryParams Q(NAME_None,false,this);const auto Shape=FCollisionShape::MakeCapsule(37.5,93);
    for(int i=1;i<=26;i++){
        const FVector Next=Claw::Path(A,End,i<=12?i*.025:.3+(i-12)*.05,Kind,Hop);      // while the winch lifts, the way bends the most
        if(GetWorld()->SweepTestByChannel(Last,Next,FQuat::Identity,ECC_Pawn,Shape,Q))return false;
        Last=Next;
    }
    return true;
}
// Is there room at the other end, and all the way there?
bool ARunner::WireFree(const FVector& End,uint8 Kind,double Hop) const {
    // Whoever crouches gets up for it, if there is room.
    const FVector A=GetActorLocation()+FVector(0,0,Kind==Claw::Wall&&bIsCrouched?94-GetCapsuleComponent()->GetScaledCapsuleHalfHeight():0.);const FCollisionQueryParams Q(NAME_None,false,this);
    const double Lifted=End.Z-A.Z,Dist=FVector::Dist(A,End);
    if(!Site::Within(End-FVector(0,0,78)))return false;
    if(Kind==Claw::Wall?Dist<240||Dist>Claw::Reach+120:Kind?Lifted>910||Lifted< -420||Dist>3300||Dist<170:Lifted<45||Lifted>210||Dist>325)return false;
    if(GetWorld()->OverlapBlockingTestByChannel(End,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(38,94),Q))return false;
    FVector Last=A;return WireWay(End,Kind,Hop,Last);
}
bool ARunner::PickPoint(bool Hook,FVector& Out,FVector* Brink) const {
    const FVector A=GetActorLocation(),Dir=GetControlRotation().Vector(),Flat=Dir.GetSafeNormal2D(),Eye=ViewOrigin();
    FCollisionQueryParams Q(NAME_None,false,this);
    FHitResult H;
    auto Trace=[&](FVector From,FVector To){
        return GetWorld()->LineTraceSingleByChannel(H,From,To,ECC_Visibility,Q)&&H.GetComponent()&&
            H.GetComponent()->GetCollisionResponseToChannel(ECC_Pawn)==ECR_Block&&!Cast<APawn>(H.GetActor());
    };
    auto Safe=[&](FVector Top,FVector Bites){
        const FVector End=Top+FVector(0,0,98);
        if(!WireFree(End,Hook?Claw::Ledge:Claw::Rest))return false;
        Out=End;if(Brink)*Brink=Bites;
        return true;
    };
    if(Hook){
        // Prefer the closest reticle angle, even if several aerials are in range.
        double Best=.958;
        int Found=-1;
        for(int i=0;i<3;i++){
            const FVector Aerial=Airwave::Tower(i)+FVector(0,0,148);
            const double Score=FVector::DotProduct((Aerial-Eye).GetSafeNormal(),Dir);
            if(Score<=Best||FVector::Dist(A,Aerial)>3300||FVector::Dist2D(A,Aerial)<205)continue;
            if(GetWorld()->LineTraceTestByChannel(Eye,Aerial,ECC_Visibility,Q))continue;
            if(Trace(Aerial,Aerial-FVector(0,0,222))&&H.ImpactNormal.Z>.68&&Safe(H.ImpactPoint,Site::Hospital?FVector(H.ImpactPoint):Airwave::Towers[i]+FVector(20,-97,154))){
                Best=Score;Found=i;
            }
        }
        if(Found>=0)return true;
    }
    const FVector From=Hook?Eye:A-FVector(0,0,51);
    if(!Trace(From,From+(Hook?Dir*3300:Flat*176)))return false;
    if(H.ImpactNormal.Z>.68)return Hook&&Safe(H.ImpactPoint,H.ImpactPoint);
    if(FMath::Abs(H.ImpactNormal.Z)>.36)return false;
    const FVector Wall=H.ImpactPoint,Edge=Wall-H.ImpactNormal.GetSafeNormal2D()*60.;
    if(!Trace(FVector(Edge.X,Edge.Y,A.Z+(Hook?830.:125.)),Edge-FVector(0,0,12)))return false;
    return H.ImpactNormal.Z>.68&&Safe(H.ImpactPoint,FVector(Wall.X,Wall.Y,H.ImpactPoint.Z));
}
void ARunner::Reel_Implementation(bool Hook){
    if(Waits())return;
    if(Hook){Throw();return;}
    ClimbOver();                                                 // without the chain: a hand on the edge, and over it
}
void ARunner::ReelTick(float D){
    if(!Active){HookReady=false;ReelBlend=0;if(ChainKind&&HasAuthority())LetGo();return;}
    ChainTick(D);
    BellTime=FMath::Max(0.f,BellTime-D);ReelCooldown=FMath::Max(0.f,ReelCooldown-D);
    // The arm goes out with the throw and stays out for as long as the chain holds something.
    if(ChainKind){ArmOut=true;ArmAim=ChainSpot(ViewOrigin());}else if(ReelTime>0)ArmOut=false;
    Cling=FMath::FInterpTo(Cling,Clings()?1.f:0.f,D,Clings()?7.f:12.f);HangClock=Clings()?HangClock+D:0;
    ReelBlend=FMath::FInterpTo(ReelBlend,Roped()&&!Towed?1.f:0.f,D,ChainKind&&!ChainHolds?26.f:13.f);
    if(Mine()&&(CheckLine-=D)<=0){
        CheckLine=.075f;
        HookReady=false;
        if(!Fading&&!Skid&&!IsRolling()&&!Heal&&Stamina>=18&&!Roped()&&ReelCooldown<=0){FVector Place;AActor* Prey=nullptr;HookKind=FindHold(HookSpot,Prey,Place,false,&HookThing);HookReady=HookKind!=Claw::Rest;}
    }
    // The server may have let go of it first: then its owner falls from here on too.
    if(ReelTime<=0&&!Clings()&&!HasAuthority()&&Mine()&&!Towed&&GetCharacterMovement()->MovementMode==MOVE_Flying)GetCharacterMovement()->SetMovementMode(MOVE_Falling);
    if(Clings()&&(HasAuthority()||Mine())){
        auto* Still=GetCharacterMovement();Still->StopMovementImmediately();if(Still->MovementMode!=MOVE_Flying)Still->SetMovementMode(MOVE_Flying);
        SetActorLocation(ReelGoal,false);return;
    }
    if(ReelTime<=0||ReelSpan<=0||(!HasAuthority()&&!Mine()))return;
    if(Towed){Drag(D);return;}
    auto* Move=GetCharacterMovement();
    Move->StopMovementImmediately();
    FHitResult Block;
    float Remaining=D;
    if(Fading)ReelTime=0;if(ReelTime>=ReelSpan-.001f)Nudge=FVector::ZeroVector;
    while(Remaining>0&&ReelTime>0){
        const float StepTime=FMath::Min(.016f,Remaining);
        Remaining-=StepTime;ReelTime=FMath::Max(0.f,ReelTime-StepTime);
        const FVector Was=GetActorLocation();
        // The way over an edge has been measured before the first step. The legs fold on it, which a capsule cannot.
        if(!CableOut)SetActorLocation(Flow::Path(ReelOrigin,ReelGoal,1.-ReelTime/ReelSpan,Climb,ClimbRise,ClimbPace),false);
        else{
            const FVector There=Claw::Path(ReelOrigin,ReelGoal,1.-ReelTime/ReelSpan,ChainKind,ReelHop),Heading=(There+Nudge-Was).GetSafeNormal();SetActorLocation(There+Nudge,true,&Block);
            // Whoever only brushes against something is pushed aside by a finger's width and goes on. Head on it still ends the ride.
            for(int32 k=0;k<8&&Block.bBlockingHit&&!Block.bStartPenetrating&&Nudge.SizeSquared()<200&&FVector::DotProduct(Block.ImpactNormal,Heading)>-.35;k++){
                const FVector Off=FVector(Block.ImpactNormal)*1.4,Beside=GetActorLocation()+Off;const auto* Round=GetCapsuleComponent();
                if(GetWorld()->OverlapBlockingTestByChannel(Beside,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(Round->GetScaledCapsuleRadius(),Round->GetScaledCapsuleHalfHeight()),FCollisionQueryParams(NAME_None,false,this)))break;
                Nudge+=Off;SetActorLocation(Beside);SetActorLocation(There+Nudge,true,&Block);
            }
        }
        if(Block.bBlockingHit){ReelTime=0;Fling=FVector::ZeroVector;break;}
        Fling=(GetActorLocation()-Was)/StepTime;
    }
    if(!ReelTime){
        // Whoever keeps the button down hangs there, on the wall, under the ceiling, or in front of whatever stood in the way.
        if(CableOut&&ChainKind==Claw::Wall&&Grips&&!Fading&&Stamina>0&&Dangles()){
            ReelGoal=GetActorLocation();Move->StopMovementImmediately();Move->SetMovementMode(MOVE_Flying);Feel.ReelRate+=46;ForceNetUpdate();
            UE_LOG(LogTemp,Display,TEXT("WIRE hangs at=%s"),*ReelGoal.ToCompactString());return;
        }
        // Off the wall the way one came, with a little hop. On top of something one simply stands.
        Move->SetMovementMode(MOVE_Falling);if(!CableOut&&!Fading)Move->Velocity=(ReelGoal-ReelOrigin).GetSafeNormal2D()*ClimbLeaves-FVector(0,0,40);
        if(CableOut&&ChainKind==Claw::Wall&&!Fading&&!Fling.IsZero())Move->Velocity=Fling.GetClampedToMaxSize(760)*.55+FVector(0,0,210);
        CableOut=false;ForceNetUpdate();
        UE_LOG(LogTemp,Display,TEXT("WIRE finish blocked=%d error=%.2f"),int(Block.bBlockingHit),FVector::Distance(GetActorLocation(),ReelGoal));
    }
}
