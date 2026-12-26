// Breath, weight and falling. The server counts, everybody else is told.
#include "Strain.h"
#include "Weight.h"
#include "Relay.h"
#include "Haul.h"
#include "Reclaim.h"
#include "Earshot.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

float Strain::Fall(float Drop){return Drop<=Free?0.f:9*FMath::Pow((Drop-Free)*.01f,1.55f);}
float Strain::Heard(float Drop){return FMath::Min(Of(Land).Heard+3.1f*FMath::Max(0.f,Drop),2700.f);}
float Strain::Floor(uint8 Below){
    switch(Below){case Ear::Glass:return 1.7f;case Ear::Metal:case Ear::Grate:return 1.3f;case Ear::Water:return 1.25f;case Ear::Boards:return 1.1f;case Ear::Snow:return .6f;case Ear::Sand:return .8f;default:return 1;}
}
float Strain::Weight(uint8 Thing){
    // In tenths of a kilo, in the order of Haul.h.
    static constexpr uint8 T[]={1,2,1,3,6,5,1,24,18,  2,1,4,2,7,1,8,9,21,  3,1,9,1,12,1,1,4,  22,26,14,3,17,2,46,28,  19,11,16,8,9,88,15,34,  2,13,17,41,  31,6,22,  9,6,5,7,9,3,2,14,4,1,4,11,  3};
    static_assert(UE_ARRAY_COUNT(T)==Haul::Count,"one weight for every thing");
    if(Haul::IsGun(Thing))return 3.4f*Arsenal::Get(Thing-Haul::Guns).Weight;
    return Thing<Haul::Count?T[Thing]*.1f:0.f;
}
// The best of what fits between two layers of canvas: small, light, and nothing that the whole building is looking for.
int32 Strain::Pocket(const TArray<uint8>& Things){
    int32 Best=-1,Top=0;
    for(int32 i=0;i<Things.Num();i++){
        const uint8 T=Things[i];if(T>=Haul::Count||T==Haul::Archive||T==Haul::Reel||Haul::Things[T].Rank>3||Weight(T)>.85f)continue;
        if(Haul::Worth(T)>Top){Top=Haul::Worth(T);Best=i;}
    }
    return Best;
}
// The pack and whoever is in a jar on one's back. The guns one went in with are part of the clothes.
float ARunner::Load() const{
    float Sum=0;for(uint8 T:Things)Sum+=Strain::Weight(T);
    return Sum+8.5f*Reclaim::Count(Carried);
}
float ARunner::Burden() const{return FMath::Clamp((Load()-Strain::Light)/(Strain::Heavy-Strain::Light),0.f,1.f);}
float ARunner::Nimble() const{return (1-Arsenal::Plate(Coat).Slow)*(1-.16f*Burden())*(Stowed?1.05f:1.f)*(Stagger>0?.52f:1.f);}
bool ARunner::Spry(uint8 Deed) const{return !Winded&&Stamina>=Strain::Of(Deed).Cost;}
void ARunner::Spend(uint8 Deed){
    if(!HasAuthority())return;
    Stamina=FMath::Max(0.f,Stamina-Strain::Of(Deed).Cost*(1+.35f*Burden()));Breather=FMath::Max(Breather,Strain::Rest);
    if(Stamina<=.01f&&!Winded){Winded=true;Breather=Strain::Gasp;}
}
// What the body is doing right now, as a line of the table.
uint8 ARunner::Doing() const{
    using namespace Strain;const float V=float(GetVelocity().Size2D());
    if(IsRolling())return Roll;if(Skid>0)return Slide;
    if(FastRun&&V>430)return Run;
    if(V<25)return bIsCrouched?Stoop:Stand;
    return bIsCrouched?Creep:Aiming?Sight:Walk;
}
void ARunner::BreathTick(float D){
    const uint8 Now=Doing();const float Cost=Strain::Of(Now).Cost;
    if(Now==Strain::Run){
        // With the gun on the back the arms are free, and a run lasts a quarter longer.
        Stamina-=Cost*(Stowed?.8f:1.f)*(1+.5f*Burden())*D;Breather=Strain::Rest;
        if(Stamina<=0){Stamina=0;Winded=true;FastRun=false;Breather=Strain::Gasp;ForceNetUpdate();}
    }else if(Now!=Strain::Roll&&Now!=Strain::Slide&&!GetCharacterMovement()->IsFalling()&&ReelTime<=0&&(Breather-=D)<=0){
        Stamina=FMath::Min(100.f,Stamina-Cost*(1-.35f*Burden())*D);
    }
    if(Winded&&Stamina>=Strain::Back)Winded=false;
}
// The step that has just come down, and who hears it.
void ARunner::Tread(){
    if(!HasAuthority()||!Active||Bound())return;
    const float R=Strain::Of(Doing()).Heard;if(R<=0)return;
    const FVector Feet=GetActorLocation()-FVector(0,0,GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
    SendNoise(R*Strain::Floor(uint8(Ear::Ground(this,Feet)))*(1+.15f*Burden()),true);
}
// The highest point of the way down is what counts. Whoever is set down somewhere by the game has not fallen.
void ARunner::FallTick(float D){
    const auto* Move=GetCharacterMovement();const float Feet=float(GetActorLocation().Z-GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
    Stagger=FMath::Max(0.f,Stagger-D);
    const bool Moved=FMath::Abs(Feet-FeetWas)>70+2600*D;FeetWas=Feet;
    if(FallOwes>0){
        // A roll that begins with the landing takes most of it away. It has a sixth of a second.
        if(IsRolling()){FallOwes=0;UE_LOG(LogTemp,Display,TEXT("STRAIN rolled out of a fall"));if(FallHurt>=1)TakeHit(FallHurt*.3f,nullptr,true);}
        else if((FallOwes-=D)<=0){FallOwes=0;if(FallHurt>=1)TakeHit(FallHurt,nullptr,true);}
    }
    // The winch brakes. Whoever the chain has pulled up somewhere comes down again without a scratch, once.
    if(CableOut&&(ReelTime>0||Roped()))Eased=true;
    if(!Active||Bound()||Moved||Roped()||ReelTime>0||!Move->IsFalling()){
        const float Drop=Peak-Feet;
        if(Airborne&&Active&&!Moved&&!Waits()&&Move->IsMovingOnGround()&&Drop>70){
            Feel.Drop=Drop;
            if(HasAuthority()){
                SendNoise(Strain::Heard(Drop));FallHurt=Eased?0.f:Strain::Fall(Drop);FallOwes=FallHurt>=1?.17f:0.f;
                if(Drop>250&&!IsRolling()){Stagger=FMath::Min(.62f,.2f+(Drop-250)*.0009f);ForceNetUpdate();}
                if(FallHurt>=1)UE_LOG(LogTemp,Display,TEXT("STRAIN fell %.0f cm hurts=%.1f"),Drop,FallHurt);
            }
        }
        if(Move->IsMovingOnGround()&&ReelTime<=0&&!Roped())Eased=false;
        Airborne=false;Peak=Feet;return;
    }
    Airborne=true;Peak=FMath::Max(Peak,Feet);
}
void ARunner::OnJumped_Implementation(){
    Super::OnJumped_Implementation();if(Swings&&Mine())Swings->Leave();
    if(HasAuthority()&&Active){Spend(Strain::Jump);SendNoise(Strain::Of(Strain::Jump).Heard);}
}
// The gun goes onto the back, or comes down from it.
void ARunner::Stow(bool Away){
    if(!HasAuthority()||Stowed==Away||(Away&&(Reload>0||Heal>0||BurstLeft>0||Fading>0)))return;
    Stowed=Away;if(Away)Aiming=false;ForceNetUpdate();
}
