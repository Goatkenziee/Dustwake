#include "Relay.h"
#include "Walk.h"
#include "Site.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

// Nobody is lost inside a building. Walls are thin skins to a body that gets squeezed hard enough, and behind them there is no way out.
// Whoever stands below every floor or in no room at all for more than a second is put back to the last place where the ground was firm.
void ARunner::Astray(float D){
    if(!HasAuthority()||!Active||Roped()||Towed){Adrift=0;return;}
    const bool Fell=GetActorLocation().Z<-220;                   // nothing in either place lies that deep
    if((AstrayClock+=D)<.2f&&!Fell)return;
    const float Gone=Fell?2.f:AstrayClock;AstrayClock=0;
    const auto* Map=UWalkMap::Of(this);if(!Map||!Map->Num())return;
    const FVector Here=GetActorLocation(),Feet=Here-FVector(0,0,GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
    // In the air and yet always at the same spot, however high: thrown into a corner and wedged between two walls. Out of it, to the nearest place with room for a body.
    const bool InAir=GetCharacterMovement()->IsFalling(),Hangs=InAir&&FVector::Dist(Here,Midair)<3;Midair=Here;
    if(Hangs){
        if((Adrift+=Gone)<.7f)return;
        Adrift=0;const int32 m=Map->At(Feet,45);if(m<0)return;
        const FVector Out=Map->Spot(m)+FVector(0,0,Here.Z-Feet.Z+2);GetCharacterMovement()->StopMovementImmediately();
        if(!TeleportTo(Out,GetActorRotation()))SetActorLocation(Out,false,nullptr,ETeleportType::TeleportPhysics);
        UE_LOG(LogTemp,Display,TEXT("ASTRAY courier wedged at %.0f %.0f %.0f, now at %.0f %.0f"),Here.X,Here.Y,Here.Z,Out.X,Out.Y);
        return;
    }
    const int32 n=Map->At(Feet);const double Side=n<0?1e9:FVector::Dist2D(Map->Spot(n),Feet),Under=n<0?0:Map->Spot(n).Z-Feet.Z;
    if(Side<60&&FMath::Abs(Under)<30){Adrift=0;if(!InAir)Firm=Here;return;}
    // Below the floor beside it, or outside of everything. On a crate, a shelf or a window sill one is still in a room.
    if(!(Under>45&&Side<170)&&Site::Within(Here)){Adrift=0;return;}
    if((Adrift+=Gone)<1.2f||Firm.IsZero())return;
    Adrift=0;GetCharacterMovement()->StopMovementImmediately();
    if(!TeleportTo(Firm,GetActorRotation()))SetActorLocation(Firm,false,nullptr,ETeleportType::TeleportPhysics);
    UE_LOG(LogTemp,Display,TEXT("ASTRAY courier brought back from %.0f %.0f %.0f to %.0f %.0f %.0f"),Here.X,Here.Y,Here.Z,Firm.X,Firm.Y,Firm.Z);
}
