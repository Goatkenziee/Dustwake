#pragma once
#include "CoreMinimal.h"
struct FHitResult;
class ARunner;
// What has left a barrel and is still on its way. The server flies the rounds that count. The marks they leave on walls every computer draws for itself.
struct FFlight{
    struct FRound{FVector At,Way;double Gone=0;float Power=0;int32 Slot=0;TArray<const AActor*,TInlineAllocator<2>> Past;};  // Past: whoever it flew by, close, but by
    struct FMark{FVector From,To;float Left=0,Whole=0;uint8 Surface=0;bool Copper=false;};
    TArray<FRound> Air;
    TArray<FMark> Marks;
    void Fire(ARunner& Who,const FVector& From,const FVector& Way,float Power);
    void Fly(ARunner& Who,float D);                 // server: move them on, and hurt whatever they meet
    void Settle(ARunner& Who,float D);              // everybody: dust and sparks where they arrive
    void Stopped(const FVector& At);                // a body was in the way: that one never reaches the wall
};
// A courier is not a cylinder. A round has to meet a head, a trunk, an arm or a leg where one can see them.
namespace Flesh {
enum EPart:uint8 {Miss,Head,Trunk,Arm,Leg};
EPart Meets(const ARunner& Who,const FVector& From,const FVector& Way,FVector& At);
inline float Share(EPart P){return P==Head?1.5f:P==Leg?.8f:P==Arm?.9f:P==Trunk?1.f:0.f;}
// The same for the two kinds of guards that wear a person's shape.
EPart Meets(const FVector& Feet,float Yaw,float Tall,float Low,const FVector& From,const FVector& Way,FVector& At);
}
// What a wall is made of, for dust or sparks: 1 stone, 2 metal, 0 the open sky.
int32 SurfaceOf(const FHitResult& Hit);
