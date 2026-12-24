// The live chain: what it takes hold of and what it does to it. The server decides, ChainRig.cpp draws.
#include "Chain.h"
#include "Relay.h"
#include "Site.h"
#include "Walk.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"

FVector Claw::Path(const FVector& A,const FVector& B,double T,uint8 Kind){
    // To a wall: a yank, straight there. Up to something: first above its edge, then over it.
    if(Kind==Wall)return FMath::Lerp(A,B,.45*T+.55*(1-FMath::Square(1-T)))+FVector(0,0,FMath::Sin(PI*T)*FMath::Clamp(FVector::Dist2D(A,B)*.022,12.,46.));
    const double Far=FVector::Dist2D(A,B),Delay=Far<400?.38:.07;
    FVector P=FMath::Lerp(A,B,FMath::SmoothStep(Delay,1.,T));
    P.Z=FMath::Lerp(A.Z,B.Z,FMath::SmoothStep(B.Z>A.Z?0.:.63,B.Z>A.Z?Delay+.05:1.,T))
        +FMath::Sin(PI*T)*(Kind?FMath::Clamp(Far*.102,58.,280.):24.);
    return P;
}
bool ARunner::Toward(const FVector& Far,FVector& Out) const{
    for(double T:{1.,.86,.72,.58}){const FVector P=FMath::Lerp(GetActorLocation(),Far,T);if(WireFree(P,Claw::Wall)){Out=P;return true;}}
    return false;
}
// What would it bite if it were thrown now? People and machines near the middle of the view first, then something to be pulled up to.
uint8 ARunner::FindHold(FVector& End,AActor*& Prey,FVector& Place,bool Walls) const{
    const FVector Eye=ViewOrigin(),Dir=GetControlRotation().Vector();
    const FCollisionQueryParams Query(NAME_None,false,this);
    uint8 Kind=Claw::Rest;double Best=1;Prey=nullptr;
    // Low and High: the middle line of a body. Wide: how far beside it one may aim.
    auto Try=[&](AActor* Who,uint8 What,const FVector& Low,const FVector& High,double Wide,double Least){
        const FVector Mid=(Low+High)*.5;const double L=FVector::Dist(Eye,Mid);
        if(L>Claw::Reach||L<Least)return;
        FVector A,B;FMath::SegmentDistToSegmentSafe(Eye,Eye+Dir*(Claw::Reach+200),Low,High,A,B);
        const double Miss=FVector::Dist(A,B)/Wide;if(Miss>=Best)return;
        FHitResult Wall;if(GetWorld()->LineTraceSingleByChannel(Wall,Eye,Mid,ECC_Visibility,Query)&&Wall.GetActor()!=Who)return;
        Best=Miss;Kind=What;Prey=Who;End=Mid;
    };
    for(TActorIterator<ASentry> I(GetWorld());I;++I)if(I->Hull>0){const FVector F=I->Feet();Try(*I,Claw::Machine,F+FVector(0,0,25),F+FVector(0,0,I->Stand()*2-12),I->Girth()+26,130);}
    for(TActorIterator<ARunner> I(GetWorld());I;++I){
        if(*I==this||!I->Active)continue;
        const FVector At=I->GetActorLocation();const bool Ours=CrewId&&I->CrewId==CrewId;
        if(Ours&&I->Fading>0&&!I->Towed)Try(*I,Claw::Friend,At-FVector(0,0,45),At+FVector(0,0,10),82,255);
        else if(!Ours&&I->Fading<=0)Try(*I,Claw::Stranger,At-FVector(0,0,70),At+FVector(0,0,74),56,110);
    }
    if(Kind!=Claw::Rest)return Kind;
    if(!bIsCrouched&&PickPoint(true,Place,&End))return Claw::Ledge;
    FHitResult Hit;const bool Solid=GetWorld()->LineTraceSingleByChannel(Hit,Eye,Eye+Dir*Claw::Reach,ECC_Visibility,Query);
    End=Solid?FVector(Hit.ImpactPoint):Eye+Dir*Claw::Reach;
    // Anything that stands still and holds a body will do. One hangs a little below the claw.
    if(Walls&&Solid&&!bIsCrouched&&Hit.GetComponent()&&Hit.GetComponent()->GetCollisionResponseToChannel(ECC_Pawn)==ECR_Block&&!Cast<APawn>(Hit.GetActor())&&!Cast<ASentry>(Hit.GetActor())){
        const FVector N=Hit.ImpactNormal;if(Toward(End+N*60-FVector(0,0,N.Z< -.5?48:FMath::Clamp(End.Z-GetActorLocation().Z-4,0.,60.)),Place))return Claw::Wall;
    }
    return Claw::Rest;
}

void ARunner::Throw(){
    if(ChainKind){LetGo();return;}                          // the same key lets go
    if(!Active||Fading||ReelTime>0||IsRolling()||Helping.IsValid()||Skid>0||ReelCooldown>0||Stamina<18)return;
    StopTending();
    FVector End=FVector::ZeroVector,Place=FVector::ZeroVector;AActor* Prey=nullptr;uint8 Kind=FindHold(End,Prey,Place);
    if(!Kind){Kind=Claw::Nothing;Message(TEXT("Nothing up there to bite."),-1);}
    StopDigging();
    ChainKind=Kind;ChainEnd=End;ChainPrey=Prey;ChainPlace=Place;ChainHolds=false;ChainCount++;ChainAge=0;
    ChainWay=Claw::Way(FVector::Dist(ViewOrigin(),End));
    Stamina=FMath::Max(0.f,Stamina-(Kind==Claw::Nothing?8:18));Breather=FMath::Max(Breather,.9f);ReelCooldown=ChainWay+(Kind==Claw::Nothing?.8f:Kind==Claw::Ledge||Kind==Claw::Wall?2.2f:Kind==Claw::Friend?3.2f:5.f);
    FastRun=Aiming=Zoom=false;Reload=0;BurstLeft=0;
    SendNoise(1770);ForceNetUpdate();
}

// The claw arrives.
void ARunner::Bite(){
    ChainHolds=true;ChainAge=0;ForceNetUpdate();
    if(ChainKind==Claw::Ledge||ChainKind==Claw::Wall){
        // The body has moved on since the throw. The way is looked at once more from here.
        const bool Up=ChainKind==Claw::Ledge;if(Up?!WireFree(ChainPlace,Claw::Ledge):!Toward(ChainPlace,ChainPlace)){LetGo();ReelCooldown=.8f;return;}
        ReelOrigin=GetActorLocation();ReelGoal=ChainPlace;CableOut=true;
        const float Far=float(FVector::Dist(ReelGoal,ReelOrigin));ReelTime=ReelSpan=Up?.44f+Far*.000275f:.28f+Far*.00034f;ReelCooldown=ReelSpan+(Up?1.65f:2.6f);
        StopJumping();GetCharacterMovement()->StopMovementImmediately();GetCharacterMovement()->SetMovementMode(MOVE_Flying);
        UE_LOG(LogTemp,Display,TEXT("WIRE start hook=1 span=%.3f from=%s to=%s"),ReelSpan,*ReelOrigin.ToCompactString(),*ReelGoal.ToCompactString());
        return;
    }
    const FVector Feet=GetActorLocation()-FVector(0,0,GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
    if(ChainKind==Claw::Machine){
        auto* M=Cast<ASentry>(ChainPrey);if(!M||M->Hull<=0||FVector::Dist(M->GetActorLocation(),GetActorLocation())>Claw::Reach*1.3){LetGo();return;}
        ChainFrom=M->Feet();ChainWay=M->Grade<2?Claw::Pull(FVector::Dist2D(ChainFrom,Feet)):0;
        M->Strike(this,16);Message(TEXT(""),6);
        if(M->Hull>0){
            // The current goes through it: whatever it was about to do is over. The big bells only stagger.
            M->Charge=M->Plume=0;M->Volley=0;M->Jam=FMath::Max(M->Jam,M->Grade>=3?.7f:M->Grade==2?1.f:ChainWay+1.9f);M->Drift=FVector::ZeroVector;M->ForceNetUpdate();
        }
        return;
    }
    auto* Who=Cast<ARunner>(ChainPrey);
    if(ChainKind==Claw::Friend){
        if(!Who||!Who->Active||Who->Fading<=0||Who->Towed){LetGo();return;}
        const FVector Way=(Who->GetActorLocation()-GetActorLocation()).GetSafeNormal2D();
        Who->BreakLink();Who->Towed=true;Who->CableOut=false;Who->ReelOrigin=Who->GetActorLocation();Who->ReelGoal=Feet+Way*118;
        Who->ReelTime=Who->ReelSpan=FMath::Clamp(float(FVector::Dist2D(Who->ReelOrigin,Who->ReelGoal))/1500.f,.35f,1.25f);
        Who->GetCharacterMovement()->StopMovementImmediately();Who->GetCharacterMovement()->SetMovementMode(MOVE_Flying);Who->ForceNetUpdate();
        return;
    }
    if(ChainKind==Claw::Stranger){
        if(!Who||!Who->Active||FVector::Dist(Who->GetActorLocation(),GetActorLocation())>Claw::Reach*1.3){LetGo();return;}
        // It hurts a little and takes the legs away for a moment. Whoever hangs on a chain of their own comes down.
        if(Who->ChainKind)Who->LetGo();
        Who->TakeHit(10,this);Who->Jolt=.9f;Who->FastRun=false;Who->ForceNetUpdate();Message(TEXT(""),6);
        return;
    }
    LetGo();
}

void ARunner::ChainTick(float D){
    Jolt=FMath::Max(0.f,Jolt-D);
    if(!HasAuthority()||!ChainKind)return;
    ChainAge+=D;
    if(!Active||Fading>0||IsRolling()){LetGo();return;}
    if(!ChainHolds){if(ChainAge>=ChainWay)Bite();return;}
    if(ChainKind==Claw::Ledge||ChainKind==Claw::Wall){if(ReelTime<=0)LetGo();return;}
    if(ChainKind==Claw::Friend){const auto* Who=Cast<ARunner>(ChainPrey);if(!Who||!Who->Active||!Who->Towed||ChainAge>1.6f)LetGo();return;}
    if(ChainKind==Claw::Machine){
        auto* M=Cast<ASentry>(ChainPrey);if(!M||M->Hull<=0||ChainAge>ChainWay+(ChainWay>0?.16f:.42f)){LetGo();return;}
        if(ChainWay<=0)return;
        // Off its feet and across the floor, but never through a wall and never over an edge.
        const FVector Feet=GetActorLocation()-FVector(0,0,GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
        FVector Way=ChainFrom-Feet;Way.Z=0;const double Far=Way.Size();if(Far<=Claw::Stop)return;
        const double T=1-FMath::Pow(1-FMath::Clamp(double(ChainAge/ChainWay),0.,1.),2.1);
        const FVector Want=ChainFrom-Way/Far*((Far-Claw::Stop)*T);
        FVector Here=M->Feet();FVector More=Want-Here;More.Z=0;const double All=More.Size();
        for(double Gone=0;Gone<All;Gone+=22)Here=TakeStep(GetWorld(),M,Here,More/All*FMath::Min(22.,All-Gone),M->Girth(),M->Stand()*2);
        M->SetActorLocation(Here+FVector(0,0,M->Stand()+2));M->Drift=FVector::ZeroVector;
        M->SetActorRotation(FMath::RInterpTo(M->GetActorRotation(),FRotator(0,(-Way).Rotation().Yaw,0),D,14.f));
        return;
    }
    if(ChainAge>.34f)LetGo();
}

void ARunner::LetGo(){
    // Whoever lets go in the middle of it flies on.
    if(CableOut&&ReelTime>0){ReelTime=0;GetCharacterMovement()->SetMovementMode(MOVE_Falling);GetCharacterMovement()->Velocity=Fling.GetClampedToMaxSize(980)*.8;}
    CableOut=false;
    if(auto* Who=Cast<ARunner>(ChainPrey);Who&&Who->Towed)Who->Untow();
    ChainKind=Claw::Rest;ChainPrey=nullptr;ChainHolds=false;ForceNetUpdate();
}

// Pulled along the floor by the chain of a friend. The server and the fallen courier's own machine both work it out.
void ARunner::Drag(float D){
    const double Half=GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    ReelTime=FMath::Max(0.f,ReelTime-D);
    const double T=1-FMath::Pow(1-(ReelSpan>0?1-double(ReelTime/ReelSpan):1.),1.7);
    FVector Here=GetActorLocation()-FVector(0,0,Half),More=FMath::Lerp(ReelOrigin,ReelGoal,T)-Here;More.Z=0;const double All=More.Size();
    for(double Gone=0;Gone<All;Gone+=18)Here=TakeStep(GetWorld(),this,Here,More/All*FMath::Min(18.,All-Gone),32,Half*2);
    GetCharacterMovement()->StopMovementImmediately();SetActorLocation(Here+FVector(0,0,Half+2.2));
    if(ReelTime<=0||!Active)Untow();
}
void ARunner::Untow(){
    Towed=false;ReelTime=0;if(Active)GetCharacterMovement()->SetMovementMode(MOVE_Falling);
    if(HasAuthority())ForceNetUpdate();
}
// Where the claw sits: on what it has bitten, wherever that goes.
FVector ARunner::ChainSpot(const FVector& From) const{
    const auto* M=Cast<ASentry>(ChainPrey);const auto* Who=Cast<ARunner>(ChainPrey);
    if(M){const FVector C=M->Heart();return C+(From-C).GetSafeNormal()*(M->Girth()*.72);}
    if(Who){const FVector C=Who->GetActorLocation()+FVector(0,0,Who->Fading>0?-34:22);return C+(From-C).GetSafeNormal()*17;}
    return ChainEnd;
}
