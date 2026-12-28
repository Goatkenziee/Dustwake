#pragma once
#include "CoreMinimal.h"
class ARunner;
// A run does not begin with a fall into a fight. The crew gathers at its gate: one sees the people one goes in with, the computer's couriers walk in
// one after the other, and everybody says that they are ready. Then it goes dark for a moment, they stand in the building, and only now the clock runs.
namespace Lineup {
inline constexpr float Takes=11,Joins=7,Dims=.5f;           // seconds until a crew sets off, what whoever comes later gets at least, and how long it takes to go dark
inline constexpr float Longest=20;                          // so much longer the others wait for people who come later, and not a second more
struct FPlace{FVector Floor=FVector::ZeroVector;float Yaw=0,Look=0;};     // Yaw: the way in. Look: where they look while they wait, with something behind them that is worth seeing
FPlace Gate(const UObject* Asker,int32 Crew);               // the middle of a crew's line
FVector Mark(const UObject* Asker,int32 Crew,int32 Place);  // where its number Place stands. The first one stands in the middle
bool Wing(const UObject* Asker,int32 Crew,int32 Place,FVector& Out);    // from where somebody can walk into the picture
float Left(const ARunner* Who);                             // seconds until this one's crew sets off
void Shot(const ARunner* Who,FVector& Eye,FRotator& Turn,float& Lens);  // the camera in front of them
void Light(ARunner* Who);                                   // and a lamp beside it, for whoever waits at this machine
}
