#pragma once
#include "CoreMinimal.h"
class ARunner;
// What mends a courier, and what gets one up again. Health, plate and breath run out separately, and each of them has its own remedy.
// All of it takes both hands for a moment, and most of what it gives comes little by little: nobody heals through a gunfight.
namespace Physic {
enum EKind:uint8{Strip,Dressing,Field,Stim,Spray,Cell,Spike,Kinds};
// Most: how many fit into the satchel. First: how many everybody starts with. Rank as in Haul. Takes: seconds with both hands, for the can until it is empty.
// Gives so many points over so many seconds, 0 is at once. Heard: centimetres.
struct FKind{const TCHAR* Name;const TCHAR* Line;const TCHAR* Does;uint8 Most,First,Rank;float Takes,Gives,Over,Heard,Kilos;};
inline const FKind& Of(int32 K){
    static const FKind T[Kinds]={
        {TEXT("Black strip"),TEXT("A coat lining, boiled twice and rolled."),TEXT("20 health in 4 seconds"),5,0,0,1.6f,20,4,420,.08f},
        {TEXT("Black dressing"),TEXT("Tar and moss under black gauze. It draws."),TEXT("35 health in 6 seconds"),4,2,0,2.1f,35,6,520,.15f},
        {TEXT("Field dressing"),TEXT("The big one. Both hands, and your teeth."),TEXT("50 health in 8 seconds"),3,0,1,2.8f,50,8,610,.30f},
        {TEXT("Red stim"),TEXT("Your heart pays for it tomorrow."),TEXT("40 health at once, and all your breath"),2,0,2,.9f,40,0,760,.10f},
        {TEXT("Healing spray"),TEXT("Cold mist from the burns ward."),TEXT("for you, or whoever stands in front of you"),2,0,2,7.5f,90,7.5f,980,.45f},
        {TEXT("Plate cell"),TEXT("Blue glass. Push it in and stay hidden."),TEXT("50 plate in 5 seconds. A hit ends it"),4,1,1,1.5f,50,5,690,.35f},
        {TEXT("Heart spike"),TEXT("Through the coat, left of the middle."),TEXT("gets a fallen courier up. Yourself only once"),2,1,2,1.6f,50,0,1400,.50f}};
    return T[FMath::Clamp(K,0,Kinds-1)];
}
inline constexpr uint8 Wheel[6]={Dressing,Field,Stim,Cell,Spray,Strip};      // clockwise from the top. The spike is not in it: it is for whoever lies on the floor
inline constexpr int32 Found=240;                                   // 240 to 246: how a kind is called where things are named by one byte
inline bool Is(int32 Id){return Id>=Found&&Id<Found+Kinds;}
// On the floor: the seconds there are the first time, the second time and every time after that.
inline float Bleeds(int32 Falls){static constexpr float S[]={30,20,12};return S[FMath::Clamp(Falls,0,2)];}
constexpr float Stops=1.6f,Steadied=20,ByHand=5,Alone=3.2f;         // hands on the wound stop the bleeding after so long and give so many seconds; up without a spike; up by oneself
constexpr int32 Weak=30,Awake=50;                                   // the health of somebody pulled up by hand, and with a spike
// What the hands do, as shares of the time it takes. The hands, the things in them and what one hears of it all read this one clock.
enum EGesture:uint8{Open,Tear,Turn,Pull,Cap,Jab,Ball,Push};
struct FWind{float From,To;int32 Turns;};                           // cloth goes round the arm
inline FWind Wind(int32 K){return K==Strip?FWind{.31f,.79f,2}:K==Dressing?FWind{.25f,.81f,3}:FWind{.195f,.79f,4};}
constexpr float Grab=.19f;                                          // seconds until the left hand has come from the gun into the satchel
inline float Torn(int32 K){return .345f/Of(K).Takes;}               // the paper comes off with the teeth
constexpr float Uncapped=.40f,Stuck=.667f;                          // the needle: its cap, and where it goes in
constexpr float Mist=.66f;                                          // the can has to be shaken first
void Beats(int32 K,float From,float To,TFunctionRef<void(EGesture)> Do);
// What lies in a piece of furniture. A cabinet in a ward holds better things than a carton, and the warehouse has the glass.
uint8 Draw(FRandomStream& Dice,int32 Furniture,int32 Tier);
}
