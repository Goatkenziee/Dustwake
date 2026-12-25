#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "Raid.generated.h"
// The clock of a raid and the six crews in it. Everybody can read it, only the server writes it.
//
// Saint Cecilia, twenty-six minutes: 0:00 quiet, every loud way out is shut and people search around the door they came in by
//                                  5:00 the crews spread through the building
//                                  7:00 the first pair of ways out has power, one on the left and one on the right. Which pair it is changes from run to run
//                                 13:00 the other pair
//                                 18:00 the bells ring and the Vielle gets up, if nobody has woken her before
//                                 23:00 last call. At 26:00 the building keeps whoever is left
// The old street keeps its own rule: six minutes for everybody from the moment they step out, and lifts that always come.
class ARunner;
// What one crew has agreed on. Only the server keeps this, for the computer couriers.
struct FCrewPlan
{
    TWeakObjectPtr<ARunner> Lead;                           // the others stay with this one: a person if there is one
    float Patience=600;                                     // the age of the run at which they want to be out
    float Temper=.5f;                                       // 0 keeps out of trouble, 1 goes looking for it
    float Fight=0;                                          // seconds they have been shooting at another crew
    float Away=0;                                           // above zero they have broken off and keep their distance
    // Mind.cpp, Weigh. A crew that is losing breaks off: seconds it still runs, where to, how long it stays out of everybody's way afterwards, and how soon it may run again.
    float Break=0,Shaken=0,Sure=0;FVector Fall=FVector::ZeroVector;
    int32 Broke=0;                                          // how often that has happened
    FVector Hunt=FVector::ZeroVector;float Trail=0,Alarm=0; // shots somewhere, how much longer that is interesting, and how much longer careful people stay away from there
    // Shots again. One fight at a time: another one has to be a good deal nearer, or the first must have been quiet for a while.
    void Scent(const FVector& At,const FVector& Here){
        if(Trail>13&&FVector::Dist(At,Hunt)>1800&&FVector::Dist(At,Here)>.55*FVector::Dist(Hunt,Here))return;
        Hunt=At;Alarm=50;if(Temper>.9f||FVector::Dist(At,Here)<2800)Trail=20;          // only the boldest walk half the building for somebody else's fight
    }
    TWeakObjectPtr<AActor> Pipe;float Shy=0;                // the machine with the lamp has aimed at one of them, and how much longer they keep out of its sight
    bool Stage=true;                                        // a person is near enough to watch
    double Free=-99;                                        // until then the mates of a person shoot at whatever they like. It begins when the person shoots or one of them is hurt
    int32 Way=0;                                            // the lift they are going for, 0 while they are still searching
    uint8 Why=0;                                            // and why they go: 1 their time is up, 2 one of them is gone for good, 3 the packs are full, 4 they find nothing any more, 5 they had to run and a way out was the nearest place
    FVector Contact=FVector::ZeroVector;                    // where one of them last saw an enemy
    float Told=99;                                          // how long ago that was
    bool Led=false;                                         // a person leads
    // Parley.cpp. By the number of the other crew: seconds of peace, seconds they still wait for an answer, seconds they are remembered for a wound.
    float Peace[8]={},Asked[8]={},Grudge[8]={};
    uint8 Cross=0;                                          // these rang and shot. Nobody believes them twice
    float Answer=0,Bell=0;bool Says=false,Lies=false;       // the leader thinks it over, how long until they ring by themselves again, what the answer is and whether it is true
};
UCLASS()
class ARaidState : public AGameStateBase
{
    GENERATED_BODY()
public:
    static constexpr int32 Crews=6,Seats=4,Full=3;          // room for four in a crew, computer couriers fill it up to three
    // Twenty-six minutes: quiet, a first pair of ways out for whoever wants to be home early, the second pair, the bells, last call.
    static constexpr float Span=1560,Doors=360,Early=420,Late=780,Bells=1080,LastCall=1380,Toll=75;
    static constexpr float Own=300;                         // for so long the crews of the computer keep to their own corner of the building
    ARaidState();
    static ARaidState* Of(const UObject* Asker);
    void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;

    UPROPERTY(Replicated) double Began=-1;                  // server time when the first one went in. Below zero: nobody is in there
    UPROPERTY(Replicated) TArray<float> Sets;               // per crew: server time at which it sets off. Until then it stands at its gate, see Lineup.h
    UPROPERTY(Replicated) uint8 First=1;                    // the ways out wake in pairs, one at each end of the building: 1 and 3 or 2 and 4. This is the pair that wakes first
    UPROPERTY(Replicated) uint8 Shift=0;                    // which gate the first crew got
    UPROPERTY(Replicated) float Woken=0;                    // the age of the run at which somebody was loud in the wrong place. The house tolls for a while, then it is quiet again and she is still up
    UPROPERTY(Replicated) TArray<uint8> Men;                // per crew: how many went in,
    UPROPERTY(Replicated) TArray<uint8> Inside;             // are still in there,
    UPROPERTY(Replicated) TArray<uint8> Home;               // and came out with what they found
    UPROPERTY(Replicated) TArray<uint8> People;             // how many of those inside are people

    bool Running() const {return Began>=0;}
    float ToGo(int32 Crew) const;                           // seconds until this crew sets off, zero when it is on its way
    void Start(double When);                                // everybody sets off then
    float Age() const;                                      // seconds since the run began
    float Left() const;                                     // seconds until it is over
    int32 Phase() const;                                    // 0 quiet, 1 the first ways out, 2 the bells, 3 last call. Whoever wakes her brings the bells for a minute
    bool Soon(int32 Way) const {return ((Way-1)&1)==First-1;}  // one of the first pair
    bool Open(int32 Way) const {return OpensIn(Way)<=0;}
    float OpensIn(int32 Way) const;
    bool Shut() const;                                      // too late to go in. The lifts run on: Open() says when
    bool Tolling() const {return Phase()>=2;}
    void Clear();                                           // back to an empty building
};
