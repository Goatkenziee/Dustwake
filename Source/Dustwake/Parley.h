#pragma once
#include "CoreMinimal.h"
class ARunner;
class UWorld;
// The bell on the wrist. Two turns of the hand say: I am here, and I want no trouble. Whoever hears it may ring back.
// Then neither crew shoots first for a while. A shot ends it, and those who were shot at never believe that crew again. Some of them lie.
namespace Parley
{
    constexpr float Reach=2600,Noise=900;                   // cm: how far people hear it, and how far the Choir does
    constexpr float Rest=1.1f,Wave=.95f;                    // seconds between two rings, and how long the hand is up
    constexpr float Waits=9,Holds=45,Sore=30;               // seconds: for an answer, the peace itself, and how long somebody who was hit stays deaf
    bool Hears(const UWorld* World,const FVector& Bell,const FVector& Listener);
    float Raised(const ARunner& R);                         // 0 the hand is at its work, 1 it is up
    float Flick(const ARunner& R);                          // the two turns of the wrist, -1 to 1
}
