#pragma once
#include "Palette.h"

namespace Yard {
struct FShop {
    double X,Y,Length,Width,Height;
    int Colour,Style;
    const TCHAR* Label;
    bool HasFloor(FVector V)const {
        return FMath::Abs(V.X-X)<Length*.5 && FMath::Abs(V.Y-Y)<Width*.5;
    }
};
inline constexpr FShop Workshops[]={
    {-6900,-2530,2650,2380,732,DW::Rust,0,TEXT("01   /   CINDER")},
    {-6900,2730,2440,2710,908,0x2D6767,1,TEXT("02   /   SIGNAL")},
    {-3200,-5020,2780,2180,716,0x35655D,1,TEXT("DRY DOCK")},
    {-3000,7560,2390,1930,625,DW::Rust,0,TEXT("EXCHANGE")},
    {4160,-3260,2930,2070,931,DW::Rust,1,TEXT("FOUNDRY")},
    {4290,3520,3290,2360,716,0x355F60,1,TEXT("PUMP 04")},
    {8960,0,2190,3580,1075,DW::Rust,0,TEXT("THE CHOIR")},
    {5650,7950,2970,2420,789,DW::Rust,0,TEXT("RECEIVING")},
    {-7890,-7290,2550,2010,902,0x446767,0,TEXT("STACK 07")},
};
inline constexpr double Grates[]={-7660.,5330.};
inline constexpr double HalfDepth=140., HalfWidth=624.;
}
