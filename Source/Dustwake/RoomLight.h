#pragma once
#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Stats/Stats.h"
#include "RoomLight.generated.h"
class UPrimitiveComponent;class UStaticMeshComponent;class ULightComponent;class UMaterialInstanceDynamic;class APostProcessVolume;class UExponentialHeightFogComponent;
// The light in one place: from all around, and how much more of it comes from +x, +y, +z.
struct FDay
{
	FVector3f All=FVector3f::ZeroVector,Way[3]={FVector3f::ZeroVector,FVector3f::ZeroVector,FVector3f::ZeroVector};int32 Room=INDEX_NONE;
	FVector3f On(const FVector3f& N) const;                                  // what falls on a surface that looks this way
	static float Lum(const FVector3f& C) {return C.X*.3f+C.Y*.6f+C.Z*.1f;}
	bool Like(const FDay& O,float Part) const;                               // nobody would see the difference
	void Move(const FDay& To,float Share);
	void Dim(float Share);
};
// Saint Cecilia is lit once and for all: Art/World calculates how the light goes round in there, and the materials of walls and furniture carry it.
// What moves has to be told where it is: people, guns, machines, boxes. This looks the light up and hands it to them, sets the eye to the brightness
// ahead, lets the dying tubes flicker, and lays a soft shadow under everybody's feet. On the street none of this happens.
UCLASS()
class URoomLight : public UTickableWorldSubsystem
{
	GENERATED_BODY()
public:
	static URoomLight* Of(const UObject* Asker);
	void Tick(float D) override;
	TStatId GetStatId() const override;
	bool DoesSupportWorldType(const EWorldType::Type Type) const override;
	void Deinitialize() override;

	bool Open(const FString& File);                                           // Content/Light/Cecilia.dwl
	bool Ready() const {return Rooms.Num()>0;}
	int32 Num() const {return Rooms.Num();}
	FDay At(const FVector& P,int32 Was=INDEX_NONE) const;                     // Was: the room it was in a moment ago
	int32 RoomOf(const FVector& P,int32 Was=INDEX_NONE) const;
	void Tell(UPrimitiveComponent* On,const FDay& D,bool Moved) const;        // Moved: another room, so the mirror picture changes too
	// How bright the picture will be in the middle; High: how bright its bright parts are; Self: whose eyes these are, or every glance ends in one's own body.
	double Glare(const FVector& Eye,const FRotator& Turn,bool Torch,double* High=nullptr,const AActor* Self=nullptr) const;
	static float Eyelid(double Bright,double High=0);                         // how far the eye opens for that
	static float Calm(double Falls,double Bright,bool Mine);                  // 0..1, how much of the light somebody shows who stands in far more of it than the picture has
	static float Dying(double Time,int32 Seed);                               // 0..1, a tube with a bad starter
	int32 Told=0;                                                             // for the tests: handed over in the last frame
private:
	struct FGrid {FIntVector N;FVector3f Low,High;float Ball=0,Balls=1,Mean=1,Sky=0;int32 First=0;};
	struct FLit {TWeakObjectPtr<AActor> Who;FDay Now,Shown;float Seen=1;TArray<TWeakObjectPtr<UPrimitiveComponent>> Parts;TWeakObjectPtr<UStaticMeshComponent> Blob;float Wait=0;bool Fresh=true;};
	struct FTube {TWeakObjectPtr<ULightComponent> Lamp;TArray<TWeakObjectPtr<UMaterialInstanceDynamic>> Glass;float Power=0;int32 Seed=0;};
	TArray<FGrid> Rooms;
	TArray<uint8> Points;                                                     // twelve bytes each: all around (as the logarithm of it), then the three directions as a share of that
	TArray<FLit> Lit;
	TArray<FTube> Tubes;
	TWeakObjectPtr<APostProcessVolume> Lens;
	TWeakObjectPtr<UExponentialHeightFogComponent> Air;
	bool Asked=false,Seen=false;
	float Look=0,Lid=-1,Want=0,LidClock=0,Ahead=-99,Middle=-99;               // Ahead: the logarithm of how bright the picture is, as the eye has got used to it
	void Census();
	void Follow(FLit& L,float D,const FVector& Eye);
	void Ground(FLit& L,const FVector& Feet);
	void Eye(float D);
	void Flicker();
};
