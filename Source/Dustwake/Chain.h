#pragma once
#include "CoreMinimal.h"
class ARunner;
class UStaticMeshComponent;
class UInstancedStaticMeshComponent;
class UPointLightComponent;
// The live chain on the left forearm. Chain.cpp: what it takes hold of and what it does to it, decided by the server.
// ChainRig.cpp: what it looks like. Every machine draws it for itself, nothing there decides anything.
namespace Claw {
// What it is out for. Ledge: up there one can stand. Wall: it only holds, and pulls its owner over. Goods: something to search, opened from here.
// Load: a thing that is not screwed down. It comes, hangs in front of its owner, and goes wherever they hurl it (Loose.h).
enum EKind:uint8{Rest,Ledge,Machine,Friend,Stranger,Nothing,Wall,Goods,Load};
inline bool Alive(uint8 Kind){return Kind>=Machine&&Kind<=Stranger;}
inline bool Catches(uint8 Kind){return Alive(Kind)||Kind==Goods||Kind==Load;}   // it brings something here
constexpr double Reach=2200;                                        // how far away it takes hold of somebody. Ledges: 3300, see PickPoint
constexpr double Stop=205;                                          // where something light ends up: right in front of you
constexpr float Hold=8;                                            // breath a second for somebody who hangs on it
inline float Way(double Far){return .05f+float(Far)/6600.f;}        // seconds until it bites. Slow enough to see it go
inline float Pull(double Far){return .20f+float(Far)*.00013f;}      // seconds something light needs to get here
FVector Path(const FVector& A,const FVector& B,double T,uint8 Kind,double Hop=0); // where the body is on its way from A to B. Rest: over an edge by hand
}
struct FChainRig {
    enum EAct:uint8{Rest,Fly,Grip,Back};
    static constexpr int32 Knots=28;                                // of the rope behind the picture
    static constexpr double Pitch=3.2;                              // from link to link
    explicit FChainRig(ARunner* R);
    void Tick(ARunner* R,float D);
    EAct Act=Rest;
    uint8 Kind=0;
    float Age=0,Live=0,Flash=0;                                     // since this act began; how much current there is; the moment of the bite
    FVector Mouth=FVector::ZeroVector,Tip=FVector::ZeroVector;      // where the chain leaves the winch, and where it hangs in the claw
    TArray<FTransform> Poses;                                       // of the links, from the claw to the winch
private:
    struct FArc{int32 At=0,Hop=6;float Size=6,Wide=.2f,Turn=0;bool Hot=false;int32 Fork=0;FVector Out=FVector::ZeroVector;float Jag[8]={0,0,0,0,0,0,0,0};};
    void Ready(ARunner* R);                                         // the parts that only exist once somebody throws
    void Go(EAct To,ARunner* R);
    void Wave(float D);                                             // both ends are held: a wave on a string
    void Whip(float D,double Long);                                 // the claw is loose: a rope that is wound in
    void Lay();                                                     // links along the rope
    void Show(ARunner* R,const FVector& Eye);
    void Sparks(ARunner* R,const FVector& Eye,float D);
    void Many(int32 Which,const TArray<FTransform>& Where);
    // Hung on the arm: 0 on the body, 1 in one's own eyes. Winch, drum, and the claw at rest.
    TWeakObjectPtr<UStaticMeshComponent> Chime[2];                         // the bell that rides on the same arm (Parley.h)
    TWeakObjectPtr<UStaticMeshComponent> Winch[2],Drum[2],Seat[2];
    TWeakObjectPtr<UStaticMeshComponent> Hook,Talon[3],Halo;        // the claw on its way, and the light around it
    TWeakObjectPtr<UStaticMeshComponent> Pack,Cord;                 // what it brings out of a box
    static constexpr int32 Swarms=6;
    TWeakObjectPtr<UInstancedStaticMeshComponent> Swarm[Swarms];    // links near, farther, far; the current; its hottest parts; the light around what runs along the chain
    TWeakObjectPtr<UPointLightComponent> Glow;
    FVector P[Knots],Q[Knots],V[Knots];                             // Fly and Grip: how far each knot is off the straight line, and its speed. Back: where it is and was
    FVector Line=FVector::ForwardVector,Side=FVector::RightVector,Lift=FVector::UpVector,Ahead=FVector::ForwardVector,Flat=FVector::RightVector;
    TArray<FVector> Fine;
    TArray<FTransform> Heap[Swarms];
    TArray<FArc> Arcs;
    FRandomStream Dice;
    double Length=0,Floor=-1e9;
    float Span=0,Spin=0,Roll=0,Open=0,Reroll=0,Left=0,Wind=0,Fuse=-1,Scrape=0;
    uint8 Count=0;
    bool Tuned=false,Charged=true,Brings=false;
    FVector LastTip=FVector::ZeroVector;
    double Bow=0;                                                   // how high the claw rises on its way: it is thrown, not drawn with a ruler
};
