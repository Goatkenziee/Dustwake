#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "Raid.generated.h"
// The clock of a raid and the six crews in it. Everybody can read it, only the server writes it.
//
// Saint Cecilia, twenty minutes:   0:00 quiet, both ways out are shut and people search the wards
//                                  5:30 the first lift wakes. Which of the two it is changes from run to run
//                                 11:30 the second lift wakes, half a minute later the bells ring and the Vielle gets up
//                                 17:00 last call. At 20:00 the building keeps whoever is left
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
    FVector Hunt=FVector::ZeroVector;float Trail=0;         // shots somewhere, and how much longer that is interesting
    // Shots again. One fight at a time: another one has to be a good deal nearer, or the first must have been quiet for a while.
    void Scent(const FVector& At,const FVector& Here){
        if(Trail>13&&FVector::Dist(At,Hunt)>1800&&FVector::Dist(At,Here)>.55*FVector::Dist(Hunt,Here))return;
        Hunt=At;Trail=20;
    }
    bool Stage=true;                                        // a person is near enough to watch
    double Free=-99;                                        // until then the mates of a person shoot at whatever they like. It begins when the person shoots or one of them is hurt
    int32 Way=0;                                            // the lift they are going for, 0 while they are still searching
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
    static constexpr float Span=1200,Doors=360,Early=330,Late=690,Bells=720,LastCall=1020;
    ARaidState();
    static ARaidState* Of(const UObject* Asker);
    void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;

    UPROPERTY(Replicated) double Began=-1;                  // server time when the first one went in. Below zero: nobody is in there
    UPROPERTY(Replicated) TArray<float> Sets;               // per crew: server time at which it sets off. Until then it stands at its gate, see Lineup.h
    UPROPERTY(Replicated) uint8 First=1;                    // the way out that wakes first
    UPROPERTY(Replicated) uint8 Shift=0;                    // which gate the first crew got
    UPROPERTY(Replicated) float Woken=0;                    // seconds the bells came early, because somebody was loud in the wrong place
    UPROPERTY(Replicated) TArray<uint8> Men;                // per crew: how many went in,
    UPROPERTY(Replicated) TArray<uint8> Inside;             // are still in there,
    UPROPERTY(Replicated) TArray<uint8> Home;               // and came out with what they found
    UPROPERTY(Replicated) TArray<uint8> People;             // how many of those inside are people

    bool Running() const {return Began>=0;}
    float ToGo(int32 Crew) const;                           // seconds until this crew sets off, zero when it is on its way
    void Start(double When);                                // everybody sets off then
    float Age() const;                                      // seconds since the run began
    float Left() const;                                     // seconds until it is over
    int32 Phase() const;                                    // 0 quiet, 1 one way out, 2 the bells, 3 last call
    bool Open(int32 Way) const {return OpensIn(Way)<=0;}
    float OpensIn(int32 Way) const;
    bool Shut() const;                                      // too late to go in. The lifts run on: Open() says when
    bool Tolling() const {return Phase()>=2;}
    void Clear();                                           // back to an empty building
};
