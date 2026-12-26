#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Tumble.h"
#include "Loose.generated.h"
class ARunner;
class ABoxCache;
class ALoose;
class UStaticMesh;
class UStaticMeshComponent;
struct FHitResult;
// What is not screwed down. Chairs, drums, crates and beds stand there as a part of the building, thousands of them for next to nothing, until somebody pulls one
// out with the chain, blows it over or throws something else at it. Then it is taken out of the building and becomes a thing of its own: it has a weight, it tumbles,
// it stops bullets, and it hurts whoever it meets. The server moves it, everybody else follows.
namespace Loose {
enum EStuff:uint8{Wood,Steel,Drum,Soft,Frail,Gas};                      // what it is made of: how it sounds and how it ends
struct FKind{const TCHAR* Mesh;const TCHAR* Name;float Kilos;EStuff Stuff;bool Round;};
int32 Num();
const FKind& Kind(int32 i);
int32 Find(const UStaticMeshComponent* C);                              // -1: it is nailed down
bool Can(const FHitResult& Hit);                                        // would it come along?
int32 Small(UWorld* W,const FVector& Eye,const FVector& Look,double Far,FVector& End);   // files, a gas mask, a drill: too small to stand in a ray's way. The nearest to the middle, or -1
ABoxCache* Tag(UWorld* W,const FBox& Around);                           // whatever the couriers have marked as worth a look stays where it is, and is emptied
void Quake(UWorld* W,const FVector& At,float Radius,ARunner* By);       // a noise that comes from there, not from whoever caused it
void Hit(const FHitResult& Met,const FVector& Way,float Force,ARunner* By);  // a round went into something. Force 1 is a rifle's
void Trample(UWorld* W,float D);                                        // machines do not walk around a chair, and couriers shove it
void Restore(UWorld* W);                                                // everything back where it stood
inline float Pace(float Kilos){return 2900.f/(1+Kilos*.035f);}          // how fast an arm and a winch can hurl it, cm/s
inline float Harm(float Kilos,double Speed){return .62f*FMath::Pow(Kilos,.55f)*float(Speed/100);}
inline float Loud(float Kilos,double Speed){return FMath::Clamp(520.f+FMath::Sqrt(Kilos)*float(Speed/100)*22,300.f,4200.f);}
}
UCLASS()
class ALoose : public AActor
{
	GENERATED_BODY()
public:
	enum EState:uint8{Lies,Pulled,Held,Flies,Broken};
	ALoose();
	void BeginPlay() override;
	void Tick(float D) override;
	void EndPlay(const EEndPlayReason::Type Why) override;
	void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
	UPROPERTY(Replicated) int32 What=0;                                 // Loose::Kind
	UPROPERTY(Replicated) FVector HomeAt=FVector::ZeroVector;           // how it stood while it belonged to the building
	UPROPERTY(Replicated) FQuat HomeTurn=FQuat::Identity;
	UPROPERTY(Replicated) FVector HomeSize=FVector::OneVector;
	UPROPERTY(ReplicatedUsing=OnRep_State) uint8 State=Lies;
	UPROPERTY(Replicated) FVector NowAt=FVector::ZeroVector;            // the server's word for the others
	UPROPERTY(Replicated) FQuat NowTurn=FQuat::Identity;
	UPROPERTY(Replicated) FVector NowSpeed=FVector::ZeroVector;
	UPROPERTY(Replicated) TObjectPtr<ARunner> By;                       // whose chain it hangs on, and then who hurled it
	UPROPERTY(Replicated) FVector Bitten=FVector::ZeroVector;           // where the claw sits, seen from its middle
	UPROPERTY(Replicated) bool Hisses=false;
	UPROPERTY(ReplicatedUsing=OnRep_Stands) bool Stands=true;           // in everybody's way
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Shape;
	FTumble Body;

	static ALoose* Take(UWorld* W,const FHitResult& Hit);               // what the claw has met: it, or a new one out of the building. Server only
	static ALoose* Pick(UWorld* W,const FVector& Near);                 // one of the small ones, by its place
	static ALoose* Tear(UStaticMeshComponent* From,const FTransform& At,int32 Kind);
	void Grab(ARunner* Who,const FVector& At);
	void Drop();
	void Hurl(const FVector& Way);
	void Shove(const FVector& Blow,const FVector& At,ARunner* Who);  // kg cm/s
	void Leak(ARunner* Who);                                            // a hole in a bottle: it hisses, and then
	void Burst();
	void Walk(const FVector& Way,const FVector& At,float D);            // somebody leans against it and goes on walking
	void Shatter();                                                     // what was glass, or boards
	void Wear(float Much);                                              // boards: 1 is the end of them
	FVector Claw() const {return GetActorLocation()+GetActorQuat().RotateVector(Bitten);}
	const Loose::FKind& Sort() const {return Loose::Kind(What);}
	double Wide() const {return Body.Half.Size();}
	FVector Post() const;                                               // where it hangs in front of whoever holds it
	bool Lost() const {return Astray>1.f;}                              // the chain pulls and it does not come
	UFUNCTION() void OnRep_State();
	UFUNCTION() void OnRep_Stands();
	UFUNCTION(NetMulticast,Unreliable) void Crash(FVector At,FVector Off,float Hard,bool Metal);
	UFUNCTION(NetMulticast,Reliable) void Ends(FVector At,bool Fire);
private:
	void Out(bool Away);                                                // takes it out of the building's own furniture, or puts it back
	void Dress(UStaticMesh* Mesh,const TArray<float>& Light);
	void Room();                                                        // carried into another room it takes on the light there
	void Haul(float D);
	void Wound(const FVector& Was);
	void Bang(const FHitResult& On,double Hard);
	void Hum();
	void Rest();
	void Put();
	void Block();
	TArray<TWeakObjectPtr<AActor>> Met;                                 // who has had it already, on this flight
	TWeakObjectPtr<UStaticMeshComponent> House;                         // the heap it came out of
	TWeakObjectPtr<ARunner> Lit;                                        // server only: who made the hole in the bottle
	FVector Middle=FVector::ZeroVector;                                 // of the mesh, seen from its foot
	double Near=1e9;
	float Age=0,Astray=0,Quiet=0,Worn=0,Fuse=-1,Yaw=0,Walks=0,Pressed=0,Ghost=0;
	int32 Where=INDEX_NONE;                                             // the room whose light it has on
	uint32 Goes=0;                                                      // what one hears for as long as it rolls or hisses
	uint8 Before=Lies;
	bool Gone=false;
};
