#include "Nurse.h"
#include "Foundry.h"
#include "ChoirMix.h"
#include "Loose.h"
#include "Earshot.h"
#include "Flow.h"
#include "Strain.h"
#include "EngineUtils.h"
#include "Animation/AnimSequence.h"

FVector ARunner::ViewOrigin() const
{
    // Measure eye height from the ground. Crouching already moves the capsule centre.
    const double Foot=GetActorLocation().Z-GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    const double Height=159.-50.*CrouchBlend-22.*SlideBlend-31.*HipDip;
    return FVector(GetActorLocation().X,GetActorLocation().Y,Foot+Height);
}
void ARunner::Dodge_Implementation(FVector Direction)
{
    auto* Move=GetCharacterMovement();
    if(!Active||Bound()||Fading>0||Helping.IsValid()||Tumble>0||RollCooldown>0||Skid>.8f||Direction.ContainsNaN()||!Move->IsMovingOnGround())return;
    Direction=Direction.GetSafeNormal2D();
    if(Direction.IsNearlyZero())return;
    StopTending();
    // Out of breath it is still possible, but it is a slow and heavy thing.
    RollSpan=Spry(Strain::Roll)?.83f:1.2f;DodgeAxis=Direction;Tumble=RollSpan;RollCooldown=RollSpan+.23f;Skid=0;Spend(Strain::Roll);
    Reload=0;FastRun=Aiming=false;
    Crouch();SendNoise(Strain::Of(Strain::Roll).Heard);
    Move->Velocity=DodgeAxis*(RollSpan>1?300.:409.);ForceNetUpdate();
    if(FParse::Param(FCommandLine::Get(),TEXT("DustwakeTest")))UE_LOG(LogTemp,Display,TEXT("CROWN dodge start %s cost=22"),*DodgeAxis.ToString());
}

void ARunner::Kinetics(float D)
{
    auto* Move=GetCharacterMovement();
    const bool Rolling=IsRolling(),Slide=Skid>0;
    auto Follow=[D](float A,float B,float Rate){return FMath::Lerp(A,B,1.f-FMath::Exp(-D*Rate));};
    CrouchBlend=Follow(CrouchBlend,(bIsCrouched||Slide||Rolling)?1.f:0.f,16.5f);
    // Keep the weight low through the short interval between a slide
    // and the next action. The simulation can accept movement immediately.
    SlideBlend=Follow(SlideBlend,Slide?1.f:0.f,Slide?18.f:Rolling?17.f:6.3f);
    const float Dip=Rolling?FMath::SmoothStep(0.f,.21f,RollPhase())*(1.f-FMath::SmoothStep(.61f,.95f,RollPhase())):0.f;
    HipDip=Follow(HipDip,Dip,21.f);
    const float Tilt=FVector::DotProduct(DodgeAxis,GetActorRightVector());
    RollBank=Follow(RollBank,Rolling?(Tilt*6.f+3.f)*FMath::Sin(PI*RollPhase()):0.f,15.f);
    const float Speed=GetVelocity().Size2D();
    const bool Ground=Move->IsMovingOnGround();
    const FVector Local=GetActorRotation().UnrotateVector(GetVelocity());
    const float ForwardAccel=float((GetVelocity()-Feel.Velocity).Dot(GetActorForwardVector()))/FMath::Max(D,.006f);
    Feel.Velocity=GetVelocity();
    Feel.Brake=Follow(Feel.Brake,Ground?FMath::Clamp(-ForwardAccel/3800.f,-1.f,1.f):0.f,14.f);
    SpeedBlend=Follow(SpeedBlend,Ground?Speed:0.f,17.f);
    RunBlend=Follow(RunBlend,Ground&&FastRun&&!Rolling&&!Slide?FMath::SmoothStep(338.f,618.f,Speed):0.f,10.4f);
    Lean=Follow(Lean,FMath::Clamp(float(Local.Y*.011),-5.5f,5.5f),11.f);
    // Somebody whose legs still have current in them does not run anywhere.
    const float TargetSpeed=Fading>0?84.f:(Jolt>0?205.f:FastRun?636.f:Aiming||Heal>0?249.f:Squeezed?330.f:414.f)*Nimble()/(Carries()?1+Carries()->Sort().Kilos*.011f:1.f);
    Move->MaxWalkSpeed=Follow(Move->MaxWalkSpeed,TargetSpeed,19.f);
    const float RollSpeed=(384.f+249.f*FMath::Sin(PI*RollPhase())-148.f*FMath::SmoothStep(.64f,1.f,RollPhase()))*(RollSpan>1?.7f:1.f)*(1-.12f*Burden());
    Move->MaxWalkSpeedCrouched=Fading>0?84.f:Rolling?RollSpeed:Slide?FMath::Max(Glide,140.f):163.f;
    Move->JumpZVelocity=Winded?455.f:525.f*(1-.08f*Burden());
    Move->MaxAcceleration=Rolling?6200.f:Slide?2500.f:FastRun?3170.f:Aiming?3470.f:3720.f;
    Move->GroundFriction=Slide?2.2f:Rolling?8.f:FastRun?5.55f:8.4f;       // little grip: a slide turns slowly
    Move->BrakingFriction=!Ground?.10f:Rolling?1.6f:Slide?.65f:FastRun?1.2f:1.74f;       // and nobody brakes in the air
    Move->BrakingDecelerationWalking=Slide?1200.f:FastRun?2390.f:2690.f;
    const float Heading=GetActorRotation().Yaw;
    const float Spin=HasYaw?FRotator::NormalizeAxis(Heading-LastBodyYaw)/FMath::Max(D,.006f):0.f;
    HasYaw=true;LastBodyYaw=Heading;
    TurnLoad=Follow(TurnLoad,FMath::Clamp(Spin*.044f,-12.f,12.f),12.f);
    Backlag=Follow(Backlag,TurnLoad,8.f);
    const auto Pos=GetActorLocation();
    const float Distance=Feel.Set?FMath::Min(float(FVector::Dist2D(Pos,Feel.LastPos)),Speed*D+3.f):0.f;
    Feel.LastPos=Pos;Feel.Set=Active;
    Feel.FootAge+=D;
    const bool Moving=Ground&&!Slide&&!Rolling&&Speed>15&&Active&&!Fading;
    const float WalkStride=FMath::Lerp(98.f,153.f,FMath::SmoothStep(180.f,414.f,Speed));
    const float Stride=bIsCrouched?89.f:FMath::Lerp(WalkStride,203.f,FMath::SmoothStep(414.f,636.f,Speed));
    const float Before=TravelPhase;
    if(Moving)TravelPhase+=Distance/(2*Stride);
    const int Plant=FMath::FloorToInt(2*TravelPhase-.105f);
    if(Moving&&Plant>FMath::FloorToInt(2*Before-.105f)&&Feel.FootAge>.184f){
        ChoirMix::Step(this,Plant,bIsCrouched);Tread();
        Feel.FootAge=0;
    }
    Step=TravelPhase*2*PI;
    Feel.Load=Follow(Feel.Load,0,10.f);
    Feel.Turn=FMath::FInterpTo(Feel.Turn,TurnLoad,D,10.f);
    if(Active&&!Fading&&GetNetMode()!=NM_DedicatedServer){
        const bool Own=Ear::Of(this)!=nullptr;
        auto Sound=[&](int Slot,float Gain){if(!Own)ChoirMix::FieldCue(this,Pos,Slot,1080,Gain);};
        const int K=(FootCycle*7+Feel.Cycle)%4;
        if(Feel.Walking&&!Moving&&!Rolling&&!Slide&&Ground&&Feel.FootAge>.138f){
            Ear::Move(this,Ear::Halt);Sound(376+K,.16f);Sound(372+K,.12f);
        }
        if(!Moving&&Ground&&!Rolling&&!Slide&&FMath::Abs(TurnLoad)>6.5f&&Feel.StepOff<=0){
            Ear::Move(this,Ear::Turn);Sound(376+K,.19f);Feel.StepOff=.48f;
        }
        Feel.StepOff=FMath::Max(0.f,Feel.StepOff-D);
        if(Feel.WasLow!=bool(bIsCrouched)&&!Rolling&&!Slide){Ear::Move(this,Ear::Stoop,bIsCrouched?1.f:.75f);Sound(372+K,bIsCrouched?.225f:.17f);}
        if(!Ground&&!Feel.Air&&GetVelocity().Z>120){Ear::Move(this,Ear::Leap);Sound(376+K,.26f);Sound(372+(K+2)%4,.215f);}
        if(Tumble>LastTumble+.08f){Ear::Move(this,Ear::RollIn);Sound(200,.33f);Sound(372+K,.37f);}
        if(Rolling&&LastTumble>.59f*RollSpan&&Tumble<=.59f*RollSpan){Sound(380+K,.46f);Sound(242,.24f);}
        if(Rolling&&LastTumble>.287f*RollSpan&&Tumble<=.287f*RollSpan){Ear::Move(this,Ear::RollOut);Sound(376+(K+2)%4,.32f);Sound(380+K,.28f);}
        if(Skid>LastSkid+.08f){Ear::Move(this,Ear::SlideIn);Sound(201,.45f);Sound(380+K,.37f);Sound(376+K,.38f);}
        if(LastSkid>.44f&&Skid<=.44f&&Slide){Sound(376+(K+1)%4,.4f);Sound(372+K,.21f);}
        const bool Over=ReelTime>0&&!CableOut;
        if(Over&&!Feel.Climbing){Ear::Move(this,Ear::Grab,Climb==Flow::Across?1.1f:.9f);Sound(201,.3f);Sound(376+K,.3f);}
        Feel.Climbing=Over;
        if(Slide&&Ground&&Speed>260){
            // Whatever lies on the floor flies up behind the heel, and it scrapes for as long as it goes on.
            if((Feel.Dust-=D)<=0){
                Feel.Dust=.045f;const FVector Heel=GetActorLocation()-FVector(0,0,GetCapsuleComponent()->GetScaledCapsuleHalfHeight()-4)+SkidDir*34;
                for(TActorIterator<ADistrict> I(GetWorld());I;++I){I->Emit(Heel,Heel-SkidDir*Speed*.2,13,int(Ear::Ground(this,Heel)));break;}
            }
            if((Feel.Scrape-=D)<=0){Feel.Scrape=.27f;if(Skid<LastSkid+.08f)Ear::Move(this,Ear::SlideOn,.35f+.65f*FMath::Clamp(Speed/760.f,0.f,1.f));}
            Feel.Quake=FMath::Max(Feel.Quake,.22f*Speed/760.f);
        }else Feel.Scrape=.3f;
        if(LastSkid>.126f&&Skid<=.126f&&!Rolling){Ear::Move(this,Ear::SlideOut);Sound(376+(K+2)%4,.19f);Sound(242,.19f);}
        Feel.Energy=FMath::Clamp(Feel.Energy+D*(Rolling?.48f:Slide?.33f:RunBlend>.54f?.41f:!Ground?.08f:-.28f),0.f,1.f);
        Feel.Breath-=D;
        if(Feel.Energy>.53f&&Feel.Breath<=0&&!Rolling&&!Slide){
            static constexpr int Order[]={0,1,4,3,2,1,5,3};
            const int Beat=Feel.Cycle++%8;
            Ear::Move(this,Ear::Breath,(.35f+.65f*Feel.Energy)*(Aiming?.5f:1.f));
            Sound(366+Order[Beat],(.006f+.044f*Feel.Energy)*(Aiming?.42f:1.f));
            Feel.Breath=2.24f-.707f*Feel.Energy+(Beat%3)*.142f;
        }
        if(Feel.Air&&Ground)Feel.FootAge=0;
    }
    Feel.Walking=Moving;Feel.Air=!Ground;Feel.WasLow=bIsCrouched;
    LastSkid=Skid;LastTumble=Tumble;
    if(!HasAuthority())return;
    RollCooldown=FMath::Max(0.f,RollCooldown-D);
    if(Slide||Rolling){
        WallClock=Speed<90?WallClock+D:0;
        if(WallClock>.083f||Fading>0||!Ground){
            Skid=0;Tumble=0;
            if(!Fading)UnCrouch();
            ForceNetUpdate();
        }
        else Tumble=FMath::Max(0.f,Tumble-D);
        if(Rolling&&Tumble<=0&&!Fading){UnCrouch();ForceNetUpdate();}
    }else WallClock=0;
}
void ARunner::AnimateBody(float D)
{
    const float Speed=SpeedBlend;
    const auto V=GetActorRotation().UnrotateVector(GetVelocity());
    const bool Downed=Fading>0, Air=(ReelTime>0&&!Towed)||Clings()||GetCharacterMovement()->IsFalling();
    const bool InMotion=Speed>(Playing==0?36.f:14.f)&&!IsRolling()&&Skid<=0;
    TakeoffClock=FMath::Max(0.f,TakeoffClock-D);
    LandingClock=FMath::Max(0.f,LandingClock-D);
    if(Air&&!WasAir&&GetVelocity().Z>90)TakeoffClock=.245f;
    if(!Air&&WasAir)LandingClock=Speed>200?.095f:.236f;
    WasAir=Air;
    int Clip=Downed?8:Air?(TakeoffClock>0?21:FMath::Abs(GetVelocity().Z)<113?22:5):Reload>0?7:
        (LandingClock>0&&!IsRolling()&&Skid<=0)?23:0;
    if(Clip==0&&InMotion){
        const float Heading=V.Rotation().Yaw;
        const int Compass[]={1,9,4,10,2,11,3,12};
        // Hysteresis keeps an analog stick near a sector or gait boundary from swapping clips.
        if(FMath::Abs(FRotator::NormalizeAxis(Heading-45.f*CompassSlot))>30.f)
            CompassSlot=(FMath::RoundToInt(Heading/45.f)+8)%8;
        const bool Walk=bIsCrouched||Speed<(Playing>=13&&Playing<21?331.f:284.f);
        Clip=Walk?13+CompassSlot:Compass[CompassSlot];
    }
    if(Clip>=13&&(!Clips.IsValidIndex(Clip)||!Clips[Clip]))Clip=Air?5:InMotion?1:0;
    if(!Clips.IsValidIndex(Clip)||!Clips[Clip])Clip=1;
    if(Clip!=Playing){
        if(Playing!=-1)CastChecked<UTransitMesh>(GetMesh())->BeginTransition(Clip==7||Downed?.10f:Clip>=21?.078f:InMotion?.145f:.185f);
        Playing=Clip;GetMesh()->PlayAnimation(Clips[Clip],Clip!=7&&Clip!=8&&Clip<21);
        if(InMotion&&!Air&&!Reload&&!Downed&&Clip<21)GetMesh()->SetPosition(FMath::Frac(TravelPhase)*Clips[Clip]->GetPlayLength(),false);
    }
    // A single distance clock drives the authored gait, IK contacts, sound and sway.
    if(InMotion&&!Air&&!Reload&&!Downed&&Clip<21&&Clip!=5){
        GetMesh()->SetPlayRate(0.f);
        GetMesh()->SetPosition(FMath::Frac(TravelPhase)*Clips[Clip]->GetPlayLength(),false);
    }else GetMesh()->SetPlayRate(Clip==7?Clips[7]->GetPlayLength()/LoadSpan():1.f);
}
// The gun follows the solved hands, never the other way round.
void ARunner::FitLoadout(){
    if(Fading>0)return;
    Held->SetRelativeTransform(Feel.Gun);
    PlaceParts(false);
    if(Nurse){const auto* B=GetMesh();Nurse->Place(*this,false,B->GetSocketTransform(TEXT("hand_l")),B->GetSocketTransform(TEXT("lowerarm_r")),B->GetSocketTransform(TEXT("hand_r")));}
}
