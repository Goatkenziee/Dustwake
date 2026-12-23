#pragma once
#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "VielleForm.h"
#include "VielleRig.generated.h"
class UStaticMeshComponent;
class UInstancedStaticMeshComponent;
class UPrimitiveComponent;
class UPointLightComponent;
class UMaterialInstanceDynamic;
class AVielle;
// Her body. Four feet that stand where they stepped, a case that rides on them, a neck that points at what she hears, and two arms on one crank.
// Every machine works it out for itself from where she is and what she is doing. The server needs it too: a bullet has to find the string.
UCLASS()
class UVielleRig : public USceneComponent
{
    GENERATED_BODY()
public:
    enum EPlace:uint8 {Nowhere,Case,Leg,Neck,Skull,Hub,Saw};
    void Build();
    void Walk(float Dt);
    EPlace Struck(const UPrimitiveComponent* Part) const;
    bool Open() const {return Stance.Out>.55&&Bare;}                        // the crank is drawn out and she is busy with it
    FVector HubAt() const {return Ground.TransformPosition(HubIn);}
    FVector Eyes() const {return Ground.TransformPosition(Stance.Crown);}
    FVector Chest() const {return Ground.TransformPosition(Stance.At+FVector(20,0,24));}
    FVector Teeth() const {return Ground.TransformPosition(FVector(Stance.At.X+118,Stance.At.Y,Stance.At.Z-12));}
    FVector Look() const {return Ground.TransformVectorNoScale(FRotator(Stance.Nod,Stance.Face,0).Vector());}
    void Sing(float Force) {Gape=FMath::Max(Gape,Force);}                   // the jaw follows the tune
    void Flinch(float Force) {Shock=FMath::Max(Shock,Force);}
    float Whirl() const {return float(Rate);}                               // degrees per second of the wheel
    float Ran() const {return float(Phase);}
    Vielle::FStance Stance;
    FTransform Ground=FTransform::Identity;
private:
    struct FStep {FVector At,From,To;float Clock=-1,Span=.4f;double High=26;};
    FStep Feet[4];
    double Raise[4]={},Phase=0,Rate=0,CrankRate=0,Bob=0,BobRate=0,Heading=0,Roof=320,Fall=0;
    FVector Mid=FVector::ZeroVector,Speed=FVector::ZeroVector,HubIn=FVector::ZeroVector,Sway=FVector::ZeroVector,SwayRate=FVector::ZeroVector,Lifted[4];
    double Base=0,Ripple=0,TiltTo=14,FaceTo=0,NodTo=0;
    float Beat=0,Tick=0,Gape=0,Shock=0,Look_=0,Grit=0;int32 Next=3,Steps=0;uint8 Seen=255,Holding=63;
    bool Standing=false,Bare=false;
    FVector Floor(const FVector& At) const;
    void Plant(int32 i,double Force);
    void March(float Dt,const Vielle::FStance& Rest);
    void Gallop(float Dt,const Vielle::FStance& Rest);
    Vielle::FStance Want(float Dt);
    void Show(float Dt);
    TArray<Vielle::FPlaced> Placed;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Pieces;
    UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> Many;       // strings, and the pegs of either side
    UPROPERTY() TArray<TObjectPtr<UPrimitiveComponent>> Hits;
    UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> Skins;
    UPROPERTY() TObjectPtr<UPointLightComponent> Wire;
    UPROPERTY() TObjectPtr<UPointLightComponent> Heat;
};
