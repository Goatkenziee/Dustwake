#include "Relay.h"
#include "Arsenal.h"
#include "Earshot.h"
#include "Rounds.h"
#include "GameFramework/CharacterMovementComponent.h"
// The gun that speaks when the finger lets go. As long as the finger holds the trigger the shutter closes: out of a cone for a room comes one line for a street.
// Whoever holds it sees and hears it at once on their own computer. How far the shutter really was, the server measures itself.
bool ARunner::MayFocus() const{
    return Active&&Prism()&&Magazine>0&&Reload<=0&&Heal<=0&&!Tending&&Fading<=0&&!IsRolling()&&(!Roped()||Clings())&&!Stowed&&StowBlend<.6f&&!Helping.IsValid()&&!Waits();
}
void ARunner::Press(bool On){
    if(On==Squeezed)return;
    Squeezed=On;FocusHeld=Focus=0;Squeeze(On);
}
void ARunner::Squeeze_Implementation(bool On){
    const bool May=On&&MayFocus();Shuts=May;
    if(!IsLocallyControlled()){Squeezed=May;FocusHeld=Focus=0;}
}
void ARunner::FocusTick(float D){
    const bool Own=IsLocallyControlled();if(!Own&&!HasAuthority())Squeezed=Shuts;                 // of everybody else one knows what the server says
    if(Squeezed&&!MayFocus()){Squeezed=false;if(HasAuthority())Shuts=false;else if(Own)Squeeze(false);}
    // It does not begin while the glass still cools from the last word. The gun of a person on another computer is a quarter of a second ahead of what the server knows.
    if(Squeezed&&WeaponReady<=(HasAuthority()&&!Own?.22f:0.f))FocusHeld+=D;
    if(!Squeezed)FocusHeld=0;
    Focus=Squeezed?Arsenal::Shutter(FocusHeld):0;
    // What one sees of it springs open again when the word is out.
    Iris=Squeezed?FMath::Max(Focus,FMath::Max(0.f,Iris-D/.13f)):FMath::Max(0.f,Iris-D/.13f);
    Ear::Shutter(this,LensId,Squeezed&&Focus>0,Focus);
}
// What the server believes of the shutter that came along with a shot: no more than the finger can have done in the time since the server heard of it.
float ARunner::Believed(float Claimed,int32 Id) const{
    if(!Prism())return 0;const float Most=Arsenal::Shutter(FocusHeld+(IsLocallyControlled()?.02f:.12f));
    if(Claimed>Most+.02f&&Person())UE_LOG(LogWeaponDamage,Log,TEXT("SHOT %d server SHUTTER claimed=%.2f counted=%.2f"),Id,Claimed,Most);
    return FMath::Clamp(Claimed,0.f,Most);
}
