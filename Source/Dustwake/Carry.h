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
// One hand closed on one thing: where the wrist is, and how far fifteen joints are turned away from the pose of rest (thumb, index, middle,
// ring, little finger, three joints each). Art/Milestone1/Atelier/grasp.cpp searched them until palm and fingers lie on the metal of each gun.
struct FGrasp {
    float Turn[4],At[3],Joints[15][4];
    FTransform Wrist() const{return FTransform(FQuat(Turn[0],Turn[1],Turn[2],Turn[3]).GetNormalized(),FVector(At[0],At[1],At[2]));}
    FQuat Joint(int32 k) const{return FQuat(Joints[k][0],Joints[k][1],Joints[k][2],Joints[k][3]).GetNormalized();}
};
const FGrasp& OnGrip();                                         // the right hand: grip and trigger are the same on every gun. Gun space.
const FGrasp& OnFore(int32 Gun);                                // the left hand under the barrel. Gun space.
const FGrasp& OnMagazine(int32 Gun);                            // the left hand round the magazine, in the magazine's own space.
// A left hand round something that stands up along z: 0 nothing, which is a fist, 1 a roll of gauze, 2 a pen, 3 a can with a button, 4 a plate cell.
const FGrasp& OnThing(int32 Thing);
// Where a gun hangs on the back, in the space of spine_04: the one that was in the hands comes over the right shoulder, the other one hangs over the left.
inline const FTransform& OnBack(bool Other){
    static const FTransform One=Axes({-.866,0,-.5},{0,1,0},{23,-45,12}),Two=Axes({-.866,0,.5},{0,-1,0},{23,-38,-12});return Other?Two:One;
}
// A hand by the way its fingers point and its back looks. The bones of the right one run the other way.
inline FQuat Open(bool Left,FVector Fingers,FVector Back){return FRotationMatrix::MakeFromXY(Left?Fingers:-Fingers,Left?Back:-Back).ToQuat();}
struct FArm {int Top=-1,Mid=-1,End=-1; bool Good() const {return Top>=0&&Mid>=0&&End>=0;}};
inline bool Under(const FReferenceSkeleton& Sk,int Bone,int Root){while(Bone>Root)Bone=Sk.GetParentIndex(Bone);return Bone==Root;}
// Turns a bone and everything it carries about its own joint.
void Turn(TArray<FTransform>& P,const FReferenceSkeleton& Sk,int Root,const FQuat& Q);
// Two bones and a wrist. The elbow keeps the way it already bends unless a pole is given, and the forearm shares the wrist's roll.
void Limb(TArray<FTransform>& P,const FReferenceSkeleton& Sk,const FArm& Arm,const FTransform& Goal,const FVector* Pole=nullptr);
// Lays the fingers of one hand on what it holds. Hold: how much of the grasp counts, the rest stays as it came from the clip. Slack: how far the hand
// has opened to the pose of rest. Pull: the finger on the trigger, 0..1.
void Close(TArray<FTransform>& P,const FReferenceSkeleton& Sk,const TArray<int32>& Digits,bool Left,const FGrasp& Grasp,double Hold,double Slack=0,double Pull=0);
inline double Reach(const TArray<FTransform>& P,const FArm& A){return FVector::Dist(P[A.Top].GetLocation(),P[A.Mid].GetLocation())+FVector::Dist(P[A.Mid].GetLocation(),P[A.End].GetLocation());}
inline double Ease(double A,double B,double X){return FMath::SmoothStep(A,B,X);}
}
