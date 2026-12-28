#pragma once
#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Lifts.generated.h"
class UStaticMeshComponent;
// What moves when a way out is called: the cage of the hoist, the car of the ropeway, the cabins of the paternoster, the platform of the goods lift, the leaves of a hatch.
// It is a picture, and every machine draws it for itself. Two clocks that travel anyway say where everything has to be: how long ago the lift was called (ARunner::Lift) and how long
// ago a crew stepped in (ARunner::Rides). The numbers of the ways are those of DW::Exit: 1 hoist, 2 ropeway, 3 paternoster, 4 goods lift, 5 and 6 the hatches.
namespace Ferry {
constexpr float Steps=.7f;                                   // so long somebody takes from where they stood to their place in the cage
constexpr float Lands=8.6f;                                  // so long after the call it stands there with its gate open
float Long(int32 Way,int32 Seat);                            // seconds from the first step until they are out
float Dark(int32 Way,int32 Seat,float Age);                  // 0..1, how black the picture is by then
FVector Moves(int32 Way,int32 Seat,float Age);               // how far the floor under their boots has carried them, cm, seen from the way out
FVector Place(int32 Way,int32 Seat);                         // where their boots stand in there, seen from the way out
FRotator Sights(int32 Way,const FRotator& Now);               // where one looks out of it
bool Inside(int32 Way,const FVector& From);                  // stands on it already, no need to step anywhere
FVector Rope(double X);                                      // the rope of the ropeway: how far along, and how high the wheels of the car run there
FVector Loop(double Along);                                  // the chain of the paternoster: up on the left, over the top, down on the right
}
UCLASS()
class ULifts : public UTickableWorldSubsystem
{
	GENERATED_BODY()
public:
	static ULifts* Of(const UObject* Asker);
	void Tick(float D) override;
	TStatId GetStatId() const override;
	bool DoesSupportWorldType(const EWorldType::Type Type) const override;
	void Deinitialize() override;

	bool Has(int32 Way) const;                               // is there something that can carry somebody? On the street there is not
	double Off(int32 Way) const;                             // how far it is from where one steps in, cm. The hatches: how far they are shut, 0..1
	const TArray<FVector>& Holes() const {return Empty;}     // where the pieces stood in the building before they became ours. The preview leaves them out there
	bool Owns(const AActor* A) const {return A&&A==Holder;}  // the one actor all of them hang on, in the order of Holes()
	void Look();                                             // finds them and takes them out, once
private:
	struct FPiece {TWeakObjectPtr<UStaticMeshComponent> Body;FTransform Home;};
	struct FRun {double P=0,V=0,Late=0;float Age=-1,After=99,Called=-1;double Gate=0;};
	FPiece Part(const TCHAR* Mesh,int32 Way,int32 Nth=0);
	void Set(const FPiece& Of,const FTransform& Moved);
	static void Glide(FRun& R,double To,double Most,double Hard,float D);
	FPiece Cage,Car,Other,Platform,Doors[4],Leaves[2][2];
	TArray<FPiece> Cabins;
	FRun Run[7];
	double Chain=0,Aim=-1,Fast=0;
	TArray<FVector> Empty;
	bool Looked=false;
	UPROPERTY() TObjectPtr<AActor> Holder;
};
