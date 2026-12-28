// The slide, and everything one gets over. The server decides, like with the chain.
#include "Flow.h"
#include "Strain.h"
#include "Relay.h"
#include "Site.h"
#include "Earshot.h"
#include "EngineUtils.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"

FVector Flow::Path(const FVector& A,const FVector& B,double T,uint8 Kind,float Rise,float Quick){
    T=FMath::Clamp(T,0.,1.);
    if(Kind==Across){
        // The speed one came with carries the body over. The legs fold, so the head rises only half as high as the thing is.
        FVector P=FMath::Lerp(A,B,FMath::Lerp(FMath::SmoothStep(0.,1.,T),T,double(Quick)));
        P.Z=FMath::Lerp(A.Z,B.Z,FMath::SmoothStep(.35,1.,T))+(8+.42*Rise)*FMath::Sin(PI*FMath::Pow(T,.86));
        return P;
    }
    // Up first, and only then over the edge. The higher it is, the longer one hangs there.
    const double Hang=FMath::GetMappedRangeValueClamped(FVector2D(Low,High),FVector2D(.12,.34),double(Rise));
    FVector P=FMath::Lerp(A,B,FMath::SmoothStep(Hang,1.,T));
    P.Z=FMath::Lerp(A.Z,B.Z,FMath::SmoothStep(.04,.78,T))+7*FMath::Sin(PI*T);
    return P;
}
// Is there an edge in front of the hands, and room behind it?
bool ARunner::FindEdge(Flow::FEdge& E) const{
    const UWorld* W=GetWorld();const FVector C=GetActorLocation(),Dir=GetControlRotation().Vector().GetSafeNormal2D();
    const double Half=GetCapsuleComponent()->GetScaledCapsuleHalfHeight(),Floor=C.Z-Half;const bool Air=!GetCharacterMovement()->IsMovingOnGround();
    const double Fast=FMath::Max(0.,GetVelocity()|Dir),Reach=88+Fast*.17;
    const FCollisionQueryParams Q(NAME_None,false,this);const auto Ball=[](float R){return FCollisionShape::MakeSphere(R);};
    if(Dir.IsNearlyZero())return false;
    // The nearest thing that would stop a body.
    FHitResult Wall;double Near=1e9;
    for(double Z:{52.,86.,120.,154.,188.}){
        FHitResult H;const FVector From(C.X,C.Y,Floor+Z);
        if(!W->SweepSingleByChannel(H,From,From+Dir*Reach,FQuat::Identity,ECC_Pawn,Ball(13),Q)||H.bStartPenetrating||H.Distance>=Near-6)continue;
        Wall=H;Near=H.Distance;
    }
    if(Near>1e8||Cast<APawn>(Wall.GetActor())||Cast<ASentry>(Wall.GetActor())||(FVector(Wall.Normal)|Dir)>-.42||FMath::Abs(Wall.Normal.Z)>.6)return false;
    // Its upper edge. A ball falls onto it, so that a rail counts as much as a table.
    FHitResult Top;const FVector Rim=FVector(Wall.ImpactPoint.X,Wall.ImpactPoint.Y,0)+Dir*8;
    if(!W->SweepSingleByChannel(Top,Rim+FVector(0,0,Floor+Flow::High+34),Rim+FVector(0,0,Floor+30),FQuat::Identity,ECC_Pawn,Ball(8),Q)||Top.bStartPenetrating)return false;
    const double Edge=Top.ImpactPoint.Z,Gain=Edge-Floor;
    if(Gain<Flow::Low||Gain>(Air?150:Flow::High)||(Air&&GetVelocity().Z>330))return false;
    E.Lip=FVector(Rim.X,Rim.Y,Edge);E.Rise=float(Gain);
    auto Free=[&](const FVector& A,const FVector& B,float R){return !W->SweepTestByChannel(A,B,FQuat::Identity,ECC_Pawn,Ball(R),Q);};
    auto Fits=[&](const FVector& P){return Site::Within(P-FVector(0,0,90))&&!W->OverlapBlockingTestByChannel(P,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(36.5,92),Q);};
    if(Gain<=Flow::Over){
        // How thick is it? If the floor comes back soon enough, one goes over it and does not stop.
        double Thick=-1;
        for(double X=20;X<=150;X+=13){
            FHitResult H;const FVector P=Rim+Dir*X;
            const bool Hit=W->SweepSingleByChannel(H,P+FVector(0,0,Edge+46),P+FVector(0,0,Edge-60),FQuat::Identity,ECC_Pawn,Ball(8),Q);
            if(Hit&&H.bStartPenetrating)break;if(!Hit||H.ImpactPoint.Z<Edge-34){Thick=X;break;}
        }
        if(Thick>0)for(double Past:{54.,74.,42.}){
            const FVector There=Rim+Dir*(Thick+Past);FHitResult H;
            const bool Hit=W->LineTraceSingleByChannel(H,There+FVector(0,0,Edge+20),There+FVector(0,0,Floor-46),ECC_Pawn,Q);
            // Nothing there to stand on: then one leaves the edge at the height one came from, and falls.
            const FVector Goal(There.X,There.Y,(Hit?FMath::Max(double(H.ImpactPoint.Z),Floor-46):Floor)+96);
            const double Ridge=Edge+40;
            if(!Fits(Goal)||!Free(FVector(C.X,C.Y,FMath::Max(C.Z,Ridge)),Rim-Dir*18+FVector(0,0,Ridge),25)||!Free(Rim-Dir*18+FVector(0,0,Ridge),FVector(There.X,There.Y,Ridge),25)||!Free(FVector(There.X,There.Y,Ridge),Goal,25))continue;
            E.Kind=Flow::Across;E.Goal=Goal;E.Span=float(FMath::Clamp(FVector::Dist2D(C,Goal)/FMath::Max(Fast*.96,330.),.36,.66));return true;
        }
    }
    for(double In:{44.,34.,60.}){
        const FVector There=Rim+Dir*(In-8);FHitResult H;
        if(!W->LineTraceSingleByChannel(H,There+FVector(0,0,Edge+44),There+FVector(0,0,Edge-32),ECC_Pawn,Q)||H.bStartPenetrating||H.ImpactNormal.Z<.7)continue;
        const FVector Goal(There.X,There.Y,H.ImpactPoint.Z+97);const double Ridge=FMath::Max(double(H.ImpactPoint.Z),Edge)+66;
        if(!Fits(Goal)||!Free(C+FVector(0,0,10),FVector(C.X,C.Y,FMath::Max(Ridge,C.Z+10)),27)||!Free(FVector(C.X,C.Y,FMath::Max(Ridge,C.Z+10)),FVector(There.X,There.Y,FMath::Max(Ridge,C.Z+10)),27))continue;
        E.Kind=Flow::Up;E.Goal=Goal;E.Span=float(.27+.00225*Gain);return true;
    }
    return false;
}
void ARunner::ClimbOver(){
    if(!Active||Bound()||Fading>0||Roped()||IsRolling()||Helping.IsValid())return;
    Flow::FEdge E;if(!FindEdge(E))return;
    StopTending();
    const FVector Way=(E.Goal-GetActorLocation()).GetSafeNormal2D();const double Fast=FMath::Max(0.,GetVelocity()|Way);
    // Out of a crouch or a slide one stands up first, and where nobody can stand nobody climbs.
    EndGlide();if(bIsCrouched){UnCrouch();GetCharacterMovement()->UnCrouch(false);if(bIsCrouched)return;}
    ReelOrigin=GetActorLocation();ReelGoal=E.Goal;CableOut=false;ReelTime=ReelSpan=E.Span;Climb=E.Kind;ClimbRise=E.Rise;Lip=E.Lip;ClimbPace=float(FMath::Clamp(Fast/560,0.,1.));
    // At a run one comes down running.
    ClimbLeaves=E.Kind==Flow::Across?float(FMath::Clamp(Fast*.94,300.,620.)):150.f;
    // Without breath the arms are slow, and it takes half as long again.
    const uint8 Deed=E.Kind==Flow::Across?Strain::Over:Strain::Up;if(!Spry(Deed)){ReelTime=ReelSpan=E.Span*1.5f;ClimbLeaves=FMath::Min(ClimbLeaves,300.f);}else if(Burden()>.5f)ReelTime=ReelSpan=E.Span*1.18f;else if(Stowed)ReelTime=ReelSpan=E.Span*.88f;      // two free hands are better than one
    Spend(Deed);FastRun=Aiming=Zoom=false;Reload=0;StopDigging();StopJumping();SendNoise(Strain::Of(Deed).Heard);
    GetCharacterMovement()->StopMovementImmediately();GetCharacterMovement()->SetMovementMode(MOVE_Flying);
    ForceNetUpdate();
    UE_LOG(LogTemp,Display,TEXT("FLOW %s rise=%.0f span=%.2f speed=%.0f"),E.Kind==Flow::Across?TEXT("over"):TEXT("up"),E.Rise,E.Span,Fast);
}
// ---------------------------------------------------------------------------------------- the slide
void ARunner::StartGlide(){
    auto* Move=GetCharacterMovement();const FVector V=GetVelocity();const float Fast=float(V.Size2D());
    if(Skid>0||SlideReady>0||!Spry(Strain::Slide)||Fast<430||!Move->IsMovingOnGround()||Fading>0||IsRolling()||Roped())return;
    StopTending();
    SkidDir=V.GetSafeNormal2D();
    // Whoever throws the weight behind it goes faster than at a run. But only every now and then: nobody gets quicker and quicker by sliding on and on.
    Glide=FMath::Clamp(PushRest<=0?FMath::Max(Fast,610.f)+Flow::Push:Fast,430.f,Flow::Most);PushRest=2.1f;
    Skid=FMath::Clamp((Glide-Flow::Ends)/516.f,.1f,1.2f);GlideAge=0;Incline=0;GlideFrom=GetActorLocation()-FVector(0,0,GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
    Spend(Strain::Slide);SlideReady=.34f;FastRun=false;Crouch();SendNoise(Strain::Of(Strain::Slide).Heard);Move->Velocity=SkidDir*Glide;ForceNetUpdate();
    UE_LOG(LogTemp,Display,TEXT("NIGHT slide started speed=%.1f cost=10"),Glide);
}
void ARunner::EndGlide(){
    if(Skid<=0)return;
    Skid=0;SlideReady=.34f;if(!Fading)UnCrouch();ForceNetUpdate();
}
// The floor takes speed away, a stair or a ramp gives some back.
void ARunner::GlideTick(float D){
    SlideReady=FMath::Max(0.f,SlideReady-D);PushRest=FMath::Max(0.f,PushRest-D);
    if(Skid<=0){Glide=0;return;}
    const FVector Feet=GetActorLocation()-FVector(0,0,GetCapsuleComponent()->GetScaledCapsuleHalfHeight());const double Went=FVector::Dist2D(Feet,GlideFrom),Fell=GlideFrom.Z-Feet.Z;
    if(Went>1)Incline=FMath::Lerp(Incline,FMath::Clamp(float(Fell/Went),-.8f,.8f),1-FMath::Exp(-D*7.f));
    GlideFrom=Feet;GlideAge+=D;
    const float Sine=Incline/FMath::Sqrt(1+Incline*Incline),Speed=float(GetVelocity().Size2D());
    Glide+=D*(1352*.86f*Sine-(300+.17f*Glide));
    // Whatever one runs into takes its share.
    if(GlideAge>.1f&&Speed<Glide-70)Glide=FMath::Max(Speed,Glide-3600*D);
    Glide=FMath::Min(Glide,Flow::Most);if(Speed>90)SkidDir=GetVelocity().GetSafeNormal2D();
    Skid=FMath::Clamp((Glide-Flow::Ends)/516.f,.02f,1.35f);
    if(Glide<Flow::Ends||Fading>0||GetCharacterMovement()->IsFalling())EndGlide();
}
// Out of the slide into the air, with all the speed it had.
void ARunner::Leap(){
    if(Skid<=0||GlideAge<.1f)return;
    auto* Move=GetCharacterMovement();FVector V=GetVelocity().GetSafeNormal2D()*FMath::Max(double(Glide),GetVelocity().Size2D());
    // Up onto the feet first, while there still is a floor under them.
    EndGlide();Move->UnCrouch(false);Spend(Strain::Leap);SendNoise(Strain::Of(Strain::Leap).Heard);
    V.Z=Move->JumpZVelocity;LaunchCharacter(V,true,true);
}
