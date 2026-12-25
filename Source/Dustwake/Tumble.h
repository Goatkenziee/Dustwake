#pragma once
#include "CoreMinimal.h"
#include "CollisionQueryParams.h"
class UWorld;
struct FHitResult;
// A body that falls, turns over, rolls and comes to rest: a box or a drum with a weight. It feels for walls and floors with lines from its middle to its
// corners, a drum to the lowest points of its rims, and is pushed back by exactly the force that stops those points.
struct FTumble
{
	FVector At=FVector::ZeroVector,Speed=FVector::ZeroVector,Spin=FVector::ZeroVector;      // its middle; cm/s; radians/s
	FQuat Turn=FQuat::Identity;
	FVector Half=FVector(20);                                                               // from the middle to its sides
	double Kilos=10,Bounce=.3,Rub=.55,Lift=0;                                               // Lift: the share of its weight that something else carries
	bool Round=false;                                                                       // a drum, its axis along z
	float Still=0;                                                                          // for how long it has hardly moved
	FVector Bed=FVector::UpVector;                                                          // the last thing it lay on

	static FCollisionObjectQueryParams Solid();                                             // what it can bump into: the building, and other loose things
	FVector Rate(const FVector& P) const {return Speed+(Spin^(P-At));}                      // how fast that point of it moves
	FVector Back(const FVector& Twist) const;                                               // what a twist does to it
	void Push(const FVector& Blow,const FVector& Where);                                    // kg cm/s
	double Step(const UWorld* World,double D,const FCollisionQueryParams& Query,FHitResult* Met=nullptr);   // gives back the hardest blow of this time, cm/s
	bool Rests() const {return Still>.45f;}
	FBox Room() const;                                                                      // the upright box around it
	double Gap(const FVector& P) const;                                                     // from its surface to a point, 0 inside
	FVector Edge(const FVector& P) const;                                                   // the point of it nearest to that one
};
