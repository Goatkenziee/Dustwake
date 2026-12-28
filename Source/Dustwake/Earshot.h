#pragma once
#include "Hearing.h"
class ARunner;
class ASentry;
class AVielle;
class ARelayPilot;
// What everything in this game sounds like, made from our own bank. Each function answers whether it has played something.
// If it has not, because the bank is missing or somebody prefers the old recordings, the old mix takes over.
namespace Ear
{
UHearing* Of(const UObject* Any);
enum EFloor:uint8{Stone,Tile,Sand,Metal,Grate,Snow,Water,Glass,Boards};
EFloor Ground(const AActor* Who,const FVector& Feet);
// ---- couriers
bool Shot(ARunner* Who,int32 Index,const FVector& To,int32 Surface,float Closed=0);      // Closed: how far the shutter of the PRISM was
void Lands(ARunner* Who,const FVector& At,const FVector& Way,int32 Surface);   // a round met somebody: 3 a shell, 4 cloth
bool Step(ARunner* Who,int32 Beat,bool Quiet);
bool Land(ARunner* Who,float Speed);
enum EMove:uint8{Halt,Turn,Stoop,Leap,RollIn,RollOut,SlideIn,SlideOut,Breath,Lamp,Grab,SlideOn,Holster,Gasp,Thud};
bool Move(ARunner* Who,EMove What,float Force=1);
bool Load(ARunner* Who,int32 Stage);                        // 0 the catch, 1 magazine out, 2 magazine home, 3 the palm, 4 the knob
bool Draw(ARunner* Who);                                    // another gun
bool Dry(ARunner* Who);                                     // the trigger, and nothing
bool Relay(ARunner* Who,int32 Event,const FVector& At);     // 0 the plate breaks, 1 down, 2 on their feet again, 3 the bleeding has stopped, 4 up with a spike
bool Tend(ARunner* Who,int32 Gesture);                      // the satchel, Physic::EGesture
void Keep(ARunner* Who,int32 What,uint32& Id,bool On,float Pitch=1);   // what goes on for as long as it goes on: 0 the can, 1 the cell in the plate, 2 the coil of a spike
void Shutter(ARunner* Who,uint32& Id,bool On,float How);      // the glass of the PRISM fills
void Runs(ARunner* Who,uint32& Id,bool On,float Fast,bool Heavy=false);        // the bobbins of RUSH-9 while the finger stays on it
void Steam(ARunner* Who);                                  // the HARROW has boiled: five flaps, and then it screams
void Hiss(AActor* Who,const FVector& At,uint32& Id,bool On);// a red flare
// ---- the letters: a sheet that is unfolded, and the machine she writes on
bool Rings(ARunner* Who,const FVector& At);              // the bell on the wrist
bool Unfold(const UObject* Any,float Gain=1);
void Types(const UObject* Any,const FString& Text,int32 Was,int32 Now,float Gain=1);    // a text that appears letter by letter: so many stood there a frame ago, so many stand there now
bool Sings(ARunner* Who,bool On,const FVector& At);          // the organ in the chapel: everybody on the hill hears it
enum EChain:uint8{Throw,Bite,Shock,Clang,Loose,Slack,Home,Charged,Skip};
bool Chain(ARunner* Who,EChain What,const FVector& At);     // the live chain. Its loops, the links, the current and the winch, are in Tick
// ---- loose things. Of: Loose::EStuff
bool Crash(AActor* Who,int32 Of,const FVector& At,float Hard,float Kilos);     // it strikes something at so many cm/s
bool Breaks(AActor* Who,int32 Of,const FVector& At);
bool Blast(AActor* Who,const FVector& At,bool Big);
bool Torn(AActor* Who,const FVector& At,float Kilos);
bool Heaves(ARunner* Who,float Kilos);                       // it leaves the chain
void Moves(AActor* Who,int32 Of,const FVector& At,uint32& Id,float Fast,bool Gas);      // a drum on its side, a bottle with a hole in it
bool Flare(AActor* Who,const FVector& At,bool Sky,bool Distress,bool Boss);
bool Note(ARunner* Who,int32 Cue,float Later=0);                          // what the server tells one courier: the cues of ARunner::Message
bool Found(const UObject* Any,int32 Rank,int32 How);        // How: 0 seen, 1 taken, 2 no room, 3 put back. Rank below zero: cartridges, a dressing
// ---- what walks in there
bool Spark(ASentry* Who,int32 Type,const FVector& From,const FVector& To);
bool Tread(ASentry* Who,const FVector& At,int32 Beat,float Size);
bool Clank(ASentry* Who,const FVector& At,float Force,bool Down);
bool Struck(ASentry* Who,bool Dead);
enum EHunter:uint8{HStep,HGallop,HCreak,HSnap,HJam,HSpit,HBite,HScrape,HDeath};
bool Kettle(ASentry* Who,uint8 What,const FVector& At,float Force=1);        // AKettle::ETell, and 64: a tap on the hide
bool Diapason(ASentry* Who,uint8 What,const FVector& From,const FVector& To);   // ADiapason::ETell
bool Hunter(AVielle* Who,EHunter What,const FVector& At,float Force=1);      // what she does. Her tune, her strings and her wheel are in Tick
struct FNote{uint8 Key,Beats;};
TArrayView<const FNote> Tune();                             // what she plays: the key on her neck, and for how many beats of .4 seconds
// ---- the menu
enum EUi:uint8{Over,Press,Back,Deny,Money,Stamp,Good,Bad};
bool Ui(const UObject* Any,EUi What);
// ---- the sound room: everything that has a voice in this game, on a shelf. Gallery.cpp
struct FExhibit{const TCHAR* Name;const TCHAR* Says;uint8 Row;};
inline constexpr int32 Stands=500;                          // what a click on the first of them is called in the menus, the next ones follow
constexpr int32 Rows=5,Places=5;
TArrayView<const FExhibit> Shelf();
const TCHAR* Row(int32 i);                                  // the heading of a column, and the name of a place to stand in
const TCHAR* Place(int32 i);
void Stand(ARelayPilot* Me,int32 Where);                    // -1: back to where one really is
float Show(ARelayPilot* Me,int32 Which);                    // seconds it takes
// ---- once a frame: loops, voices, the building itself
void Tick(ARelayPilot* Me,float D);
}
