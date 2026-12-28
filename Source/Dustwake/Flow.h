#pragma once
#include "CoreMinimal.h"
// How a courier gets on: the slide, over things and up onto them.
namespace Flow {
constexpr float Push=112,Most=930,Ends=232;        // what a slide adds at its start, the fastest one can go downhill, and when it is over. Centimetres a second
constexpr float Low=42,Over=128,High=206;          // above the feet: a step, the highest thing one goes over with a hand on it, the highest edge one can pull up to
enum EKind:uint8 {None,Up,Across};                 // Up: onto it. Across: over it and on
struct FEdge {
    FVector Lip=FVector::ZeroVector;                 // where the hand goes
    FVector Goal=FVector::ZeroVector;                // where the middle of the body ends up
    float Rise=0,Span=0;                             // how high the edge is above the feet, seconds it takes
    uint8 Kind=None;
};
// Where the middle of the body is on its way. Rise as above. Quick: 0 from a stand, 1 at a run.
FVector Path(const FVector& A,const FVector& B,double T,uint8 Kind,float Rise,float Quick);
}
