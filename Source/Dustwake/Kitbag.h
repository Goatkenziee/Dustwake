#pragma once
#include "CoreMinimal.h"
class UStaticMesh;
// Small sculpted pieces that travel in one file, Content/Wardrobe/Kitbag.dwm, and are put together when they are first asked for.
// Nobody has to import them. Written by Art/Milestone1/kitbag.py.
namespace Kitbag {
// Every level of a piece, or a mesh that has just the one: parts that are drawn by the hundred choose their level themselves.
UStaticMesh* Piece(const TCHAR* Name,int32 Level=-1);
}
