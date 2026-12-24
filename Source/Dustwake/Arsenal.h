#pragma once
#include "CoreMinimal.h"
// The seven guns sculpted in Art/Milestone1/Atelier/guns.cpp. Gun space: origin in the right palm, x along the barrel,
// y to the right, z up, centimetres. They share one grip, one bore height and one magazine well.
namespace Arsenal {
constexpr double Bore=6.4;
constexpr int Count=7,Animal=3;
// The hand works the next round in: seconds after the shot. The picture (Works.cpp) and the sound (Earshot.cpp) both read them here.
struct FHandwork{float Up,Upped,Back,Backed,Home,Homed,Down,Downed;};
constexpr FHandwork Bolt{.24f,.33f,.33f,.45f,.54f,.66f,.66f,.76f},Pump{0,0,.22f,.34f,.40f,.54f,0,0};
// And the same for a magazine, as parts of the time it takes: catch, out, in, home, the palm that makes sure, the knob back and home.
struct FReload{float Catch,Out,In,Home,Palm,Back,Shut;};
constexpr FReload Reload{.150f,.172f,.455f,.478f,.535f,.700f,.742f};
inline const FVector Well(16.6,0,1.6),Knob(14.3,2.2,7.3),Coil(43,0,1.4);
struct FGun{
    const TCHAR* Body; const TCHAR* Mag;
    double Muzzle,SightX,SightZ,Fore; // end of the barrel, the sight and its height, the left wrist
    float Load,Zoom,Weight;           // seconds to change the magazine, field of view over the sights, how slowly it swings
    float Power;                      // one round or pellet, up close
    float Near,Far,Floor;             // full power up to Near, this share of it from Far on
    float Punch,Snap;                 // how hard the gun jumps back, how fast that jump is over
    float Flesh;                      // the share of it that goes through a courier's coat. Every gun needs about a second and a half of hits to bring somebody down
};
// Where the rounds go. A cone is given as its half angle in degrees, and the crosshair draws exactly this cone. Over the sights the first round of
// somebody who stands goes where the dot is. Everything else has a price one can see before one pulls the trigger.
struct FHandle{
    float Hip,Step,Most;              // from the hip: standing, added at a walk, added by the time the cone is fully open
    float Sight,Sway,Top;             // the same over the sights
    float Open;                       // rounds until it is fully open
    float Up,Side;                    // degrees one round throws the view up, and how far it swings to the sides in a long burst
    float Speed;                      // metres a second the round flies
};
inline const FHandle& Handle(int Slot){
    static const FHandle Hands[]={
        {1.9f,1.2f,2.3f,  .04f,.26f,.45f,  7, .42f,.10f,720},     // CINDER: three at a time, on one spot
        {5.1f, .4f, 0.f, 3.00f,.20f, 0.f,  1, 3.4f,.60f,400},     // VESPERS: the cone of its nine pellets. Walking hardly matters to it
        {4.6f,3.0f,2.0f,  0.f ,.24f,.50f,  2, 3.8f,.50f,860},     // KNELL: one round, from somebody who stands still
        {1.4f, .8f,1.9f,  .07f,.27f,.48f, 14, .30f,.17f,420},     // TIMMY II: heavy and slow
        {1.5f, .8f,2.0f,  .06f,.27f,.50f, 14, .25f,.20f,450},     // WREN: light, and it wanders
        {1.2f, .4f,1.5f,  .10f,.18f,.55f, 15, .20f,.15f,480},     // RUSH-9: the one for the run
        {2.4f,1.5f,2.2f,  .04f,.28f,.55f,  3, 1.4f,.35f,640}};    // OXIDE: give it time
    return Hands[FMath::Clamp(Slot,0,Count-1)];
}
// The climb of a gun is its own and always the same, so that a hand can learn it: a jolt, straight up, and after a dozen rounds more to the sides than up.
struct FClimb{float Up,Side;};
inline FClimb Climb(int Slot,int Round){
    static constexpr float Turn[]={.9f,2.1f,1.7f,.40f,.52f,.61f,1.1f},Lead[]={.4f,.9f,2.6f,0.f,2.9f,.8f,.2f};
    const auto& H=Handle(Slot);const int i=FMath::Clamp(Slot,0,Count-1);const float n=float(Round);
    const float Late=FMath::SmoothStep(2.f,9.f,n);
    return {H.Up*(Round==0?1.45f:FMath::Lerp(1.f,.42f,FMath::SmoothStep(8.f,20.f,n))),H.Side*(H.Open>6?.25f+.75f*Late:1.f)*FMath::Sin(n*Turn[i]+Lead[i])};
}
// The same guns by the names the new workshop uses (Forged.h).
inline const TCHAR* Set(int Slot){static const TCHAR* Names[]={TEXT("Cinder"),TEXT("Vespers"),TEXT("Knell"),TEXT("Timmy"),TEXT("Wren"),TEXT("Rush"),TEXT("Oxide")};return Names[FMath::Clamp(Slot,0,Count-1)];}
inline const FGun& Get(int Slot){
    static const FGun Guns[]={
        {TEXT("GunCinder"), TEXT("MagSlab"),70.6,19.6,14.6,28, 2.00f,55,1.15f,  28, 4500,11000,.55f, 34,31,   .345f},
        {TEXT("GunVespers"),TEXT("MagDrum"),60.3,56.6, 9.9,28, 2.30f,64,1.25f,  18,  900, 2600,.16f, 46,15,   .33f},
        {TEXT("GunKnell"),  TEXT("MagBox"), 87.0,-4.1,12.6,28, 2.40f,30,1.40f, 112,20000,20100,1.f,  48,12.5f,.40f},
        {TEXT("GunTimmy"),  TEXT("MagDrum"),54.0, 9.6,13.2,28, 1.90f,57,1.00f,  13, 3000, 8000,.50f, 36,36,   .365f},
        {TEXT("GunWren"),   TEXT("MagWren"),54.0, 9.6,13.2,28, 1.75f,57,1.00f,  14, 3000, 8000,.50f, 36,36,   .355f},
        {TEXT("GunRush"),   TEXT("MagWren"),45.6, 7.6,12.9,24, 1.55f,62, .80f,  11, 2200, 6000,.42f, 31,38,   .47f},
        {TEXT("GunOxide"),  TEXT("MagBox"), 74.2, 9.0,13.4,24, 2.15f,52,1.20f,  63, 7000,15000,.70f, 42,20,   .30f}};
    return Guns[FMath::Clamp(Slot,0,Count-1)];
}
}
