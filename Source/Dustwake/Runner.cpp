#include "Nurse.h"
#include "Weight.h"
#include "Crew.h"
#include "Ember.h"
#include "Chain.h"
#include "Carry.h"
#include "Foundry.h"
#include "Strain.h"
#include "Physic.h"
#include "Reclaim.h"
#include "ChoirMix.h"
#include "Earshot.h"
#include "WrenTrack.h"
#include "Works.h"
#include "Rounds.h"
#include "Flow.h"
#include "Site.h"
#include "Front.h"
#include "Mind.h"
#include "Walk.h"
#include "Haul.h"
#include "Counter.h"
#include "Story.h"
#include "Lineup.h"
#include "Showcase.h"
#include "CollisionQueryParams.h"
#include "Animation/AnimSequence.h"
#include "Materials/Material.h"
#include "Camera/CameraTypes.h"
#include "Components/SceneComponent.h"
#include "Components/PoseableMeshComponent.h"

#include "Reel.inl"
ARunner::ARunner(const FObjectInitializer& Init):Super(Init.SetDefaultSubobjectClass<UTransitMesh>(ACharacter::MeshComponentName)){
    PrimaryActorTick.bCanEverTick=true;
    bReplicates=true;bAlwaysRelevant=true;bUseControllerRotationYaw=true;
    GetCapsuleComponent()->InitCapsuleSize(38,94);
    GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
    GetMesh()->SetRelativeLocationAndRotation(FVector(0,0,-94),FRotator(0,-90,0));
    GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    GetCharacterMovement()->GetNavAgentPropertiesRef().bCanCrouch=true;
    GetCharacterMovement()->MaxWalkSpeedCrouched=235;
    GetCharacterMovement()->JumpZVelocity=525;                   // about a metre. Everything higher is climbed, Flow.cpp
    GetCharacterMovement()->GravityScale=1.38;
    GetCharacterMovement()->SetCrouchedHalfHeight(60.f);
    GetCharacterMovement()->MaxStepHeight=38.f;                  // the same as in Walk.cpp
    GetCharacterMovement()->PerchRadiusThreshold=10.f;           // the last hand's breadth of the body does not hold on to an edge
    GetCharacterMovement()->bUseSeparateBrakingFriction=true;
    GetCharacterMovement()->BrakingFriction=3.6f;
    GetCharacterMovement()->BrakingFrictionFactor=1.f;
    GetCharacterMovement()->AirControl=.34f;
    GetCharacterMovement()->MaxAcceleration=3200;
    GetCharacterMovement()->BrakingDecelerationWalking=2400;
    SetNetUpdateFrequency(42);
}
void ARunner::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ARunner,Active);
    DOREPLIFETIME(ARunner,Truce);
    DOREPLIFETIME(ARunner,Calls);
    DOREPLIFETIME(ARunner,CrewId);
    DOREPLIFETIME(ARunner,Alias);DOREPLIFETIME(ARunner,Crest);DOREPLIFETIME_CONDITION(ARunner,Medals,COND_OwnerOnly);
    DOREPLIFETIME(ARunner,SaidReady);
    DOREPLIFETIME(ARunner,Fading);
    DOREPLIFETIME(ARunner,Recovery);DOREPLIFETIME(ARunner,Rescue);
    DOREPLIFETIME(ARunner,Buffer);DOREPLIFETIME(ARunner,Coat);
    DOREPLIFETIME(ARunner,Spent);
    DOREPLIFETIME(ARunner,SuitColor);
    DOREPLIFETIME(ARunner,Tool);
    DOREPLIFETIME(ARunner,Hp);
    DOREPLIFETIME(ARunner,Maximum);
    DOREPLIFETIME(ARunner,Magazine);
    DOREPLIFETIME(ARunner,Reserve);
    DOREPLIFETIME_CONDITION(ARunner,Satchel,COND_OwnerOnly);DOREPLIFETIME(ARunner,Tending);DOREPLIFETIME(ARunner,HpDue);DOREPLIFETIME(ARunner,PlateDue);DOREPLIFETIME_CONDITION(ARunner,Canned,COND_OwnerOnly);
    DOREPLIFETIME(ARunner,Bands);DOREPLIFETIME(ARunner,Falls);DOREPLIFETIME(ARunner,FadeSpan);DOREPLIFETIME(ARunner,Steady);
    DOREPLIFETIME(ARunner,Cargo);DOREPLIFETIME(ARunner,Digging);DOREPLIFETIME(ARunner,DigAct);
    DOREPLIFETIME_CONDITION(ARunner,Things,COND_OwnerOnly);DOREPLIFETIME_CONDITION(ARunner,Dig,COND_OwnerOnly);
    DOREPLIFETIME(ARunner,Value);
    DOREPLIFETIME(ARunner,Capacity);
    DOREPLIFETIME(ARunner,Kills);
    DOREPLIFETIME(ARunner,ContractId);DOREPLIFETIME_CONDITION(ARunner,Learned,COND_OwnerOnly);DOREPLIFETIME_CONDITION(ARunner,Reading,COND_OwnerOnly);
    DOREPLIFETIME(ARunner,Boss);
    DOREPLIFETIME(ARunner,Archive);
    DOREPLIFETIME(ARunner,LampOn);DOREPLIFETIME(ARunner,FastRun);
    DOREPLIFETIME(ARunner,Aiming);
    DOREPLIFETIME(ARunner,TimeLeft);
    DOREPLIFETIME(ARunner,Rides);
    DOREPLIFETIME(ARunner,Reload);
    DOREPLIFETIME(ARunner,Lift);
    DOREPLIFETIME(ARunner,Scan);
    DOREPLIFETIME(ARunner,Pulse);
    DOREPLIFETIME(ARunner,Stamina);DOREPLIFETIME(ARunner,Winded);DOREPLIFETIME(ARunner,Stowed);DOREPLIFETIME(ARunner,Stagger);DOREPLIFETIME(ARunner,RollSpan);
    DOREPLIFETIME(ARunner,Skid);
    DOREPLIFETIME(ARunner,Glide);
    DOREPLIFETIME(ARunner,Climb);
    DOREPLIFETIME(ARunner,ClimbRise);
    DOREPLIFETIME(ARunner,ClimbPace);
    DOREPLIFETIME(ARunner,Lip);
    DOREPLIFETIME(ARunner,Signature);DOREPLIFETIME(ARunner,Slung);
    DOREPLIFETIME(ARunner,RelayDrive);
    DOREPLIFETIME(ARunner,ChargeHits);
    DOREPLIFETIME(ARunner,ReelOrigin);
    DOREPLIFETIME(ARunner,ReelGoal);
    DOREPLIFETIME(ARunner,ReelSpan);
    DOREPLIFETIME(ARunner,ReelHop);
    DOREPLIFETIME(ARunner,ReelTime);
    DOREPLIFETIME(ARunner,ReelCooldown);
    DOREPLIFETIME(ARunner,CableOut);
    DOREPLIFETIME(ARunner,ChainKind);DOREPLIFETIME(ARunner,ChainCount);DOREPLIFETIME(ARunner,ChainHolds);
    DOREPLIFETIME(ARunner,ChainEnd);DOREPLIFETIME(ARunner,ChainPrey);
    DOREPLIFETIME(ARunner,Towed);DOREPLIFETIME(ARunner,Jolt);
    DOREPLIFETIME(ARunner,Stations);
    DOREPLIFETIME(ARunner,Carried);
    DOREPLIFETIME(ARunner,Kit);
    DOREPLIFETIME(ARunner,Shuts);
    DOREPLIFETIME(ARunner,Calibre);
    DOREPLIFETIME(ARunner,Tumble);
    DOREPLIFETIME(ARunner,DodgeAxis);
    DOREPLIFETIME(ARunner,SkidDir);
    DOREPLIFETIME(ARunner,Heal);
}
void ARunner::BeginPlay(){
    Super::BeginPlay();
    OnRep_Active();
    if(GetNetMode()!=NM_DedicatedServer){
        PutOn();
        GetMesh()->SetAnimationMode(EAnimationMode::AnimationSingleNode);
        GetMesh()->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
        for(const TCHAR* Name:{TEXT("MF_Rifle_Idle_ADS"),TEXT("Jog/MF_Rifle_Jog_Fwd"),TEXT("Jog/MF_Rifle_Jog_Bwd"),TEXT("Jog/MF_Rifle_Jog_Left"),TEXT("Jog/MF_Rifle_Jog_Right"),TEXT("Jump/MM_Rifle_Jump_Fall_Loop"),TEXT("Walk/MF_Rifle_Walk_Fwd"),TEXT("MM_Rifle_Reload"),TEXT("../Death/MM_Death_Front_01")}){
            FString File=Name;
            if(File.StartsWith(TEXT("../Death"))){Clips.Add(LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Characters/Mannequins/Anims/Death/MM_Death_Front_01.MM_Death_Front_01")));continue;}
            FString Base=FPaths::GetCleanFilename(File);
            Clips.Add(LoadObject<UAnimSequence>(nullptr,*(TEXT("/Game/Characters/Mannequins/Anims/Rifle/")+File+TEXT(".")+Base)));
        }
        for(const TCHAR* Extra:{TEXT("Fwd_Right"),TEXT("Bwd_Right"),TEXT("Bwd_Left"),TEXT("Fwd_Left")}){
            const FString Name=FString(TEXT("MF_Rifle_Jog_"))+Extra;
            Clips.Add(LoadObject<UAnimSequence>(nullptr,*(TEXT("/Game/Characters/Mannequins/Anims/Rifle/Jog/")+Name+TEXT(".")+Name)));
        }
        // The eight slow-direction cycles share the rifle stance with the jog family.
        for(const TCHAR* Direction:{TEXT("Fwd"),TEXT("Fwd_Right"),TEXT("Right"),TEXT("Bwd_Right"),TEXT("Bwd"),TEXT("Bwd_Left"),TEXT("Left"),TEXT("Fwd_Left")}){
            const FString Name=FString(TEXT("MF_Rifle_Walk_"))+Direction;
            Clips.Add(LoadObject<UAnimSequence>(nullptr,*(TEXT("/Game/Characters/Mannequins/Anims/Rifle/Walk/")+Name+TEXT(".")+Name)));
        }
        for(const TCHAR* Stage:{TEXT("Start"),TEXT("Apex"),TEXT("Fall_Land")}){
            const FString Name=FString(TEXT("MM_Rifle_Jump_"))+Stage;
            Clips.Add(LoadObject<UAnimSequence>(nullptr,*(TEXT("/Game/Characters/Mannequins/Anims/Rifle/Jump/")+Name+TEXT(".")+Name)));
        }
        Flare=NewObject<UPointLightComponent>(this);Flare->SetupAttachment(RootComponent);
        Flare->SetLightColor(DW::C(0xFFC687));Flare->SetAttenuationRadius(390);Flare->SetIntensity(0);Flare->SetCastShadows(false);Flare->RegisterComponent();
        Held=DW::Root(this,RootComponent);
        ViewGear=DW::Root(this,RootComponent);
        BuildGuns();
        Chain=MakeShared<FChainRig>(this);Nurse=MakeShared<FNurse>(this);Swings=MakeShared<FWeight>();
        Appearance();
    }
}
void ARunner::EndPlay(const EEndPlayReason::Type Reason){
    if(HasAuthority())BreakLink();
    if(VoiceOut)VoiceOut->Stop();
    Super::EndPlay(Reason);
}
// Exact critically damped response for a held input. Reversals keep momentum
// without delaying look input or depending on the number of render ticks.
static void LensResponse(float& X,float& V,float Goal,float Rate,float Seconds){
    const float Error=X-Goal,Power=V+Rate*Error,Weight=FMath::Exp(-Rate*Seconds);
    X=Goal+(Error+Power*Seconds)*Weight;
    V=(V-Rate*Power*Seconds)*Weight;
    if(FMath::Abs(X-Goal)<.0001f&&FMath::Abs(V)<.004f){X=Goal;V=0;}
}
static FVector ShoulderOffset(bool Left,float Focus,float Low,float Run=0)
{
    const double Blend=FMath::SmoothStep(0.f,1.f,Focus);
    const double Sign=Left?-1.:1.;
    // Far enough back to see the whole courier move, close over the shoulder to shoot.
    return FMath::Lerp(FVector(-248.-14.*Low-44.*Run,Sign*(63.+4.*Low+3.*Run),20.+8.*Low-9.*Run),FVector(-118.,Sign*43.,3.),Blend);
}
// The visible centre and the trace share the same recoil, including while the sight settles.
FRotator ARunner::HeldAim() const{
    FRotator Look=GetViewRotation();
    Look.Pitch=FMath::Clamp(FRotator::NormalizeAxis(Look.Pitch)+Rise+Kick*.205+LandOffset*.155+Feel.Weave.Y+Feel.Blow.Y,-86.,86.);
    Look.Yaw+=SidePull+Feel.Weave.X+Feel.Blow.X;
    return Look;
}
// Half the cone a round can leave in, in radians. The crosshair draws exactly this, and Discharge() shoots exactly this.
float ARunner::Spread() const{
    const auto& H=Gear().Hand;
    // One's own sights count as far as they are up. Of everybody else the server only knows that they are aiming.
    const float A=Mine()?FMath::SmoothStep(.45f,.96f,AimEase):Aiming?1.f:0.f;
    const bool Off=GetCharacterMovement()->IsFalling(),Low=bIsCrouched&&Skid<=0,Pellets=Tool==1;
    // A slide is smooth, the gun lies quieter in it than at a walk.
    const float Walk=Skid>0?.4f:FMath::Min(1.5f,float(GetVelocity().Size2D())/FMath::Lerp(414.f,249.f,A));
    const bool Flywheel=Arsenal::Settles(GunId());const float Open=Flywheel?1-H.Wide(WrenHeat):H.Wide(WrenHeat);
    float Hip=H.Hip+H.Step*Walk+H.Most*Open+(Off?Pellets?.8f:2.2f:0.f)+(LandingClock>0?.6f:0.f);
    float Eye=H.Sight+H.Sway*Walk+H.Top*Open+(Off?Pellets?.5f:1.3f:0.f)+(LandingClock>0?.3f:0.f);
    // One hand on the chain, one on the gun.
    if(Clings()){Hip+=Pellets?.5f:1.3f;Eye+=Pellets?.3f:.42f;}
    // The shutter of the PRISM: what is left is one line, and only somebody who runs about or hangs in the air can still make it miss.
    if(Prism()){Hip=FMath::Lerp(Hip,.45f+.55f*Walk+(Off?1.6f:0.f),Focus);Eye=FMath::Lerp(Eye,.22f*Walk+(Off?.9f:0.f),Focus);}
    return FMath::DegreesToRadians(FMath::Lerp(Hip,Eye,A)*(Low&&!Pellets?Flywheel?.45f:.72f:1.f)*(Timmy()&&RelayDrive?1.15f:1.f));
}
// The hand that pulls against a climbing gun takes the climb back. What it has taken does not come a second time when the gun settles.
void ARunner::Counter(float& Across,float& Up){
    auto Take=[](float& Off,float& Hand){if(Off*Hand>=0)return;const float T=FMath::Min(FMath::Abs(Off),FMath::Abs(Hand))*(Hand<0?-1.f:1.f);Off+=T;Hand-=T;};
    Take(Rise,Up);Take(SidePull,Across);
}
// Nobody holds a gun quite still. The dot wanders a little with the breath and with every step, and the round goes where the dot is.
void ARunner::WeaveTick(){
    if(!Mine()||AimEase<.02f){Feel.Weave=FVector2D::ZeroVector;return;}
    const double T=GetWorld()->GetTimeSeconds(),Walk=FMath::Min(1.f,SpeedBlend/249.f),Low=bIsCrouched?.5:1,Long=GunId()==2?1.5:Gear().Gun.Weight;
    Feel.Weave=FVector2D(.030*Low*Long*FMath::Sin(T*1.31)+.115*Walk*FMath::Cos(Step),.038*Low*Long*FMath::Sin(T*1.93+.6)+.075*Walk*FMath::Sin(2*Step-.5))*AimEase;
}
void ARunner::CalcCamera(float Dt,FMinimalViewInfo& View){
    auto* Viewer=Cast<ARelayPilot>(Controller);
    if(Viewer&&Viewer->Screen==7&&!Active){
        auto& Fit=Viewer->Deck;
        const int Look=Fit.Style+Fit.Carry*3;
        if(SuitColor!=Look){SuitColor=Look;Appearance();}
        Reveal(true);
        Held->SetVisibility(true,true);ViewGear->SetVisibility(false,true);Arms->SetVisibility(false);
        Fit.Focus=FMath::FInterpTo(Fit.Focus,Fit.Spin,Dt,8.f);
        const FVector Axis=FRotator(0,Fit.Focus,0).Vector();
        FVector Center=GetActorLocation()+FVector(0,0,Fit.Zoom?44.:0.);
        View.Location=Center+Axis*(Fit.Zoom?165.:345.)+FVector(0,0,8);
        View.Rotation=(Center-View.Location).Rotation();View.Rotation.Yaw-=13.f;View.FOV=66;
        if(Flare){
            Flare->SetWorldLocation(Center+Axis.RotateAngleAxis(32,FVector::UpVector)*138.+FVector(0,0,89));
            Flare->SetLightColor(DW::C(0xFFF2DB));Flare->SetIntensity(13600*Site::Glow());
        }
        return;
    }
    // Behind the pages between two runs the building drifts by.
    if(Viewer&&!Active&&Viewer->Screen){
        float Dim=0;
        if(Viewer->Screen==11){FShowcase::Shot(View.Location,View.Rotation,View.FOV);View.bUseFirstPersonParameters=false;Feel.Camera=-1;return;}
        if(Front::Shot(GetWorld()->GetTimeSeconds(),View.Location,View.Rotation,View.FOV,Dim)){View.bUseFirstPersonParameters=false;Feel.Camera=-1;return;}
    }
    // The crew stands at its gate and waits: one sees the people one goes in with, and oneself among them.
    if(Viewer&&Waits()){
        Lineup::Shot(this,View.Location,View.Rotation,View.FOV);View.bUseFirstPersonParameters=false;Feel.Camera=-1;
        Reveal(true);if(Held)Held->SetVisibility(true,true);
        if(ViewGear&&Arms){ViewGear->SetVisibility(false,true);Arms->SetVisibility(false);}
        return;
    }
    const FRotator Dir=HeldAim();
    const FVector EyePos=ViewOrigin();
    const float Target=(ThirdPerson||Fading>0)?1.f:0.f;
    const float Side=Left?-1.f:1.f;
    const bool First=Feel.Camera<0||Feel.CameraActive!=Active;
    const float Tick=FMath::Min(.0667f,Dt);
    if(First){
        Feel.Camera=Target;Feel.CameraSide=Side;Feel.Boom=1;
        Feel.CameraActive=Active;Feel.BodyShown=Target>.5f;
    }
    if(First){
        Feel.SideSpeed=Feel.AimSpeed=Feel.ViewSpeed=0;
        Feel.ViewAim=AimEase;Feel.FollowZ=EyePos.Z;
    }
    LensResponse(Feel.CameraSide,Feel.SideSpeed,Side,19.5f,Tick);
    // A light gun is at the eye in an eighth of a second, the long rifle needs nearly twice that.
    LensResponse(Feel.ViewAim,Feel.AimSpeed,Zoom&&!Fading?1.f:0.f,25.f/Gear().Gun.Weight,Tick);
    // A bounded phase keeps the pull back and the push in symmetric. The
    // short velocity ramp lets V reverse mid-travel without snapping.
    const float Speed=(Target-Feel.Camera)>0?1.90f:Target==Feel.Camera?0.f:-1.90f;
    const float LastSpeed=Feel.ViewSpeed;
    Feel.ViewSpeed=FMath::FInterpConstantTo(LastSpeed,Speed,Tick,40.f);
    Feel.Camera=FMath::Clamp(Feel.Camera+(LastSpeed+Feel.ViewSpeed)*.5f*Tick,0.f,1.f);
    if(Feel.Camera==0||Feel.Camera==1)Feel.ViewSpeed=0;
    const float U=Feel.Camera,Blend=FMath::SmoothStep(0.f,1.f,U),Lens=Feel.ViewAim;
    Feel.Dash=FMath::Lerp(Feel.Dash,RunBlend,1.f-FMath::Exp(-Tick*6.45f));
    const bool Shoulder=U>.0001f;
    FVector P=EyePos;
    if(Shoulder){
        // Pass *beside* the head. Complete the forward motion first, then
        // ease inboard. Both endpoints have zero velocity on all three axes.
        FVector Swing=ShoulderOffset(false,Lens,FMath::Max(HipDip,SlideBlend*.77f),Feel.Dash);
        const float Dolly=FMath::SmoothStep(.396f,1.f,U);
        const float Cross=FMath::SmoothStep(0.f,.533f,U);
        const float Swell=Cross*(1-Dolly);
        Swing.X=Swing.X*Dolly+12.*Swell;
        Swing.Y=(Swing.Y*Dolly+68.*Swell)*Feel.CameraSide;
        // Briefly clear the crown when traversing the centre in ADS.
        const double Crown=FMath::Square(1.f-FMath::Square(Feel.CameraSide));
        Swing.Z=Swing.Z*Dolly+9.*Swell+(9.+13.*Lens)*Crown*Dolly;
        const FVector Arm=Dir.RotateVector(Swing);
        FHitResult Hit;FCollisionQueryParams Q(NAME_None,false,this);
        const bool Blocked=GetWorld()->SweepSingleByChannel(Hit,EyePos,EyePos+Arm,FQuat::Identity,ECC_Camera,FCollisionShape::MakeSphere(12),Q);
        const float Clear=Blocked?FMath::Max(0.f,float(Hit.Time)-.015f):1.f;
        // Immediate collision retraction, damped recovery from walls and railings.
        Feel.Boom=FMath::Min(Clear,FMath::Lerp(Feel.Boom,Clear,1.f-FMath::Exp(-Tick*10.f)));
        P=EyePos+Arm*Feel.Boom;
    }else Feel.Boom=1;
    // Suppress floor steps and capsule height jitter without filtering jumps.
    const float TravelZ=FMath::Abs(GetVelocity().Z);
    Feel.FollowZ=FMath::Lerp(Feel.FollowZ,float(EyePos.Z),1.f-FMath::Exp(-Tick*(TravelZ>45?36.f:16.f)));
    Feel.FollowZ=FMath::Clamp(Feel.FollowZ,float(EyePos.Z)-7.f,float(EyePos.Z)+7.f);
    P.Z+=(Feel.FollowZ-EyePos.Z)*Blend*Feel.Boom;
    const float StrideMotion=FMath::SmoothStep(40.f,430.f,SpeedBlend)*(1-AimEase)*(1-SlideBlend)*(1-HipDip);
    const float Settle=-FMath::Lerp(3.25f,2.1f,Blend)*Feel.Load+StrideMotion*(.52f*FMath::Sin(2*Step-.46f)-.26f*FMath::Sin(Step))-.89f*Feel.Brake;
    // How much the picture is thrown about belongs to whoever sits in front of it.
    const float Shakes=Viewer&&Viewer->Profile?FMath::Clamp(Viewer->Profile->Shake,0.f,1.f):1.f;
    P+=FVector(0,0,Settle*(.3f+.7f*Shakes)-Feel.Slump*(.4f+.6f*Shakes));
    // The first two seconds of a run: up from one knee.
    if(Landed<1.9f)P.Z-=(1-Blend)*46*FMath::Square(1-FMath::SmoothStep(0.f,1.9f,Landed));
    P+=Dir.RotateVector({-Feel.Impulse*(1.05+1.60*Blend),StrideMotion*.41*FMath::Cos(Step)+Feel.YawJolt*.49,.47*Feel.Impulse});
    if(FParse::Param(FCommandLine::Get(),TEXT("DustwakeSurvey"))&&Shoulder)P=EyePos+Dir.RotateVector(FVector(-390,111,14));
    // On the chain one swings, less and less.
    const double Sways=Cling*Shakes*(.35+1.15*FMath::Exp(-HangClock*.7)),Beat_=HangClock*2.3;
    if(Cling>.01f)P+=Dir.RotateVector(FVector(1.2*FMath::Sin(Beat_*.71),3.4*FMath::Sin(Beat_),-1.1*FMath::Abs(FMath::Cos(Beat_)))*Sways);
    const double Rumble=Shakes*Feel.Quake*FMath::Sin(GetWorld()->GetTimeSeconds()*43.);
    Feel.Quake*=FMath::Exp(-Tick*6.5f);
    P.Z+=2.1*Rumble;
    Feel.ShotEye=P;if(Viewer&&!Front::InPage())Viewer->Picture();
    View.Location=P;View.Rotation=Dir;View.Rotation.Roll+=.5*Rumble+1.7*Sways*FMath::Sin(Beat_-.5);
    View.Rotation.Roll+=Feel.YawJolt*(.55f-.22f*Blend)+RollImpulse-Lean*.12f-Feel.Turn*.037f-SlideBlend*3.4f*(1.f-.45f*Lens)+RollBank*(.74f-.58f*Blend);
    {
        // Over something: the head goes down to the planted hand and comes up again behind it.
        const float Over=ReelTime>0&&!CableOut&&ReelSpan>0?FMath::Sin(PI*(1.f-ReelTime/ReelSpan))*(Climb==Flow::Across?1.f:.62f):0.f;
        Feel.Haul=FMath::FInterpTo(Feel.Haul,Over,Tick,15.f);
        View.Rotation.Roll+=Feel.Reel*(.25f+.75f*Shakes)-6.5f*Feel.Haul;View.Rotation.Pitch-=5.f*Feel.Haul;
    }
    if(Fading>0){
        // Follow the body rather than the capsule while the fall animation shifts the torso.
        const FVector Look=GetMesh()->GetSocketLocation(TEXT("spine_03"))+FVector(0,0,21);
        const FVector Desired=Look+FRotator(0,Dir.Yaw,0).RotateVector(FVector(-273,119,170));
        FHitResult Block;
        P=GetWorld()->SweepSingleByChannel(Block,Look,Desired,FQuat::Identity,ECC_Camera,FCollisionShape::MakeSphere(13),FCollisionQueryParams(NAME_None,false,this))?Block.Location:Desired;
        View.Location=P;View.Rotation=(Look+FVector(0,0,39)-P).Rotation();
    }
    const auto& Gun=Gear().Gun;
    const float Sees=Viewer&&Viewer->Profile?FMath::Clamp(Viewer->Profile->Lens,60.f,120.f):90.f;
    View.FOV=FMath::Lerp(Sees-14.f*Blend,FMath::Lerp(Gun.Zoom,FMath::Max(Gun.Zoom,44.f),Blend),Lens)+(Feel.Dash*4.6f+ReelBlend*(CableOut?5.f:2.f)+SlideBlend*(1.5f+5.5f*FMath::Clamp((Glide-300.f)/560.f,0.f,1.f))+HipDip*1.1f)*(1.f-.8f*Lens)
        -.62f*FMath::Min(2.f,Kick)*(1.f-.5f*Lens);
    const float Radius=FVector::Dist(P,EyePos);
    // A close wall can also force the viewpoint inside the character.
    const bool Body=Fading>0||(U>.443f&&Radius>(Feel.BodyShown?43.f:49.f));
#if !UE_BUILD_SHIPPING
    if(Viewer&&FParse::Param(FCommandLine::Get(),TEXT("ViewStudy"))&&Active)
        UE_LOG(LogTemp,Display,TEXT("LENS t=%.4f u=%.4f side=%.4f ads=%.4f arm=%.2f clear=%.4f body=%d fov=%.3f"),Viewer->DemoElapsed,U,Feel.CameraSide,Lens,Radius,Feel.Boom,int(Body),View.FOV);
#endif
    if(Body!=Feel.BodyShown&&FParse::Param(FCommandLine::Get(),TEXT("DistrictLine")))
        UE_LOG(LogTemp,Display,TEXT("SQUALL view body=%d arm=%.2f blend=%.3f"),int(Body),FVector::Dist(P,EyePos),Blend);
    Feel.BodyShown=Body;
    Reveal(Body&&Active);
    if(Held)Held->SetVisibility(Body&&Active&&!Fading,true);
#if !UE_BUILD_SHIPPING
    // A separate tracking camera for inspecting hand placement, ground contact and the clip.
    // It never drives the controller's aim, character transforms, or shot selection.
    if(Body&&Viewer&&FParse::Param(FCommandLine::Get(),TEXT("CheckHands"))&&FParse::Param(FCommandLine::Get(),TEXT("DistrictLine"))){
        const double t=Viewer->DemoElapsed;
        const double Detail=FMath::SmoothStep(8.41,9.59,t);
        const FVector Root=GetActorLocation();
        const FVector Center=Root+FVector(9.+21.*Detail,8.*Detail,4.+35.*Detail+SlideBlend*(-19.)-HipDip*12.);
        // Stay forward of the left elbow as the player pivots, so the pack
        // cannot obscure the catch and the magazine during inspection.
        const double Angle=FMath::Lerp(FMath::Lerp(-77.,-97.,FMath::SmoothStep(1.8,5.5,t)),-35.,Detail);
        const FVector C=Center+FRotator(0,Angle,0).Vector()*(255.-155.*Detail)+FVector(0,0,23.+17.*Detail);
        View.Location=C;
        View.Rotation=(Center-C).Rotation();
        View.FOV=78.f-Detail*13.f;
    }
#endif
    if(ViewGear&&Arms){
        const bool Near=!Body&&Active&&!Fading;
        const float A=FMath::SmoothStep(0.f,1.f,Lens),Off=1.f-A;
        // The scope of the long rifle fills the whole view, so the gun around it is put away. Display.cpp draws the glass.
        const bool Scoped=GunId()==2&&Lens>.86f;
        // Mending: with both hands busy the gun goes the same way, to hang on its strap. With one hand it only moves aside.
        const float Give=FMath::SmoothStep(0.f,1.f,FMath::Clamp(Feel.Tend-ReelBlend,0.f,1.f)),Hung=Nurse&&Nurse->Slung()?Give:0.f,Aside=Give-Hung;
        const float Away=FMath::Max(FMath::SmoothStep(0.f,1.f,StowBlend),Hung);const bool Gone=StowBlend>.97f||Hung>.97f;                  // the gun on the back: it goes down out of the picture, and the hands with it
        ViewGear->SetVisibility(Near&&!Scoped&&!Gone,true);Arms->SetVisibility(Near&&!Scoped&&(!Gone||(RunBlend>.03f&&Hung<.03f)||ReelBlend>.03f||Give>.03f));
        const FRotator Change=(Dir-PreviousEye).GetNormalized();PreviousEye=Dir;
        if(First||!Near)Swings->Still();Swings->Tick(*this,Change,A,FMath::Min(.0667f,Dt));const FVector Hung_=Swings->At,Nod=Swings->Tip;      // everything that weight does to it, Weight.cpp
        const FQuat Look=View.Rotation.Quaternion();
        const double T=LoadPhase(),Time=GetWorld()->GetTimeSeconds();
        const float Work=Reload>0?float(Carry::Ease(0,.12,T)*(1-Carry::Ease(.85,1,T))):0.f;
        const float Busy=FMath::Clamp(ReelBlend*(1-.94f*Cling),0.f,1.f);
        const float Drawing=FMath::SmoothStep(0.f,.33f,DrawPulse);
        const float Run=RunBlend*Off*(1-Work)*(1-FMath::Max(Busy,Give));
        const float Walk=FMath::Clamp(SpeedBlend/535.f,0.f,1.f)*(1-A*.93f)*(1-SlideBlend)*(1-HipDip)*(1+1.25f*Run);
        const float Check=FMath::Max(FMath::SmoothStep(0.f,1.f,Inspect)*Off*(1-Work),.53f*FMath::Sin(PI*Feel.ClipTime/.59f));
        const float Sway=StrafeLoad*(1.f-.83f*A),Arc=FMath::Sin(PI*A);
        // Eye space: ahead, right, up. From the hip to the sights, then everything the body does to them.
        FVector At=FMath::Lerp(FVector(33,12.4,-16.8),FVector(17,0,-Gun.SightZ),A);
        At+=FVector(-2.1*Arc,-.5*Arc,-1.7*Arc);
        At+=FVector(-.55*Kick-.32*Feel.Impulse+Hung_.X*(1-.30*A),Feel.YawJolt*.22*(1-.5*A)+Hung_.Y*(1-.80*A),.20*Kick*Off+Hung_.Z*(1-.74*A));
        At+=FVector(0,Walk*1.05*FMath::Cos(Step)-Sway*.5,Walk*.66*FMath::Sin(2*Step-.5)+LandOffset*.4*(1-.55*A)-1.2*Feel.Load)+Swings->Breath(*this)*(1-.90*A);
        At+=FVector(-3.5,-3,-4.2)*Run+FVector(1,-5.5,7)*Check+FVector(-5,3,-19)*Drawing+FVector(-9,5,-33)*Away+FVector(-2.5,4.5,-8.5)*Aside+FVector(-3,-3.8,4.6)*Work+FVector(0,0,-27)*HipDip+FVector(-1.5,-1.2,-1.4)*(SlideBlend*Off);
        const FRotator Tip(Kick*(.95-.60*A)+.2*Feel.Impulse*(1-.45*A)+Nod.X*(1-.70*A)-16*Run+4*Check-34*Drawing-46*Away-9*Aside-38*HipDip+Walk*.5*FMath::Sin(2*Step+.7)-.4*LandOffset*Off,
            Feel.YawJolt*(.34-.18*A)+Nod.Y*(1-.76*A)-2.2*Off-34*Run-47*Check-Sway*.8+Walk*.8*FMath::Cos(Step-.35)+Kick*.1*Off,
            Feel.YawJolt*.5*(1-.6*A)+Nod.Z*(1-.62*A)-5.5*Arc+15*Run+13*Check+18*Drawing-23*SlideBlend*Off+Sway*2.2+Walk*1.1*FMath::Cos(Step+.2)-Lean*.35*Off);
        FTransform Rig(Look*Tip.Quaternion(),P+Look.RotateVector(At));
        // The recorded magazine change turns the gun the way a person really would. Borrow three quarters of it.
        if(Work>0)Rig.SetRotation((Rig.GetRotation()*FQuat::Slerp(FQuat::Identity,Feel.ClipTurn,.74f*Work)).GetNormalized());
        if(Busy>.001f){
            // While the left arm is out with the chain, the gun hangs where the body really holds it.
            FTransform Real=Feel.Gun*GetActorTransform();
            Real.AddToTranslation(P-EyePos);
            Rig.BlendWith(Real,Busy);
        }
        // The same weapon continues on its world-space trajectory across
        // the rig handoff. Only then guide its sights into the eye position.
        const float Hand=Body||!Held?0.f:FMath::SmoothStep(0.f,.443f,U)*FMath::SmoothStep(13.f,39.f,Radius);
        if(Hand>0){
            const FTransform Start=Held->GetComponentTransform();
            // Interpolate in lens space. Removing the remaining sideways truck
            // prevents it being counted twice when the viewmodel takes over.
            const FVector Meet=Dir.RotateVector(FVector(8.6,62.*Feel.CameraSide,8.3))*Feel.Boom;
            const FVector Source=Start.GetLocation()+(P-EyePos-Meet)*FMath::SmoothStep(.6f,1.f,Feel.Boom);
            const FVector Guide=Dir.RotateVector(FVector(13.,0.,-3.))*4.*Hand*(1.-Hand);
            Rig=FTransform(FQuat::Slerp(Rig.GetRotation(),Start.GetRotation(),Hand),FMath::Lerp(Rig.GetLocation(),Source,Hand)+Guide);
        }
        ViewGear->SetWorldLocationAndRotation(Rig.GetLocation(),Rig.GetRotation());
        // Hands and gun get a longer lens than the street, and are drawn small and close so that no wall can cut into them.
        const float World=FMath::Clamp(FMath::Max(Hand,ReelBlend),0.f,1.f);
        const double Wide=FMath::Tan(FMath::DegreesToRadians(View.FOV*.5)),Long=FMath::Tan(FMath::DegreesToRadians(FMath::Lerp(66.,52.,A)*.5));
        Feel.LensGain=FMath::Lerp(Wide/Long,1.,World);Feel.LensTurn=View.Rotation;
        if(Near){
            View.bUseFirstPersonParameters=true;
            View.FirstPersonFOV=2*FMath::RadiansToDegrees(FMath::Atan(Wide/Feel.LensGain));
            View.FirstPersonScale=FMath::Lerp(.3f,1.f,World);
            View.PerspectiveNearClipPlane=2.f;
            PlaceParts(true);
            if(!Scoped)PoseArms(P,Look);
        }
        if(Nurse&&(!Near||Scoped))Nurse->Hide(true);
    }
    if(Chain&&Active&&Mine()&&ChainFrame!=GFrameCounter){ChainFrame=GFrameCounter;Chain->Tick(this,Dt);}
}
void ARunner::Tick(float D){
    Super::Tick(D);
    // A body nobody sees keeps its last pose: eighteen couriers in fifty rooms, and mostly none of them is in the picture. One's own always moves.
    GetMesh()->VisibilityBasedAnimTickOption=Mine()?EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones:EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
    RideTick(D);ReelTick(D);Kinetics(D);FallTick(D);LampTick(D);if(!Rides)Astray(D);
    if(Flight){if(HasAuthority())Flight->Fly(*this,D);Flight->Settle(*this,D);}
    // One's own chain is drawn after the camera has found its place, see CalcCamera. Everybody else's here.
    if(Chain&&GFrameCounter>ChainFrame+1)Chain->Tick(this,D);
    if(Active&&Timmy()&&RelayDrive!=Feel.Attaching){
        Feel.Attaching=RelayDrive;Feel.ClipTime=.59f;
        if(!Ear::Load(this,0))ChoirMix::FieldCue(this,GetActorLocation(),384+int(RelayDrive),1270,.34f);
    }
    if(Feel.ClipTime>0){
        const float Was=Feel.ClipTime;
        Feel.ClipTime=FMath::Max(0.f,Was-D);
        if(Was>.184f&&Feel.ClipTime<=.184f){
            Ear::Load(this,RelayDrive?2:1);
            ChoirMix::FieldCue(this,GetActorLocation(),RelayDrive?407:405,1400,.38f);
            ChoirMix::FieldCue(this,GetActorLocation(),RelayDrive?386:385,1180,.19f);
            if(FParse::Param(FCommandLine::Get(),TEXT("DistrictLine")))UE_LOG(LogTemp,Display,TEXT("CONTACT flux seated=%d"),int(RelayDrive));
        }
    }
    Inspect=FMath::FInterpTo(Inspect,(Active&&Checking&&!Zoom&&!FastRun&&!Fading&&Heal<=0&&Reload<=0&&RecentShot<=0)?1.f:0.f,D,7.3f);
    WrenHeat=FMath::Max(0.f,WrenHeat-D*(Arsenal::Settles(GunId())?RecentShot>.05f?0.f:.55f:RecentShot>.112f?.25f:3.4f));      // a flywheel runs on for two seconds
    Recess=FMath::Max(0.f,Recess-D);
    // Exact damped return gives the same travel at different display frame rates.
    auto Damped=[D](float& Position,float& Velocity,float Frequency){
        const float E=FMath::Exp(-Frequency*D),B=Velocity+Frequency*Position;
        Position=(Position+B*D)*E;
        Velocity=(Velocity-B*Frequency*D)*E;
    };
    const float Lateral=GetActorRotation().UnrotateVector(GetVelocity()).Y;
    StrafeSpeed+=FMath::Clamp((Lateral-LastLateral)*.048f,-19.f,19.f);
    LastLateral=Lateral;
    Damped(StrafeLoad,StrafeSpeed,13.f);
    // Two separate time constants. The action snaps back first, then the stock
    // transfers momentum into the shoulder and the stance catches up.
    Damped(Feel.Impulse,Feel.ImpulseRate,19.5f);
    Damped(Feel.YawJolt,Feel.YawRate,28.f);
    Feel.Blowback=FMath::Max(0.f,Feel.Blowback-D);
    {
        // The jump of the gun is a spring. The climb of the view is spent over a few frames, held while the trigger is down, then given back.
        const auto& G=Gear().Gun;
        Damped(Kick,KickSpeed,G.Snap);
        const float Give=1.f-FMath::Exp(-D*42.f),Up=Feel.Climb*Give,Aside=Feel.Swerve*Give;
        Feel.Climb-=Up;Rise+=Up;Feel.Swerve-=Aside;SidePull=FMath::Clamp(SidePull+Aside,-6.f,6.f);
        if(RecentShot<=.112f){
            const float Back=D/G.Weight;Rise=Rise>0?FMath::Max(0.f,Rise-Back*(3.f+4.5f*Rise)):FMath::Min(0.f,Rise+Back*(3.f-4.5f*Rise));
            SidePull*=FMath::Exp(-6.f*Back);
        }
        WeaveTick();
        // A hit throws the head aside. A stiff neck: a tenth of a second, and it is back.
        Feel.BlowRate+=(Feel.Blow*-(17*17)-Feel.BlowRate*(2*.62*17))*FMath::Min(D,.03f);Feel.Blow+=Feel.BlowRate*FMath::Min(D,.03f);
        Feel.ReelRate+=(-Feel.Reel*(12*12)-Feel.ReelRate*(2*.5f*12))*FMath::Min(D,.03f);Feel.Reel+=Feel.ReelRate*FMath::Min(D,.03f);
    }
    Brace=FMath::Lerp(Brace,(RecentShot>.078f&&Reload<=0)?1.f:0.f,1.f-FMath::Exp(-D*13.f));
    DrawPulse=FMath::Max(0.f,DrawPulse-D);
    RollImpulse=FMath::FInterpTo(RollImpulse,0.f,D,17.f);
    const float Vertical=GetVelocity().Z;
    if(LastZ<-260&&Vertical>-25&&GetCharacterMovement()->IsMovingOnGround()){
        LandOffset=FMath::Max(-4.5f,LastZ*.0052f);
        // A long way down goes into the knees, and up again slowly.
        if(LastZ<-640){const float Much=FMath::Clamp((-LastZ-640)/760.f,0.f,1.f);Feel.SlumpRate+=190+420*Much;Feel.Quake=FMath::Max(Feel.Quake,.5f+1.1f*Much);Ear::Move(this,Ear::Thud,.6f+.6f*Much);}
        Feel.Load=FMath::Clamp(-LastZ/495.f,.34f,1.24f);ChoirMix::Landing(this,-LastZ);if(Swings)Swings->Land(-LastZ);
    }
    Damped(Feel.Slump,Feel.SlumpRate,8.5f);
    LastZ=Vertical;LandOffset=FMath::FInterpTo(LandOffset,0.f,D,13.f);
    RecentShot=FMath::Max(0.f,RecentShot-D);Fracture=FMath::Max(0.f,Fracture-D);PlateBlink=FMath::Max(0.f,PlateBlink-D);PlateBroke=FMath::Max(0.f,PlateBroke-D);
    if(BeaconTime>0)BeaconTick(D);
    FlashHit=FMath::Max(0.f,FlashHit-D);
    DamageGlow=FMath::Max(0.f,DamageGlow-D);Muzzle=FMath::Max(0.f,Muzzle-D);
    {
        const float Heft=Gear().Gun.Weight;
        AimEase=FMath::Lerp(AimEase,Zoom?1.f:0.f,1.f-FMath::Exp(-D*(Zoom?20.5f:16.5f)/Heft));
        // How the body carries the gun: at the shoulder, low across the chest, or wherever a recorded clip needs it.
        const bool Hands=Reload>0||Heal>0||IsRolling()||(Roped()&&!Clings())||Fading>0||Feel.ClipTime>0;
        Feel.Hold=FMath::Max(0.f,Feel.Hold-D);
        const bool Up=Active&&!Hands&&(Zoom||Aiming||Feel.Hold>0);
        const bool Low=!Active||(!Hands&&!Up&&(Playing==0||Playing==5||Playing>=13||Skid>0));
        auto Toward=[D](float& X,float Goal,float Rate){X=FMath::Lerp(X,Goal,1.f-FMath::Exp(-D*Rate));};
        Toward(Feel.Raise,Up?1.f:0.f,Up?22.f/Heft:Hands?14.f:5.f);
        Toward(Feel.Rest,Low?1.f:0.f,9.f);
        {const bool Mending=(Heal>0||(Recovery>0&&Active))&&!Fading;Feel.Tend=FMath::FInterpConstantTo(Feel.Tend,Mending?1.f:0.f,D,Mending?3.6f:3.7f);}          // both hands leave the gun in .28 s and are back in .27
        StowBlend=FMath::Clamp(StowBlend+(Stowed&&Active&&Fading<=0?D*2.8f:-D*2.4f),0.f,1.f);
        Feel.Loft=FMath::FInterpTo(Feel.Loft,GetCharacterMovement()->IsFalling()&&ReelTime<=0?1.f:0.f,D,7.f);
        if(Stowed!=StowWas){StowWas=Stowed;if(Active&&!Waits()){if(Stowed)Ear::Move(this,Ear::Holster);else if(Mine())Ear::Draw(this);else Ear::Move(this,Ear::Holster,.8f);}}
        if(Winded!=WindWas){WindWas=Winded;if(Winded&&Active)Ear::Move(this,Ear::Gasp);}
        Feel.Layer=FMath::Max(Feel.Raise,Feel.Rest);
    }
    auto* Move=GetCharacterMovement();
    if(Move->IsComponentTickEnabled()!=Active)Move->SetComponentTickEnabled(Active);
    FocusTick(D);HumTick(D);BoilTick(D);
    if(Held){
        Appearance();
        if(Works)Works->Tick(*this,D);
        if(Timmy())SignalDrive();
        if(!Mine()){
            Reveal(Active);
            Held->SetVisibility(Active&&!Fading,true);ViewGear->SetVisibility(false,true);Arms->SetVisibility(false);
        }
        PinTick();
        // Gear follows the final post-IK skeleton in Transit.cpp.
        if(Flare){
            const bool Shield=Fracture>.63f;
            Flare->SetLightColor(DW::C(Shield?0xFFA24A:Prism()?0xFFAE3A:0xFFD29C));
            const float Life=FMath::Clamp(Muzzle/.052f,0.f,1.f);
            Flare->SetIntensity(Site::Glow()*(Shield?FMath::Clamp((Fracture-.63f)/.14f,0.f,1.f)*3800.f:Life*Life*(Prism()?17000.f:Tool==1?11700.f:5100.f)+2600.f*Iris*Iris));      // the glass lights the hands that hold it
            if(Shield)Flare->SetRelativeLocation({25,8,54});
            else if(Muzzle>0||Iris>0)Flare->SetWorldLocation(MuzzleAt());
        }
        AnimateBody(D);
    }
    if(Active&&Reload>0){
        const float Current=LoadPhase();
        if(Current<Feel.ReloadAge)Feel.ReloadAge=0;
        int32 Stage=0;
        auto Hit=[&](float At,int Cue,float Gain){
            const int32 Now=Stage++;
            if(Feel.ReloadAge<At&&Current>=At){
                if(!Ear::Load(this,Now))ChoirMix::FieldCue(this,GetActorLocation()+FVector(0,0,34),Cue,1230,Gain);
                if(Swings)Swings->Load(*this,Now);
                if(FParse::Param(FCommandLine::Get(),TEXT("DistrictLine")))UE_LOG(LogTemp,Display,TEXT("CONTACT reload phase=%.3f slot=%d"),Current,Cue);
            }
        };
        // Release, magazine out, magazine home, the palm that makes sure of it, and the knob. Each call comes a little early: Ear::Load knows when it must be heard.
        Hit(.150f,384+Tool,.245f); Hit(.185f,372+Tool,.229f);
        Hit(.415f,404+Tool,.455f); Hit(.515f,372+((Tool+2)%4),.21f); Hit(.640f,384+((Tool+1)%4),.318f);
        Feel.ReloadAge=Current;
    }else Feel.ReloadAge=0;
    if(!Active)Standing=Landed=0;
    else if(Waits()){Standing+=D;Landed=0;Invulnerable=0;}
    else{
        // The gun comes up, a breath, and it begins.
        if(Standing>0&&Landed<=0&&Mine()){DrawPulse=.33f;Ear::Draw(this);Ear::Move(this,Ear::Breath,.8f);}
        Standing=0;Landed+=D;
    }
    if(!HasAuthority())return;
    SignalBudget=FMath::Max(0.f,SignalBudget-D*38000.f);
    if(!Active||Bound())return;
    GlideTick(D);
    BurstTick(D);
    TimeLeft-=D;WeaponReady=FMath::Max(0.f,WeaponReady-D);Pulse=FMath::Max(0.f,Pulse-D);Scan=FMath::Max(0.f,Scan-D);
    if(TimeLeft<=0||GetActorLocation().Z< -600){Finish(false);return;}
    PhysicTick(D);
    if(RescueTick(D)){StopDigging();return;}
    DigTick(D);
    TaleTick(D);
    BreathTick(D);
    if(Reload>0){
        Reload=FMath::Max(0.f,Reload-D);
        if(!Reload){int N=FMath::Min(MagSize()-Magazine,Reserve);Magazine+=N;Reserve-=N;}
    }
    if(Lift>0){
        if(!LiftHere()||(Site::Hospital&&Quiet&&!KeyHere())){Lift=0;Message(Site::Hospital&&Quiet?TEXT("You let go of the lock."):TEXT("The lift stopped. Stay with it."),1);}
        else if((Lift-=D)<=0)Depart();
    }else if(CrewId&&LiftHere())for(TActorIterator<ARunner> I(GetWorld());I;++I)if(*I!=this&&I->Active&&I->CrewId==CrewId&&I->Lift>0&&I->LiftHere()==LiftHere()){
        // One of the crew has called it already: stand in the circle and it takes you along.
        Lift=I->Lift;Quiet=I->Quiet;Message(Quiet?TEXT("It is open. Down you go."):TEXT("It is coming. So is everybody who heard it."),-1);break;
    }
}

void ARunner::OnRep_Active(){
    SetActorEnableCollision(Active);
    auto* Move=GetCharacterMovement();
    if(Move->IsComponentTickEnabled()!=Active)Move->SetComponentTickEnabled(Active);
    if(!Active){if(Beacon){BeaconTime=0;Beacon->Quench();}Move->StopMovementImmediately();Move->DisableMovement();}
    else if(Move->MovementMode==MOVE_None)Move->SetMovementMode(MOVE_Walking);
}
void ARunner::TurnedAway_Implementation(bool Shut){
    auto* PC=Cast<ARelayPilot>(GetController());if(!PC)return;
    if(PC->Profile&&PC->Profile->Raid){PC->Profile->TurnsBack(PC->Profile->Raid);PC->Commit();}
    if(Shut||!PC->Screen)PC->Page(1);
    if(Shut){PC->Notice=TEXT("The doors are shut.");PC->NoticeTime=4;}
}
bool ARunner::Person() const{return Cast<APlayerController>(GetController())!=nullptr;}
bool ARunner::Mine() const{return Person()&&IsLocallyControlled();}
bool ARunner::Waits() const{return Lineup::Left(this)>0;}
void ARunner::FaceRotation(FRotator Way,float D){
    if(Person()&&Waits())Way=FRotator(0,Lineup::Gate(this,CrewId).Look+7*FMath::SmoothStep(.6f,.95f,FMath::Sin(Standing*.7f))-9*FMath::SmoothStep(.7f,.97f,FMath::Sin(Standing*.53f+2)),0);
    Super::FaceRotation(Way,D);
}
void ARunner::StepOut(){
    if(!Active)return;
    Active=SaidReady=false;OnRep_Active();ForceNetUpdate();
    if(Booked){Booked=0;TurnedAway(false);}                 // the book of that raid is closed again, or the next GO IN would wait for an answer that never comes
    if(auto* State=ARaidState::Of(this);State&&State->Men.IsValidIndex(CrewId-1)&&State->Men[CrewId-1])State->Men[CrewId-1]--;
}
void ARunner::Arrive_Implementation(FVector Start,float Yaw){
    if(auto* PC=Cast<ARelayPilot>(GetController()))PC->SetControlRotation(FRotator(0,Yaw,0));
    if(HasAuthority())return;
    GetCharacterMovement()->StopMovementImmediately();
    SetActorLocationAndRotation(Start,FRotator(0,Yaw,0),false,nullptr,ETeleportType::TeleportPhysics);
    SetActorEnableCollision(true);
    GetCharacterMovement()->SetMovementMode(MOVE_Walking);
}
void ARunner::Enter_Implementation(int32 Suit,int32 Pack,int32 Color,int32 Crew,int32 Task,bool HotDrop){
    if(Active)return;
    FVector Start(-10400,0,114);FRotator Face=FRotator::ZeroRotator;int32 Team=FMath::Clamp(Crew,0,2);
    const bool Script=FParse::Param(FCommandLine::Get(),TEXT("DustwakeTest"));SaidReady=false;Standing=Landed=0;
    // Who goes in with whom, and through which gate. The scripted tests bring their own places.
    auto* Mode=GetWorld()->GetAuthGameMode<ARelayMode>();
    const bool Drills=Task==Exercise&&Mode&&Mode->OpenRange(this,Start,Face);
    if(!Script&&!Drills&&Mode&&!Mode->Seat(this,Crew,Team,Start,Face)){Booked=0;TurnedAway(true);return;}
    // Whoever does not say which two guns they carry gets the two that are lent to everybody. The whole rack is open only where the game itself opens it.
    if(Person()&&Slung.IsEmpty()&&!Script&&!Drills&&!(Mode&&Mode->EveryGun)){for(const int32 G:{3,4})Slung.Add(Smith::FBuild::Of(G).Code());TunedFor=-1;}
    BreakLink();Fading=0;Recovery=0;Invulnerable=0;Loosed=0;Rides=0;RideAge=0;Unpacked();for(const int32 k:{Color>>11&7,Color>>14&7})if(k)Satchel[k-1]=uint8(FMath::Min<int32>(Physic::Of(k-1).Most,Satchel[k-1]+1));Coat=uint8(FMath::Clamp(Suit,0,3));Buffer=Arsenal::Plate(Coat).Charge;Owed=Worn=0;
    Maximum=100;Hp=Maximum;
    Capacity=10+2*FMath::Clamp(Pack,0,3);CrewId=Drills?0:Team;
    SuitColor=FMath::Clamp(Color&3,0,2)+((Color&16)?3:0);ContractId=Drills?Exercise:Site::Hospital&&Tale::Is(Task)?Task:FMath::Clamp(Task,0,5);Learned=false;Reading=0;
    Calibre=(Color>>6)&15;Kit=Stations=Carried=0;JumpQueue=ReelSpan=ReelTime=ReelCooldown=0;CableOut=HookReady=false;
    ChainKind=0;ChainPrey=nullptr;ChainHolds=Towed=ArmOut=false;Jolt=ChainAge=0;Parcel=HookThing=-1;
    ChargeHits=8*((Color>>2)&3);RelayDrive=false;Signature=true;
    Kills=Cargo=Value=Called=0;Things.Reset();Yields=Quiet=false;Truce=Calls=0;BellRest=BellTime=0;
    if((Color>>10&1)&&Site::Hospital&&!Drills){Things.Add(uint8(Haul::Key));Cargo=1;Value=Haul::Worth(uint8(Haul::Key));}      // from the locker
    Digging=nullptr;Dig=0;WrenHeat=0;Inspect=0;Checking=false;RecentShot=0;DrawPulse=.32f;
    FastRun=Aiming=Archive=Boss=false;Lift=Heal=Reload=Pulse=Scan=WeaponReady=0;
    Stamina=100;Winded=Stowed=Airborne=false;Stagger=Breather=FallOwes=FallHurt=StowBlend=0;RollSpan=.83f;Skid=SlideReady=LastSkid=SlideBlend=0;Rise=SidePull=Kick=KickSpeed=StrafeLoad=StrafeSpeed=LastLateral=Brace=AimEase=0;
    const auto* State=ARaidState::Of(this);TimeLeft=Site::Hospital&&State&&State->Running()?State->Left():360;
    for(int32 i=0;i<Arsenal::Count;i++){Rounds[i]=Full(i);Stock[i]=i==5?160:i==6?60:i==Arsenal::Hammer?180:Arsenal::Rounds(i)*6;}
    Hold(Slung.Num()?Smith::FBuild::Of(Slung[0]).Gun:Arsenal::Animal);
    int Occupied=0;
    for(TActorIterator<ARunner> I(GetWorld());I;++I)if(I->Active)Occupied++;
    HasYaw=WasAir=false;TurnLoad=Backlag=LandingClock=TakeoffClock=0;CompassSlot=0;
    FootCycle=0;Tumble=RollCooldown=SlideBlend=CrouchBlend=HipDip=RollBank=LastTumble=SpeedBlend=WallClock=TravelPhase=0;
    Feel.AirClock=0;Feel.Gust=0;Feel.Set=Feel.Air=Feel.Walking=false;Feel.FootAge=1;Feel.Energy=Feel.ClipTime=Feel.ClipSeat=Feel.ReloadAge=Feel.Load=0;
    Feel.Attaching=false;Feel.Velocity=FVector::ZeroVector;
    FastRun=false;Skid=Glide=PushRest=SlideReady=0;UnCrouch();NextWren=0;for(double& T:FreeAt)T=0;BurstLeft=0;Feel.Climb=Feel.Swerve=Feel.Hold=0;Feel.Weave=FVector2D::ZeroVector;if(Flight)Flight->Air.Reset();
    if(HotDrop&&GetNetMode()==NM_Standalone){
        ContractId=6;Start=FVector(3850,-120,114);Face=FRotator::ZeroRotator;
        if(auto* Clock=ARaidState::Of(this);Clock&&Clock->Running()){Clock->Start(Clock->GetServerWorldTimeSeconds());TimeLeft=360;}
        Message(TEXT("Bellmother. Dodge across the fire."),-1);
    }
    if(Script&&Occupied)Start.Y=440*((Occupied+1)/2)*(Occupied%2?1:-1);
    GetCharacterMovement()->StopMovementImmediately();
    // Somebody may stand on that place already. Then the nearest free one beside it: nobody stays behind under the floor.
    if(!TeleportTo(Start,Face)){
        const auto* Map=UWalkMap::Of(this);bool There=false;
        for(int32 i=0;i<40&&!There;i++){
            FVector P=Start+FRotator(0,i*137.5f,0).Vector()*(90+17*i);
            if(Map&&Map->Num()){const int32 n=Map->At(P-FVector(0,0,90));if(n<0||FMath::Abs(Map->Spot(n).Z+100-Start.Z)>120)continue;P=Map->Spot(n)+FVector(0,0,100);}
            There=TeleportTo(P,Face);
        }
        if(!There)SetActorLocationAndRotation(Start,Face,false,nullptr,ETeleportType::TeleportPhysics);
    }
    if(Controller)Controller->SetControlRotation(Face);
    SetActorEnableCollision(true);GetCharacterMovement()->SetMovementMode(MOVE_Walking);
    Active=true;OnRep_Active();ForceNetUpdate();Arrive(GetActorLocation(),Face.Yaw);Musters();
    UE_LOG(LogTemp,Display,TEXT("DUSTWAKE entered, active couriers %d"),Occupied+1);
}
void ARunner::MovementFlags_Implementation(bool Fast,bool Sights){
    if((Roped()&&!Clings())||Bound())return;
    FastRun=Active&&!Roped()&&!Fading&&!IsRolling()&&Skid<=0&&Jolt<=0&&Fast&&!Sights&&!Winded&&Stamina>2&&Heal<=0;Aiming=Sights&&Active&&!Fading&&!IsRolling()&&Heal<=0;if(Aiming)Stow(false);
}
void ARunner::SendNoise(float Radius,bool Steps){
    for(TActorIterator<ASentry> It(GetWorld());It;++It)if(It->Stage||!Alias)It->Listen(GetActorLocation(),Radius);
    // People have worse ears than the Choir: feet are heard not quite half as far.
    for(TActorIterator<ACourierMind> It(GetWorld());It;++It)It->Hear(GetActorLocation(),Steps?Radius*.42f:Radius,this);
}
bool ARunner::MetGoal()const{
    if(Tale::Is(ContractId))switch(Tale::Of(ContractId).Goal){
        case Tale::Carry:return Carried||Cargo>=3;
        case Tale::Read:case Tale::Play:return Learned;
        case Tale::Fetch:return Learned&&Things.Contains(uint8(Haul::Reel));
        case Tale::Soul:return Carried!=0;
        case Tale::Bell:return Boss;
        case Tale::Nine:return false;                       // only the profile knows who is home already: Debrief
    }
    switch(ContractId){case 0:return Carried||Cargo>=3;case 1:return Kills>=4;case 2:return Value>=350;case 6:case 3:return Boss;case 4:return Archive;default:return Cargo>=5&&Kills>=5;}
}
void ARunner::Finish(bool Won){
    if(!Active)return;
    if(Practises()){StepOut();return;}                      // nothing is lost and nothing won on the range
    StopDigging();
    // One small thing is sewn into the lining. Whoever finds the pack does not find that.
    int32 Sewn=-1;
    if(const int32 k=Won||Yields?-1:Strain::Pocket(Things);k>=0){Sewn=Things[k];Things.RemoveAt(k);Cargo=FMath::Max(0,Cargo-1);Value=FMath::Max(0,Value-Haul::Worth(uint8(Sewn)));}
    const auto Marks=Homeward(Won);                         // before the bag falls: what is in it is not theirs any more
    if(!Won&&TimeLeft>0&&Site::Within(GetActorLocation()))DropBag();
    Medals.Reset();
    // Which way out it was, whether they ever fired, and whether anything was at stake: with the whole rack open nobody brought a gun of their own.
    const auto* House=GetWorld()->GetAuthGameMode<ARelayMode>();const int32 Deeds=(Won?LiftHere()&7:0)|(Loosed?0:Counter::Quiet)|(House&&House->EveryGun?Counter::Free:0);
    BreakLink();Fading=Recovery=0;Active=false;Lift=0;if(Rides){Rides=0;SetReplicateMovement(true);}GetCharacterMovement()->DisableMovement();SetActorEnableCollision(false);
    const bool Job=(Won||Tale::Keeps(ContractId))&&MetGoal();auto* Mode=GetWorld()->GetAuthGameMode<ARelayMode>();
    if(Mode&&Pass.Len()&&(Alias==Lineless||(Person()&&!IsLocallyControlled()))){
        // Nobody is there to hear it, or their line is dead and nobody has noticed yet. The host keeps the sum until they knock. The book takes each of them once.
        ARelayMode::FSum Sum;Sum.Pass=Pass;Sum.Marks=Marks;Sum.Home=MakeShared<Counter::FHome>();auto& H=*Sum.Home;H.Number=Booked;H.Contract=ContractId;H.Alive=Won;H.Job=Job;H.Worth=Value;H.Broken=Kills;H.Signals=Airwave::Count(Stations);H.People=Carried;H.Sewn=Sewn;H.Deeds=Deeds;H.Brought=Things;
        Mode->Sums.Add(Sum);if(Mode->Sums.Num()>64)Mode->Sums.RemoveAt(0);
    }
    if(Alias!=Lineless)Debrief(Won,Value,Cargo,Kills,Job,Airwave::Count(Stations),Carried,Things,Sewn,Booked,Deeds);
    if(auto* PC=Cast<ARelayPilot>(GetController());PC&&Booked&&Alias!=Lineless)PC->Badges(Booked,Won,Marks.Found,Marks.Fell,Marks.Beside,Marks.Taker,Marks.Wronged);
    Booked=0;Pass.Empty();ForceNetUpdate();
    if(Mode&&Alias&&!Won)Mode->Fallen++;
    if(auto* State=ARaidState::Of(this);State&&Won&&State->Home.IsValidIndex(CrewId-1))State->Home[CrewId-1]++;
    UE_LOG(LogTemp,Display,TEXT("DUSTWAKE result %d cargo %d"),Won,Cargo);
}
void ARunner::Depart(){
    TArray<ARunner*> All;const int32 N=LiftHere();
    for(TActorIterator<ARunner> I(GetWorld());I;++I)if(I->Active&&(*I==this||(CrewId&&I->CrewId==CrewId&&I->LiftHere()==N)))All.Add(*I);
    if(DW::Hatch(N)){
        // The key stays in the lock. Whoever turned it had it, or one of those who go with them.
        All.Sort([this](const ARunner& A,const ARunner& B){return &A==this&&&B!=this;});
        for(auto* R:All)if(const int32 k=R->Things.IndexOfByKey(uint8(Haul::Key));k!=INDEX_NONE){R->Things.RemoveAt(k);R->Cargo=FMath::Max(0,R->Cargo-1);R->Value=FMath::Max(0,R->Value-Haul::Worth(Haul::Key));break;}
        UE_LOG(LogTemp,Display,TEXT("HATCH way=%d people=%d"),N,All.Num());
    }
    int32 Seat=0;for(auto* R:All)R->Boards(N,Seat++);   // on their feet or carried
}
ARunner::FDealt ARunner::TakeHit(float Points,AActor* By,bool Bare){
    FDealt Took;Took.PlateWas=Took.Plate=Buffer;Took.HealthWas=Took.Health=Hp;
    auto Nothing=[&](const TCHAR* Why){Took.Why=Why;return Took;};
    if(!Active)return Nothing(TEXT("NOT_IN_THE_RAID"));
    if(!HasAuthority())return Nothing(TEXT("NOT_THE_SERVER"));
    if(Waits())return Nothing(TEXT("LINE_UP"));
    if(Rides)return Nothing(TEXT("ON_THE_WAY_OUT"));
    if(Invulnerable>0)return Nothing(TEXT("INVULNERABLE"));
    auto* From=Cast<ARunner>(By);
    if(From&&From!=this&&From->CrewId!=0&&From->CrewId==CrewId)return Nothing(TEXT("SAME_CREW"));
    // Where no person can see it the computer's crews hurt each other less, or the place would be empty before anybody meets them.
    auto* Mode=GetWorld()->GetAuthGameMode<ARelayMode>();
    const bool Unseen=Alias&&Mode&&!Mode->Plans[FMath::Clamp(CrewId-1,0,ARaidState::Crews-1)].Stage&&(!From||From->Alias);
    Points=FMath::Max(0.f,Points)*(Unseen?.35f:1.f);
    if(Points<=0)return Nothing(TEXT("ZERO"));
    if(By)HurtBy=By;
    if(From&&From!=this&&Mode)Mode->Offends(From->CrewId,CrewId);
    // The plate wears away by all of the blow that meets it, and a share of that never gets through. What is more than it still has goes into the body whole.
    const float Has=!Bare&&Fading<=0&&Buffer>0?FMath::Max(0.f,Buffer-Worn):0.f,Met=FMath::Min(Points,Has);float Felt=Met*(1-Arsenal::Plate(Coat).Share)+Points-Met;
    if(Unseen&&!Mode->MayFall()&&(Fading>0||Hp-Owed-Felt<30)){
        // Enough of them are gone for this minute: they get away, and both crews break off.
        if(Fading>0)return Nothing(TEXT("ENOUGH_LOST"));
        Felt=FMath::Max(0.f,Hp-Owed-30);
        for(const ARunner* Side:{static_cast<const ARunner*>(this),static_cast<const ARunner*>(From)})if(Side&&Side->CrewId){auto& Plan=Mode->Plans[FMath::Clamp(Side->CrewId-1,0,ARaidState::Crews-1)];Plan.Away=FMath::Max(Plan.Away,18.f);Plan.Fight=0;}
        if(Felt<=0)return Nothing(TEXT("ENOUGH_LOST"));
    }
    if(Fading>0){
        // Somebody who lies on the ground can be finished off, but it takes a moment and makes noise.
        if(!From)return Nothing(TEXT("ALREADY_DOWN"));
        BreakLink();Fading=FMath::Max(.01f,Fading-Points*.16f);ForceNetUpdate();return Took;
    }
    // Plate and health are counted in whole points. What is left over waits for the next round, so that twenty small hits are worth what the table says.
    if(Met>0){
        Worn+=Met;const int32 Off=FMath::FloorToInt(Worn+1e-4f);Worn=FMath::Max(0.f,Worn-Off);Buffer=FMath::Max(0,Buffer-Off);if(Has-Met<.05f)Buffer=0;
        if(!Buffer){Worn=0;RelayCue(0,GetActorLocation());}
    }
    Jolted();
    Owed+=Felt;const int32 Loss=FMath::FloorToInt(Owed+1e-4f);Owed=FMath::Max(0.f,Owed-Loss);Took.Met=Met;Took.Felt=Felt;
    Hp=FMath::Max(0,Hp-Loss);Message(TEXT(""),Met<=0?4:Buffer?15:16);if(By&&By!=this)Struck(By->GetActorLocation(),uint8(FMath::Clamp(FMath::RoundToInt(Points),6,255)));
    // It takes the legs along: the more it hurts, the shorter the next steps.
    if(auto* Legs=GetCharacterMovement();Legs->IsMovingOnGround()&&Skid<=0)Legs->Velocity*=1-FMath::Min(.45f,Loss*.011f);
    StopDigging();if(auto* Mind=Cast<ACourierMind>(GetController()))Mind->Hurt(By);
    if(auto* Table=GetWorld()->GetAuthGameMode<ARelayMode>();Table&&CrewId>=1&&CrewId<=ARaidState::Crews)Table->Plans[CrewId-1].Free=GetWorld()->GetTimeSeconds()+14;
    if(Helper.IsValid()||Helping.IsValid())BreakLink();
    Took.Plate=Buffer;Took.Health=Hp;
    if(!Hp){
        Tumble=Skid=0;
        if(Hope()){
            Fading=Physic::Bleeds(Falls);FadeSpan=uint8(Fading);Falls=uint8(FMath::Min(250,Falls+1));Steady=false;
            FastRun=Aiming=false;StopTending();Reload=Lift=0;Crouch();
            RelayCue(1,GetActorLocation());ForceNetUpdate();
        }else Finish(false);
    }
    return Took;
}
void ARunner::Books_Implementation(int32 Number,const FString& Word){if(!Active){Booked=FMath::Max(0,Number);Pass=Booked&&Word.Len()>=16&&Word.Len()<=64?Word:FString();LineLost=0;}}
void ARunner::Debrief_Implementation(bool Survived,int32 Worth,int32 Count,int32 Frags,bool Job,int32 Signals,int32 People,const TArray<uint8>& Brought,int32 Sewn,int32 Number,int32 Deeds){
    auto* PC=Cast<ARelayPilot>(GetController());if(!PC)return;
    Counter::FHome H;H.Number=Number;H.Contract=ContractId;H.Alive=Survived;H.Job=Job;H.Worth=Worth;H.Broken=Frags;H.Signals=Signals;H.People=People;H.Sewn=Sewn;H.Deeds=Deeds;H.Brought=Brought;
    if(PC->Report(H,Count))Carried=People&511;
}
bool ARelayPilot::Report(const Counter::FHome& H,int32 Count){
    auto* P=Profile.Get();if(!P)return false;
    if(H.Number!=P->Raid){UE_LOG(LogTemp,Warning,TEXT("BOOK raid=%d is not open (open=%d): nothing is paid twice"),H.Number,P->Raid);return false;}
    Counter::FPaid Paid;
    // A run that is in nobody's book, as the scripts of the workshop make them, ends like any other. It pays nothing and costs nothing.
    if(P->Pays(H,Paid)){
        if(Paid.Letter)Letter=-1;
        UE_LOG(LogTemp,Display,TEXT("RECLAIM outcome won=%d people=%d saved=%d coils=%d"),int(H.Alive),H.People,P->Freed,P->Coils);
        Commit();
    }else Paid.Job=false;
    Filled=Paid.Filled;Gone=Paid.Gone;New=Paid.New;Sewn=Paid.Sewn;Answered=Paid.Letter;Completed=Paid.Job;
    Brought=H.Brought;Feed.Reset();Earned=H.Worth;Recovered=Count;Fragged=H.Broken;Success=H.Alive;
    Page(4);if(!Ear::Ui(this,H.Alive?Ear::Good:Ear::Bad))PlayLocal(H.Alive?TEXT("Win"):TEXT("Lost"),.39f);
    return true;
}
void ARunner::Message_Implementation(const FString& Text,int32 CueId){
    if(auto* PC=Cast<ARelayPilot>(GetController())){
        if(!Text.IsEmpty()){PC->Notice=Text;PC->NoticeTime=Text.StartsWith(TEXT("FLUX SPINE"))?.65f:2.7f;}
        // To whoever shot: 6 a guard, 10 its weak spot, 13 the plate of a person, 12 that plate is gone, 14 the person behind it, 11 down. 64 on top: it was the head.
        // To whoever was hit: 4 it went in, 15 the plate took it, 16 the plate is gone.
        const bool Skull=CueId>=64;CueId=CueId>=64?CueId&63:CueId;
        if(CueId==4)DamageGlow=FMath::Max(DamageGlow,.2f);
        if(CueId==15||CueId==16){PlateBlink=.3f;if(CueId==16)PlateBroke=1.f;}
        else if(CueId==6||CueId>=10){
            const int32 Kind=CueId==11?2:CueId==12?3:CueId==13?4:CueId==14?5:CueId==10?1:0;
            // What is final stays on the screen: a hit in the same breath does not wipe it away.
            if(!(FlashHit>.12f&&(HitKind==2||HitKind==3)&&Kind!=2)){static constexpr float Long[]={.16f,.21f,.52f,.42f,.18f,.20f};FlashHit=Long[Kind];HitKind=Kind;HitSkull=Skull;}
        }
        if(Skull)Ear::Note(this,17);
        if(Ear::Of(this)){Ear::Note(this,CueId);return;}
        const TCHAR* Names[]={TEXT("Find"),TEXT("Alert"),TEXT("Down"),TEXT("Ping"),TEXT("Hurt"),TEXT("Siren"),TEXT("Find"),TEXT("Seal"),TEXT("Patch")};
        if(CueId==0)PC->PlayLocal(TEXT("Field2"),.42f,1.12f);
        else if(CueId==8)PC->PlayLocal(TEXT("QuietWren"),.38f,.78f);
        else if(CueId==7&&Tool==3&&!PC->OldTake&&PC->CloseTrack&&PC->CloseTrack->ReloadSound())return;
        else if(CueId==7)PC->PlayLocal(FString(TEXT("Seat"))+FString::FromInt(Tool),.44f,FMath::FRandRange(.984f,1.013f));
        else if(CueId==4&&PC->CloseTrack&&PC->CloseTrack->Clip(380+(FootCycle%4),.26f))return;
        else if(CueId>=0&&CueId<9&&CueId!=6)PC->PlayLocal(Names[CueId],.23f);
    }
}
void ARunner::Struck_Implementation(FVector From,uint8 Weight){
    if(!Cast<ARelayPilot>(GetController()))return;
    // Several hits out of one direction are one arc that starts again.
    const FVector Here=GetActorLocation(),To=(From-Here).GetSafeNormal2D();
    {
        const FVector Way=FRotator(0,GetControlRotation().Yaw,0).UnrotateVector(-To);const float Much=FMath::Min(1.f,.24f+Weight*.021f);
        Feel.BlowRate+=FVector2D(Way.Y*34,(Way.X<0?24:-13)+5)*Much;Feel.ReelRate+=float(Way.Y)*78*Much+(Way.Y>0?14:-14)*Much;Feel.Quake=FMath::Max(Feel.Quake,.55f*Much);
        DamageGlow=FMath::Max(DamageGlow,.18f+.34f*Much);
    }
    for(auto& B:Blows)if(((B.From-Here).GetSafeNormal2D()|To)>.94){B.From=From;B.Age=0;B.Weight=FMath::Min(60.f,B.Weight*.6f+Weight);return;}
    if(Blows.Num()>=6)Blows.RemoveAt(0);
    Blows.Add(FBlow{From,float(Weight),0.f});
}
int32 ARunner::LiftHere()const{
    if(Rides)return Rides&7;
    // The chapel hangs over the coal hoist, so height counts too.
    for(int32 i=1;i<=DW::Louds();i++)if(DW::Flat(this,DW::Exit(i))<521&&(!Site::Hospital||FMath::Abs(GetActorLocation().Z-DW::Exit(i).Z-94)<250))return i;
    // A hatch is as wide as two people. One kneels beside it.
    for(int32 i=DW::Louds()+1;i<=DW::Exits();i++)if(DW::Flat(this,DW::Exit(i))<175&&FMath::Abs(GetActorLocation().Z-DW::Exit(i).Z-80)<110)return i;
    return 0;
}
bool ARunner::HasKey() const{return Things.Contains(uint8(Haul::Key));}
bool ARunner::KeyHere() const{
    if(HasKey())return true;
    const int32 N=LiftHere();for(TActorIterator<ARunner> I(GetWorld());I&&CrewId;++I)if(I->Active&&I->CrewId==CrewId&&I->HasKey()&&I->LiftHere()==N)return true;
    return false;
}
void ARunner::ActivateLift(){
    int N=LiftHere();if(!N||Lift>0)return;
    Quiet=DW::Hatch(N);
    if(Quiet){
        // No engine, no bell, and nobody comes. That is what the key is worth.
        if(!HasKey()){Message(TEXT("It takes a porter's key."),1);return;}
        Lift=4;Message(TEXT("The lock turns. Quietly now."),0);SendNoise(560);return;
    }
    auto* State=ARaidState::Of(this);auto* Mode=GetWorld()->GetAuthGameMode<ARelayMode>();
    if(State&&!State->Open(N)){const int32 T=FMath::CeilToInt32(State->OpensIn(N));Message(FString::Printf(TEXT("No power for another %d:%02d."),T/60,T%60),1);return;}
    Lift=10;Message(Site::Hospital&&N==4?TEXT("The engine warms up. Everybody can hear it."):TEXT("It is coming. So is everybody who heard it."),5);SendNoise(5100);
    if(!(Called&(1<<N))){
        Called|=1<<N;
        if(Site::Hospital){if(Mode)Mode->Ambush(N,GetActorLocation());return;}
        for(int S:{-1,1}){
            FVector At=DW::Exit(N)+FVector(S*1420.,N==1?-600.:830.,294);
            auto* B=GetWorld()->SpawnActor<ASentry>(At,FRotator::ZeroRotator);
            if(B)B->Listen(GetActorLocation(),2900);
        }
    }
}
ASentry* ARunner::Disconnectable() const{
    if(Fading||ReelTime>0||!Active)return nullptr;
    ASentry* Found=nullptr;float Distance=255;
    for(TActorIterator<ASentry> It(GetWorld());It;++It){
        if(It->Hull<=0||It->Grade>=2||It->Jam<=0)continue;
        const FVector To=It->GetActorLocation()-GetActorLocation();
        if(To.Size()>Distance||To.GetSafeNormal2D().Dot(GetActorForwardVector())<.16)continue;
        FHitResult Wall;
        if(GetWorld()->LineTraceSingleByChannel(Wall,ViewOrigin(),It->GetActorLocation(),ECC_Visibility,FCollisionQueryParams(NAME_None,false,this))&&Wall.GetActor()!=*It)continue;
        Distance=To.Size();Found=*It;
    }
    return Found;
}
void ARunner::DoInteract(){
    if(auto* B=Disconnectable()){B->Disconnect(this);return;}
    const int Post=PostHere();
    if(Post>=0){
        Stations|=1<<Post;
        const int N=Airwave::Count(Stations),Pay=N==3?220:N==2?120:80;
        Value+=Pay;SendNoise(N==3?5300:2800);
        const TCHAR* Spoken[]={TEXT("Nine still breathing"),TEXT("Floodgate shut"),TEXT("Send the last train")};
        Message(FString::Printf(TEXT("%s. %d scrip and a coil."),Spoken[Post],Pay),0);
        UE_LOG(LogTemp,Display,TEXT("WIRE relay=%d mask=%d reward=%d"),Post,Stations,Pay);
        ForceNetUpdate();return;
    }
    if(TaleHere()){if(Reading<=0){StopDigging();Reading=.001f;ReadFrom=GetActorLocation();ForceNetUpdate();if(FVector At;Tale::Of(ContractId).Goal==Tale::Play&&TaleSpot(At)){RelayCue(5,At);SendNoise(4200);}}return;}
    auto* C=Near();
    if(LiftFirst(C)){ActivateLift();return;}
    if(!C)return;
    if(C->Person()){
        const int Person=FMath::Clamp(C->Tier-6,0,8);
        Carried|=1<<Person;Value+=95;
        Message(FString::Printf(TEXT("%s: %s"),Reclaim::Identity(Person),Reclaim::Memory(Person)),0);
        UE_LOG(LogTemp,Display,TEXT("RECLAIM capsule=%d mask=%d"),Person,Carried);
        C->Destroy();ForceNetUpdate();return;
    }
    StartDigging(C);
}
void ARunner::Act_Implementation(int32 What){
    if(!Active||Rides)return;
    if(What==25){Ring();return;}                                // also in the line, as a greeting
    if(What==20){if(Waits()&&!SaidReady){SaidReady=true;ForceNetUpdate();}return;}
    if(Waits()){
        // In the line one can choose the gun, or go home again. Nothing else.
        if(What==99){StepOut();return;}
        if(SlotOf(What)<0&&(What<30||What>32))return;
    }
    if(What==98){if(Fading>0)Finish(false);return;}             // lets go
    if(What==27){Hurl();return;}                                 // whatever hangs on the chain
    if(What==28){Grips=true;return;}                             // the button stays down: hang there
    if(What==26){Grips=false;if(Clings())LetGo();return;}
    if(What==29){SpringOff();return;}
    if((Fading||IsRolling()||Roped())&&What!=99)return;
    if(What==69){StopTending();return;}
    if(What==3){if(Tending)StopTending();else Tend(Remedy());return;}
    if(What>=60&&What<60+Physic::Kinds){StopTending();Tend(What-60);return;}
    if(What==6){LampOn=!LampOn;ForceNetUpdate();return;}
    if(What!=1&&What!=2)StopDigging();
    if(What==5){StartGlide();return;}
    if(What==21){if(GlideAge>.22f)EndGlide();return;}            // back onto the feet, and on
    if(What==22){Leap();return;}
    if(What==23||What==24){Stow(What==23&&!Stowed);return;}      // the gun onto the back or down from it. 24: into the hands, wherever it was
    // Another gun: by its name, by its place on the shoulder (30 the first, 31 the second), or simply the other one (32).
    if(What==32&&Slung.Num()==2)What=Smith::FBuild::Of(Slung[0]).Gun==GunId()?31:30;
    if(What==30||What==31)What=Slung.IsValidIndex(What-30)?40+Smith::FBuild::Of(Slung[What-30]).Gun:-1;
    if(const int32 Slot=SlotOf(What);Slot>=0){
        if(Helping.IsValid()||Slot==GunId()||!Bears(Slot))return;
        StopTending();
        // A gun that is put away goes on being busy with its last round. Taking it out again does not load it.
        const double Now=GetWorld()->GetTimeSeconds();FreeAt[Chamber()]=FMath::Max(Now+WeaponReady,Tool==3?NextWren:0.);
        Rounds[Chamber()]=Magazine;Stock[Chamber()]=Reserve;Hold(Slot);
        Reload=0;Stowed=false;WeaponReady=Kit==1||Kit==3?.235f:.28f;NextWren=0;if(Tool==3)NextWren=FreeAt[Slot];else WeaponReady=FMath::Max(WeaponReady,float(FreeAt[Slot]-Now));
        RunIndex=0;RecentShot=0;BurstLeft=0;ForceNetUpdate();return;
    }
    if(What==16&&Timmy()&&!Heal&&!Reload&&!IsRolling()&&Skid<=0&&WeaponReady<=0){
        RelayDrive=!RelayDrive;WeaponReady=.59f;ForceNetUpdate();

        Message(RelayDrive?TEXT("FLUX SPINE on"):TEXT("FLUX SPINE off"),-1);return;
    }
    if(What==1)DoInteract();
    if(What==2&&Pulse<=0){
        Scan=6;Pulse=16;int N=0;
        for(TActorIterator<ASentry> I(GetWorld());I;++I)if(I->Hull>0&&(I->Charge>0||I->Plume>0||(I->Grade<2&&DW::Flat(*I,GetActorLocation())<1050))&&DW::Flat(*I,GetActorLocation())<2800){
            I->Charge=I->Plume=0;I->Jam=I->Grade>=2?1.8:4.15;N++;
        }
        SendNoise(N?1100:3200);Message(N?TEXT("Their wire is cut. Get close and free them."):TEXT("Echo."),3);
    }
    if(What==4&&!Heal&&!Reload&&Magazine<MagSize()&&Reserve>0){Stow(false);Reload=LoadSpan();BurstLeft=0;Message(TEXT(""),7);}
    if(What==99){Yields=true;Finish(false);}
}
float ARunner::FireGap() const{
    const float Rate=Gear().Rate;
    if(Kit==1||Kit==2)return Airwave::Period(Kit,Tune())/Rate;
    if(!Timmy())return Arsenal::Beat(GunId())/Rate;          // CINDER: three rounds and a breath
    return Arsenal::Fury(AnimalStage())*(RelayDrive?.74f:1.f)/Rate;
}
int32 ARunner::SlotOf(int32 What){
    switch(What){case 10:return 0;case 11:return 1;case 12:return 2;case 13:return 3;case 15:return 4;case 17:return 5;case 18:return 6;default:return What>=40&&What<40+Arsenal::Count?What-40:-1;}
}
bool ARunner::OutOfRounds() const{
    if(Magazine+Reserve>0)return false;
    for(int32 i=0;i<Arsenal::Count;i++)if(i!=Chamber()&&Bears(i)&&Rounds[i]+Stock[i]>0)return false;
    return true;
}
bool ARunner::Bears(int32 Slot) const{
    if(Slung.IsEmpty())return true;
    for(int32 C:Slung)if(Smith::FBuild::Of(C).Gun==Slot)return true;
    return false;
}
void ARunner::Hold(int32 Slot){
    Kit=Arsenal::KitOf(Slot);Tool=Arsenal::ToolOf(Slot);Signature=Slot==Arsenal::Animal;Magazine=Rounds[Slot];Reserve=Stock[Slot];
}
const Smith::FTuned& ARunner::Gear() const{
    const int32 Id=GunId();int32 Code=Id;for(int32 C:Slung)if((C&15)==Id)Code=C;
    if(!Tuned||TunedFor!=Code){TunedFor=Code;Tuned=MakeShared<Smith::FTuned>(Smith::Tune(Smith::FBuild::Of(Code)));}
    return *Tuned;
}
int32 ARunner::Full(int32 Slot) const{
    float More=1;for(int32 C:Slung)if((C&15)==Slot)More=Smith::Tune(Smith::FBuild::Of(C)).Rounds;
    return FMath::RoundToInt((Slot==5?Airwave::Capacity(1,Calibre&3):Slot==6?Airwave::Capacity(2,(Calibre>>2)&3):Arsenal::Rounds(Slot))*More);
}
// What one takes along is settled before one goes in. A mode that opens the whole rack (the range, the tests) does not ask.
void ARunner::Sling_Implementation(int32 One,int32 Two){
    if(Active)return;
    const auto* Mode=GetWorld()->GetAuthGameMode<ARelayMode>();
    Slung.Reset();TunedFor=-1;if(One<0||(Mode&&Mode->EveryGun&&!Alias))return;
    Slung.Add(Smith::FBuild::Of(One).Code());if(Two>=0&&Smith::FBuild::Of(Two).Gun!=Smith::FBuild::Of(One).Gun)Slung.Add(Smith::FBuild::Of(Two).Code());
    ForceNetUpdate();
}
void ARunner::StartFire(){
    Trigger(HeldAim(),ThirdPerson,Left);
    if(Prism()&&!HasAuthority()){Squeezed=false;FocusHeld=Focus=0;}      // the server has it now, and opens its own when the word is out
}
void ARunner::Trigger(const FRotator& Facing,bool Shoulder,bool OnLeft){
    const auto* World=GetWorld();const auto* Me=Cast<ARelayPilot>(GetController());const double Now=World->GetTimeSeconds();const FVector Eye=ViewOrigin();const int32 Id=++ShotId;
    double Seen=-1;
    if(Me){
        // The picture on the screen is a moment old when the finger bends, and on somebody else's server older still.
        const double Late=Me->Pictures>=0?FMath::Clamp(Now-Me->Pictures,0.,.2):0.;const auto* Table=World->GetGameState();
        Seen=(HasAuthority()||!Table?Now:double(Table->GetServerWorldTimeSeconds()))-Late;
        UE_LOG(LogWeaponDamage,Log,TEXT("SHOT %d client FIRE %s rounds=%d eye=%.0f,%.0f,%.0f yaw=%.3f pitch=%.3f seen=%.3f now=%.3f"),Id,Arsenal::Name(GunId()),Magazine,Eye.X,Eye.Y,Eye.Z,Facing.Yaw,Facing.Pitch,Seen,Now);
    }
    // How far the shutter is closed travels in the upper six bits.
    Fired(Facing,Eye,Seen,Id,uint8((Shoulder?1:0)|(OnLeft?2:0)|(Prism()?FMath::RoundToInt32(Focus*63)<<2:0)));
}
EVerdict ARunner::Judge(const FRotator& Facing,double Now) const{
    if(!Active||Rides)return EVerdict::NotIn;
    if(Waits())return EVerdict::LineUp;
    if(Fading>0)return EVerdict::Down;
    if(IsRolling())return EVerdict::Rolling;
    if(Helping.IsValid())return EVerdict::Helping;
    if(Reload>0)return EVerdict::Reloading;
    if(Heal>0)return EVerdict::Healing;
    // A bumpy line holds shots back and delivers them all at once. Over a third of a second nobody shoots faster than the gun. Within it nobody is turned away: four rounds of a slow gun may come in one heap, too.
    const bool Remote=Person()&&!IsLocallyControlled();
    if(WeaponReady>(Remote?.22f:0.f)||Shriek>(Remote?.25f:0.f))return EVerdict::TooSoon;
    if(Roped()&&!Clings())return EVerdict::OnTheChain;
    if(BurstLeft>0)return EVerdict::InBurst;
    if(Facing.ContainsNaN())return EVerdict::BadNumber;
    if(!Magazine)return EVerdict::Empty;
    if(Facing.Vector().Dot(GetControlRotation().Vector())<.65)return EVerdict::Angle;
    // Whoever runs carries the gun across the chest. It has to come up before anything leaves it where one looks.
    if(RunBlend>(Remote?.6f:.3f)||Stowed||StowBlend>(Remote?.6f:.35f))return EVerdict::GunNotUp;
    if(Tool==3&&Now+(Remote?FMath::Clamp(3.1*FireGap(),.22,.34):.035)<NextWren)return EVerdict::TooSoon;
    return EVerdict::Pass;
}
void ARunner::Fired_Implementation(FRotator Facing,FVector From,double Seen,int32 Id,uint8 Side){
    const double Now=GetWorld()->GetTimeSeconds();const bool Told=Person(),Remote=Told&&!IsLocallyControlled();const EVerdict V=Judge(Facing,Now);
    if(Told){
        if(V==EVerdict::Pass){UE_LOG(LogWeaponDamage,Log,TEXT("SHOT %d server PASS %s rounds=%d picture=%.3fs old"),Id,Arsenal::Name(GunId()),Magazine,Now-Seen);}
        else{UE_LOG(LogWeaponDamage,Log,TEXT("SHOT %d server REJECT reason=%s"),Id,Reason(V));}
    }
    if(V==EVerdict::Pass||V==EVerdict::GunNotUp||V==EVerdict::TooSoon)FastRun=false;
    if(V==EVerdict::Empty)Act_Implementation(4);
    const float Closed=Believed((Side>>2)/63.f,Id);if(Prism()){Squeezed=Shuts=false;FocusHeld=Focus=0;}
    if(V!=EVerdict::Pass)return;
    // Somebody on another computer is a little ahead of what the server has heard of them. Their eye counts, as long as they can have got there.
    ShotOff=FVector::ZeroVector;
    if(Remote){
        const FVector Own=ViewOrigin();const double Off=FVector::Dist(From,Own),Most=70+FMath::Max(GetVelocity().Size(),300.)*FFlight::Old;
        if(!From.ContainsNaN()&&Off<=Most&&!GetWorld()->LineTraceTestByChannel(Own,From,ECC_Visibility,FCollisionQueryParams(NAME_None,false,this)))ShotOff=From-Own;
        else UE_LOG(LogWeaponDamage,Log,TEXT("SHOT %d server EYE kept, theirs is %.0fcm off"),Id,Off);
        if(Now-Seen>FFlight::Old||Seen>Now+.05)UE_LOG(LogWeaponDamage,Log,TEXT("SHOT %d server PICTURE %.3fs old, counted as %.3fs"),Id,Now-Seen,FMath::Clamp(Now-Seen,0.,FFlight::Old));
    }
    ShotNow=Id;ShotRound=0;ShotLag=Told?FMath::Clamp(Now-Seen,0.,FFlight::Old):-1;
    // One frame of early tolerance, charged against the next interval. This
    // prevents a 33 ms frame from losing an input while preserving long-run rate.
    if(Tool==3){
        NextWren=FMath::Max(NextWren,Now-.027)+FireGap();
        if(Timmy()&&FParse::Param(FCommandLine::Get(),TEXT("DustwakeTest")))
            UE_LOG(LogTemp,Display,TEXT("ANIMAL stamp=%d drive=%d hits=%d period=%.5f"),AnimalStage()+1,RelayDrive,ChargeHits,FireGap());
    }
    WeaponReady=Tool==3?0.f:(Remote?WeaponReady:0.f)+FireGap()-.012f;
    const bool Shoulder=(Side&1)!=0,OnLeft=(Side&2)!=0;Focus=Closed;Discharge(Facing,Shoulder,OnLeft);Focus=0;
    if(Tool==0&&!Kit){BurstLeft=2;BurstClock=.058f;BurstShoulder=Shoulder;BurstLefty=OnLeft;}
}
void ARunner::BurstTick(float D){
    if(BurstLeft<=0)return;
    if(Tool!=0||Kit||Magazine<=0||Reload>0||Heal>0||IsRolling()||Fading>0||(Roped()&&!Clings())){BurstLeft=0;return;}
    BurstClock-=D;
    while(BurstLeft>0&&BurstClock<=0&&Magazine>0){BurstClock+=.058f;BurstLeft--;ShotRound++;Discharge(HeldAim(),BurstShoulder,BurstLefty);}
}
// One round, or one shell, leaves the gun. Only the server gets here.
void ARunner::Discharge(FRotator Facing,bool Shoulder,bool OnLeft){
    const auto& Gun=Gear().Gun;
    const FVector Eye=ViewOrigin()+ShotOff,Dir=Facing.Vector();
    const double Now=GetWorld()->GetTimeSeconds(),Seen=ShotLag<0?-1:Now-ShotLag;
    StopDigging();Magazine--;Loosed++;if(!Flight)Flight=MakeShared<FFlight>();if(GunId()==Arsenal::Hammer)Boiled();
    if(Tool==3&&FParse::Param(FCommandLine::Get(),TEXT("DustwakeTest")))
        UE_LOG(LogTemp,Display,TEXT("WREN fired time=%.5f mag=%d yaw=%.3f pitch=%.3f spread=%.5f"),Now,Magazine,Facing.Yaw,Facing.Pitch,Spread());
    FCollisionQueryParams Q(NAME_None,false,this);
    FVector Point=Eye+Dir*20000;
    FVector Origin=Eye;
    // Use the camera to choose a focus point, then trace from the courier against cover.
    if(Shoulder){
        const float ShoulderFocus=Mine()?AimEase:(Aiming?1.f:0.f);
        FVector Desired=Eye+Facing.RotateVector(ShoulderOffset(OnLeft,ShoulderFocus,FMath::Max(HipDip,SlideBlend*.77f)));
        FHitResult H;Origin=GetWorld()->SweepSingleByChannel(H,Eye,Desired,FQuat::Identity,ECC_Camera,FCollisionShape::MakeSphere(14),Q)?H.Location:Desired;
    }
    if(Mine()&&Feel.CameraActive&&FVector::DistSquared(Feel.ShotEye,Eye)<FMath::Square(430.)){
        // Resolve crosshair from the rendered shoulder even during V. The
        // gameplay ray below still has to clear cover from the player.
        FHitResult Block;
        Origin=GetWorld()->LineTraceSingleByChannel(Block,Eye,Feel.ShotEye,ECC_Visibility,Q)?Block.Location:Feel.ShotEye;
    }
    // What the middle of the picture lies on, with everybody standing where the picture shows them.
    if(FFlight::FMet On;FFlight::First(*this,Origin,Dir,20000,Seen,0,On))Point=Origin+Dir*On.Along;
    // Every round leaves inside the cone the crosshair shows, more often near its middle than at its edge. Of a shell the first pellet goes where one points.
    const FVector Way=(Point-Eye).GetSafeNormal();const float Half=FFlight::Exact?0.f:Spread(),Power=Gun.Power+(Timmy()?AnimalStage():0);FVector Across,Over;Way.FindBestAxisVectors(Across,Over);
    // The shards of the open shutter run together into one line, which carries what all nine of them carried. Almost: the glass keeps a little for itself.
    const bool One=Prism()&&Focus>=Arsenal::Shut;const float Each=Prism()?Power*FMath::Lerp(1.f,.96f,Focus)*(One?9:1):Power;
    FVector First=Way;const int N=Tool==1&&!One?9:1;const double Turned=FMath::FRand()*2*PI;const int32 Fresh=Flight->Air.Num();
    for(int j=0;j<N;j++){
        const double A=N>1?j*2.39996+Turned:FMath::FRand()*2*PI,Off=N>1?j?FMath::Tan(Half)*FMath::Sqrt((j-.5+FMath::FRandRange(-.3f,.3f))/8.):0.:FMath::Tan(Half)*FMath::Pow(FMath::FRand(),.75f);
        const FVector Ray=(Way+Across*(Off*FMath::Cos(A))+Over*(Off*FMath::Sin(A))).GetSafeNormal();
        if(!j)First=Ray;Flight->Fire(*this,Eye,Ray,Each,Seen,ShotNow,N>1?j:ShotRound,Focus);
    }
    // The picture: where the first of them ends if nobody steps into its way. Whoever does is found by the round itself, see Rounds.cpp.
    FHitResult Wall;const bool Hits=GetWorld()->LineTraceSingleByObjectType(Wall,Eye,Eye+First*20000,FCollisionObjectQueryParams(ECC_WorldStatic),Q);
    LastSample=LastSample<0?FMath::RandRange(0,2):(LastSample+FMath::RandRange(1,2))%3;
    const bool Room=GetWorld()->LineTraceTestByChannel(Eye,Eye+FVector(0,0,1250),ECC_Visibility,Q);
    WrenHeat=FMath::Min(1.f,WrenHeat+1/(Gear().Hand.Open+Gear().Hand.Calm));
    if(GetNetMode()==NM_DedicatedServer)RecentShot=.21f;
    Shot(Hits?Wall.ImpactPoint:Eye+First*20000,Tool,LastSample,Hits?SurfaceOf(Wall):0,Room,uint8(FMath::RoundToInt32(Focus*63)));SendNoise(Arsenal::Loud(GunId())*Gear().Noise);
    // The first metres are over within the picture in which one pulls the trigger.
    Flight->Newest=First;Flight->Shots++;
    Flight->Fly(*this,FMath::Max(1/60.f,900/(Gear().Hand.Speed*100)),Fresh);
}
void ARunner::Grown(){
    if(auto* Pilot=Cast<ARelayPilot>(Controller))if(Pilot->CloseTrack)Pilot->CloseTrack->Clip(AnimalStage()==3?365:364,.33f);
    Message(AnimalStage()==3?TEXT("TIMMY II: ANIMAL"):FString::Printf(TEXT("TIMMY II: %d of 4"),AnimalStage()+1),-1);
    ForceNetUpdate();
}
void ARunner::Shot_Implementation(FVector Target,int32 Index,int32 Sample,int32 Surface,bool Indoor,uint8 Closed){
    if(GetNetMode()==NM_DedicatedServer)return;
    const float Shutter=Closed/63.f;const bool Light=Prism(),One=Light&&Shutter>=Arsenal::Shut;
    RunIndex=(Index==3||Index==0)&&RecentShot>(FireGap()>.14f&&Index==3?.0f:.067f)?RunIndex+1:0;      // a slow gun is still in its burst when the last shot is almost forgotten
    const auto& Gun=Gear().Gun;
    Feel.Hold=1.1f;if(!Flight)Flight=MakeShared<FFlight>();
    if(!HasAuthority()){WrenHeat=FMath::Min(1.f,WrenHeat+1/(Gear().Hand.Open+Gear().Hand.Calm));if(GunId()==Arsenal::Hammer)Boiled();}
    {
        // The gun climbs its own way, always the same, and stays up until the finger is off the trigger. A hand that knows it pulls against it.
        const float Hold=(Aiming?1.f:1.2f)*(bIsCrouched&&Skid<=0?.82f:1.f)*(GetCharacterMovement()->IsFalling()?1.25f:1.f)*(Timmy()&&RelayDrive?1.14f:Kit==1?.92f-.056f*Tune():Kit==2?1.f-.07f*Tune():1.f);
        auto Up=Arsenal::Climb(Gear().Hand,GunId(),Index==3||Index==0?RunIndex:Magazine,Gear().First);if(Light)Up.Up*=1-.45f*Shutter;      // one line pushes, the whole cone kicks
        Feel.Climb+=FMath::Clamp(14.f-Rise-Feel.Climb,0.f,Up.Up*Hold);Feel.Swerve+=Up.Side*Hold;RollImpulse=Up.Side*Hold*3.2f;
        if(Index==3){Recess=.053f;Kick+=RunIndex?.077f:.154f;KickSpeed+=Hold*(RunIndex==0?1.58f*Gun.Punch:Gun.Punch+WrenHeat*4.f);}
        else{Kick+=.012f*Gun.Punch*Hold;KickSpeed+=Gun.Punch*Hold;}
    }
    const float Force=(Index==3?(Kit==1||Kit==3?.86f:Kit==4?1.35f:GunId()==Arsenal::Hammer?1.22f:Timmy()&&RelayDrive?1.09f:1.f):Index==0?1.05f:Index==1?1.87f:1.54f)*(Aiming?.79f:1.f);
    Feel.ImpulseRate=FMath::Min(69.f,Feel.ImpulseRate+Force*(RunIndex?20.f:43.f));
    static constexpr float Torque[]={.68f,-.45f,.28f,.66f,-.61f,.47f,-.17f,-.44f,.19f};
    Feel.YawRate+=54.f*Force*Torque[(RunIndex+Sample)%9];
    Feel.Blowback=.087f;if(Swings&&Mine())Swings->Shot(*this,RunIndex==0,Index==3||Index==0?RunIndex:Magazine,Aiming?.84f:1.f);
    Muzzle=Index==3?.057f:.073f;RecentShot=.21f;
    const bool Heard=Ear::Shot(this,Index,Target,Surface,Shutter);
    if(!Heard)ChoirMix::Play(Cast<ARelayPilot>(UGameplayStatics::GetPlayerController(this,0)),this,Index,Sample,Indoor);
    const FVector Start=MuzzleAt();const double Fast=Gear().Hand.Speed*100.;const int32 Which=GunId();const bool Copper=Which==6||Which==Arsenal::Box;const int32 Green=Which==Arsenal::Hammer&&RunIndex%3?1:Arsenal::Burns(Which);      // the hammer lights the room with every third blow
    // Keep the emitter at the visible muzzle, even on the first frame after V.
    if(Flare&&Fracture<.63f){Flare->SetWorldLocation(Start);Flare->SetLightColor(DW::C(Light?0xFFAE3A:Green?0x46FF8C:0xFFD29C));Flare->SetIntensity((Light?17000:Green>1?13000:Index==1?11400:5100)*Site::Glow());}
    for(TActorIterator<ADistrict> I(GetWorld());I;++I){
        // Light has no smoke and no bullet: it stands in the air for a moment, from the glass to where it ends, and throws splinters of itself.
        if(Light){I->Emit(Start,Target,16,One?1:0);I->Streak(Start,One?Target:Start+(Target-Start).GetClampedToMaxSize(2600),1,19,One?.24f:.11f);}
        else{
            I->Emit(Start,Target,Green?17:Index==1?1:0,Green);I->Streak(Start,Target,Fast,Green?5:4);
            // The big one tears the air open. What is left of it hangs there, crooked, and falls down in sparks.
            if(Green==3)I->Streak(Start,Start+(Target-Start).GetClampedToMaxSize(5200),1,5,.46f);
        }
        if(Index==1&&!One){
            // The other pellets, for the eye: they arrive around the first one.
            const FVector Way=(Target-Start).GetSafeNormal();FVector Across,Over;Way.FindBestAxisVectors(Across,Over);
            const float Now_=Focus;Focus=Shutter;const double Wide=FMath::Tan(Spread());Focus=Now_;
            for(int k=1;k<9;k++){
                const double A=k*2.39996+Sample*2.1,Off=Wide*FMath::Sqrt((k-.5)/8.);const FVector Ray=(Way+Across*(Off*FMath::Cos(A))+Over*(Off*FMath::Sin(A))).GetSafeNormal();FHitResult H;
                const bool Met=GetWorld()->LineTraceSingleByObjectType(H,Start,Start+Ray*(Light?2600:4200),FCollisionObjectQueryParams(ECC_WorldStatic),FCollisionQueryParams(NAME_None,false,this));
                if(Light)I->Streak(Start,Met?H.ImpactPoint:Start+Ray*2600,1,19,.07f+.01f*(k%4));if(!Met)continue;
                const float Late=float(FVector::Dist(Start,H.ImpactPoint)/Fast);if(k%2)Flight->Marks.Add({Start,H.ImpactPoint,Late,Late,uint8(SurfaceOf(H)),uint8(Light?2:0)});if(k%3==0&&!Light)I->Streak(Start,H.ImpactPoint,Fast,4);
            }
        }
        break;
    }
    if(Surface){const float Late=float(FVector::Dist(Start,Target)/Fast);Flight->Marks.Add({Start,Target,Late,Late,uint8(Surface),uint8(Light?2:Copper?1:0)});}
    if(FParse::Param(FCommandLine::Get(),TEXT("DistrictLine")))UE_LOG(LogTemp,Display,TEXT("CONTACT shot tool=%d surface=%d range=%.1f"),Index,Surface,FVector::Dist(Start,Target));
    if(Heard)return;
    const int Strike=(Sample+RunIndex)%4;
    if(Surface==3&&ChoirMix::FieldCue(this,Target,202+Strike,3210,RunIndex%3?.31f:.44f))return;
    if(Surface&&FVector::Dist(Start,Target)<9200){
        if(ChoirMix::FieldCue(this,Target,Surface==1?428+Strike:432+Strike,3520,Surface==1?.194f:.268f)){
            ChoirMix::FieldCue(this,Target,Surface==1?376+Strike:202+Strike,3100,.121f);
            // Emit already supplied this strike. Avoid a second combat Niagara system
            // for each mark on the pavement. Armor breaks retain their own emitter.
            return;
        }
    }
    if(Surface&&FVector::Dist(Start,Target)<9200){
        if(Surface!=3)Shatter(Target+(Start-Target).GetSafeNormal()*6,Surface==1?.24f:.42f);
        const FString Impact=FString(Surface==1?TEXT("Grit"):TEXT("Alloy"))+FString::FromInt(Sample);
        const FVector Point=Target+(Start-Target).GetSafeNormal()*12;
        FTimerHandle After;
        GetWorldTimerManager().SetTimer(After,FTimerDelegate::CreateWeakLambda(this,[this,Point,Impact](){
            DW::At(this,Impact,Point,.26f,FMath::FRandRange(.94f,1.05f));
        }),.028f+FVector::Dist(Start,Point)/34000.f,false);
    }
}
