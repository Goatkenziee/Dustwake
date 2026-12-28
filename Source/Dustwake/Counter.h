#pragma once
#include "CoreMinimal.h"
class URelayProfile;
// The lost property office at the station, between two raids. It asks for what somebody out there needs, it sells what nobody came back for,
// and now and then it has your own gun lying there. What it has and what it asks for changes with every raid, not with the clock on the wall.
namespace Counter {
// ---- the slips: what it asks for
enum EAsk:uint8{Thing,Way,Machines,Silent,Jar};            // so many of one thing out of the locker, or something that has to be done in there
struct FSlip{EAsk Ask;int16 Id;uint8 Many;int16 Pays;int16 Gift;const TCHAR* Says;};      // a gift is a thing of Haul.h plus one, 0 is none
constexpr int32 Slips=36,Open=3;
const FSlip& Slip(int32 i);
FString Wants(const FSlip& S);                              // TWO RELAY COILS, or RIDE THE PATERNOSTER
// ---- the window: what it sells
enum EWare:uint8{Medicine,Key,Part,Gun};
struct FGood{EWare Ware;int32 Id,Price;};                   // a kind of Physic.h, a thing of Haul.h, or a gun
constexpr int32 Goods=6,Waits=3;                            // so many raids it keeps a gun that is yours
FGood Good(int32 Luck,int32 i);
const TCHAR* Name(const FGood& G);
const TCHAR* Line(const FGood& G);
int32 Fee(int32 Code);                                      // what one's own gun costs, with everything that is still on it
int32 Price(int32 Medicine);
// Nothing here says no without a reason.
enum EAnswer:uint8{Done,Gone,Poor,Full,Missing};
const TCHAR* Why(EAnswer A);
// What somebody did in there, as the server tells it: the way out in the lowest three bits, and 8 if they never fired.
constexpr int32 Quiet=8,Free=16;                            // and 16 if nothing was at stake, because the whole rack was open
bool Did(const FSlip& S,int32 Deeds,int32 Broken,int32 People);
// A raid is over: what the server says about it, and what the book made of it. Backend/book.js does the same sum for the online locker, and a test compares the two.
struct FHome{
    int32 Number=0,Contract=0;bool Alive=false,Job=false;   // which raid, which errand, and whether it was done
    int32 Worth=0,Broken=0,Signals=0,People=0,Sewn=-1,Deeds=0;
    TArray<uint8> Brought;
};
struct FPaid{bool Job=false;TArray<int32> Filled;TArray<uint8> Gone;int64 New=0;int32 Sewn=-1,Letter=0;};      // slips filled, guns that stayed in there, things nobody here had seen, a letter answered
}
