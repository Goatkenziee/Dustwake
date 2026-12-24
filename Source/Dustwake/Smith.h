#pragma once
#include "CoreMinimal.h"
#include "Arsenal.h"
// The gunsmith's bench. What it has learned about a gun stays learned, whatever becomes of the gun. The parts come out of the hospital: things one
// finds, carries home and fits, one in each of five places. They go down with the gun they sit on.
namespace Smith {
enum EPlace:uint8{Muzzle,Feed,Fore,Works,Butt,Places};
constexpr int32 Pieces=12,First=49;                       // as things to find they stand in Haul::Things from First on
struct FPiece{
    const TCHAR* Name;const TCHAR* Does;                  // what it is called, and what it is good for, in the voice of the bench
    uint8 Place;int32 Fits;                               // where it goes, and on which guns, one bit each
    float Climb,Side,Cone,Grow,Sway,Aim,Load,Rounds,Rate,Fast,Noise,First;      // what it does to the numbers. 1 leaves them alone
};
const FPiece& Piece(int32 i);
const TCHAR* PlaceName(int32 Place);
const TCHAR* Stage(int32 Level);                          // I to IV
// One gun the way it goes out of the door: which, how much the bench knows about it, and what is screwed onto it. Travels as one number.
struct FBuild{
    int32 Gun=0,Level=0;uint8 Part[Places]={};            // 0 nothing, else 1 + the number of the piece
    int32 Code() const;
    static FBuild Of(int32 Code);
};
// The numbers of a gun after the bench has had it.
struct FTuned{Arsenal::FGun Gun;Arsenal::FHandle Hand;float Rate=1,Noise=1,First=1.45f,Rounds=1;};
FTuned Tune(const FBuild& B);
inline bool Open(int32 Level,int32 Place){static constexpr int32 From[]={0,0,1,2,3};return Place>=0&&Place<Places&&Level>=From[Place];}
bool Takes(int32 Gun,int32 i);                            // does this piece go onto this gun at all?
bool Lent(int32 Gun);                                     // the two the bench lends to everybody, for ever
int32 Price(int32 Gun);                                   // scrip for building one
int32 Lesson(int32 Gun,int32 Level);                      // scrip for the step from this level to the next, 0 if there is none
const TCHAR* Tale(int32 Gun);                             // where it comes from
// What a gun can do, in figures one can check on the range. Of: where it stands among all guns, 0 the worst and 1 the best.
enum EBar:uint8{Stops,Reach,Flies,Holds,Loads,Kicks,Hip,Eye,Heard,Bars};
struct FRead{float Of[Bars]={},Figure[Bars]={};};
FRead Read(const FBuild& B);
const TCHAR* BarName(int32 i);
FString Figure(int32 i,float V);
}
