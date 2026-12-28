#pragma once
#include "CoreMinimal.h"
class ARunner;
class UStaticMeshComponent;
class UPoseableMeshComponent;
// What both hands do while they mend somebody, and what is in them. One set of movements, for one's own eyes and for everybody who watches.
// All places are in the frame of whoever does it, from the eye: x ahead, y right, z up, in centimetres. Others see it lower, in front of the chest.
struct FNurse {
    static constexpr int32 Wraps=4,Bands=4;                       // turns of black cloth on the forearm one sees oneself; places where a bandage stays for the raid
    explicit FNurse(ARunner* R);
    ~FNurse();
    void Tick(ARunner& R,float D);                                // reads the clock of the satchel
    bool Works() const{return Kind>=0;}
    bool Slung() const;                                           // it takes both hands, and the gun hangs on its strap. Otherwise the right one keeps it
    FTransform Right(bool Own) const;
    // The left hand works on the right forearm, so that one has to be in its place first: its elbow and its wrist.
    FTransform Left(bool Own,const FVector& Elbow,const FVector& Wrist) const;
    int32 Thing() const;                                          // what its fingers are closed on, for Carry::OnThing
    float Slack(bool LeftHand) const;                             // how far they are open
    static FVector Pole(bool Own){return Own?FVector(.60,.79,-.12):FVector(.10,.72,-.68);}      // where the right elbow goes
    static const FVector& Lean(){static const FVector V(12.6,-1,2.4);return V;}                 // and how far the shoulder comes along, which nobody sees
    // Puts the things into the hands. Three places in the world: the left hand, the right forearm, the right hand.
    void Place(ARunner& R,bool Near,const FTransform& Hand,const FTransform& Fore,const FTransform& End);
    void Hide(bool Near);
    int32 Laid() const;                                           // how many turns are on the arm by now
    int32 Kind=-1;                                                // Physic::EKind, or Hands: on somebody's wound with nothing in them, or Heart: with a spike
    enum{Hands=20,Heart};
    float T=0,Age=0;                                              // how much of it is done, and for how many seconds it has been going on
    bool Someone=false,Lit=false;                                 // the can is for somebody in front; the light of a cell has been seen
private:
    FTransform Hold(bool Own,const FVector& Elbow,const FVector& Wrist) const;          // the thing itself
    bool Seen() const;                                            // the thing is out of the satchel and not yet away
    void Throw(ARunner& R,const FTransform& From,bool Own,bool Cap);
    void Fly(float D);
    struct FFlung{TWeakObjectPtr<UStaticMeshComponent> Mesh;FVector Course=FVector::ZeroVector;float Aloft=0;}Flung[2];bool Gone=false,Bare=false;      // the empty needle and its cap
    void Make(ARunner& R,bool Near);
    struct FKit{TWeakObjectPtr<UStaticMeshComponent> Main,Cap,Tail;int32 Is=-1;} Kit[2];
    TWeakObjectPtr<UPoseableMeshComponent> Wrap[Wraps];TWeakObjectPtr<UStaticMeshComponent> Band[Bands];
    int32 First=0,Turns=0,Before=0,Worn=0;float Puff=0;       // the first turn of this kind, how many are laid now, how many were left from the last time, how many bandages there are
};
