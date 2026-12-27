#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SaveGame.h"
#include "Components/SkeletalMeshComponent.h"
#include "ReferenceSkeleton.h"
#include "Studio.h"
#include "Flinch.h"
#include "Smith.h"
#include "Walk.h"
#include "Raid.h"
#include "Badge.h"
#include "Relay.generated.h"
class USoundWaveProcedural;
class IVoiceCapture;
class ARunner;
class ASentry;
struct FInputKeyEventArgs;
class ABoxCache;
class UAnimSequence;
class UInstancedStaticMeshComponent;
class UStaticMesh;
class UStaticMeshComponent;
class UMaterialInterface;
class UPoseableMeshComponent;
class UCarillonRig;
struct FStreamableHandle;
namespace Flow {struct FEdge;}
namespace Counter {enum EAnswer:uint8;struct FHome;struct FPaid;}
enum class EVerdict:uint8;
struct FSignalFlight {FVector Origin; float Time; bool Royal; float Rise=0;};
struct FHaulNote {uint8 Id,How; float Age;};
struct FBlow {FVector From; float Weight,Age;};              // a hit, and where it came from
struct FCinderParticle
{
    FVector Origin, Speed;
    float Age, Duration, Size;
    uint8 Kind;
};

UCLASS()
class URelayProfile : public USaveGame
{
    GENERATED_BODY()
public:
    UPROPERTY() int32 Coils=0;
    UPROPERTY() int32 RushLevel=0;
    UPROPERTY() int32 OxideLevel=0;
    UPROPERTY() int32 Scrip=0;
    UPROPERTY() int32 Bank=0;
    UPROPERTY() int32 Freed=0;
    UPROPERTY() int32 Runs=0;
    UPROPERTY() int32 Exits=0;
    UPROPERTY() int32 Story=0;
    UPROPERTY() int32 Armor=0;
    UPROPERTY() int32 Pockets=0;
    UPROPERTY() int32 Dye=0;
    UPROPERTY() int32 Optic=0;
    UPROPERTY() int32 Mix=0;
    UPROPERTY() int32 GunTone=0;
    UPROPERTY() int32 BootTone=1;
    UPROPERTY() int32 SignalTone=0;
    UPROPERTY() int32 Music=1;
    UPROPERTY() bool First=true;
    UPROPERTY() int32 TimmyRank=0;
    UPROPERTY() bool TakesKey=true;                      // a porter's key from the locker goes along into the raid
    UPROPERTY() TArray<int32> Store;                     // how many of each thing lie in the locker. Bank counts their worth and the pay from the relays
    UPROPERTY() int64 Shelf=0;                           // which things ever came home, one bit each
    UPROPERTY() bool OldSound=false;                            // the recordings from before, for whoever likes them better
    UPROPERTY() float Hand=1;                                   // how fast the view follows the hand, and how fast while aiming
    UPROPERTY() float Steady=1;
    UPROPERTY() float Shake=1;                                  // how much the picture is thrown about: steps, blows, blasts
    UPROPERTY() float Lens=90;                                  // how much one sees to the sides, in degrees
    UPROPERTY() bool Flip=false;                                // up is down
    UPROPERTY() float Loud=1;                                   // everything, the score, and other people
    UPROPERTY() float Score=1;
    UPROPERTY() float Voices=1;
    UPROPERTY() TArray<int32> Rack;                             // how many of each gun hang in the locker. The two that are lent are always there
    UPROPERTY() TArray<int32> Smithed;                          // for each kind of gun what the bench knows about it and what it has screwed onto it (Smith::FBuild)
    UPROPERTY() int32 GunOne=11;                                // what goes over the shoulder, and what goes on the back
    UPROPERTY() int32 GunTwo=12;
    UPROPERTY() int32 Chapter=0;                                // how many letters of the story are answered (Story.h)
    UPROPERTY() int32 Opened=0;                                 // and how many were read at home
    UPROPERTY() int32 Nines=0;                                  // how often nine of them were let go
    UPROPERTY() int64 Heard=0;                                  // which rooms C. has already said something about
    // Counter.cpp. The lost property office, and the book in which every raid stands once.
    UPROPERTY() int64 Edition=0;                                // counts up with every save. Of two files the later one is right (Vault.h)
    UPROPERTY() int32 Raid=0;                                   // the number of the raid this courier is out in. 0: at home
    UPROPERTY() int32 Numbers=0;                                // how many numbers were given out so far
    UPROPERTY() TArray<int32> Along;                            // the guns that went along, with everything on them. Meanwhile they are not in the locker
    UPROPERTY() int32 AlongToo=0;                               // and what else: 1 a porter's key, above that the bought medicine
    // Comeback.cpp: the way back into a run after the line broke.
    UPROPERTY() FString Pass;                                   // a word that only this book and the host know
    UPROPERTY() FString House;                                  // where it runs, if it runs on somebody else's computer and this courier has really been in there
    UPROPERTY() int64 Since=0;                                  // when it began, in seconds since 1970
    UPROPERTY() bool Underway=false;                            // they have left the gate. A run that breaks off before that has never begun, and everything is back
    bool MayGoBack() const;
    void Forget();
    UPROPERTY() int32 Luck=0;                                   // what lies behind the window is drawn from this number. After every raid it is another one
    UPROPERTY() int32 Sold=0;                                   // what of it is gone, one bit each
    UPROPERTY() int32 Extra=0;                                  // medicine bought for the next raid: two places of three bits, the kind and one
    UPROPERTY() TArray<int32> Asked;                            // three slips: which one, or -1
    UPROPERTY() int32 LastSlip=-1;
    UPROPERTY() int32 Served=0;                                 // how many of them were filled so far
    UPROPERTY() TArray<int32> Kept;                             // one's own guns that stayed in there. Some of them are handed in
    UPROPERTY() TArray<int32> KeptFor;                          // for how many raids they have been lying at the counter. 0: nobody has found them yet
    // Founder.cpp. The badges this courier has, whom they gave theirs to, and what they brought home of others.
    UPROPERTY() FString Founded;                                // their own Post, and they are number 1. Empty: there is none yet
    UPROPERTY() TArray<FString> Given;                          // badges other founders gave them
    UPROPERTY() int32 Wears=0;                                  // 0 their own, from 1 on one of those
    UPROPERTY() int32 Issued=0;                                 // the last number their Post gave out. None is ever given twice
    UPROPERTY() TArray<FString> Roster;                         // Badge::FMember
    UPROPERTY() TArray<FString> Board;                          // badges of others that wait for a decision
    UPROPERTY() TArray<FString> Trophies;                       // and those that were kept
    UPROPERTY() TArray<int32> Ties;                             // with the six crews, -3 to 3. Place 0 is empty
    UPROPERTY() int32 TakenBy=0;                                // who has the badge off their coat: 1 to 6 a crew, 7 something in the building
    UPROPERTY() int32 Settled=0;                                // the last raid whose badges are in the book
    Badge::FBadge Own() const;                                  // the badge they are entitled to, whether they have it on them or not
    Badge::FBadge Issue(const Badge::FMember& M) const;         // what one of their people wears
    bool Founds(const Badge::FBadge& B);                        // the first time, and every change after that. The first one is free
    int32 Gives(int32 Alias,const FString& Name);               // the next number goes to somebody. 0: that cannot be
    int32 Accepts(const FString& Text);                          // somebody else's badge, from their hand or out of a code
    bool Signs(const FString& Name);                                     // how the others read them, on every badge they have
    bool Strikes();                                                      // a new one for oneself instead of the one that is gone
    bool Summons(int32 i);                                      // a member comes along from now on, or stays at home
    void Follow(TArray<FString>& Come,TArray<uint8>& Times,TArray<FString>& Abroad) const;      // who goes along, and what of theirs is still in there
    int32 Repute() const;                                       // the ties with all six in one number
    bool Homecoming(int32 Number,bool Alive,const TArray<FString>& Found,const TArray<FString>& Fell,const TArray<FString>& Beside,int32 Taker,int32 Wronged,TArray<FString>& News);
    bool Decides(int32 i,bool Return);                          // about a badge on the board
    int32 Leaves(bool Key,const FString& Same=FString());                                     // goes into a raid: what one carries is no longer in the house. The number of that raid
    bool Returns(int32 Number,bool Alive);                      // comes back from it, once. False: it is settled already
    bool Pays(const Counter::FHome& H,Counter::FPaid& Out);     // the whole sum at the end of a raid. False: it belongs to no open raid and changes nothing
    void TurnsBack(int32 Number);                               // the doors were shut. Everything is back where it was
    bool Vanished();                                            // the game ended in the middle of a raid: settled when it starts again
    void NextDay();
    void Away(int32 Code,int32 Lain);                           // a gun that stayed in there, and for how many raids it has lain at the counter
    void Back(int32 Code);                                      // a gun that came home
    Counter::EAnswer Buys(int32 i);
    Counter::EAnswer Fetches(int32 i);                          // one's own gun
    Counter::EAnswer Hands(int32 i);                            // fills a slip out of the locker
    void Fills(int32 i);
    int32 Wanted(int32 Id) const;                               // how many of this thing the slips ask for
    int32 Calls() const;                                        // how many things at the counter are worth going there for
    void Unpack();                                              // a new locker, or one from before the bench: one of each to try
    bool Has(int32 Gun) const;
    int32 Level(int32 Gun) const;
    int32 Build(int32 Gun) const;                               // the gun with everything on it, as one number
    void Loses(int32 Gun);                                      // it stayed in there, and everything on it
    void Settle();                                              // nobody goes in with a gun that is gone
    // The bench. Each says whether it was done.
    int32 Asks(int32 Gun) const;                                // what the next lesson costs: scrip, or coils for the two copper guns. 0: there is nothing left to learn
    bool Fit(int32 Gun,int32 Piece);                            // screws a piece on, or off again. What sat there before goes back into the drawer
    bool Raise(int32 Gun);
    bool Make(int32 Gun);                                       // one more of it for the rack
    bool Trade(int32 Gun);                                      // one less, for half of what it cost
    void Carry(int32 Gun,int32 Which);                          // 0 over the shoulder, 1 on the back
};

UCLASS()
class ARelayMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ARelayMode();
    void InitGame(const FString& MapName,const FString& Options,FString& Error) override;
    void BeginPlay() override;
    void Populate();
    void Furnish();
    void Tick(float D) override;
    int32 EmptyTicks=0;
    bool WasActive=false;
    // Raid.cpp: who goes in with whom, through which gate, and the computer couriers that fill the other places.
    bool Bots=true;
    TArray<uint8> Muster;                               // crews that still wait for a computer courier, in the order they come in
    float MusterClock=0,StageClock=0;
    float Gather=0;                                     // ?Muster=11: seconds a crew gathers at its gate before the run begins. 0: in at once
    double LastStart=0;                                 // later than this the run does not begin, whoever else comes and goes
    bool Keen=false;                                    // the scripted checks are timed for machines that never doubt
    FCrewPlan Plans[ARaidState::Crews];
    bool Seat(ARunner* Courier,int32 Wish,int32& Crew,FVector& Start,FRotator& Face);
    void CallCrews(int32 Ahead);
    void Fill(float D);
    static constexpr int32 Crowd=38;                    // so many guards at once at the most, however many lifts are called
    void Ambush(int32 Way,const FVector& Caller);       // two guards come for whoever called the lift
    // Comeback.cpp: couriers whose player has lost the line, and the sums of those who came to an end meanwhile.
    struct FMarks{TArray<FString> Found,Fell,Beside;int32 Taker=0,Wronged=0;};       // the badges of a run: brought home, lost of one's own people, who walked out alongside, who has one's own, and which crews they broke their word with
    struct FSum{FString Pass;TSharedPtr<Counter::FHome> Home;FMarks Marks;};
    TArray<FSum> Sums;
    bool Leads(ARunner* Who);                           // false: there is nothing to come back to
    void Knock(class ARelayPilot* Who,int32 Number,const FString& Word);
    // Founder.cpp: whoever has a Post of their own brings their people along, and what was taken from them is somewhere in there.
    struct FRegular{int32 Crew=0,Raids=0;FString Crest;};
    struct FStray{int32 Holder=0;FString Crest;FVector From=FVector::ZeroVector;};
    TArray<FRegular> Regulars;TArray<FStray> Strays;
    TArray<FString> Felled;                             // the badges of everybody of a Post who fell in this run
    TArray<FString> Fetched[ARaidState::Crews+1];       // what the computer's couriers of a crew carried out before the people of that crew
    float StrayClock=0;void Scatter(float D);
    void Rings(ARunner* Who);void Offends(int32 By,int32 Whom);void PeaceTick(float D);     // Parley.cpp: the bell, whoever breaks its word, and the clocks of both
    void Reinforce(float D);                            // the Choir sends new ones for those that fell, more of them as the run gets later
    int32 Rolling=0;float DrumClock=0;void Perch();void Drums(float D);     // the two that came after the guards: Kettle.h, Diapason.h
    float SendClock=12;TArray<float> Stood;                    // per post of the building: the age of the run at which somebody last held it
    int32 FirstGate=-1;                                 // ?Gate=0 to 5: where the first crew of the first run starts
    bool EveryGun=false;                                // ?Guns=1: the whole rack is open, nobody chooses two
    // Range.cpp: the warehouse as a shooting range, for one person alone.
    struct FMark_{FVector From=FVector::ZeroVector,To=FVector::ZeroVector;int32 Grade=0;float Down=0;TWeakObjectPtr<ASentry> Man;};
    TArray<FMark_> Marks;bool Range=false;
    bool OpenRange(ARunner* Who,FVector& Start,FRotator& Face);
    void RangeTick(float D);
    int32 Huntress=-1;                                  // ?Vielle=0: a run without her. 1: she is up and close by from the beginning
    bool Came=false;                                    // once in a run, and not again when somebody has stopped her
    class AVielle* Nest(const FVector& Floor,float Yaw);
    void Loose();
    // Nobody is there to see most of what the computer's crews do to each other. It counts, but it may not empty the building before a person has met them.
    int32 Fallen=0;                                     // computer couriers lost for good in this run
    bool Raw=false;                                     // for tests: as if everything were watched
    bool Attended(const FVector& Place) const;          // is a person near enough to notice?
    int32 MayLose() const;                              // how many of them may be gone by now
    bool MayFall() const;                               // can one more of them go down out of sight?
    ASentry* Post(const FVector& Floor,float Yaw,int32 Grade,int32 Mind,bool Hollow);
};

UCLASS()
class ADistrict : public AActor
{
    GENERATED_BODY()
public:
    ADistrict();
    void BeginPlay() override;
    TMap<FString,UInstancedStaticMeshComponent*> Batches;
    void BuildCity();
    void StreamDressing();
    void DressStreet();
    TSharedPtr<FStreamableHandle> StreetLoad;
    void Tick(float Delta) override;
    void PrimeVfx(); void Emit(FVector A,FVector B,int Effect,int Surface);
    struct FStreak {FVector From,Way;float Long,Speed,Age;uint8 Kind;float Stay;};
    TArray<FStreak> Streaks;                             // rounds one can see fly
    void Streak(FVector From,FVector To,float Speed,int Kind,float Stay=0);      // Stay: not a round that flies but light that stands for so many seconds
    void Cut(FVector At);                                // one of them ends here
    TArray<FCinderParticle> Cinders;
    void Scar(FVector At,FVector Normal,int Surface);    // what a round leaves in a wall
    int32 ScarSlot[3]={};
    UInstancedStaticMeshComponent* Shards[23]={};
    // Dust in the air of a room. One sees it only where the lamp of whoever looks catches it: where that lamp is, where it points, how bright it is.
    FVector DustLamp=FVector::ZeroVector,DustWay=FVector::ForwardVector;float DustLight=0;
    void Dust(FVector Lamp,FVector Way,float Light);
    TArray<FSignalFlight> Flights;
    UPROPERTY() TObjectPtr<class UPointLightComponent> LightPool[6];
    float LightLife[6]={};
    int LightSlot=0; TSharedPtr<struct FDistrictWind> Gale;
    void LightAt(FVector Where,FLinearColor Color,float Strength,float Radius,float Life);
    UFUNCTION(NetMulticast,Reliable) void GreenSignal(FVector At,bool Royal);
};

// Something to look through: a cabinet, a desk, a crate, the bag of somebody who fell. Or one of the nine in a jar. See Haul.h and Haul.cpp.
UCLASS()
class ABoxCache : public AActor
{
    GENERATED_BODY()
public:
    ABoxCache();
    void BeginPlay() override;
    UPROPERTY(Replicated) int32 Tier=0;                  // 1 to 4 how good the place is, 5 the archive, 6 to 14 one of the nine
    UPROPERTY(Replicated) uint8 Kind=0;                  // Haul::EKind
    UPROPERTY(ReplicatedUsing=OnRep_State) TArray<uint8> Open;   // found, and still in there
    UPROPERTY(ReplicatedUsing=OnRep_State) uint8 Left=0;         // how many nobody has seen yet. What they are only the server knows
    UPROPERTY(ReplicatedUsing=OnRep_State) uint8 Rounds=0;       // ammunition
    UPROPERTY(ReplicatedUsing=OnRep_State) TArray<uint8> Meds;   // dressings, needles and cells, Physic.h
    UPROPERTY(ReplicatedUsing=OnRep_State) bool Bare=false;      // nothing left
    UPROPERTY(Replicated) FString Whose;                         // a bag: who carried it
    UPROPERTY(ReplicatedUsing=OnRep_State) TArray<FString> Medals;  // the badge of whoever fell, and those they had picked up
    TArray<uint8> Hidden;
    bool Touched=false;                                  // somebody has opened it
    int32 Zone=-1;                                       // the gate it lies nearest to, once somebody has asked
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Lamp;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Coins;     // the badges lie beside it
    UPROPERTY(Replicated) uint8 Cut=0;                   // a bag: the dye of the coat, six times the crew, and forty-two times the size of the pack
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Hide;          // its canvas, with the lamp in it
    bool Lays(USceneComponent* On);                      // puts the pack there. False: the clothes have not been brought in yet
    bool Person() const {return Tier>=6;}
    bool Own() const;                                    // it brought its own model and stands on the floor. Everything else is a tag on furniture
    FVector Hand() const;                                // where the hand goes in
    FVector Spot() const;                                // where one stands to do it
    FString Label() const;
    void Stock(FRandomStream& Dice);
    void Changed();
    UFUNCTION() void OnRep_State();
    void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
};

UCLASS()
class ASentry : public AActor
{
    GENERATED_BODY()
public:
    ASentry();
    void BeginPlay() override;
    void Tick(float D) override;
    virtual void Strike(ARunner* Source,float HowMuch);
    virtual void Listen(FVector At,float Radius);
    UPROPERTY(Replicated) int32 Grade=0;
    UPROPERTY(Replicated) int32 Mind=0;
    UPROPERTY(ReplicatedUsing=OnRep_Crest) FString Crest;       // the badge of somebody who fell, and now this one wears it. Founder.cpp
    UFUNCTION() void OnRep_Crest();Badge::FBadge Emblem;
    void Sheds();
    // Enamel.cpp: it hangs from the pipe across the chest, on a loop of wire, and swings.
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Pin;
    void PinTick(float D);void PinPlace();
    int64 Minted=-2;float Dangle=0,DangleRate=0;FVector PipeWas=FVector::ZeroVector,PipeRate=FVector::ZeroVector;
    UPROPERTY(Replicated) bool Hollow=false;                    // sent later: nobody left in there to save, so no flare and no jar
    bool Dummy=false;FVector Lane[2]={FVector::ZeroVector,FVector::ZeroVector};int32 Leg=1;      // on the range: it hurts nobody, stands on its mark or walks between two
    void Parade(float D);
    FVector Beat=FVector::ZeroVector;                           // the place a hollow one walks to and then guards
    bool Stage=true;                                            // a person is near. Without one it does not care about computer couriers
    UPROPERTY() TObjectPtr<USkeletalMeshComponent> HostBody;
    UPROPERTY() TArray<TObjectPtr<UAnimSequence>> Strides;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Cannon;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Coals[2];
    bool Robed=false;                                           // wears a body from the Forge
    FVector LastFoot=FVector::ZeroVector;
    float RecoilTime=0,StepPhase=0,Pace=0,DeathAge=0,FootClock=0;
    int32 StrideId=-1,StepCount=0;
    void BodyTick(float Delta);
    void Disconnect(ARunner* Courier);
    // Flinch.cpp: what a hit does to it.
    virtual void Jar(const FVector& At,const FVector& Way,float Force);
    virtual void Topple(float Weight);                          // something heavy flew into it, in kilos times metres per second
    FVector Blown=FVector::ZeroVector;                          // where the last round pushed it, and how hard
    float FallTurn=0,FallYaw=0,Reels=0,LimpRead=0;                                 // Reels: seconds until it has its feet under it again. Server only
    float Whole() const {return Grade==6?190.f:Grade==5?230.f:Grade==3?1080.f:Grade==2?610.f:Grade==1?165.f:78.f;}
    bool Lame() const {return Grade<2&&Hull>0&&Hull<.36f*Whole();}
    // Grades 0 and 1 are borrowed people. 2 and 3 are walking bells, and their legs, bell and lamp are what a bullet can strike.
    UPROPERTY() TObjectPtr<UCarillonRig> Rig;
    // 4 is the Vielle, 5 the Kettle that rolls, 6 the Diapason that shoots from afar. Each has a file of its own.
    float Height() const {return Grade>=2?1.f:Grade==1?1.12f:1.04f;}
    float Girth() const {return Grade==6?44.f:Grade==5?50.f:Grade==4?40.f:Grade==3?104.f:Grade==2?80.f:35.f*Height();}
    float Stand() const {return Grade==6?76.f:Grade==5?54.f:Grade==4?92.f:Grade==3?165.f:Grade==2?122.f:92.f*Height();}
    virtual bool Hard() const {return Rig!=nullptr;}             // sparks, not cloth
    virtual bool Dormant() const {return false;}
    virtual float Gloom() const {return Hull<=0||Jam>0?0.f:Grade==3?2600.f:Grade==2?1700.f:620.f;}      // how far around it lamps go weak
    virtual void Touch(const FHitResult& Hit,float Power) {}       // where a bullet went in, before the damage is counted
    virtual FVector Heart() const;                                      // where to aim at it
    virtual FVector Sight() const;                                      // where it looks from
    virtual bool Menaces(const ARunner* Who,FVector& Aside) const {return false;}   // something is coming that Who can still get out of the way of. Aside: where to and how far, or nothing if only a jump helps
    void Wreck(TArray<uint8> Parts);                            // what is left of it can be taken apart
    ARunner* LookOut(float Delta,float& Gap,ARunner*& Doubtful); // ten times a second: whom does it see, and is it sure
    FVector SweepPoint() const;                                 // where it is shouting at this moment
    virtual float Weak(const FHitResult& Hit,const FVector& Ray) const; // share of a bullet's damage that counts there
    void Bolt(int32 Points);
    void Waves(float Delta);
    UPROPERTY(Replicated) uint8 Mode=0;                         // what the charge will become: 0 shots or flame, 1 the ground toll
    float Wave=-1,TollWait=2,VolleyClock=0;
    FVector WaveAt=FVector::ZeroVector;
    TArray<TWeakObjectPtr<ARunner>> Rung;
    FVector Socket() const;
    void Ground();
    void Dress();
    UPROPERTY(Replicated) float Hull=80;
    UPROPERTY(Replicated) float Charge=0;
    UPROPERTY(Replicated) float Jam=0;
    UPROPERTY() TObjectPtr<class UPointLightComponent> Eye;
    float Wait=1, Heard=0, Phase=0, LookClock=0;
    TWeakObjectPtr<class ARunner> Eyed;                     // whom it saw at the last look around
    FVector Home=FVector::ZeroVector,NoisePoint=FVector::ZeroVector,Drift=FVector::ZeroVector;
    UPROPERTY(Replicated) FVector TargetPoint=FVector::ZeroVector;
    UPROPERTY(Replicated) float Plume=0;
    UPROPERTY(Replicated) bool Chasing=false;
    // It does not know at once what it sees. It stops, it looks, and only when it is sure it screams. Until then one can still step back behind the corner.
    UPROPERTY(Replicated) uint8 Sure=0;                         // the same for everybody else's screen, 0 to 200
    float Hunch=0;bool Wondered=false;
    FVector Glimpse=FVector::ZeroVector;
    float Takes(const ARunner* Who,float Gap) const;            // seconds until it is sure
    float Drowsy() const;
    float SearchDelay=0,VoiceClock=0,GlowTime=0,FireTick=0,FlightBeat=0;
    bool Rage=false,Warned=false;
    UPROPERTY(Replicated) int32 Volley=0;

    void CastJet(float Delta);
    virtual void Pursue(float Delta);
    // Finding its way. Calm it wanders around its post, then it follows a noise, looks around there, and goes home again.
    FTrail Trail;FRandomStream Dice;
    FVector Mark=FVector::ZeroVector;
    float Seek=0,Pause=0;int32 Looks=0;bool HasMark=false,Knows=false;
    FVector Feet() const {return GetActorLocation()-FVector(0,0,Stand()+2);}
    void Move(float Delta,ARunner* Victim,float Gap,const ARunner* Doubtful=nullptr);
    UFUNCTION(NetMulticast,Unreliable) void Spark(FVector From,FVector End,int32 Type);
    void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
};

UCLASS()
class UTransitMesh : public USkeletalMeshComponent
{
    GENERATED_BODY()
public:
    void FinalizeBoneTransform() override;
    void BeginTransition(float Seconds);
    TArray<FTransform> PreviousPose;
    double Posed=-1;                                           // when it was last drawn in this shape
    double Started=-1.0;
    float BlendSeconds=.18f;
    float KneeBlend=0;
    float ReloadStride=0;
    TArray<int32> LegMap;
    float FloorBias[2]={0,0};
    TArray<int32> Targets;
    TArray<FQuat> Rest;
    TArray<FTransform> LocalFrame;
    void ApplyMovement(ARunner* Runner,TArray<FTransform>& Pose,const FReferenceSkeleton& Skeleton,float Delta);
    void Settle(TArray<FTransform>& Pose,const FReferenceSkeleton& Skeleton);
    // Carry.cpp: the reference pose, the recorded rifle stance, and the arms and head laid over whatever the legs do.
    TArray<FTransform> Bind;
    TArray<int32> Digits;                                      // fifteen finger joints of the right hand, then of the left
    TArray<FQuat> Stance,StanceBody;
    TArray<uint8> Upper;
    void Study(const FReferenceSkeleton& Skeleton);
    bool LearnStance(UAnimSequence* Aim,const FReferenceSkeleton& Skeleton);
    void HoldGun(ARunner* Runner,TArray<FTransform>& Pose,const FReferenceSkeleton& Skeleton);
    void HostPose(ASentry* Host,TArray<FTransform>& Pose,const FReferenceSkeleton& Skeleton,float Delta);
    float Lift=0,Arms=0,Slump=0;
    FFlinch Flinch;                                            // what the last hits still do to this body
    void Struck(const FVector& At,const FVector& Way,const FVector& Feet,double Tall,float Force);
    float CrouchWeight=0, SprintWeight=0, GroundWeight=0;
};

UCLASS()
class ARunner : public ACharacter
{
    GENERATED_BODY()
public:
    ARunner(const FObjectInitializer& ObjectInitializer);
    void BeginPlay() override;
    void CalcCamera(float Dt,FMinimalViewInfo& View) override;
    void Tick(float D) override;
    void EndPlay(const EEndPlayReason::Type Reason) override;
    void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
    void Appearance();
    void BuildGuns();
    void PlaceParts(bool Near);
    void PoseArms(const FVector& Eye,const FQuat& View);
    FVector Seen(FVector P) const;
    FVector MuzzleAt() const;
    void PlayVoice(const TArray<uint8>& Buffer);
    // What a hit took, and if it took nothing, why not. Fractions of a point are kept for the next one.
    struct FDealt{int32 PlateWas=0,Plate=0,HealthWas=0,Health=0;float Met=0,Felt=0;const TCHAR* Why=nullptr;};float Owed=0,Worn=0;      // Met: what the plate took off itself, Felt: what came through to the body
    UPROPERTY(Replicated) uint8 Coat=0;                         // which plate, see Arsenal::Plate
    bool HitSkull=false;float PlateBlink=0,PlateBroke=0;         // for the screen: the last hit was a head, my own plate was hit, my own plate went
    FDealt TakeHit(float Points,AActor* From,bool Bare=false);     // Bare: no plate helps, as with a fall
    TWeakObjectPtr<AActor> HurtBy;                      // whoever hit last. Only the server knows
    void Finish(bool Success);
    UFUNCTION(NetMulticast,Reliable) void RelayCue(int32 Event,FVector Point);
    UFUNCTION(Server,Reliable) void Assist(bool HeldDown);
    UPROPERTY(Replicated) float Fading=0;
    UPROPERTY(Replicated) float Recovery=0;
    UPROPERTY(Replicated) uint8 Rescue=0;                // how somebody is being got up, or does it: 1 by hand, 2 with a spike, 3 alone
    UPROPERTY(Replicated) int32 Buffer=0;
    UPROPERTY(Replicated) bool Spent=false;
    TWeakObjectPtr<ARunner> Helping;
    TWeakObjectPtr<ARunner> Helper;
    ARunner* CanReach() const;
    bool RescueTick(float Dt);
    void BeaconTick(float Dt);
    UPROPERTY() TObjectPtr<class UEmber> Beacon;        // the red flare of somebody who went down
    FVector Launch; float LaunchRise=2930;
    float BeaconTime=0,Invulnerable=0,Fracture=0,Channel=0;
    float RecentShot=0;
    void Shatter(FVector Point,float Size);
    void BreakLink();
    void SendNoise(float Radius,bool Steps=false);
    // Strain.cpp: breath, weight, falls, and who hears the feet.
    UPROPERTY(Replicated) bool Winded=false;            // nothing left: no running and no slide until a third of it is back
    UPROPERTY(Replicated) bool Stowed=false;            // the gun hangs on the back
    UPROPERTY(Replicated) float Stagger=0;              // seconds of heavy legs after a long way down
    UPROPERTY(Replicated) float RollSpan=.83f;          // how long this roll takes. Without breath it is a slow one
    float Breather=0,Peak=0,FeetWas=0,FallOwes=0,FallHurt=0,StowBlend=0;bool Airborne=false,Eased=false,StowWas=false,WindWas=false;
    float Load() const;                                 // kilos in the pack
    float Burden() const;                               // 0: nobody feels it, 1: all one can drag
    float Nimble() const;                               // what plate, pack and a hard landing leave of the speed
    bool Spry(uint8 Deed) const;                        // is there breath enough for it?
    void Spend(uint8 Deed);
    uint8 Doing() const;                                // Strain::EDeed
    void BreathTick(float D);
    void FallTick(float D);
    void Tread();
    void Stow(bool Away);
    void OnJumped_Implementation() override;
    void ActivateLift();
    void StartFire();
    void DoInteract();
    int32 LiftHere() const;                          // in the circle of which way out, see DW::Exit. 0 for none
    bool HasKey() const;
    void Depart();                                      // the lift goes, with everybody of the crew who stands in it
    // Lifts.cpp: the ride out. The way (1 to 6) in the lower three bits, the place in the cage above them. 0: nobody rides.
    UPROPERTY(Replicated) uint8 Rides=0;
    float RideAge=0;                                    // seconds since they stepped in, on every machine by itself
    uint64 RideFrame=0;                                 // they step in together: the clock of all of them begins with the next picture
    FVector RideFrom=FVector::ZeroVector;
    FRotator RideTurn=FRotator::ZeroRotator;            // how far the eyes are turned towards the opening, unless the mouse says something else
    void Boards(int32 Way,int32 Seat);
    void RideTick(float D);
    bool Bound() const;                                 // stands in the line or rides out: no deed, no shot, no harm
    bool Person() const;                                // somebody at a keyboard, not the computer. Only the server can tell
    bool Somebody() const;                              // a person, or one whose line broke less than three minutes ago: the run and the machines go on as if they were here
    bool KeyHere() const;                               // the porters' key is on this hatch, in somebody's pocket of this crew
    bool Mine() const;                                  // the courier of whoever sits at this machine
    // Founder.cpp: the badge on the coat, and those of the fallen in the pocket.
    UPROPERTY(ReplicatedUsing=OnRep_Crest) FString Crest;       // Badge::FBadge. Empty: a plain disc of tin
    UPROPERTY(ReplicatedUsing=OnRep_Medals) TArray<FString> Medals;     // only whoever carries them hears of them
    Badge::FBadge Emblem;                                       // the same as Crest, read once
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Pins;  // Enamel.cpp: hood, shoulder, pack
    int64 Minted=-2;int32 PinMask=0;                            // which look is on them, and which of the three are in use
    int32 MedalsSeen=0,Wronged=0,Repute=0,Loaned=0;bool Tin=false,Rode=false;  // Tin: they had a badge, and somebody has it. Rode: they got out. Loaned: badges their founder gave out in this session
    Badge::FBadge Papers;                                       // the Post they belong to and their number there, whether they have the badge on them or not. Only the server
    TArray<FString> Company,Abroad;TArray<uint8> CompanyTimes;  // who comes along with them, and what of theirs is still in there
    UFUNCTION() void OnRep_Crest();
    UFUNCTION() void OnRep_Medals();
    void PinOn(const FString& Text);
    void Rummage(ABoxCache* Bag);
    void Musters();                                             // they have a place in the run: their people and their strays go in too
    ARelayMode::FMarks Homeward(bool Won);
    void PinTick();
    void PinPlace();                                            // after the body has found its pose
    void PinShow(bool On);
    int32 Likes(int32 Who) const;                               // how the people of that crew think of this one, -3 to 3
    UFUNCTION(Server,Reliable) void Introduce(const FString& Text,bool Missing,const TArray<FString>& Come,const TArray<uint8>& Times,const TArray<FString>& Lost,int32 Standing_);
    UPROPERTY(Replicated) uint8 Alias=0;                // the call sign of a computer courier, 0 for a person
    // Lineup.h: before a run the crew stands side by side and waits for each other.
    UPROPERTY(Replicated) bool SaidReady=false;
    int32 LinePlace=0;                                  // its number in the line. Only the server needs it
    float Standing=0,Landed=0;                          // seconds in the line, and then seconds since the crew set off
    UPROPERTY() TObjectPtr<class USpotLightComponent> Portrait;
    bool Waits() const;
    void FaceRotation(FRotator Way,float D) override;      // in the line a person looks into the picture, wherever the mouse points
    void StepOut();                                     // home again before it began: nothing was risked, nothing is lost
    ABoxCache* Near() const;
    // Physic.cpp: what mends one, and getting up again. The server counts, everybody is told.
    UPROPERTY(Replicated) TArray<uint8> Satchel;        // how many of each kind
    UPROPERTY(Replicated) uint8 Tending=0;              // what the hands are busy with: a kind plus one, 0 nothing. Heal is the time it still takes
    UPROPERTY(Replicated) uint8 HpDue=0;                // health that is still on its way
    UPROPERTY(Replicated) uint8 PlateDue=0;             // and plate
    UPROPERTY(Replicated) uint8 Canned=0;               // what is left in the open can
    UPROPERTY(Replicated) uint8 Bands=0;                // how often black gauze was wound round this arm. Everybody can see it
    UPROPERTY(Replicated) uint8 Falls=0;                // how often this one went down in this run
    UPROPERTY(Replicated) uint8 FadeSpan=30;            // the seconds there were on the floor to begin with
    UPROPERTY(Replicated) bool Steady=false;            // somebody has stopped the bleeding
    float Due=0,DuePace=0,Filling=0,FillPace=0,Grain=0,Can=0,Sated=0,Crumb=0;      // the server's own count, with fractions
    float TendAge=0;uint8 TendWas=0;                    // everywhere: how long the hands have been at it
    uint32 MistId=0,HumId=0,WhineId=0;                  // what goes on for as long as it goes on
    int32 Has(int32 Kind) const;
    int32 Medicine() const;                             // all of it together
    int32 Remedy() const;                               // the best thing for what is missing, or -1
    bool Stows(int32 Kind);                             // into the satchel, if there is room for one more
    bool Uses(const ABoxCache* C) const;                // it holds something the satchel has room for
    void Unpacked();                                    // a fresh satchel, and no wounds
    bool Tend(int32 Kind);
    void Tended(int32 Kind);
    void StopTending();
    void Mends(float Points);
    void Jolted();
    void Tally();
    void PhysicTick(float D);
    void PhysicLook(float D);
    float TendPhase() const;
    ARunner* InFront() const;                           // whom the spray would reach
    bool CanRise() const;                               // by oneself, with a spike
    bool Hope() const;                                  // somebody can still come
    // Haul.cpp: looking for things, the pack, and what one leaves behind.
    UPROPERTY(Replicated) TArray<uint8> Things;         // what is in the pack, in the order it came. Cargo counts them
    UPROPERTY(Replicated) TObjectPtr<ABoxCache> Digging; // what the hands are in
    UPROPERTY(Replicated) float Dig=0;                  // 0 to 1: how long until the next thing turns up
    UPROPERTY(Replicated) uint8 DigAct=0;               // 0 getting it open, 1 looking, 2 taking
    float DigSpan=1;FVector DigFrom=FVector::ZeroVector;
    bool Room() const;
    bool Better(const ABoxCache* C) const;              // it holds something worth more than the poorest thing in the pack
    bool Fits(const ABoxCache* C) const;
    bool LiftFirst(const ABoxCache* C) const;           // in the circle of a lift: does the hand go to the call button or into the box?
    void StartDigging(ABoxCache* C);
    void StopDigging();
    void DigTick(float D);
    void DropBag();
    UFUNCTION(Client,Reliable) void Found(uint8 Thing,uint8 How); // 0 seen, 1 taken, 2 seen but no room, 3 put back

    UFUNCTION(Server,Reliable) void Enter(int32 Suit,int32 Pack,int32 Color,int32 Crew,int32 Task,bool HotDrop);
    UFUNCTION(Server,Reliable) void Act(int32 What);
    // The finger, on the computer of whoever shoots. It sends along where the eye is, which moment the picture shows, and a number.
    void Trigger(const FRotator& Facing,bool Shoulder,bool OnLeft);
    UFUNCTION(Server,Reliable) void Fired(FRotator Facing,FVector From,double Seen,int32 Id,uint8 Side);
    EVerdict Judge(const FRotator& Facing,double Now) const;      // may this shot leave the gun?
    int32 ShotId=0,ShotNow=0,ShotRound=0;FVector ShotOff=FVector::ZeroVector;double ShotLag=-1;      // the shot the server is busy with: its number, how far the shooter's eye is from where the server has it, how old their picture is
    UFUNCTION(Server,Reliable) void MovementFlags(bool Fast,bool Sights);
    UFUNCTION(NetMulticast,Unreliable) void Shot(FVector Target,int32 Index,int32 Sample,int32 Surface,bool Indoor,uint8 Closed);
    // Prism.cpp: the gun that speaks when the finger lets go.
    bool Prism() const {return Kit==Arsenal::KitOf(Arsenal::Lamp);}
    UPROPERTY(Replicated) bool Shuts=false;             // the server's word for the others: the finger is on it
    bool Squeezed=false;                                // the finger itself, and whatever stands in for it on other computers
    float FocusHeld=0,Focus=0,Iris=0;                   // seconds on the trigger; 0 a cone, 1 one line; and what one sees of it
    uint32 LensId=0;                                    // the tone of the glass while it fills
    uint32 CoilId=0;float Spun=0;                        // Dynamo.cpp: the current in a copper gun, and how far it has climbed
    void HumTick(float D);
    float Boil=0,Shriek=0,Puff=0;bool SpunHeavy=false;   // Dynamo.cpp: how full the boiler of the HARROW is, 0 to 1, and how long it still stands there and screams
    void Boiled(),BoilTick(float D);
    UFUNCTION(Server,Reliable) void Squeeze(bool On);
    void Press(bool On);
    void FocusTick(float D);
    bool MayFocus() const;
    float Believed(float Claimed,int32 Id) const;
    // A pull always originates on the authoritative pawn.
    UFUNCTION(Server,Reliable) void Reel(bool Hook);
    UPROPERTY(Replicated) FVector ReelOrigin=FVector::ZeroVector;
    UPROPERTY(Replicated) FVector ReelGoal=FVector::ZeroVector;
    UPROPERTY(Replicated) float ReelSpan=0;
    UPROPERTY(Replicated) float ReelHop=0;
    FVector Nudge=FVector::ZeroVector;                         // how far the ride was pushed aside by things it only brushed against
    UPROPERTY(Replicated) float ReelTime=0;
    UPROPERTY(Replicated) float ReelCooldown=0;
    UPROPERTY(Replicated) bool CableOut=false;
    // Chain.cpp: the live chain on the left forearm.
    UPROPERTY(Replicated) uint8 ChainKind=0;            // Claw::EKind: what it is out for, 0 while it is in
    UPROPERTY(Replicated) uint8 ChainCount=0;           // one more with every throw
    UPROPERTY(Replicated) bool ChainHolds=false;        // the claw has bitten
    UPROPERTY(Replicated) FVector ChainEnd=FVector::ZeroVector;
    UPROPERTY(Replicated) TObjectPtr<AActor> ChainPrey;
    UPROPERTY(Replicated) bool Towed=false;             // a friend's chain pulls this one along the floor
    UPROPERTY(Replicated) float Jolt=0;                 // the current is still in the legs: no sprinting
    float ChainAge=0,ChainWay=0;                        // server only, like the next two
    FVector ChainPlace=FVector::ZeroVector,ChainFrom=FVector::ZeroVector;
    TSharedPtr<struct FChainRig> Chain;                 // what it looks like
    TSharedPtr<struct FNurse> Nurse;                    // what both hands do while they mend, and the bandages that stay
    uint64 ChainFrame=0;
    uint8 FindHold(FVector& End,AActor*& Prey,FVector& Place,bool Walls=true,int32* Thing=nullptr) const;
    class ALoose* Carries() const;                      // what hangs on the chain in front of this one
    void Hurl();                                        // and away with it
    void Snatch(ABoxCache* From);                       // the lid is torn off, one thing comes back with the claw
    void Pouch(ABoxCache* From);                        // rounds and medicine go in by themselves
    int32 Parcel=-1,HookThing=-1;float ParcelIn=0;      // server: what is on its way here. Its owner: which kind of thing the chain would take
    void Throw();
    void Bite();
    void LetGo();
    void ChainTick(float Delta);
    void Drag(float Delta);
    void Untow();
    FVector ChainSpot(const FVector& From) const;
    bool Roped() const {return ReelTime>0||ChainKind!=0;}
    bool Clings() const;                                // hangs on the wall or under the ceiling, one hand on the chain, the other one on the gun
    bool Dangles() const;                               // nothing under the feet
    void SpringOff();                                   // and away from there
    bool Grips=false;float Cling=0,HangClock=0;         // keeps the button down. The server and the one who hangs know it
    UPROPERTY(Replicated) int32 Stations=0;
    UPROPERTY(Replicated) int32 Carried=0;
    ASentry* Disconnectable() const;
    UPROPERTY(Replicated) int32 Kit=0;
    UPROPERTY(Replicated) int32 Calibre=0;
    float CheckLine=0,JumpQueue=0,ReelBlend=0;
    bool HookReady=false,ArmOut=false;
    uint8 HookKind=0;                                   // what it would bite now, for the mark on the screen
    FVector Fling=FVector::ZeroVector;                  // how fast the chain pulls just now
    FVector HookSpot=FVector::ZeroVector,ArmAim=FVector::ZeroVector;
    bool WireFree(const FVector& End,uint8 Kind,double Hop=0) const;
    bool WireWay(const FVector& End,uint8 Kind,double Hop,FVector& Last) const;     // how far the body gets on the way there
    bool Toward(const FVector& Far,FVector& Out,float& Hop) const;                      // how far the chain can pull its owner there
    bool PickPoint(bool Hook,FVector& Out,FVector* Lip=nullptr) const;
    void ReelTick(float Delta);
    int32 PostHere() const;
    int32 Chamber() const {return GunId();}                                // every gun keeps its own rounds
    bool OutOfRounds() const;                                              // not a round left, in no gun they carry
    int32 Tune() const {return Kit==1?(Calibre&3):Kit==2?((Calibre>>2)&3):0;}
    int GunId() const {return Kit?4+Kit:Timmy()?3:Tool==3?4:Tool;}
    float LoadSpan() const;
    float LoadPhase() const;
    float CoilSeat() const;
    int32 MagSize() const;
    float Barrel() const;
    int32 LastSample=-1;
    UFUNCTION(Client,Reliable) void Message(const FString& Text,int32 Cue);
    UFUNCTION(Client,Unreliable) void Struck(FVector From,uint8 Weight);  // so that the screen can point at whoever did it
    TArray<FBlow> Blows;
    UFUNCTION(Client,Reliable) void Debrief(bool Survived,int32 Worth,int32 Count,int32 Frags,bool Job,int32 Signals,int32 People,const TArray<uint8>& Brought,int32 Sewn,int32 Number,int32 Deeds);
    UFUNCTION(Server,Reliable) void Books(int32 Number,const FString& Word);     // the number this raid has in the courier's own book. It comes back with the result, and only once
    int32 Booked=0,Loosed=0;                             // server only: that number, and how many shots they fired since
    FString Pass;double LineLost=0;                      // server only: the word their player can say, and since when nobody holds the line
    static constexpr uint8 Lineless=255;                 // Alias of a courier whose player is gone for the moment
    UFUNCTION(Server,Unreliable) void Radio(const TArray<uint8>& Data);
    UFUNCTION(Client,Unreliable) void Receive(ARunner* Sender,const TArray<uint8>& Data);
    UFUNCTION() void OnRep_Active();
    UFUNCTION(Client,Reliable) void Arrive(FVector Start,float Yaw);
    UFUNCTION(Client,Reliable) void TurnedAway(bool Shut); // it never began: the doors were shut, or they walked out of the line-up. Everything goes back into the locker
    UPROPERTY(ReplicatedUsing=OnRep_Active) bool Active=false;
    UPROPERTY(Replicated) int32 CrewId=0;
    UPROPERTY(Replicated) int32 SuitColor=0;
    UPROPERTY(Replicated) int32 Tool=3;
    UPROPERTY(Replicated) int32 Hp=100;
    UPROPERTY(Replicated) int32 Maximum=100;
    UPROPERTY(Replicated) int32 Magazine=24;
    UPROPERTY(Replicated) int32 Reserve=120;
    UPROPERTY(Replicated) int32 Cargo=0;
    UPROPERTY(Replicated) int32 Value=0;
    UPROPERTY(Replicated) int32 Capacity=6;
    UPROPERTY(Replicated) int32 Kills=0;
    UPROPERTY(Replicated) int32 ContractId=0;
    UPROPERTY(Replicated) bool Boss=false;
    UPROPERTY(Replicated) bool Learned=false;                   // Story.cpp: what the letter asks for has been read, taken or played
    UPROPERTY(Replicated) float Reading=0;                      // how far one is with it, 0 to 1
    FVector ReadFrom=FVector::ZeroVector;
    bool TaleSpot(FVector& At) const;                           // where the letter sends one, if it sends one anywhere
    bool TaleHere() const;                                      // within reach of it, and not done yet
    void TaleTick(float D);
    UPROPERTY(Replicated) bool Archive=false;
    UPROPERTY(Replicated) bool LampOn=false;                    // the lamp on the strap. Whoever carries it sees, and is seen. Lamp.cpp
    UPROPERTY() TObjectPtr<class USpotLightComponent> Beam;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Glare;
    UPROPERTY() TObjectPtr<class USpotLightComponent> Bounce;   // the lit wall, which is a lamp itself
    TSharedPtr<struct FTorch> Torch;                            // what the beam finds, Lamp.cpp
    FRotator BeamTurn=FRotator::ZeroRotator;
    float BeamLife=0,Dread=0;                                   // Dread: something that eats current is close
    bool LampWas=false;
    void LampTick(float D);
    void Astray(float D);                                        // back from behind a wall or under a floor, Astray.cpp
    FVector Firm=FVector::ZeroVector,Midair=FVector::ZeroVector;float AstrayClock=0,Adrift=0;
    UPROPERTY(Replicated) bool FastRun=false;
    UPROPERTY(Replicated) bool Aiming=false;
    UPROPERTY(Replicated) float TimeLeft=360;
    UPROPERTY(Replicated) float Reload=0;
    UPROPERTY(Replicated) float Lift=0;
    bool Quiet=false;                                // what opens is a hatch, not a lift
    // The bell. Truce: crews with which this one keeps the peace, a bit each. Calls: crews that rang and wait for an answer.
    UPROPERTY(Replicated) uint8 Truce=0;
    UPROPERTY(Replicated) uint8 Calls=0;
    void Ring();float BellRest=0,BellTime=0;
    bool Yields=false;                               // whoever gives up leaves everything there, the pocket in the lining too
    UPROPERTY(Replicated) float Scan=0;
    UPROPERTY(Replicated) float Pulse=0;
    UPROPERTY(Replicated) float Stamina=100;
    UPROPERTY(Replicated) float Heal=0;
    void SuitLights();
    int32 OldLights=-1;
    void OutfitColors();
    // What is worn, in parts that follow the coat (GetMesh). Garb.cpp
    UPROPERTY() TArray<TObjectPtr<USkeletalMeshComponent>> Garb;
    void PutOn();
    void Reveal(bool On);
    float LandingClock=0, TakeoffClock=0, TurnLoad=0, Drape=0, LastBodyYaw=0, Backlag=0;
    bool WasAir=false, HasYaw=false;
    int32 CompassSlot=0;
    float HeadingAge=0;
    UPROPERTY() TObjectPtr<USceneComponent> Held;
    UPROPERTY() TObjectPtr<class UPointLightComponent> Flare;
    float Lean=0,RunBlend=0;
    FRotator PreviousEye;
    FVector2D Drift=FVector2D::ZeroVector;
    UPROPERTY() TObjectPtr<USceneComponent> ViewGear;
    UPROPERTY() TObjectPtr<UAudioComponent> VoiceOut;
    UPROPERTY() TObjectPtr<USoundWaveProcedural> VoiceWave;
    UPROPERTY() TArray<TObjectPtr<UAnimSequence>> Clips;
    int32 OldLook=-1,OldGun=-1,Playing=-1,Called=0;
    int32 HitKind=0; // 0 it landed, 1 somewhere that matters, 2 the last one
    float Kick=0,Muzzle=0,DamageGlow=0,FlashHit=0,Step=0,AimEase=0,WeaponReady=0,SignalBudget=0;
    // The gun in the hands. Index 0 is the one everybody sees, 1 the one in front of its owner's eyes.
    UPROPERTY() TArray<TObjectPtr<UStaticMesh>> Racks;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Spare[3];                    // the other gun, on the back: body, magazine, bolt
    int32 OldSpare=-1;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Shell[2];
    UPROPERTY() TObjectPtr<UStaticMeshComponent> MagPart[2];
    UPROPERTY() TObjectPtr<UStaticMeshComponent> KnobPart[2];
    UPROPERTY() TObjectPtr<UStaticMeshComponent> CoilPart[2];
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Gems[8];
    TSharedPtr<struct FWeight> Swings;                          // the gun in one's own hands as something heavy, Weight.cpp
    TSharedPtr<struct FGunWorks> Works;                         // the parts that move on a gun from the new workshop, Works.cpp
    UPROPERTY() TObjectPtr<UPoseableMeshComponent> Arms;
    UPROPERTY() TObjectPtr<UMaterialInterface> Glass;
    UPROPERTY(Replicated) float Skid=0;                         // how much of a slide is left. Above nothing: it slides
    // Flow.cpp: the slide, and everything one gets over.
    UPROPERTY(Replicated) float Glide=0;                        // how fast it slides just now
    UPROPERTY(Replicated) uint8 Climb=0;                        // Flow::EKind: over it or up onto it, while ReelTime runs
    UPROPERTY(Replicated) float ClimbRise=0;
    UPROPERTY(Replicated) float ClimbPace=0;
    UPROPERTY(Replicated) FVector Lip=FVector::ZeroVector;      // where the hand is
    float GlideAge=0,Incline=0,PushRest=0,ClimbLeaves=0;
    FVector GlideFrom=FVector::ZeroVector;
    void StartGlide();
    void EndGlide();
    void GlideTick(float Delta);
    void Leap();
    void ClimbOver();
    bool FindEdge(Flow::FEdge& Out) const;
    UPROPERTY(Replicated) float Tumble=0;
    UPROPERTY(Replicated) FVector DodgeAxis=FVector::ForwardVector;
    UFUNCTION(Server,Reliable) void Dodge(FVector Direction);
    float RollCooldown=0, LastTumble=0, TravelPhase=0, HipDip=0, WallClock=0;
    float SpeedBlend=0, RollBank=0;
    FVector ViewOrigin() const;
    void Kinetics(float Delta);
    void AnimateBody(float Delta);
    void FitLoadout();
    float RollPhase() const {return FMath::Clamp(1.f-Tumble/FMath::Max(.1f,RollSpan),0.f,1.f);}
    bool IsRolling() const {return Tumble>.001f;}
    UPROPERTY(Replicated) FVector SkidDir=FVector::ForwardVector;
    int32 FootCycle=0; FDWStride Feel;
    float SlideBlend=0, SlideReady=0, LastSkid=0;
    float CrouchBlend=0;
    float WrenHeat=0, Recess=0, Inspect=0, LandOffset=0, LastZ=0, RollImpulse=0, DrawPulse=0;
    int32 RunIndex=0;
    double NextWren=0,FreeAt[Arsenal::Count]={};         // from when on each gun may fire again, also the one on the back
   
    UPROPERTY(Replicated) bool Signature=true;
    UPROPERTY(Replicated) bool RelayDrive=false;
    UPROPERTY(Replicated) int32 ChargeHits=0;
    bool Timmy() const {return !Kit&&Tool==3&&Signature;}
    int AnimalStage() const {return FMath::Clamp(ChargeHits/8,0,3);}
    float FireGap() const;
    void SignalDrive();
    // The Cinder fires in threes. The server owns the second and third round.
    int32 BurstLeft=0;
    float BurstClock=0;
    bool BurstShoulder=false,BurstLefty=false;
    void Discharge(FRotator Facing,bool Shoulder,bool OnLeft);
    void BurstTick(float Delta);
    float Rise=0, SidePull=0, KickSpeed=0, StrafeLoad=0, LastLateral=0, StrafeSpeed=0, Brace=0;
    float Spread() const;
    FRotator HeldAim() const;
    void Counter(float& Across,float& Up);                       // the mouse against the climb of the gun
    void WeaveTick();
    void Grown();
    TSharedPtr<struct FFlight> Flight;                           // the rounds that are still in the air, Rounds.cpp
    UFUNCTION(NetMulticast,Unreliable) void Lands(AActor* Met,FVector At,FVector Way,uint8 Kind,uint8 Force); // a round met a body. 3 a shell, 4 cloth, 5 a person. Force in fortieths of a rifle round
    void Jar(const FVector& At,const FVector& Way,float Force);
    bool Checking=false;
    int32 Rounds[Arsenal::Count]={},Stock[Arsenal::Count]={};               // what is in the magazines and in the pockets of the guns that are not in hand
    // The two guns one went in with, as numbers of the bench (Smith.h). None: every gun there is, for the range and for the tests.
    UPROPERTY(Replicated) TArray<int32> Slung;
    UFUNCTION(Server,Reliable) void Sling(int32 One,int32 Two);
    static int32 SlotOf(int32 What);                                        // which gun an Act means, or -1
    bool Bears(int32 Slot) const;
    void Hold(int32 Slot);                                                  // server: this one into the hands
    void Leaves(TArray<uint8>& Out) const;                                  // what of them others find in the bag
    int32 Full(int32 Slot) const;                                           // what a magazine of it holds, with whatever the bench did
    // The range: what the last hits did, and to which of them.
    static constexpr int32 Exercise=7;struct FDrill{const void* On=nullptr;int32 Hits=0;float Dealt=0,Far=0;double First=0,Last=-99;bool Down=false;};FDrill Drill;
    bool Practises() const {return ContractId==Exercise;}
    void Practise(const URelayProfile& P,int32 Gun,int32 Color);
    void Counted(const ASentry* On,float HowMuch);
    const Smith::FTuned& Gear() const;                                      // the numbers of the gun in hand
    mutable TSharedPtr<Smith::FTuned> Tuned;mutable int32 TunedFor=-1;
    bool ThirdPerson=true,Left=false,Zoom=false;
    bool MetGoal() const;
};
UCLASS()
class ARelayPilot : public APlayerController
{
    GENERATED_BODY()
public:
    void BeginPlay() override;
    void EndPlay(const EEndPlayReason::Type Reason) override;
    // Comeback.cpp
    void PawnLeavingGame() override;
    UFUNCTION(Server,Reliable) void Knocks(int32 Number,const FString& Word);     // is my courier still in there?
    UFUNCTION(Client,Reliable) void Opens(int32 What);                            // 0 nobody knows them, 1 back in their boots, 2 it is over and the sum has come
    UFUNCTION(Client,Reliable) void Later(bool Alive,int32 Worth,int32 Count,int32 Frags,bool Job,int32 Signals,int32 People,const TArray<uint8>& Things,int32 Lining,int32 Number,int32 Deeds,int32 Contract);
    void Inside(const ARunner* R);
    bool Report(const Counter::FHome& H,int32 Count);                             // the end of a run in the book and on the page
    double Knocked=-1e9;
    // Founder.cpp
    UFUNCTION(Client,Reliable) void Badges(int32 Number,bool Alive,const TArray<FString>& Found,const TArray<FString>& Fell,const TArray<FString>& Beside,int32 Taker,int32 Wronged);
    UFUNCTION(Server,Reliable) void Hands(const FString& Text,int32 Whom);         // to another person in the same session. Whom 0: back to whoever lost it
    UFUNCTION(Client,Reliable) void Offered(const FString& Text);
    void Posts(int32 Item);                                                        // Pick, 400 to 499
    bool InputKey(const FInputKeyEventArgs& Args) override;
    void Types(const FString& What);                                               // letters that come from a keyboard, or a whole text that was pasted
    void Written(bool Keep);
    Badge::FBadge Draft;int32 Sheet=0,Typing=0;FString Writing,Slip;               // the badge on the drawing board, the sheet that lies on top, and what is being typed: 1 the name, 2 the motto, 3 a code, 4 one's own name, 5 a friend's. Slip: the last badge in letters
    TArray<FString> Trove,Mates,Told,Offers;TArray<int32> Awarded;                 // the last run: badges brought home, who walked out alongside, what there is to say about it, who got a badge since
    FString Medal;float MedalTime=0;                                               // the badge somebody has just picked up, for the screen
    void PostProcessInput(float D,bool Paused) override;
    void PlayerTick(float D) override;
    void Commit();
    void Page(int32 Next);
    void Pick(int32 Item);
    void Upgrade(int32 Which);
    void Errand(int32 Item);                                                // what somebody wants at the counter
    void Smithy(int32 Item);                                                // what the armoury page asks for
    void PushToTalk(bool On);
    void MixMusic(float D);
    void PlayLocal(const FString& Name,float Volume=1,float Pitch=1);
    void LoadTheme(int32 Index);
    void Audition(int32 Id);
    UPROPERTY() TObjectPtr<URelayProfile> Profile;
    UPROPERTY() TObjectPtr<UAudioComponent> Music;
    UPROPERTY() TObjectPtr<UAudioComponent> Rhythm;
    TSharedPtr<IVoiceCapture> Mic;
    TArray<uint8> PendingVoice;
    UPROPERTY() TObjectPtr<class UWrenTrack> CloseTrack;
    UPROPERTY() TObjectPtr<class UHearing> Hearing;            // our own bank, every sound with a place
    TSharedPtr<struct FSounds> Sounds;
    bool OldTake=false;
    void PreviewField(int32 Group);
    void AudioCheck(ARunner* R);
    float PreviewLength=0;
    int32 FieldGroup=0,Bench=1; FDWDesk Deck;
    FVector PingPoint=FVector::ZeroVector;
    float PingTime=0;
    FVector BellPoint=FVector::ZeroVector;float BellShow=0,HoldBell=0;bool Belled=false;      // where the last bell rang, how long the strip at the top still shows it, and the button that rings when it stays down
    int32 BenchGun=1;
    bool WasFiring=false;
    void Pace(float D,const ARunner* R);
    TArray<float> Frames;float Paced=0;
    int32 ListenSerial=0,SelectedVoice=3;
    bool Pad=false,Thumbs=false;                         // a gamepad in the hands, or fingers on glass
    int32 ItemFocus=0,NavIndex=0;
    float HoldF=0,LetGo=0;bool Wheel=false;int32 WheelPick=-1;FVector2D WheelAt=FVector2D::ZeroVector;     // F held: the satchel is open, and the hand picks
    float RollBuffer=0,HoldY=0,StowAsk=0,SlideBuffer=0,UseBuffer=0,PullBuffer=0;bool WasPull=false,Hurled=false;      // the trigger that hurled something fires nothing until it was let go of
    void CrownTest(ARunner* R,float Delta);
    bool Hunt=false;
    TWeakObjectPtr<ASentry> TestBoss;
    float MixDip=0,DemoVoice=0;
    bool HoldingAid=false;
    int32 DemoStep=0;
    float DemoElapsed=0;
    int32 Screen=1,Choice=0,Crew=0,FocusMenu=-1,LastTheme=-1;
    int32 Earned=0,Recovered=0,Fragged=0;
    TArray<int32> Shown;                                 // what the page on the screen lets one pick, in the order it was drawn
    double Pictures=-1;void Picture();                          // the moment the last picture was taken. Whoever shoots is judged by it
    void Mail(int32 Item);                                      // Pick, 300 and up: the letters
    int32 Letter=-1,Answered=0;                                 // the sheet that lies open, and the contract number of the letter the last run answered
    int32 Looked=7;TSharedPtr<struct FShowcase> Case;           // the armoury: the gun one looks at, and the gun itself
    int32 Booth=1,Playing=-1,Nudge=0;                    // the sound room: where one stands and what is on. Nudge: a gamepad pushes a slider
    double PlayedTo=0;
    TArray<FHaulNote> Feed;                              // what the hands found last, newest first
    int32 Sewn=-1;                                            // what the lining saved
    TArray<int32> Filled;                                     // the slips of the counter that were done in there
    double WentAt=-1e9;                                       // when they last asked to be let in. Until the server answers nobody asks twice
    TArray<uint8> Brought,Gone;int64 New=0;                   // the last run: what came home, and which of it nobody had seen before
    bool Success=false,Completed=false,Talk=false,ShowMap=false,ShowBag=false,WasFast=false,WasZoom=false,Muted=false;
    FString Notice,SaveNote;
    bool SaveTrouble=false;
    float NoticeTime=0,PendingViewSave=0,FireTimer=0,WaitInput=0,RadioLamp=0,Intensity=0;
};

UCLASS()
class ARelayHUD : public AHUD
{
    GENERATED_BODY()
public:
    void DrawHUD() override;
    UPROPERTY() TObjectPtr<UTexture2D> TitleArt;
    UPROPERTY() TObjectPtr<UFont> FontDW;
    float S=1,W=0,H=0;
    TSharedPtr<struct FFieldFace> Face;                  // what the screen in there remembers from one picture to the next. Field.cpp
    ARelayPilot* Pilot=nullptr;
    void Label(const FString& Text,float X,float Y,float Size,FLinearColor Color,bool Center=false);
    void Plate(float X,float Y,float Width,float Height,FLinearColor Color);
    void Stroke(float X,float Y,float U,float V,FLinearColor Color,float T=2);
    void Button(int32 Id,const FString& Text,float X,float Y,float Width,bool Hot=false);
    void Lobby();                                        // the listening room, and the frame around the sound desk
    void Pages();                                        // everything else between two runs. Front.cpp
    TSharedPtr<struct FFrontFace> FrontFace;
    void Field(ARunner* R);                              // Field.cpp
    void Scope(float Weight);
};
