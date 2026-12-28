#pragma once
#include "CoreMinimal.h"
struct FReferenceSkeleton;
// What a hit does to a body: it bends where it is struck, away from the round, and comes back like something that weighs eighty kilos.
// Everything in the space of the body: x to its left hand, y ahead, z up.
struct FFlinch {
    FVector Bend=FVector::ZeroVector,BendRate=FVector::ZeroVector;     // the trunk, in radians about the three axes
    FVector Nod=FVector::ZeroVector,NodRate=FVector::ZeroVector;       // the head on top of it
    float Lame=0;                                                       // 0 to 1: how badly it drags itself along
    // High: where it was struck, 0 the feet, 1 the crown. Off: how far from the middle line, in centimetres. Force: 1 is a rifle round.
    void Hit(const FVector& Way,double High,const FVector& Off,float Force);
    void Step(float D);
    bool Still() const {return Bend.SizeSquared()+BendRate.SizeSquared()*.01+Nod.SizeSquared()+NodRate.SizeSquared()*.01<1e-7&&Lame<.01f;}
    void Pose(TArray<FTransform>& P,const FReferenceSkeleton& Sk,double Stride) const;
};
