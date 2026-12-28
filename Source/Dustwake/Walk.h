#pragma once
#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Stats/Stats.h"
#include "Walk.generated.h"
// Where a person can stand and how to get from one place to another. It is measured from the real collision after a map has loaded,
// a little every frame, so it is right for the street and for the hospital and nobody places anything by hand.
// Enemies, computer couriers, and the muffling of voices and shots all ask this one map.
UCLASS()
class UWalkMap : public UTickableWorldSubsystem
{
    GENERATED_BODY()
public:
    struct FNode {FVector3f At;int32 Next[8];uint8 Free,Room;bool Main;};
    struct FDoor {FVector At;int32 In,Out;uint8 A,B;};           // In lies in room A, Out next to it in room B
    static UWalkMap* Of(const UObject* Asker);
    void Initialize(FSubsystemCollectionBase& Others) override;   // tells Site which map this is, before anything stands in it
    void Tick(float D) override;
    TStatId GetStatId() const override;
    bool DoesSupportWorldType(const EWorldType::Type Type) const override;

    void Begin();                                       // the place stands: start measuring
    bool Build(double Seconds);                         // one slice of the work. True once everything is known
    void Finish();                                      // whatever is left, now
    bool Ready() const {return Part==Done;}
    int32 Num() const {return Nodes.Num();}
    FVector Spot(int32 i) const {return FVector(Nodes[i].At);}
    const FNode& Look(int32 i) const {return Nodes[i];}
    double Gap(int32 i) const {return FMath::Max(34.,Nodes[i].Free*4.-16.);}     // free space around the middle of a place

    int32 At(const FVector& Feet,double Girth=34,int32 With=-1) const;           // the nearest place on connected ground, or -1. With: one that can be reached from there
    int32 Stand(const FVector& Feet,double Girth=34) const;                      // the same for somebody who is there now: never a place behind a wall
    bool Straight(const FVector& From,const FVector& To,double Girth,bool Roomy=false) const;      // Roomy: not through a gap as narrow as a body     // can it be walked without a turn?
    bool Route(const FVector& From,const FVector& To,double Girth,TArray<FVector>& Way) const;
    bool Stroll(const FVector& Home,double Reach,double Girth,FRandomStream& Dice,FVector& Out) const;   // somewhere to wander to
    // How far a sound has to travel through open doors. Door is where it comes from for the listener at B.
    double Far(const FVector& A,const FVector& B,FVector* Door=nullptr) const;
    const TArray<FDoor>& Doorways() const {return Doors;}
    // How loud it still is over there: doors carry a sound around corners, walls and floors let a little of it through.
    double Heard(const FVector& A,const FVector& B) const {return FMath::Min(Far(A,B),FVector::Dist(A,B)*1.9);}
    bool Spare() const;                                 // a few routes per frame, so that a whole raid never thinks at once
    double Took=0;
private:
    enum EPart {Waiting,Columns,Links,Islands,Room,Openings,Between,Done};
    EPart Part=Waiting;
    double X0=0,Y0=0,Cell=50;int32 W=0,H=0,Turn=0;
    TArray<int32> Head;TArray<uint8> Count;
    TArray<FNode> Nodes;TArray<FDoor> Doors;TArray<float> Table;TArray<TArray<int32>> DoorsOf;
    // Ready-made ways: how far every place of a room is from each of its doors, in units of four centimetres, and which door comes next.
    static constexpr uint16 Never=65535;
    TArray<int32> Local;TArray<TArray<uint16>> Field;TArray<uint8> Via;
    TArray<int16> Isles[2];                             // ground that hangs together for a body of 80 and one of 104
    struct FOpen {float F;int32 N;bool operator<(const FOpen& O) const {return F<O.F;}};
    mutable uint64 Beat=0;mutable int32 Asked=0;
    mutable TArray<float> Cost;mutable TArray<int32> Came;mutable TArray<uint32> Seen;mutable uint32 Round=0;mutable TArray<FOpen> Open;
    void Column(int32 c);
    void Link(int32 c);
    void Join();
    void Widen();
    void FindDoors();
    void Measure(int32 Door);
    int32 Step(int32 n,int32 dx,int32 dy) const;
    bool Holds(int32 n,const FVector& P) const;
    double Price(int32 n,int32 m,int k) const;
    int32 Side(int32 Door,uint8 Hall) const {return Doors[Door].A==Hall?Doors[Door].In:Doors[Door].Out;}
    const TArray<uint16>& Steps(int32 Door,uint8 Hall) const {return Field[Door*2+(Doors[Door].A==Hall?0:1)];}
    void Down(int32 n,int32 Door,uint8 Hall,TArray<int32>& Line) const;
    bool Search(int32 A,int32 B,double Girth,int32 Hall,TArray<int32>& Line) const;
    bool Relay(int32 A,int32 B,TArray<int32>& Line) const;
    int32 Grid(const FVector& P) const;
};
// Somebody on the way to somewhere. Keeps a route, follows it from corner to corner and asks for a new one when the goal has moved.
struct FTrail {
    TArray<FVector> Way;
    FVector Goal=FVector(1e9),Last=FVector::ZeroVector;
    int32 Next=0;
    float Clock=0,Held=0,Slow=0;
    double Best=1e9;                                    // the shortest rest of the way so far, and for how long it has not got shorter
    double Beyond=0;                                    // what is still to walk where this way ends, because it was made for another goal
    bool Lost=false;                                    // there is no way there
    FVector Steer(const UWalkMap& Map,const FVector& Feet,const FVector& To,double Girth,float D);   // the direction to walk in now, flat. Zero when it has arrived
    bool Parts(const FVector& Feet,const TArray<FVector>& Other) const;
    void Forget(){Way.Reset();Next=0;Goal=FVector(1e9);Clock=0;Held=0;Slow=0;Best=1e9;Beyond=0;Lost=false;}
};
// One step of a body that is not a Character: slides along walls, climbs stairs, never leaves the floor. Feet in, feet out.
FVector TakeStep(const UWorld* World,const AActor* Self,const FVector& Feet,FVector Step,double Girth,double Tall);
// The same for a heavy machine among people: whoever is in the way is shoved aside, as far as the walls allow. Where there is no room left for
// them the machine has to wait. Bumped is the last one it touched.
FVector ShoveStep(UWorld* World,const AActor* Self,const FVector& Feet,FVector Step,double Girth,double Tall,class ARunner** Bumped=nullptr);
