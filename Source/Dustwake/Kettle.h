#pragma once
#include "Relay.h"
#include "Components/SceneComponent.h"
#include "Kettle.generated.h"
class UStaticMeshComponent;
class UPrimitiveComponent;
class UPointLightComponent;
class UMaterialInstanceDynamic;
class UKettleRig;
// The roller. It was the copper of the laundry and boiled sheets. The Choir stretched a hide over it, hung it in a cage of cart hoops and gave it two beaters.
//
// It rolls its round and taps the time. Once it is sure of somebody it stops, turns its lamp on them, and the beaters begin. When they are fast enough it
// comes: in a straight line, faster than anybody runs, and it can hardly turn. At the end it lifts both beaters and strikes once. The blow runs over the
// floor in a ring; whoever is off the ground or behind something lets it pass. Then the pot swings over and shows the fire underneath.
// Whoever makes it run into a wall has it lying there twice as long, and without the blow.
UCLASS()
class AKettle : public ASentry
{
    GENERATED_BODY()
public:
    enum EAct:uint8 {Rolls,Warns,Comes,Lifts,Swung,Rights};
    enum ETell:uint8 {Blow,Clonk,Ripped,Rammed,Crashed,Cold};               // what every machine hears about at once
    static constexpr float Full=230,Hide=55;                                // its hull, and what the hide takes before it tears
    static constexpr float Warning=1.15f,Lifting=.42f,Quick=760,Reach=1650,Ring=520,Sworn=500;     // Sworn: from there on it does not steer any more
    static constexpr int32 Ram=32,Loud=38;                                  // points: run over, and the blow from close by. At the edge of the ring a third of that
    static constexpr float Lying=2.4f,Stunned=3.6f;                         // seconds the fire is open: after a blow, and after a wall or a chain
    AKettle();
    void BeginPlay() override;
    void Tick(float D) override;
    void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
    void Strike(ARunner* Source,float HowMuch) override;
    void Touch(const FHitResult& Hit,float Power) override;
    void Jar(const FVector& At,const FVector& Way,float Force) override;
    void Pursue(float D) override;
    FVector Heart() const override;
    float Weak(const FHitResult& Hit,const FVector& Ray) const override;
    bool Hard() const override {return true;}
    float Gloom() const override {return Hull<=0?0.f:Act==Warns||Act==Comes?900.f:420.f;}
    bool Menaces(const ARunner* Who,FVector& Aside) const override;         // it is coming, and Who stands in its way

    UPROPERTY(Replicated) uint8 Act=Rolls;
    UPROPERTY(Replicated) uint8 Tale=0;                                     // goes up with every act, so that the others notice when one follows itself
    UPROPERTY(Replicated) bool Torn=false;                                  // the hide is gone: it can still run people over, but it has no voice
    UPROPERTY() TObjectPtr<UKettleRig> Body;
    float Clock=0,Seconds=0;                                                // since the act began, and how long it may last
    UFUNCTION(NetMulticast,Unreliable) void Tell(uint8 What,FVector At,float Force);

    // Only the server thinks.
    // Lane and Leg are the round it rolls: from one end to the other and back. Without them it stays around the place where it stands.
    TWeakObjectPtr<ARunner> Prey;
    float Frayed=0,Fast=0,Gone=0,Blunt=0,Past=0,Still=0,Lost=0;
    void Turn(EAct New,float For=0);
    bool Free(const FVector& P) const;                                      // nothing in between and no step: it could get there in one run
    bool Clear(const ARunner* Who) const;                                   // nothing between its lamp and them
    bool Go(const FVector& P,double Speed,float D);                         // true when it is there
    double Shift(const FVector& Way,float D);                               // one step over the floor. How far it got along it
    void Face(const FVector& At,double Rate,float D);
    void Wander(float D);
    void Run(float D);
    void Bang();                                                            // it ran into something that does not give
    void Ringing(float D);                                                  // the blow on its way over the floor
    void Die(ARunner* Source);
};
// Its body: the cage turns with the way it has come, the pot hangs in it and swings, the beaters do what it is thinking.
UCLASS()
class UKettleRig : public USceneComponent
{
    GENERATED_BODY()
public:
    enum EPlace:uint8 {Nowhere,Copper,Skin_,Fire,Works_};
    static constexpr double Tyre=54;
    void Build();
    void Walk(float Dt);
    EPlace Struck(const UPrimitiveComponent* Part) const;
    bool Barred(const FVector& At,const FVector& Ray) const;                // a hoop was in the way
    FVector Ember() const {return Pot.TransformPosition(FVector(0,0,-24));}
    FVector Lamp() const {return Pot.TransformPosition(FVector(41,-13.5,-1.6));}
    FVector Drum() const {return Pot.TransformPosition(FVector(0,0,14));}
    double Swing() const {return Tilt;}                                     // degrees the pot has swung over. 118: the fire is on top
    double Rolled=0,Speed=0;                                                // degrees the cage has turned, and how fast it goes
    int32 Beats=0;                                                          // taps so far, for the sound
    void Slam(float Force) {Hit=FMath::Max(Hit,Force);}
private:
    FTransform Pot=FTransform::Identity;
    FVector Was=FVector::ZeroVector;
    double Tilt=0,TiltRate=0,Lean=0,LeanRate=0,Raise[2]={},Raised[2]={},Shove=0,Low=0;
    float Beat=0,Clock=0,Hit=0,Glow=0,Lit=0;bool Standing=false;uint8 Seen=255;
    void Show();
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Cage;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Pan;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Whole;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Rag;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Stick[2];
    UPROPERTY() TArray<TObjectPtr<UPrimitiveComponent>> Hits;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Ink;
    UPROPERTY() TObjectPtr<UPointLightComponent> Coal;
    UPROPERTY() TObjectPtr<UPointLightComponent> Bulb;
};
