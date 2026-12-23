#include "Foundry.h"
#include "Earshot.h"
#include "Components/SpotLightComponent.h"
#include "Camera/PlayerCameraManager.h"
// The lamp on the shoulder strap. It shows the way through dark wards, and it shows everybody else where you are.
// The Choir runs on the building's old current. Whatever of it comes close pulls the light out of a lamp before it can be seen or heard.
static float Tremble(float T){                                  // a bad contact: mostly fine, then not at all
    const float A=FMath::PerlinNoise1D(T*7.3f),B=FMath::PerlinNoise1D(T*23.f+41);
    return FMath::Clamp(.5f+1.15f*A+.6f*B,0.f,1.f);
}
void ARunner::LampTick(float D){
    if(GetNetMode()==NM_DedicatedServer)return;
    if(LampOn!=LampWas){LampWas=LampOn;if(Active)Ear::Move(this,Ear::Lamp);}
    if((Heal>0)!=HealWas){HealWas=Heal>0;if(HealWas&&Active)Ear::Move(this,Ear::Heal);}
    // Somebody on the floor: the lamp goes with them.
    const bool Want=LampOn&&Active&&(Fading<=0||FMath::Fmod(Fading,1.3f)>.7f);
    BeamLife=FMath::FInterpTo(BeamLife,Want?1.f:0.f,D,Want?24.f:15.f);
    const auto* Me=GetWorld()->GetFirstPlayerController();const auto* Camera=Me?Me->PlayerCameraManager.Get():nullptr;
    const FVector Eye=Camera?Camera->GetCameraLocation():GetActorLocation();const double Far=FVector::Dist(Eye,GetActorLocation());
    const FRotator Aim=Mine()?GetControlRotation():GetBaseAimRotation();
    if(BeamLife<.02f||Far>7000){
        BeamTurn=Aim;if(Beam&&Beam->IsVisible()){Beam->SetVisibility(false);Glare->SetVisibility(false);}
        return;
    }
    if(!Beam){
        Beam=NewObject<USpotLightComponent>(this);Beam->SetupAttachment(RootComponent);Beam->SetAbsolute(true,true,true);
        Beam->SetIntensityUnits(ELightUnits::Candelas);Beam->SetLightColor(DW::C(0xFFE9C4));Beam->SetAttenuationRadius(3400);
        Beam->SetInnerConeAngle(10);Beam->SetOuterConeAngle(35);Beam->SetSourceRadius(1.6f);Beam->SetVolumetricScatteringIntensity(1.4f);Beam->SetIntensity(0);
        Beam->RegisterComponent();
        Glare=NewObject<UStaticMeshComponent>(this);Glare->SetupAttachment(RootComponent);Glare->SetAbsolute(true,true,true);
        Glare->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane")));Glare->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Glare->SetMaterial(0,Foundry::Film(Glare,TEXT("Sunburst"),0xFFE2B0,1,5.f));Glare->SetCastShadow(false);Glare->RegisterComponent();Glare->SetVisibility(false);
    }
    // Every machine of the Choir drinks from it: the walking bells across a whole hall, the small ones only up close.
    float Pull=0;
    for(TActorIterator<ASentry> I(GetWorld());I;++I)if(I->Hull>0&&I->Jam<=0){
        const float Reach=I->Grade==3?2600.f:I->Grade==2?1700.f:620.f,Gap=float(FVector::Dist(I->GetActorLocation(),GetActorLocation()));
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
    const FVector At=Inside?ViewOrigin()+Q.RotateVector(FVector(6,-19,-15)):GetMesh()->GetSocketLocation(TEXT("clavicle_l"))+Q.RotateVector(FVector(15,-9,1));
    Beam->SetWorldLocationAndRotation(At,Turn);Beam->SetIntensity(132.f*Power);
    // A shadow costs a second picture of the room. Only the lamps that matter get one: our own, and one that is near.
    static uint64 Frame=0;static int32 Others=0;if(Frame!=GFrameCounter){Frame=GFrameCounter;Others=0;}
    const bool Sharp=Mine()||(Far<2300&&Others++<1);if(bool(Beam->CastShadows)!=Sharp)Beam->SetCastShadows(Sharp);
    if(!Beam->IsVisible())Beam->SetVisibility(true);
    // Whoever looks into it sees a star instead of a person.
    const FVector To=(Eye-At).GetSafeNormal();const float Face=float(FMath::Max(0.,To|Q.GetForwardVector()));const bool Star=!Inside&&Face>.2f&&Power>.05f;
    if(Glare->IsVisible()!=Star)Glare->SetVisibility(Star);
    if(Star){const float Size=(9+float(FMath::Min(1.,Far/2600.))*46+110*FMath::Pow(Face,14.f))*FMath::Sqrt(Power);Glare->SetWorldLocationAndRotation(At+To*7,FRotationMatrix::MakeFromZ(To).Rotator());Glare->SetWorldScale3D(FVector(Size*.01));}
}
