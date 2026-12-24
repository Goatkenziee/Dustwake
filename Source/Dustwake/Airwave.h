#pragma once
#include "Site.h"
#include "Arsenal.h"
namespace Airwave {
    inline const FVector Towers[]={{-8390,-629,310},{-6050,720,310},{-3080,510,310}};
    inline FVector Tower(int i){return Site::Hospital?Site::Relays[i].At(110):Towers[i];}
    inline const TCHAR* Rank(int T){return T>=3?TEXT("A"):T==2?TEXT("3"):T==1?TEXT("2"):TEXT("1");}
    inline const TCHAR* Model(int K){return Arsenal::Name(4+K);}
    inline float Period(int K,int T){return K==1?.06667f-.00555f*T:.236f-.014f*T;}
    inline int Capacity(int K,int T){return (K==1?32:12)+2*T;}
    inline int Count(int S){return (S&1)+((S>>1)&1)+((S>>2)&1);}
}
