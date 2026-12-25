#pragma once
#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Rounds.generated.h"
struct FHitResult;
class ARunner;
class ASentry;
class USkeletalMeshComponent;
// Everything a shot goes through, one line for every step, and all of them carry the number of the shot. Nothing is turned away without a reason in here.
//   SHOT 41 client FIRE   the finger, on the computer of whoever shoots
//   SHOT 41 server PASS   or REJECT with the reason
//   SHOT 41 server END    where a round ended and why: BODY, WALL, RANGE
//   SHOT 41 server DAMAGE what it weighs when it arrives: centimetres and metres, falloff in and out, before any rounding
//   SHOT 41 server APPLY  plate and health before and after, or why nothing was taken
//   SHOT 41 client HIT    what the shooter is told
DECLARE_LOG_CATEGORY_EXTERN(LogWeaponDamage,Log,All);
enum class EVerdict:uint8{Pass,NotIn,LineUp,Down,Rolling,Helping,Reloading,Healing,TooSoon,OnTheChain,InBurst,BadNumber,Empty,Angle,GunNotUp,Many};
const TCHAR* Reason(EVerdict V);
// Where a body stood during the last half second. What a round meets is decided by the picture its shooter saw, not by where everybody has run to while it was on its way.
struct FWake{
    struct FSpot{double When=-1;FVector Feet=FVector::ZeroVector;float Yaw=0;};
    static constexpr int32 Most=48;
    FSpot Spots[Most];int32 Last=-1,Num=0;
    void Note(double When,const FVector& Feet,float Yaw);
    FSpot At(double When) const;
};
// It writes all of them down at the end of every tick, where everything stands the way it is going to be drawn.
UCLASS()
class UWakes : public UTickableWorldSubsystem
{
    GENERATED_BODY()
public:
    static UWakes* Of(const UObject* Asker);
    void Tick(float D) override;
    TStatId GetStatId() const override;
    FWake::FSpot At(const AActor* Who,double When) const;
private:
    TMap<const AActor*,FWake> All;
};
// A courier is not a cylinder. A round has to meet a head, a trunk, an arm or a leg where one can see them.
namespace Flesh {
enum EPart:uint8 {Miss,Head,Trunk,Arm,Leg};
// The joints that count, seen from the feet of the body, which looks along x.
struct FShape{FVector Skull,Neck,Hips,Shoulder[2],Elbow[2],Hand[2],Knee[2],Foot[2];float Fat=1;};
FShape Book(float Tall,float Low);                               // standing or ducking, the way it is written in the book
FShape Of(const ARunner& Who);                                   // the body that is drawn. Only if nobody draws it, the one from the book
FShape Of(const ASentry& Who);
// Thick: a round gets this much wider on its way, no more than the dot in the middle of the screen covers there.
EPart Meets(const FShape& S,const FVector& Feet,float Yaw,const FVector& From,const FVector& Way,double Thick,double& Along);
const TCHAR* Name(EPart P);
}
// What has left a barrel and is still on its way. The server flies the rounds that count. The marks they leave on walls every computer draws for itself.
struct FFlight{
    static constexpr double Fair=.30,Old=.35;                    // so long the picture counts and not the place somebody has reached meanwhile; an older picture nobody is believed
    // Seen: the moment of the picture somebody aimed at. A computer has none: it aims ahead like a marksman, and one can step out of the way of its rounds.
    struct FRound{FVector At,Way;double Gone=0,Age=0,Seen=-1;float Power=0,Speed=600,End=20000,Focus=0;int32 Slot=0,Shot=0,Pellet=0;};
    struct FMark{FVector From,To;float Left=0,Whole=0;uint8 Surface=0,Of=0;};       // Of: 0 lead, 1 copper, 2 light
    struct FMet{ASentry* Host=nullptr;ARunner* Other=nullptr;Flesh::EPart Part=Flesh::Miss;double Along=0;FVector Where=FVector::ZeroVector;float Weak=1;bool Wall=false;FHitResult Thing;};
    static bool Exact;                                           // for measuring: every round goes down the middle of its cone
    TArray<FRound> Air;FVector Newest=FVector::ZeroVector;int32 Shots=0;      // which way the last shot went, and how many there were
    TArray<FMark> Marks;
    void Fire(ARunner& Who,const FVector& From,const FVector& Way,float Power,double Seen,int32 Shot,int32 Pellet,float Focus=0);
    void Fly(ARunner& Who,float D,int32 First=0);   // server: move them on, and hurt whatever they meet
    void Settle(ARunner& Who,float D);              // everybody: dust and sparks where they arrive
    void Stopped(const FVector& At);                // a body was in the way: that one never reaches the wall
    // The first thing on a line, with everybody standing where they stood at that moment. When below zero: now.
    static bool First(const ARunner& Who,const FVector& From,const FVector& Way,double Length,double When,double Gone,FMet& Out,float Power=0);
};
// What a wall is made of, for dust or sparks: 1 stone, 2 metal, 0 the open sky.
int32 SurfaceOf(const FHitResult& Hit);
