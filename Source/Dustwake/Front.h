#pragma once
#include "CoreMinimal.h"
// The pages between two runs, and the building that drifts by behind them. Front.cpp
namespace Front {
// Where the picture behind the pages is taken at this moment. Dark: 1 is black, the moment between two places.
// False: this map has no such places, then a painting hangs there.
bool Shot(double Time,FVector& At,FRotator& Turn,float& Lens,float& Dim);
// What a contract asks for, in the words of the place it is for.
FString Task(int32 Id);
// The other map, if this copy of the game has it. Empty: there is nowhere else to go.
FString Elsewhere();
// The game runs inside a web page: it has one map, one player, and no way out but the tab.
bool InPage();
}
// The six crews a run has room for. People can join any of them. Computer couriers go in under these names.
namespace Post {
struct FPost{const TCHAR* Name;const TCHAR* Motto;int32 Color;};
inline const FPost Made[]={
    {TEXT("NO CREW"),TEXT("You go in with nobody and owe nobody."),0xEDE6D6},
    {TEXT("LAMPLIGHTERS"),TEXT("We leave one on."),0xF0B04C},
    {TEXT("SALT ROAD"),TEXT("Walked it twice."),0x8FB7D9},
    {TEXT("NINTH BELL"),TEXT("It does not ring for us."),0xE0604A},
    {TEXT("TIN GULLS"),TEXT("First to the dump."),0xC9CF8A},
    {TEXT("OLD FERRY"),TEXT("Everybody pays once."),0x74C7A4},
    {TEXT("QUIET HANDS"),TEXT("You heard nothing."),0xB9A2D6}
};
inline const FPost& Of(int32 Crew){return Made[FMath::Clamp(Crew,0,6)];}
}
