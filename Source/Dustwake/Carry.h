#pragma once
#include "Arsenal.h"
#include "ReferenceSkeleton.h"
// How a body holds a gun. The frames were measured on the mannequin's aiming and reloading clips and checked on the
// sculpted courier in Art/Milestone1/Atelier/carry.cpp. All of them are plain bone or gun spaces, in centimetres.
namespace Carry {
inline FTransform Axes(FVector X,FVector Y,FVector At){return FTransform(FRotationMatrix::MakeFromXY(X,Y).ToQuat(),At);}
// The gun in the space of hand_r, and the other way round.
inline const FTransform& InHand(){static const FTransform T=Axes({-.9685,.1942,-.1559},{-.1400,-.9423,-.3040},{-8.377,2.228,2.215});return T;}
inline const FTransform& Right(){static const FTransform T=InHand().Inverse();return T;}
// hand_l under the fore-end, in gun space.
inline FTransform Left(double Fore){static const FTransform T=Axes({.8376,.5456,-.0265},{.4005,-.6465,-.6493},FVector::ZeroVector);return FTransform(T.GetRotation(),FVector(Fore,-6.3,1.));}
// A magazine between the fingers of hand_l.
inline const FTransform& Magazine(){static const FTransform T=Axes({.4562,.0209,.8896},{.6971,-.6298,-.3427},{18.56,.13,-4.92});return T;}
// The gun at rest across the body, muzzle low, in the space of spine_04.
inline const FTransform& Ready(){static const FTransform T=Axes({-.616,.1918,-.764},{.083,.9803,.1791},{-5.338,24.053,-8.464});return T;}
struct FArm {int Top=-1,Mid=-1,End=-1; bool Good() const {return Top>=0&&Mid>=0&&End>=0;}};
inline bool Under(const FReferenceSkeleton& Sk,int Bone,int Root){while(Bone>Root)Bone=Sk.GetParentIndex(Bone);return Bone==Root;}
// Turns a bone and everything it carries about its own joint.
void Turn(TArray<FTransform>& P,const FReferenceSkeleton& Sk,int Root,const FQuat& Q);
// Two bones and a wrist. The elbow keeps the way it already bends unless a pole is given, and the forearm shares the wrist's roll.
void Limb(TArray<FTransform>& P,const FReferenceSkeleton& Sk,const FArm& Arm,const FTransform& Goal,const FVector* Pole=nullptr);
inline double Reach(const TArray<FTransform>& P,const FArm& A){return FVector::Dist(P[A.Top].GetLocation(),P[A.Mid].GetLocation())+FVector::Dist(P[A.Mid].GetLocation(),P[A.End].GetLocation());}
inline double Ease(double A,double B,double X){return FMath::SmoothStep(A,B,X);}
}
