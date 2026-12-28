#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Controller.h"
#include "Walk.h"
#include "Mind.generated.h"
class ARunner;
class ASentry;
class ABoxCache;
class ARelayMode;
// A computer courier. It sits in an ordinary courier and presses the same buttons a player has, and the server treats it the same way.
// It only knows what its eyes and ears tell it, it needs a moment to react, its hands shake, and it wants what everybody in there wants:
// fill the pack and get out. In a crew with a person it follows, covers and picks people up. In its own crew it decides for itself.
UCLASS()
class ACourierMind : public AController
{
    GENERATED_BODY()
public:
    ACourierMind();
    void Tick(float D) override;
    // Crest: somebody who belongs to a Post, and how often they have come home already: their hands get steadier. Empty: one of the crew.
    static ACourierMind* Send(UWorld* World,int32 Crew,int32 Place,const FString& Crest=FString(),int32 Raids=0);
    static int32 Called(const FString& Name);                // the call sign that belongs to a name. 0: there is none
    static ACourierMind* Lead(ARunner* R);                   // takes a courier over whose player is gone for the moment. Comeback.cpp
    static ACourierMind* Shadow(ARunner* R);                 // for a test: leads a player's body without taking it away from them. Autoplay.inl
    static TWeakObjectPtr<ARunner> Skin;                    // whose body that is. Their crew goes its own way then, like the others
    void Pack(ARunner* R);
    static const TCHAR* Name(int32 Alias);
    void Hear(const FVector& At,float Radius,const ARunner* Who);
    void Hurt(const AActor* By);
    bool Shuns() const {return Job==Cover&&Shun>0;}         // it is on its way behind something, because of the machine with the lamp

    enum EJob : uint8 {Idle,Follow,Search,Fight,Cover,Mend,Rescue,Leave,Down,Flee,Guide};
    struct FSight {
        TWeakObjectPtr<AActor> Who;
        FVector At=FVector::ZeroVector,Speed=FVector::ZeroVector;
        float Known=0,Gone=0;bool Clear=false;              // Known reaches one when it is sure what it sees. Gone: seconds since it last saw it
    };
    EJob Job=Idle;
    int32 Place=0;                                          // its number in the crew
    float Skill=.5f,Nerve=.5f;                              // how steady the hands are, and how much it likes trouble
    TArray<FSight> Seen;
    TWeakObjectPtr<AActor> Foe;
    TWeakObjectPtr<ABoxCache> Loot;bool ForCrew=false;       // the place it goes to, and whether that one is for the others because its own pack is full
    TWeakObjectPtr<ARunner> Friend;
    FTrail Trail;
    FRandomStream Dice;
    FVector Goal=FVector::ZeroVector,Watch=FVector::ZeroVector,Noise=FVector::ZeroVector;
    float Pace=0;                                           // 0 stand, .6 walk, 1 jog, 2 run
    const FSight* Eye(const AActor* Who) const;
private:
    float Dazzled=0,Shun=0;      // how long the light of the pipe has been on them, and how much longer they stay behind something because of it
    float Next=0,Since=0,React=0,Settle=1,Rest=0,Side=1,SideClock=0,Hiding=0,Curious=0,Opening=0,Roam=0,Stuck=0,Quiet=9,DodgeClock=0,Phase=0,Pain=99,Rested=0,Loose=0,LampWait=1,Wary=0,Swing=4,Halt=0;
    FVector Out=FVector::ZeroVector,Anchor=FVector::ZeroVector;     // the way it takes for a moment when nothing else helps, and where it last got on
    float Adrift=0,Sounding=0;FVector Ledge=FVector::ZeroVector;bool Climbs=false;       // how long it has stood on something the map does not know, and the way off it
    float Pinned=0,Made=400,Thin=0;int32 Tries=0;FVector Stood=FVector::ZeroVector,Gap=FVector::ZeroVector;
    bool Watched(const ARunner* R) const;
    void Gather(ARunner* R,const UWalkMap& Map,float D);     // before the run: to its place in the line
    float Waited=0,InLine=0,Wavers=0;bool There=false;       // how long it is on its way, how long it stands there, and how long it takes until it says that it is ready
    int32 Rounds=5,LastMag=0;
    bool Fast=false,Sights=false,Holding=false,OnStage=true,Crowd=false,Casting=false;    // Casting: it wants its friend on the chain
    TArray<TWeakObjectPtr<ABoxCache>> Barred;               // things it could not get to
    void Look(ARunner* R,float D);
    void Think(ARunner* R,ARelayMode* Mode,const UWalkMap& Map,float D);
    void Weigh(ARunner* R,struct FCrewPlan& Plan,const UWalkMap& Map);        // the leader counts heads: do they still win this?
    void Move(ARunner* R,ARelayMode* Mode,const UWalkMap& Map,float D);
    void Aim(ARunner* R,float D);
    void Shoot(ARunner* R,float D);
    void Pick(ARunner* R,ARelayMode* Mode,const UWalkMap& Map);
    bool Hide(ARunner* R,const UWalkMap& Map,const AActor* From=nullptr);      // from this one, or from whom it is fighting
    bool Blocked(const FVector& A,const FVector& B,const AActor* Self,const AActor* Other) const;
    int32 Burst(double Range);
    static FVector Heart(const AActor* A);
};
