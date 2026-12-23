#pragma once
#include "Relay.h"
#include "Vielle.generated.h"
class UVielleRig;
// The building's hunter: a hurdy-gurdy that walks. She sleeps in the nursery until the bells ring, or until somebody is loud next door.
//
// She plays a nursery tune while she looks for you. When she notices something the tune stops in the middle, and she listens.
// Then she comes without a sound, or she winds herself up and runs. Her spring lasts seven seconds. After that she has to wind again,
// with the crank drawn out of her side: that is the moment to shoot. Every string that is torn takes a voice and a bit of her speed.
UCLASS()
class AVielle : public ASentry
{
    GENERATED_BODY()
public:
    enum EAct:uint8 {Asleep,Waking,Prowl,Listening,Creep,Wind,Hunt,Shred,Spit,Broken};
    enum ETell:uint8 {Torn,Unhinged,Teeth,Bitten,Scrape,Over};              // what all machines hear about at once
    static constexpr float Whole=2400,Holds=120,Hinge=170;                  // her hull, what one string takes, and what the crank takes while it is out
    static constexpr float Lasts=7.4f;                                      // seconds a wound spring runs
    AVielle();
    void BeginPlay() override;
    void Tick(float D) override;
    void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
    void Strike(ARunner* Source,float HowMuch) override;
    void Touch(const FHitResult& Hit,float Power) override;
    void Listen(FVector At,float Radius) override;
    void Pursue(float D) override;
    FVector Heart() const override;
    float Weak(const FHitResult& Hit,const FVector& Ray) const override;
    bool Hard() const override {return true;}
    bool Dormant() const override {return Act==Asleep;}
    float Gloom() const override;
    void Wake(const FVector& Why,bool Called);                              // Called: the bells did it, nobody has to feel guilty
    int32 Torn_() const {return 6-FMath::CountBits(uint64(Holding&63));}
    float Legs() const {return 1-.07f*Torn_();}
    bool Wound() const {return Act==Wind||Act==Hunt||Act==Shred||Act==Spit;}

    UPROPERTY(Replicated) uint8 Act=Asleep;
    UPROPERTY(Replicated) uint8 Tale=0;                                     // goes up with every act, so that the others notice when one follows itself
    UPROPERTY(Replicated) uint8 Holding=63;                                 // one bit for every string that is whole
    UPROPERTY(Replicated) float Unrest=0;                                   // asleep: how close she is to waking, 0 to 1
    UPROPERTY() TObjectPtr<UVielleRig> Body;
    float Clock=0,Spring=0;                                                 // seconds since the act began, and how much of the spring is left
    UFUNCTION(NetMulticast,Unreliable) void Tell(uint8 What,FVector At);
    void Fan(FVector* Ends) const;                                          // where the five teeth fly. Every machine works out the same ones
    static AVielle* Of(const UObject* Any);

    // Only the server thinks.
    struct FKnown {TWeakObjectPtr<ARunner> Who;FVector At=FVector::ZeroVector;float Sure=0,Gone=99;};
    TArray<FKnown> Known;
    TWeakObjectPtr<ARunner> Prey;FVector PreyAt=FVector::ZeroVector;float PreyGone=99;
    float Rumour=0;                                                         // how sure she is that there was something
    float Fray=0,Sore=0,Think=0,Menace=0,Shy=0,Bitter=0,Blunt=0,Seconds=0,Still=0,Quick=0;
    FVector Call=FVector::ZeroVector,Was=FVector::ZeroVector;bool Settled=false,Cutting=false;
    void Turn(EAct New,float For=0);
    void Sense();
    void Choose();                                                          // whom she wants
    bool Go(const FVector& To,double Speed,double Rate,float D);            // true when she is there
    void Face(const FVector& At,double Rate,float D,double Aside=0);
    void Roam();                                                            // where the tune goes next
    void Rip(float D);
    void Throw();
    void Die(ARunner* Source);
};
