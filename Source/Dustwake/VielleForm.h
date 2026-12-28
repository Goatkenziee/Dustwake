#pragma once
#include "CoreMinimal.h"
// Where every joint of the Vielle is, and how a stance becomes a placed set of parts.
// The same sums as Art/Milestone1/Atelier/vielle_pose.inl, where she was sculpted and photographed. Change both together.
// Body space: x ahead, y right, z up, centimetres, origin in the middle of the sound box.
namespace Vielle {
enum EPart:uint8 {Box,Rump,Lid,Wheel,Crank,Neck,Head,Jaw,ArmUpper,ArmLower,ArmHand,Palm,Thigh,Shin,Spike,Peg,String,Parts};
extern const TCHAR* const Names[Parts];
constexpr int32 Bones=13,Voices=6;

struct FPose
{
    FVector T=FVector::ZeroVector,X=FVector(1,0,0),Y=FVector(0,1,0),Z=FVector(0,0,1);
    FVector Dir(const FVector& P) const {return X*P.X+Y*P.Y+Z*P.Z;}
    FVector Out(const FVector& P) const {return T+Dir(P);}
    FVector In(const FVector& P) const {const FVector O=P-T;return FVector(O|X,O|Y,O|Z);}
    FPose operator*(const FPose& B) const {FPose O;O.X=Dir(B.X);O.Y=Dir(B.Y);O.Z=Dir(B.Z);O.T=Out(B.T);return O;}
    FQuat Turn() const {return FMatrix(X,Y,Z,FVector::ZeroVector).ToQuat();}
};
FPose Spin(const FVector& At,double Pitch,double Yaw,double Roll);          // the engine's rotator: pitch lifts the nose, yaw turns right, roll leans right

// Everything she can do with her body, in numbers. Feet and head are given in the space of the ground she stands on.
struct FStance
{
    FVector At=FVector(0,0,90);double Pitch=0,Yaw=0,Roll=0,Flex=0;             // Flex: how far the case hinges at the waist; above 0 the hind part hangs lower
    FVector Foot[4]={FVector(44,70,0),FVector(24,-70,0),FVector(-78,64,0),FVector(-100,-64,0)};    // fore right, fore left, hind right, hind left
    double Wide=46;                                                           // how far the knees point out instead of back
    FVector Crown=FVector(100,0,170);double Nod=0,Face=0,Tilt=0;                // where the neck holds the head, and the head's pitch, yaw and roll on that ground
    double Hood=.3;                                                           // the neck leaves the chest leaning back (above 0) or ahead
    double Crank=40,Wheel=0,Jaw=6,Lid=8,Out=1;                                 // Out: 1 while the crank is drawn out to wind
    FVector Grab=FVector::ZeroVector;double Reach=0;                            // the left hand lets go and goes there
    // The rest moves towards another stance. Feet, crank and wheel are left alone: they have a will of their own.
    void Ease(const FStance& To,double K,double Quick);
};
FStance Asleep();FStance Creeping();FStance Listening();FStance Winding();FStance Charging();FStance Shredding();FStance Hanging();FStance Fallen();

struct FPlaced {EPart Part;bool Left=false;FPose At;FVector Grow=FVector::OneVector;int32 Id=0;};     // Left: the mirrored piece. Id: which leg, bone or voice
// Voices: one bit per string that still holds. Sway: how far the ends of the torn ones swing.
void Place(const FStance& S,uint8 Holding,const FVector& Sway,TArray<FPlaced>& Out);
}
