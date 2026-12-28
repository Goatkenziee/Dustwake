#include "Foundry.h"
#include "Earshot.h"
#include "Lineup.h"
#include "Components/SpotLightComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/TextureLightProfile.h"
// The lamp on the shoulder strap. It shows the way through dark wards, and it shows everybody else where you are.
// The Choir runs on the building's old current. Whatever of it comes close pulls the light out of a lamp before it can be seen or heard.
static float Tremble(float T){                                  // a bad contact: mostly fine, then not at all
    const float A=FMath::PerlinNoise1D(T*7.3f),B=FMath::PerlinNoise1D(T*23.f+41);
    return FMath::Clamp(.5f+1.15f*A+.6f*B,0.f,1.f);
}
// What the beam finds. The bright spot on a wall is a lamp itself: it lights the room, in the colour of the wall. Without that a torch
// looks like a slide projector: a disc on the wall, and black everywhere else.
struct FTorch{
    static constexpr int32 Rays=7;
    FVector At[Rays],Way[Rays];FLinearColor Ink[Rays];float Off[Rays];bool Hit[Rays]={};int32 Next=1;
    FVector Seat=FVector::ZeroVector,Face=FVector::UpVector;FLinearColor Tint=FLinearColor::White;float Give=0,Gap=600,Ahead=6;bool Fresh=true;
    void Cast(const AActor* Who,const FVector& From,const FQuat& Q,int32 k){
        // The hard core, three rays in the halo round it, three in the wide weak rest.
        const double Out=k==0?0:k<4?.14:.36,A=k*2.0944+(k<4?0:1.05);const FVector Dir=Q.RotateVector(FVector(1,Out*FMath::Cos(A),Out*FMath::Sin(A)).GetSafeNormal());
        FHitResult H;FCollisionQueryParams Params(NAME_None,false,Who);Hit[k]=Who->GetWorld()->LineTraceSingleByChannel(H,From,From+Dir*3400,ECC_Visibility,Params);
        Off[k]=Hit[k]?float(H.Distance):3400.f;if(!Hit[k])return;
        At[k]=H.ImpactPoint;Way[k]=H.ImpactNormal;Ink[k]=Wall(H.ImpactPoint+H.ImpactNormal*20,H.ImpactNormal);
    }
    // How much light the walls of a room give back, and in which colour.
    static FLinearColor Wall(const FVector& P,const FVector& N){
        static const FLinearColor Of[]={{.46f,.47f,.40f},{.46f,.47f,.40f},{.50f,.48f,.42f},{.36f,.38f,.30f},{.44f,.47f,.41f},{.52f,.54f,.50f},{.45f,.50f,.49f},{.48f,.49f,.46f},{.30f,.19f,.14f},{.42f,.43f,.38f},{.46f,.47f,.40f},{.42f,.42f,.38f},
            {.47f,.44f,.38f},{.46f,.42f,.35f},{.48f,.50f,.46f},{.48f,.45f,.38f},{.30f,.25f,.21f},{.28f,.27f,.26f},{.74f,.78f,.82f},{.32f,.31f,.30f},{.70f,.73f,.78f},{.46f,.46f,.42f},{.50f,.52f,.50f}};
        const auto* Room=Site::Hospital?Site::RoomAt(P):nullptr;const int32 S=Room?Room->Style:-1;const FLinearColor C=S>=0&&S<int32(UE_ARRAY_COUNT(Of))?Of[S]:FLinearColor(.30f,.28f,.26f);
        return S==18||S==20||N.Z<.7?C:C*.62f;                     // floors are trodden dark, unless there is snow on them
    }
    void Settle(float D,const FVector& From){
        static constexpr float Share[Rays]={.31f,.12f,.12f,.12f,.11f,.11f,.11f};
        FVector P=FVector::ZeroVector,N=FVector::ZeroVector;FLinearColor C(0,0,0,0);double Sum=0;float Back=0;
        for(int32 k=0;k<Rays;k++)if(Hit[k]){
            // Rays that ended somewhere else altogether count little for the place, or the light would hang in the air between a near post and a far wall.
            const float G=Share[k]*(Ink[k].R+Ink[k].G+Ink[k].B)/3;const double Near=Fresh?1:1/(1+FVector::DistSquared(At[k],Seat)/90000.),W=G*Near;
            P+=At[k]*W;N+=Way[k]*W;C+=Ink[k]*float(W);Sum+=W;Back+=G;
        }
        const float Quick=Fresh?1.f:1-FMath::Exp(-D*13.f);Gap+=(FMath::Min(Off[0],1800.f)-Gap)*(Fresh?1.f:1-FMath::Exp(-D*9.f));
        Give+=(Back-Give)*Quick;if(Sum<=0)return;
        N=N.GetSafeNormal();if(N.IsNearlyZero())N=(From-P/Sum).GetSafeNormal();
        Seat+=(P/Sum+N*14-Seat)*Quick;Face=(Face+(N-Face)*Quick).GetSafeNormal();C*=float(1/Sum);const float Top=FMath::Max(.05f,FMath::Max3(C.R,C.G,C.B));Tint+=(C*(1/Top)-Tint)*Quick;Fresh=false;
    }
};
void ARunner::LampTick(float D){
    if(GetNetMode()==NM_DedicatedServer)return;
    if(Mine())Lineup::Light(this);
    if(LampOn!=LampWas){LampWas=LampOn;if(Active)Ear::Move(this,Ear::Lamp);}
    PhysicLook(D);
    // Somebody on the floor: the lamp goes with them.
    const bool Want=LampOn&&Active&&(Fading<=0||FMath::Fmod(Fading,1.3f)>.7f);
    BeamLife=FMath::FInterpTo(BeamLife,Want?1.f:0.f,D,Want?24.f:15.f);
    const auto* Me=GetWorld()->GetFirstPlayerController();const auto* Camera=Me?Me->PlayerCameraManager.Get():nullptr;
    const FVector Eye=Camera?Camera->GetCameraLocation():GetActorLocation();const double Far=FVector::Dist(Eye,GetActorLocation());
    const FRotator Aim=Mine()?GetControlRotation():GetBaseAimRotation();
    if(BeamLife<.02f||Far>7000){
        BeamTurn=Aim;if(Beam&&Beam->IsVisible()){Beam->SetVisibility(false);Glare->SetVisibility(false);Bounce->SetVisibility(false);}
        if(Torch)Torch->Fresh=true;
        return;
    }
    if(!Beam){
        Beam=NewObject<USpotLightComponent>(this);Beam->SetupAttachment(RootComponent);Beam->SetAbsolute(true,true,true);
        // The reflector decides what a torch looks like: a small hard core, a halo round it, and a weak wide rest that ends with an edge.
        // Art/Milestone1/torch.py writes that as a light profile. Without the file a plain cone has to do.
        auto* Reflector=LoadObject<UTextureLightProfile>(nullptr,TEXT("/Game/World/Forge/IES_Torch.IES_Torch"),nullptr,LOAD_NoWarn|LOAD_Quiet);
        Torch=MakeShared<FTorch>();Beam->SetIntensityUnits(ELightUnits::Candelas);Beam->SetLightColor(DW::C(0xFFF4E4));Beam->SetAttenuationRadius(4200);if(Reflector)Beam->SetIESTexture(Reflector);
        Beam->SetInnerConeAngle(Reflector?34.f:3.f);Beam->SetOuterConeAngle(Reflector?36.f:27.f);Beam->SetSourceRadius(1.2f);Beam->SetVolumetricScatteringIntensity(.35f);Beam->SetIntensity(0);
        Beam->RegisterComponent();
        Bounce=NewObject<USpotLightComponent>(this);Bounce->SetupAttachment(RootComponent);Bounce->SetAbsolute(true,true,true);Bounce->SetIntensityUnits(ELightUnits::Candelas);Bounce->SetAttenuationRadius(1400);
        Bounce->SetInnerConeAngle(38);Bounce->SetOuterConeAngle(86);Bounce->SetSourceRadius(34);Bounce->SetSoftSourceRadius(60);Bounce->SetSpecularScale(.15f);Bounce->SetCastShadows(false);Bounce->SetVolumetricScatteringIntensity(.4f);
        Bounce->SetIntensity(0);Bounce->RegisterComponent();Bounce->SetVisibility(false);
        Glare=NewObject<UStaticMeshComponent>(this);Glare->SetupAttachment(RootComponent);Glare->SetAbsolute(true,true,true);
        Glare->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane")));Glare->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Glare->SetMaterial(0,Foundry::Film(Glare,TEXT("Sunburst"),0xFFE2B0,1,5.f));Glare->SetCastShadow(false);Glare->RegisterComponent();Glare->SetVisibility(false);
    }
    // Every machine of the Choir drinks from it: the walking bells across a whole hall, the small ones only up close.
    float Pull=0;
    for(TActorIterator<ASentry> I(GetWorld());I;++I){
        const float Reach=I->Gloom(),Gap=float(FVector::Dist(I->GetActorLocation(),GetActorLocation()));
        if(Gap<Reach)Pull=FMath::Max(Pull,(1-Gap/Reach)*(I->Charge>0?1.5f:1.f));
    }
    Dread=FMath::FInterpTo(Dread,FMath::Max(Pull,DamageGlow*1.6f),D,3.1f);
    const float Time=GetWorld()->GetTimeSeconds()+Alias*17.f,Weak=FMath::Clamp(Dread*1.5f-.12f,0.f,.94f);
    const float Power=BeamLife*(1-Weak*(1-Tremble(Time)));
    // It hangs on a strap, not on the eyes: it comes after the look, and it nods with every step.
    BeamTurn=FMath::RInterpTo(BeamTurn,Aim,D,16.f);
    const float Beat=TravelPhase*2*PI,Go=FMath::Min(1.5f,SpeedBlend/420.f);
    const FRotator Turn=BeamTurn+FRotator(.75f*Go*FMath::Sin(Beat*2),.95f*Go*FMath::Sin(Beat),0);const FQuat Q=Turn.Quaternion();
    const bool Inside=Mine()&&!ThirdPerson&&Fading<=0;
    // Through one's own eyes the lamp sits ahead of one's own hands: otherwise it would light a glove brighter than the room. Not inside a wall, though.
    Torch->Ahead=FMath::Clamp(Torch->Gap+Torch->Ahead-34,6.f,38.f);
    const FVector At=Inside?ViewOrigin()+Q.RotateVector(FVector(Torch->Ahead,-19,-14)):GetMesh()->GetSocketTransform(TEXT("spine_05")).TransformPosition(FVector(0,25,-10.4));      // on the left strap, high on the chest
    // It is aimed at what one looks at, not beside it: the beam and the eyes meet on the wall.
    const FVector Meet=ViewOrigin()+Q.RotateVector(FVector(FMath::Clamp(double(Torch->Gap),220.,1500.),0,0));const FQuat Aimed=(Meet-At).ToOrientationQuat();
    Torch->Cast(this,At,Aimed,0);if(Torch->Fresh)for(int32 k=1;k<FTorch::Rays;k++)Torch->Cast(this,At,Aimed,k);else{Torch->Cast(this,At,Aimed,Torch->Next);Torch->Next=Torch->Next%(FTorch::Rays-1)+1;}
    Torch->Settle(D,At);
    // Right in front of a wall a real one blinds. The hand is held back a little, as the eye would do it.
    const float Metres=Torch->Gap*.01f,Spared=Metres*Metres/(Metres*Metres+6.f);
    Beam->SetWorldLocationAndRotation(At,Aimed.Rotator());Beam->SetIntensity(900.f*(.08f+.92f*Spared)*Power*Site::Glow());
    // A shadow costs a second picture of the room. Only the lamps that matter get one: our own, and one that is near.
    static uint64 Frame=0;static int32 Others=0;if(Frame!=GFrameCounter){Frame=GFrameCounter;Others=0;}
    const bool Sharp=Mine()||(Far<2300&&Others++<1);if(bool(Beam->CastShadows)!=Sharp)Beam->SetCastShadows(Sharp);
    if(!Beam->IsVisible())Beam->SetVisibility(true);
    if(Mine()&&Site::Hospital)for(TActorIterator<ADistrict> I(GetWorld());I;++I){I->Dust(At,Aimed.GetForwardVector(),Power);break;}
    static uint64 Then=0;static int32 Walls=0;if(Then!=GFrameCounter){Then=GFrameCounter;Walls=0;}
    const float Glow=84.f*Torch->Give*(.15f+.85f*Spared)*Power;const bool Lit=Glow>.15f&&(Mine()||(Far<1800&&Walls++<2));
    if(Lit){Bounce->SetWorldLocationAndRotation(Torch->Seat,Torch->Face.Rotation());Bounce->SetLightColor(Torch->Tint*FLinearColor(DW::C(0xFFF4E4)));Bounce->SetIntensity(Glow*Site::Glow());}
    if(Bounce->IsVisible()!=Lit)Bounce->SetVisibility(Lit);
    // Whoever looks into it sees a star instead of a person.
    const FVector To=(Eye-At).GetSafeNormal();const float Face=float(FMath::Max(0.,To|Q.GetForwardVector()));const bool Star=!Inside&&Face>.2f&&Power>.05f;
    if(Glare->IsVisible()!=Star)Glare->SetVisibility(Star);
    if(Star){const float Size=(9+float(FMath::Min(1.,Far/2600.))*46+110*FMath::Pow(Face,14.f))*FMath::Sqrt(Power);Glare->SetWorldLocationAndRotation(At+To*7,FRotationMatrix::MakeFromZ(To).Rotator());Glare->SetWorldScale3D(FVector(Size*.01));}
}
