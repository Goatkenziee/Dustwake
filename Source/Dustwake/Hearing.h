#pragma once
#include "CoreMinimal.h"
#include "Components/SynthComponent.h"
#include "Takes.h"
#include "Site.h"
#include "Hearing.generated.h"

class ARelayPilot;
struct FHearing;
struct FEars;
// How one sound is played. Every value has an ordinary answer.
struct FTone
{
    enum EBus:uint8{World,Guns,Air,Own,Voice};              // what makes room for what: gunfire pushes the air back, nothing pushes the menu back
    float Gain=1,Reach=900,Pitch=1,Delay=0;                 // Reach: centimetres at which it is half as loud as beside the ear
    EBus Bus=World;
    bool Loop=false;
    float In=0,Long=0;                                      // seconds it takes to come up, and how long a loop goes on if nobody ends it
    float Wet=1;                                            // how much of it the room answers
    uint32 Key=0;float Gap=0;                               // rounds of one gun: they follow each other at exactly this distance, and each one cuts the last
    bool Lands=false;                                       // the delay says when its hardest moment is heard, not when it begins
    const AActor* Who=nullptr;bool Stays=false;             // what makes the sound: it is not in its own way. Stays: the sound moves along with it
    FTone()=default;
    FTone(float G,float R=900,float P=1,float D=0,EBus B=World):Gain(G),Reach(R),Pitch(P),Delay(D),Bus(B){}
    FTone& From(const AActor* A,bool Along=false){Who=A;Stays=Along;return *this;}
    FTone& Land(){Lands=true;return *this;}
    FTone& Round(float Up){Loop=true;In=Up;return *this;}
};
// Plays our own bank, Content/FieldTakes/Foundry.dwr. Every sound has a place: it comes from the left or from behind, goes through
// open doors and round corners, gets dull on the way and rings in the room the listener stands in.
UCLASS()
class UHearing final : public USynthComponent
{
    GENERATED_BODY()
public:
    UHearing(const FObjectInitializer& ObjectInitializer);
    bool OpenBank();
    bool Works() const;
    // The answer is the number of the sound, for loops and for things that move. Without a place it is in the listener's own hands.
    uint32 Play(int32 Take,const FVector* At,const FTone& Tone);
    uint32 Any(const Foundry::FSet& Set,const FVector* At,const FTone& Tone);      // one of them, never the same twice in a row
    void Move(uint32 Id,const FVector& At);
    void Set(uint32 Id,float Gain,float Pitch=1);
    void End(uint32 Id,float Out=.08f);
    bool Runs(uint32 Id) const;
    void Clear(float Out=.3f);
    // Once a frame, with the eyes of the listener.
    void Listen(ARelayPilot* Me,float D);
    void Stand(const FVector& Where,const FRotator& Head);  // where the ears are and which way they point
    void Pretend(const Site::FRoom* There);                 // the sound room: hear everything as if one stood there. Null: where one really is
    void Volume(float All,float Voices);                    // both from 0 to 1
    uint32 Asked() const;                                   // how many sounds there have been, and how many go on right now
    int32 Going() const;
    bool Shut=false;                                        // nobody is in there: what happens in the building is not heard, only the pages are
    float Dull=0;                                           // 0 clear, 1 as under water: close to death, or right after a blast
    float Seconds(int32 Take) const;
    float Energy(int32 Take) const;                         // what is in it: the mean of its squares, times its seconds
    const int16* Samples(int32 Take,int32& Frames) const;    // the take itself, left and right in turn
    float Peak() const;                                     // loudest sample since the last question, for the checks
    // What a sound goes through on its way. Seems: where it appears to come from.
    struct FWay{FVector Seems;double Path=0;float Cut=20000,Loud=1,Wet=.2f;};
    FWay Through(const FVector& To,const FVector& From,const AActor* Skip) const;
    const Site::FRoom* Room() const;                        // where the listener is, and whether there is a roof
    bool Roofed() const;
    FVector Ear() const;
    // For the checks: is told about every sound that starts, and how loud it arrives.
    using FSpy=void(*)(int32 Take,float Loud,float Pitch,bool Loop,const FVector* At,float Delay);static FSpy Spy;
    static void Offer(TArray<uint8>&& Raw);                 // a bank that is in memory already
    int32 Drain(TArray<uint8>& Out,float& All,float& Voices);   // for the browser page, whose mixer runs in another thread
    void Heard(float Loudest);
protected:
    virtual bool Init(int32& SampleRate) override;
    virtual ISoundGeneratorPtr CreateSoundGenerator(const FSoundGeneratorInitParams& Params) override;
private:
    TSharedPtr<FHearing,ESPMode::ThreadSafe> Stream;
    TSharedPtr<FEars> Ears;
};
