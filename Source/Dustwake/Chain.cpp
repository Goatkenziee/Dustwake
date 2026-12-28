// The live chain: what it takes hold of and what it does to it. The server decides, ChainRig.cpp draws.
#include "Chain.h"
#include "Haul.h"
#include "Loose.h"
#include "Relay.h"
#include "Site.h"
#include "Walk.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"

FVector Claw::Path(const FVector& A,const FVector& B,double T,uint8 Kind,double Hop){
    // To a wall: a yank, straight there. If a bed or a belt stands in between, the winch first lifts one off the feet and then over it.
    // Up to something: first above its edge, then over it.
    if(Kind==Wall){
        // Whoever is pulled downwards leaves the edge first.
        const double Wait=Hop>0?.10+Hop*.0006:0.,S=FMath::Clamp((T-Wait)/(1-Wait),0.,1.);
        const double Q=.45*S+.55*(1-FMath::Square(1-S));FVector P=FMath::Lerp(A,B,Q);if(B.Z<A.Z-30)P.Z=FMath::Lerp(A.Z,B.Z,Q*Q);
        return P+FVector(0,0,FMath::Sin(PI*T)*FMath::Clamp(FVector::Dist2D(A,B)*.022,12.,46.)+(Hop>0?Hop*FMath::SmoothStep(0.,Wait+.03,T)*(1-FMath::SmoothStep(.6,1.,T)):0.));
    }
    const double Far=FVector::Dist2D(A,B),Delay=Far<400?.38:.07;
    FVector P=FMath::Lerp(A,B,FMath::SmoothStep(Delay,1.,T));
    P.Z=FMath::Lerp(A.Z,B.Z,FMath::SmoothStep(B.Z>A.Z?0.:.63,B.Z>A.Z?Delay+.05:1.,T))
        +FMath::Sin(PI*T)*(Kind?FMath::Clamp(Far*.102,58.,280.):24.);
    return P;
}
bool ARunner::Toward(const FVector& Far,FVector& Out,float& Hop) const{
    // Straight there, or over whatever is low, or most of the way. And if something tall stands in it, then up to that: it ends the ride, it does not forbid it.
    const FVector A=GetActorLocation()+FVector(0,0,bIsCrouched?94-GetCapsuleComponent()->GetScaledCapsuleHalfHeight():0.);
    static constexpr double High[]={0,75,150,230};
    for(double T=1;T>.35;T-=.15){const FVector P=FMath::Lerp(A,Far,T);for(double H:High)if(WireFree(P,Claw::Wall,H)){Out=P;Hop=float(H);return true;}}
    double Most=70;for(double H:High){FVector P=A;WireWay(Far,Claw::Wall,H,P);if(const double Went=FVector::Dist2D(A,P);Went>Most+(H>0?25:0)){Most=Went;Out=P;Hop=float(H);}}
    return Most>70;
}
// What would it bite if it were thrown now? People and machines near the middle of the view first, then something to be pulled up to.
uint8 ARunner::FindHold(FVector& End,AActor*& Prey,FVector& Place,bool Walls,int32* Thing) const{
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
    // A box with something in it, from where one stands. Close by the hand is quicker, and quieter.
    for(TActorIterator<ABoxCache> I(GetWorld());I;++I){
        if(I->Person()||!Fits(*I))continue;
        const FVector At=I->Hand(),To=At-Eye;const double L=To.Size();if(L<245||L>Claw::Reach||(!I->Own()&&(-To|I->GetActorForwardVector())<8))continue;
        const double Miss=(To-Dir*(To|Dir)).Size()/(24+L*.012);if((To|Dir)<0||Miss>=Best)continue;
        if(GetWorld()->LineTraceTestByChannel(Eye,I->Own()?At+FVector(0,0,12):At+I->GetActorForwardVector()*11,ECC_Visibility,Query))continue;
        Best=Miss;Kind=Claw::Goods;Prey=*I;End=At;
    }
    if(Kind!=Claw::Rest)return Kind;
    FHitResult Hit;const bool Solid=GetWorld()->LineTraceSingleByChannel(Hit,Eye,Eye+Dir*Claw::Reach,ECC_Visibility,Query);
    // Whatever is not screwed down.
    if(Solid&&Loose::Can(Hit)&&FVector::Dist(Eye,Hit.ImpactPoint)>70){
        End=Hit.ImpactPoint;auto* L=Cast<ALoose>(Hit.GetActor());Prey=L;if(Thing)*Thing=L?L->What:Loose::Find(Cast<UStaticMeshComponent>(Hit.GetComponent()));return Claw::Load;
    }
    if(const int32 Small=Loose::Small(GetWorld(),Eye,Dir,Solid?FVector::Dist(Eye,Hit.ImpactPoint)+40:Claw::Reach,End);Small>=0){if(Thing)*Thing=Small;return Claw::Load;}
    if(!bIsCrouched&&PickPoint(true,Place,&End))return Claw::Ledge;
    End=Solid?FVector(Hit.ImpactPoint):Eye+Dir*Claw::Reach;
    // Anything that stands still will do: wall, ceiling, floor, a cupboard. One hangs a little below the claw, or comes to stand where it bit.
    if(Walls&&Solid&&!Cast<APawn>(Hit.GetActor())&&!Cast<ASentry>(Hit.GetActor())){
        const FVector N=Hit.ImpactNormal;FVector To=End+N*(N.Z>.6?2:60)-FVector(0,0,N.Z< -.5?68:FMath::Clamp(End.Z-GetActorLocation().Z-4,0.,60.));
        // Under a ceiling one hangs behind the claw, with it before the eyes, not with the head against the plaster.
        if(N.Z< -.5)To-=FRotator(0,GetControlRotation().Yaw,0).Vector()*FMath::Min(40.,FVector::Dist2D(End,GetActorLocation())+25);
        FHitResult Under;if(GetWorld()->LineTraceSingleByChannel(Under,To+FVector(0,0,30),To-FVector(0,0,104),ECC_Visibility,Query)&&Under.ImpactNormal.Z>.6)To.Z=FMath::Max(To.Z,Under.ImpactPoint.Z+98);
        float High=0;if(Toward(To,Place,High))return Claw::Wall;
    }
    return Claw::Rest;
}

void ARunner::Throw(){
    if(ChainKind){LetGo();return;}                          // the same key lets go
    if(!Active||Fading||ReelTime>0||IsRolling()||Helping.IsValid()||Skid>0||ReelCooldown>0||Stamina<18)return;
    StopTending();
    FVector End=FVector::ZeroVector,Place=FVector::ZeroVector;AActor* Prey=nullptr;uint8 Kind=FindHold(End,Prey,Place);
    if(!Kind){
        // It is thrown anyway, and one is told why nobody was pulled.
        Kind=Claw::Nothing;const FVector Eye=ViewOrigin();FHitResult Met;const bool Some=GetWorld()->LineTraceSingleByChannel(Met,Eye,Eye+GetControlRotation().Vector()*Claw::Reach,ECC_Visibility,FCollisionQueryParams(NAME_None,false,this));
        Message(!Some?TEXT("Too far. The chain ends after twenty-two metres."):FVector::Dist(Eye,Met.ImpactPoint)<330?TEXT("Too close."):TEXT("No way through."),-1);
    }
    StopDigging();Grips=false;
    ChainKind=Kind;ChainEnd=End;ChainPrey=Prey;ChainPlace=Place;ChainHolds=false;ChainCount++;ChainAge=0;
    ChainWay=Claw::Way(FVector::Dist(ViewOrigin(),End));
    Stamina=FMath::Max(0.f,Stamina-(Kind==Claw::Nothing||Kind==Claw::Load?8:Kind==Claw::Goods?12:18));Breather=FMath::Max(Breather,.9f);ReelCooldown=ChainWay+(Kind==Claw::Nothing||Kind==Claw::Load?.8f:Kind==Claw::Goods?1.4f:Kind==Claw::Ledge||Kind==Claw::Wall?2.2f:Kind==Claw::Friend?3.2f:5.f);
    FastRun=Aiming=Zoom=false;Reload=0;BurstLeft=0;
    SendNoise(1770);ForceNetUpdate();
}

// The claw arrives.
void ARunner::Bite(){
    ChainHolds=true;ChainAge=0;ForceNetUpdate();
    if(ChainKind==Claw::Ledge||ChainKind==Claw::Wall){
        // The body has moved on since the throw. The way is looked at once more from here.
        const bool Up=ChainKind==Claw::Ledge;ReelHop=0;if(Up?!WireFree(ChainPlace,Claw::Ledge):!Toward(ChainPlace,ChainPlace,ReelHop)){LetGo();ReelCooldown=.8f;return;}
        if(bIsCrouched)UnCrouch();
        ReelOrigin=GetActorLocation();ReelGoal=ChainPlace;CableOut=true;
        const float Far=float(FVector::Dist(ReelGoal,ReelOrigin));ReelTime=ReelSpan=Up?.44f+Far*.000275f:.28f+Far*.00034f+ReelHop*.0011f;ReelCooldown=ReelSpan+(Up?1.2f:1.6f);       // breath is what holds one back, not a clock
        StopJumping();GetCharacterMovement()->StopMovementImmediately();GetCharacterMovement()->SetMovementMode(MOVE_Flying);
        UE_LOG(LogTemp,Display,TEXT("WIRE start hook=1 span=%.3f from=%s to=%s"),ReelSpan,*ReelOrigin.ToCompactString(),*ReelGoal.ToCompactString());
        return;
    }
    if(ChainKind==Claw::Goods){
        auto* C=Cast<ABoxCache>(ChainPrey);if(!C||C->Bare||FVector::Dist(C->GetActorLocation(),GetActorLocation())>Claw::Reach*1.3){LetGo();return;}
        Snatch(C);return;
    }
    if(ChainKind==Claw::Load){
        // It is taken out of the building at the very moment the claw is in it.
        auto* L=Cast<ALoose>(ChainPrey);const FVector Eye=ViewOrigin(),Way=(ChainEnd-Eye).GetSafeNormal();
        if(!L){
            FHitResult Hit;const FCollisionQueryParams Q(NAME_None,false,this);
            if(GetWorld()->LineTraceSingleByChannel(Hit,Eye,ChainEnd+Way*24,ECC_Visibility,Q)&&Loose::Can(Hit))L=ALoose::Take(GetWorld(),Hit);
            else L=ALoose::Pick(GetWorld(),ChainEnd);
        }
        if(!L||L->State==ALoose::Pulled||L->State==ALoose::Held||L->State==ALoose::Broken){ChainPrey=nullptr;LetGo();return;}
        ChainPrey=L;L->Grab(this,ChainEnd);Loose::Quake(GetWorld(),ChainEnd,900,this);
        UE_LOG(LogTemp,Display,TEXT("LOOSE taken %s kilos=%.1f far=%.0f"),L->Sort().Mesh,L->Sort().Kilos,FVector::Dist(L->Body.At,GetActorLocation()));return;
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
    if(HasAuthority()&&Parcel>=0&&(ParcelIn-=D)<=0){Found(uint8(Parcel),1);Parcel=-1;}      // it is in the hand
    if(!HasAuthority()||!ChainKind)return;
    ChainAge+=D;
    if(!Active||Fading>0||IsRolling()){LetGo();return;}
    if(!ChainHolds){if(ChainAge>=ChainWay)Bite();return;}
    if(ChainKind==Claw::Ledge||ChainKind==Claw::Wall){
        if(ReelTime>0)return;
        // To hang there costs breath. When it is gone the hand opens by itself.
        if(Clings()&&Grips){Stamina=FMath::Max(0.f,Stamina-Claw::Hold*D);Breather=FMath::Max(Breather,.4f);FastRun=false;if(Stamina>0)return;}
        LetGo();return;
    }
    if(ChainKind==Claw::Goods){if(ChainAge>.20f)LetGo();return;}
    if(ChainKind==Claw::Load){
        // Holding it costs breath, the heavier the more. Somebody else may have broken it, or it hangs behind a corner.
        auto* L=Cast<ALoose>(ChainPrey);if(!L||L->By!=this||(L->State!=ALoose::Pulled&&L->State!=ALoose::Held)){ChainPrey=nullptr;LetGo();return;}
        Stamina=FMath::Max(0.f,Stamina-(4.5f+L->Sort().Kilos*.12f)*D);Breather=FMath::Max(Breather,.4f);FastRun=false;
        if(Stamina<=0||L->Lost())LetGo();
        return;
    }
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
    else if(Clings()){GetCharacterMovement()->SetMovementMode(MOVE_Falling);GetCharacterMovement()->Velocity=FVector(0,0,-20);}
    CableOut=false;Grips=false;
    if(auto* Who=Cast<ARunner>(ChainPrey);Who&&Who->Towed)Who->Untow();
    if(auto* L=Cast<ALoose>(ChainPrey);L&&L->By==this)L->Drop();
    ChainKind=Claw::Rest;ChainPrey=nullptr;ChainHolds=false;ForceNetUpdate();
}

bool ARunner::Clings() const{return ChainKind==Claw::Wall&&ChainHolds&&ReelTime<=0&&CableOut;}
bool ARunner::Dangles() const{
    const FVector A=GetActorLocation();return !GetWorld()->SweepTestByChannel(A,A-FVector(0,0,30),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(34,GetCapsuleComponent()->GetScaledCapsuleHalfHeight()-1),FCollisionQueryParams(NAME_None,false,this));
}
void ARunner::SpringOff(){
    // Where one looks, and up a little if there is no ceiling right above. From wall to wall one gets as far as the breath goes.
    if(!Clings())return;
    const FVector Way=GetControlRotation().Vector(),A=GetActorLocation();
    const bool Roof=GetWorld()->SweepTestByChannel(A,A+FVector(0,0,70),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(34,GetCapsuleComponent()->GetScaledCapsuleHalfHeight()-1),FCollisionQueryParams(NAME_None,false,this));
    LetGo();GetCharacterMovement()->Velocity=FVector(Way.X,Way.Y,0).GetClampedToMaxSize(1)*620+FVector(0,0,Roof?-30:300+220*FMath::Max(0.,Way.Z));
    Stamina=FMath::Max(0.f,Stamina-7);Breather=FMath::Max(Breather,.9f);ReelCooldown=FMath::Min(ReelCooldown,.45f);ForceNetUpdate();
}
ALoose* ARunner::Carries() const{auto* L=ChainKind==Claw::Load&&ChainHolds?Cast<ALoose>(ChainPrey.Get()):nullptr;return L&&(L->State==ALoose::Pulled||L->State==ALoose::Held)?L:nullptr;}
void ARunner::Hurl(){
    auto* L=Carries();if(!L||L->By!=this)return;
    const float K=L->Sort().Kilos;ChainPrey=nullptr;L->Hurl(GetControlRotation().Vector());
    Stamina=FMath::Max(0.f,Stamina-(3+K*.20f));Breather=FMath::Max(Breather,.9f);ReelCooldown=.40f+K*.012f;SendNoise(900);LetGo();
    UE_LOG(LogTemp,Display,TEXT("LOOSE hurled %s speed=%.0f"),L->Sort().Mesh,L->Body.Speed.Size());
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
    if(const auto* L=Cast<ALoose>(ChainPrey))return L->Claw();
    if(M){const FVector C=M->Heart();return C+(From-C).GetSafeNormal()*(M->Girth()*.72);}
    if(Who){const FVector C=Who->GetActorLocation()+FVector(0,0,Who->Fading>0?-34:22);return C+(From-C).GetSafeNormal()*17;}
    return ChainEnd;
}
