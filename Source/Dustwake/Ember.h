#pragma once
#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "Ember.generated.h"
class UStaticMeshComponent;
class UPointLightComponent;
// A red flare: a star nobody can look into, smoke that is lit from below, sparks that fall, and the hiss that belongs to it.
// Whoever goes down sends one up. Whoever stays there gets one that burns on the bag.
UCLASS()
class UEmber final : public USceneComponent
{
    GENERATED_BODY()
public:
    UEmber();
    static UEmber* Strike(AActor* Owner,const FVector& At,float Seconds,bool Sky=false);
    void Again(float Seconds);                           // the same one once more
    void Quench();
    bool Burns() const {return Age<Span;}
    float Fierce() const;                                // 0 to 1: how bright it is right now
    virtual void TickComponent(float D,ELevelTick Type,FActorComponentTickFunction* Function) override;
    virtual void OnComponentDestroyed(bool Whole) override;
    float Age=0,Span=0,Next=0;
    bool Sky=false;
private:
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Star;
    UPROPERTY() TObjectPtr<UPointLightComponent> Glow;
    uint32 Hiss=0;
};
