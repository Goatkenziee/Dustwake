#include "Airwave.h"
int32 ARunner::MagSize() const { return Kit?Airwave::Capacity(Kit,Tune()):DW::MaxMag(Tool); }
int32 ARunner::PostHere() const {
    for(int i=0;i<3;i++){
        const FVector Diff=GetActorLocation()-Airwave::Tower(i);
        if(!(Stations&(1<<i))&&Diff.Size2D()<185&&Diff.Z>48&&Diff.Z<141&&GetCharacterMovement()->IsMovingOnGround())return i;
    }
    return -1;
}
static FVector WirePath(FVector A,FVector B,double T,bool Hook){
    const double Span=FVector::Dist2D(A,B);
    const double Delay=Span<400?.38:.07;
    FVector P=FMath::Lerp(A,B,FMath::SmoothStep(Delay,1.,T));
    P.Z=FMath::Lerp(A.Z,B.Z,FMath::SmoothStep(B.Z>A.Z?0.:.63,B.Z>A.Z?Delay+.05:1.,T))
        +FMath::Sin(PI*T)*(Hook?FMath::Clamp(Span*.102,58.,280.):24.);
    return P;
}
bool ARunner::PickPoint(bool Hook,FVector& Out) const {
    const FVector A=GetActorLocation(),Dir=GetControlRotation().Vector(),Flat=Dir.GetSafeNormal2D(),Eye=ViewOrigin();
    FCollisionQueryParams Q(NAME_None,false,this);
    FHitResult H;
    auto Trace=[&](FVector From,FVector To){
        return GetWorld()->LineTraceSingleByChannel(H,From,To,ECC_Visibility,Q)&&H.GetComponent()&&
            H.GetComponent()->GetCollisionResponseToChannel(ECC_Pawn)==ECR_Block&&!Cast<APawn>(H.GetActor());
    };
    auto Safe=[&](FVector Top){
        const FVector End=Top+FVector(0,0,98);
        const double Lifted=End.Z-A.Z,Dist=FVector::Dist(A,End);
        if(!Site::Within(Top+FVector(0,0,20)))return false;
        if(Hook?(Lifted>910||Lifted< -420||Dist>3300||Dist<170):(Lifted<45||Lifted>210||Dist>325))return false;
        if(GetWorld()->OverlapBlockingTestByChannel(End,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(38,94),Q))return false;
        FVector Last=A;
        const auto Shape=FCollisionShape::MakeCapsule(37.5,93);
        for(int i=1;i<=20;i++){
            const FVector Next=WirePath(A,End,i*.05,Hook);
            if(GetWorld()->SweepTestByChannel(Last,Next,FQuat::Identity,ECC_Pawn,Shape,Q))return false;
            Last=Next;
        }
        Out=End;return true;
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
            if(Trace(Aerial,Aerial-FVector(0,0,222))&&H.ImpactNormal.Z>.68&&Safe(H.ImpactPoint)){
                Best=Score;Found=i;
            }
        }
        if(Found>=0)return true;
    }
    const FVector From=Hook?Eye:A-FVector(0,0,51);
    if(!Trace(From,From+(Hook?Dir*3300:Flat*176)))return false;
    if(H.ImpactNormal.Z>.68)return Hook&&Safe(H.ImpactPoint);
    if(FMath::Abs(H.ImpactNormal.Z)>.36)return false;
    const FVector Edge=H.ImpactPoint-H.ImpactNormal.GetSafeNormal2D()*60.;
    if(!Trace(FVector(Edge.X,Edge.Y,A.Z+(Hook?830.:125.)),Edge-FVector(0,0,12)))return false;
    return H.ImpactNormal.Z>.68&&Safe(H.ImpactPoint);
}
void ARunner::Reel_Implementation(bool Hook){
    if(!Active||Fading||IsRolling()||Helping.IsValid()||Skid>0||Heal||bIsCrouched)return;
    if(ReelTime>0){
        if(Hook&&CableOut){ReelTime=0;CableOut=false;GetCharacterMovement()->SetMovementMode(MOVE_Falling);ForceNetUpdate();}
        return;
    }
    if(Hook?(ReelCooldown>0||Stamina<18):!GetCharacterMovement()->IsMovingOnGround())return;
    FVector Dest;
    if(!PickPoint(Hook,Dest)){
        if(Hook)Message(TEXT("C STRING   /   Find a clear ledge"),-1);
        return;
    }
    ReelOrigin=GetActorLocation();ReelGoal=Dest;CableOut=Hook;
    ReelTime=ReelSpan=Hook?.44f+float(FVector::Dist(Dest,ReelOrigin))*.000275f:.49f;
    if(Hook){ReelCooldown=ReelSpan+1.65f;Stamina-=18;SendNoise(1770);}
    FastRun=Aiming=Zoom=false;Reload=0;StopJumping();
    GetCharacterMovement()->StopMovementImmediately();GetCharacterMovement()->SetMovementMode(MOVE_Flying);
    ForceNetUpdate();
    UE_LOG(LogTemp,Display,TEXT("WIRE start hook=%d span=%.3f from=%s to=%s"),int(Hook),ReelSpan,*ReelOrigin.ToCompactString(),*Dest.ToCompactString());
}
void ARunner::ReelTick(float D){
    if(!Active){HookReady=ShowTether=false;ReelBlend=0;return;}
    ReelCooldown=FMath::Max(0.f,ReelCooldown-D);
    ReelBlend=FMath::FInterpTo(ReelBlend,ReelTime>0?1.f:0.f,D,13.f);
    if(ShowTether!=CableOut){
        ShowTether=CableOut;
        ChoirMix::FieldCue(this,GetActorLocation(),CableOut?407:386,1550,CableOut?.57f:.35f);
        DW::At(this,CableOut?TEXT("DrawWren"):TEXT("Seat0"),GetActorLocation(),.33f,CableOut?1.32f:.78f);
    }
    if(IsLocallyControlled()&&(CheckLine-=D)<=0){
        CheckLine=.075f;
        HookReady=!Fading&&!Skid&&!IsRolling()&&!bIsCrouched&&!Heal&&Stamina>=18&&ReelTime<=0&&ReelCooldown<=0&&PickPoint(true,HookSpot);
    }
    if(ReelTime<=0||ReelSpan<=0||(!HasAuthority()&&!IsLocallyControlled()))return;
    auto* Move=GetCharacterMovement();
    Move->StopMovementImmediately();
    FHitResult Block;
    float Remaining=D;
    if(Fading)ReelTime=0;
    while(Remaining>0&&ReelTime>0){
        const float StepTime=FMath::Min(.016f,Remaining);
        Remaining-=StepTime;ReelTime=FMath::Max(0.f,ReelTime-StepTime);
        SetActorLocation(WirePath(ReelOrigin,ReelGoal,1.-ReelTime/ReelSpan,CableOut),true,&Block);
        if(Block.bBlockingHit){ReelTime=0;break;}
    }
    if(!ReelTime){
        Move->SetMovementMode(MOVE_Falling);CableOut=false;ForceNetUpdate();
        UE_LOG(LogTemp,Display,TEXT("WIRE finish blocked=%d error=%.2f"),int(Block.bBlockingHit),FVector::Distance(GetActorLocation(),ReelGoal));
    }
}
