#pragma once
#include "Relay.h"
#include "Components/SceneComponent.h"
#include "Diapason.generated.h"
class UStaticMeshComponent;
class UPrimitiveComponent;
class UPointLightComponent;
class USpotLightComponent;
class UMaterialInstanceDynamic;
class UDiapasonRig;
// The one that shoots from afar. It was the longest pipe of the chapel organ, and now it lies in a fork on the three legs of a surveyor's instrument,
// with a theatre lamp at one end and a pair of bellows under the other.
//
// Its light goes slowly from one end of the hall to the other. Whoever stands in it long enough is found. Then it draws breath, and the light grows thin and follows,
// a little ahead of whoever runs. When it is white it does not follow any more: less than half a second, and one note goes along that line to the other end of the house.
// So run, and when it turns white, stop. Or step behind something: it does not shoot at what it cannot see.
// It cannot turn fast, and it is afraid of whoever comes close. Without its glass it only aims at what it hears. With torn bellows it needs twice as long.
UCLASS()
class ADiapason : public ASentry
{
    GENERATED_BODY()
public:
    enum EAct:uint8 {Sweeps,Draws,Holds,Spent};
    enum ETell:uint8 {Note,Ripped,Blinded,Cold,Planted};                   // what every machine hears about at once. Planted: an iron point on the floor
    static constexpr float Full=190,Bag=60,Glass=26;                       // its hull, and what the leather and the glass take
    static constexpr float Breath=1.7f,Wheeze=3.f,Holding=.42f,Empty=2.6f,Leak=4.2f;       // seconds: drawing it in, the same with a hole, standing still, and until it can begin again
    static constexpr float Far=9000,See=7500,Cone=15,Rate=26;              // how far the note goes and the light looks, half its angle, and how many degrees a second it follows
    static constexpr float Shy=470,Leash=620;                              // it backs away from whoever is so close, but not farther from its place than this
    static constexpr int32 Blow=58;
    ADiapason();
    void BeginPlay() override;
    void Tick(float D) override;
    void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
    void Strike(ARunner* Source,float HowMuch) override;
    void Touch(const FHitResult& Hit,float Power) override;
    void Jar(const FVector& At,const FVector& Way,float Force) override;
    void Topple(float Weight) override;
    void Pursue(float D) override;
    FVector Heart() const override;
    FVector Sight() const override;
    float Weak(const FHitResult& Hit,const FVector& Ray) const override;
    bool Hard() const override {return true;}
    float Gloom() const override {return Hull<=0?0.f:Act==Draws||Act==Holds?700.f:300.f;}
    bool Menaces(const ARunner* Who,FVector& Aside) const override;        // the line is white, and Who stands on it
    bool Lights(const ARunner* Who) const;                                 // it aims at them, and they can see that
    bool Commands(const FVector& Place) const;                             // what it looks over from its place

    UPROPERTY(Replicated) uint8 Act=Sweeps;
    UPROPERTY(Replicated) uint8 Tale=0;                                    // goes up with every act
    UPROPERTY(Replicated) bool Torn=false;                                 // the bellows have a hole
    UPROPERTY(Replicated) bool Dark=false;                                 // the glass is gone
    UPROPERTY(Replicated) float Raised=0;                                  // the pipe in its fork, degrees up. Its bearing is that of the actor
    UPROPERTY() TObjectPtr<UDiapasonRig> Body;
    float Clock=0,Seconds=0;
    UFUNCTION(NetMulticast,Unreliable) void Tell(uint8 What,FVector From,FVector To);
    FRotator Bore() const {return FRotator(Raised,GetActorRotation().Yaw,0);}
    FVector Pivot() const {return GetActorLocation()+FVector(0,0,70);}     // where the pipe turns in its fork
    float Inhale() const {return Torn?Wheeze:Breath;}

    // Only the server thinks. Lane[0] is where it looks when nothing happens; without it, straight ahead.
    TWeakObjectPtr<ARunner> Prey;
    float Cracked=0,Frayed=0,Swept=0,Lost=0,Facing=0,Level=0,Shots=0;bool Settled=false,Answered_=false;
    void Turn(EAct New,float For=0);
    bool Plain(const ARunner* Who) const;                                  // nothing between its glass and them
    ARunner* Spy(float D,float& Gap,ARunner*& Doubtful);                   // ten times a second it looks along its own light
    double Steer(const FVector& At,double Quick,float D);                  // turns the pipe towards a place. How many degrees are missing
    void Sing();
    void Shuffle(float D);                                                 // three legs, away from whoever is close, and home again
    void Die(ARunner* Source);
};
// Its body. The feet stand on the floor and nowhere else: one after the other they step to where they ought to be, and everything above follows.
UCLASS()
class UDiapasonRig : public USceneComponent
{
    GENERATED_BODY()
public:
    enum EPlace:uint8 {Nowhere,Lens_,Pipe_,Bag_,Hub_,Leg_};
    static constexpr double Spread=64,Thigh=62,Shin=66,Hips=13.5,Hang=36;  // the feet and the hips from the middle, and how far below the pipe the legs begin
    void Build();
    void Walk(float Dt);
    EPlace Struck(const UPrimitiveComponent* Part) const;
    FVector Eye() const {return Tube.TransformPosition(FVector(109,0,0));}
    FVector Bellows() const {return Tube.TransformPosition(FVector(-54,0,-20));}
    const FTransform& Pipe() const {return Tube;}
    FVector Foot(int32 i) const {return Feet[i].At;}
    double Tall() const {return Tube.GetLocation().Z-Floor;}               // how high the pipe still is
    double Open() const {return Wide;}                                     // the bellows, 0 shut to 1 full
    void Kick(float Force) {Knock=FMath::Max(Knock,Force);}
    void Snap() {Wide=0;WideRate=0;Knock=1;Flash=1;}
private:
    struct FPoint{FVector At=FVector::ZeroVector,From=FVector::ZeroVector,To=FVector::ZeroVector;float T=1,Long=.2f;};
    FPoint Feet[3];
    FTransform Tube=FTransform::Identity;
    FVector Was=FVector::ZeroVector,Speed=FVector::ZeroVector;
    double Hubs=0,Yaw=0,Pitch=0,Roll=0,Low=0,Floor=0,Wide=.3,WideRate=0,Fall=0,FallRate=0,Beam_=1;
    float Clock=0,Knock=0,Glow=0,Flash=0,Glint=0;bool Standing=false;uint8 Seen=255;
    FVector Rest(int32 i,double Out) const;
    FVector Ground(const FVector& P) const;
    void Show();
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Pipe_M;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Whole;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Shards;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Folds;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Board;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Fork;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Hub;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Upper[3];
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Lower[3];
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Hair;                     // the line of light while it draws breath
    UPROPERTY() TArray<TObjectPtr<UPrimitiveComponent>> Hits;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Ink;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Line;
    UPROPERTY() TObjectPtr<USpotLightComponent> Search;
    UPROPERTY() TObjectPtr<UPointLightComponent> Arc;
};
