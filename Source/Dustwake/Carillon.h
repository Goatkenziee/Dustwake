#pragma once
#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "Carillon.generated.h"
class UStaticMeshComponent;
class UPrimitiveComponent;
class UPointLightComponent;
class USpotLightComponent;
class UMaterialInstanceDynamic;

// A church bell that walks. Four legs stand where they stepped until they have to move, the bell hangs from its own axle,
// and the clapper hangs inside the bell. Every machine in the session works this out for itself from where the actor is;
// the server also uses it to decide what a bullet struck.
UCLASS()
class UCarillonRig : public USceneComponent
{
    GENERATED_BODY()
public:
    void Build(float Scale,bool Royal);
    void Walk(float Dt);
    FVector Mouth() const;
    FVector Core() const {return Hub+Voice()*40.*Size;}
    FVector Voice() const;                                       // the way the mouth faces
    float Weak(const UPrimitiveComponent* Part,FVector At,FVector Ray) const;
    void Toll(float Force);                                      // the clapper is thrown
    float Size=1;
private:
    struct FStand {FVector At,From,To; float Clock=-1,Span=.3f;};
    FStand Feet[4];
    FVector Hub=FVector::ZeroVector,Last=FVector::ZeroVector,Speed=FVector::ZeroVector,Push=FVector::ZeroVector;
    FQuat Face=FQuat::Identity,Frame=FQuat::Identity;
    double HubRate=0,Swing=0,SwingRate=0,Tongue=0,TongueRate=0,Base=0,Glow=0,Sweep=0,Fall=0;
    int LastPair=1,Steps=0;
    float Clank=0,Flash=0;
    bool Standing=false;
    FVector Floor(FVector At) const;
    FVector Spot(int Leg) const;
    void Plant(int Leg);
    void Limbs();
    void Lights(float Dt);
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Stock;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Bell;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Clapper;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Thigh[4];
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Shin[4];
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Chimes;
    UPROPERTY() TObjectPtr<UPrimitiveComponent> BellHit;
    UPROPERTY() TObjectPtr<UPrimitiveComponent> StockHit;
    UPROPERTY() TObjectPtr<UPrimitiveComponent> LampHit;
    UPROPERTY() TObjectPtr<UPrimitiveComponent> JarHit;
    UPROPERTY() TObjectPtr<UPrimitiveComponent> ThighHit[4];
    UPROPERTY() TObjectPtr<UPrimitiveComponent> ShinHit[4];
    UPROPERTY() TObjectPtr<UPointLightComponent> Throat;
    UPROPERTY() TObjectPtr<USpotLightComponent> Search;
    UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> Coals;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Lamp;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Jar;
};
