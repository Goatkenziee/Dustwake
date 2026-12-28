#pragma once
#include "CoreMinimal.h"
class ARunner;
// The gun in one's own hands is a heavy thing on springs. It lags behind the eyes and swings past the place where it was meant to stop, every step and every
// landing goes through it, and every gun answers a shot in its own way. All of this happens in front of the lens only: where a round goes is decided by
// Airwave and Arsenal::Climb.
struct FWeight{
	struct FGun{
		float Back,Up,Side;                       // the blow of a shot in cm/s: into the shoulder, up, and to one side and then the other
		float Nose,Twist,Roll;                    // in degrees/s: the muzzle up, aside, and about the barrel. Twist and Roll change sides from shot to shot
		float Seat,Turn;                          // how fast shoulder and wrists bring it back, 1/s
		float Dead;                               // how soon that is over: 1 comes back once, .35 swings three times
		float Shiver,Hertz;                       // its works tremble on for a moment: cm, times a second
		float Lean;                               // whether all of that always goes the same way (1), or from side to side (0)
	};
	static const FGun& Of(int32 Slot);
	FVector At=FVector::ZeroVector,Speed=FVector::ZeroVector;      // ahead, right, up
	FVector Tip=FVector::ZeroVector,Rate=FVector::ZeroVector;      // muzzle up, muzzle right, clockwise
	void Shot(const ARunner& R,bool First,int32 Round,float Force);
	void Step(bool OnLeft,float Fast,bool Low);                    // a foot comes down
	void Land(float Fall);                                         // cm/s
	void Leave();                                                  // off the ground
	void Load(const ARunner& R,int32 Stage);                       // the hands on it: magazine out, in, the palm that makes sure, the knob
	FVector Breath(const ARunner& R) const;                        // cm: hands are never still
	void Tick(const ARunner& R,const FRotator& Turned,float Aim,float D);
	void Still(){At=Speed=Tip=Rate=FVector::ZeroVector;Buzz=0;Lates.Reset();}
	float Smokes=0,Wisp=0;                                         // how hot the muzzle is: it smokes on after a long burst. And when the next wisp leaves it
private:
	FVector Went=FVector::ZeroVector;                              // the body's speed a moment ago, in its own directions
	float Buzz=0,Time=0,Loft=0;
	bool Had=false,Slid=false;float Rough=0;                       // in a slide, and when the next joint of the floor goes through it
	struct FLate{float In;FVector Push,Turn;};TArray<FLate> Lates; // a hand that is on its way to it
};
