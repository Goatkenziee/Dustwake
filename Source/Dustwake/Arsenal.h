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
    float Hip,Aimed;                  // half the cone in radians, from the hip and over the sights
    float Near,Far,Floor;             // full power up to Near, this share of it from Far on
    float Climb,Punch,Snap;           // degrees the view rises, how hard the gun jumps back, how fast that jump is over
    float Flesh;                      // the share of it that goes through a courier's coat. Every gun needs about a second and a half of hits to bring somebody down
};
// The same guns by the names the new workshop uses (Forged.h).
inline const TCHAR* Set(int Slot){static const TCHAR* Names[]={TEXT("Cinder"),TEXT("Vespers"),TEXT("Knell"),TEXT("Timmy"),TEXT("Wren"),TEXT("Rush"),TEXT("Oxide")};return Names[FMath::Clamp(Slot,0,Count-1)];}
inline const FGun& Get(int Slot){
    static const FGun Guns[]={
        {TEXT("GunCinder"), TEXT("MagSlab"),70.6,19.6,14.6,28, 2.00f,55,1.15f,  28,.0105f,.0011f, 4500,11000,.55f,  .34f,34,31,   .345f},
        {TEXT("GunVespers"),TEXT("MagDrum"),60.3,56.6, 9.9,28, 2.30f,64,1.25f,  18,.0890f,.0530f,  900, 2600,.16f,  1.75f,46,15,   .33f},
        {TEXT("GunKnell"),  TEXT("MagBox"), 87.0,-4.1,12.6,28, 2.40f,30,1.40f, 112,.0240f,.0002f,20000,20100,1.f,  2.50f,48,12.5f,.40f},
        {TEXT("GunTimmy"),  TEXT("MagDrum"),54.0, 9.6,13.2,28, 1.90f,57,1.00f,  13,.0038f,.00105f,3000, 8000,.50f,  .17f,36,36,   .365f},
        {TEXT("GunWren"),   TEXT("MagWren"),54.0, 9.6,13.2,28, 1.75f,57,1.00f,  14,.0038f,.00105f,3000, 8000,.50f,  .17f,36,36,   .355f},
        {TEXT("GunRush"),   TEXT("MagWren"),45.6, 7.6,12.9,24, 1.55f,62, .80f,  11,.0046f,.0018f, 2200, 6000,.42f,  .15f,31,38,   .47f},
        {TEXT("GunOxide"),  TEXT("MagBox"), 74.2, 9.0,13.4,24, 2.15f,52,1.20f,  63,.0135f,.0008f, 7000,15000,.70f,  .95f,42,20,   .30f}};
    return Guns[FMath::Clamp(Slot,0,Count-1)];
}
}
