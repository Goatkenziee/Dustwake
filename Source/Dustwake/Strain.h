#pragma once
#include "CoreMinimal.h"
// What moving costs, how far it is heard, what one carries, and what a fall does. One table, and everybody reads it: the legs, the guards, the screen and the tests.
namespace Strain {
enum EDeed:uint8{Stand,Stoop,Creep,Walk,Sight,Run,Slide,Roll,Jump,Leap,Over,Up,Land,Throw,Deeds};
struct FDeed{const TCHAR* Name;float Cost;bool Flows;float Heard;};      // Cost: breath at once, or for every second it goes on; below zero it comes back. Heard: centimetres, along the way the sound takes
inline const FDeed& Of(int32 K){
    static const FDeed T[Deeds]={
        {TEXT("STANDING"),-27,true,0},{TEXT("CROUCHED"),-31,true,0},{TEXT("CREEPING"),-24,true,150},{TEXT("WALKING"),-19,true,640},{TEXT("AIMING"),-19,true,380},{TEXT("RUNNING"),10.5f,true,2510},
        {TEXT("SLIDING"),10,false,1180},{TEXT("ROLLING"),22,false,1290},{TEXT("JUMPING"),7,false,520},{TEXT("LEAPING"),9,false,980},{TEXT("GOING OVER"),8,false,1100},{TEXT("CLIMBING UP"),13,false,900},
        {TEXT("LANDING"),0,false,520},{TEXT("THE CHAIN"),18,false,1770}};
    return T[FMath::Clamp(K,0,Deeds-1)];
}
constexpr float Rest=.9f,Gasp=1.6f,Back=32;                              // seconds before breath comes back, the same when there was none left, and how much of it one needs to run again
constexpr float Light=9,Heavy=27;                                        // kilos: nobody feels this much, and this much is all one can drag
constexpr float Free=360;                                                // centimetres one can fall without a scratch
float Fall(float Drop);                                                  // what a fall takes. No plate helps
float Heard(float Drop);                                                 // and how far it is heard
float Floor(uint8 Below);                                                // the floors of Earshot.h: glass tells everybody, snow nobody
float Weight(uint8 Thing);                                               // of everything one can carry off, in kilos
int32 Pocket(const TArray<uint8>& Things);                               // which of them is sewn into the lining and comes home whatever happens. -1: nothing is small enough
}
