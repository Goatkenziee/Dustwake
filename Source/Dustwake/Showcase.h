#pragma once
#include "CoreMinimal.h"
class ARelayPilot;
class UStaticMeshComponent;
class USceneComponent;
class USpotLightComponent;
class UMaterialInstanceDynamic;
// The gun one looks at on the armoury page: the whole thing, with everything that belongs to it, slowly turning in the light of two lamps.
struct FShowcase
{
    USceneComponent* Root=nullptr;                              // all of it belongs to the pilot's courier, who keeps it alive
    TArray<UStaticMeshComponent*> Parts;
    UStaticMeshComponent* Wall=nullptr;                         // on the street there is no room to stand in, so there is a wall behind it
    USpotLightComponent* Lamps[3]={};
    int32 Gun=-1;
    float Since=0,Lean=0,Tip=0;                                 // since it was taken from the wall, and how far the hand has turned it
    void Tick(ARelayPilot& Me,float D);
    // Where the picture is taken while that page is open.
    static void Shot(FVector& At,FRotator& Turn,float& Lens);
private:
    void Build(ARelayPilot& Me);
    void Dress(int32 Which);
    void Show(bool On);
};
