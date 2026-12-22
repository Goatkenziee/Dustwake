#pragma once
#include "CoreMinimal.h"

namespace Reclaim {
inline const TCHAR* Identity(int ID){
    static const TCHAR* Names[]={TEXT("MARA"),TEXT("ILO"),TEXT("JUNE"),TEXT("LEV"),TEXT("ESME"),TEXT("KAI"),TEXT("RO"),TEXT("KIT"),TEXT("VENA")};
    return Names[FMath::Clamp(ID,0,8)];
}
inline const TCHAR* Memory(int ID){
    static const TCHAR* Echoes[]={TEXT("Did the train come back?"),TEXT("My son is still at Gate 4."),TEXT("We hid below the tracks."),TEXT("I can feel my hands."),TEXT("The city thinks with us."),TEXT("Tell Ro I remember."),TEXT("Kai left a light on."),TEXT("I used to drive this line."),TEXT("Open the floodgate.")};
    return Echoes[FMath::Clamp(ID,0,8)];
}
inline int Count(int Bits){int N=0;for(int j=0;j<9;j++)N+=(Bits>>j)&1;return N;}
inline FString Names(int Mask){
    FString Text;
    for(int i=0;i<9;i++)if((1<<i)&Mask){if(Text.Len())Text+=TEXT("   ");Text+=Identity(i);}
    return Text;
}
inline FString Mission(int Mask,int Home){
    if(Mask)return FString::Printf(TEXT("Extract with %d mind%s"),Count(Mask),Count(Mask)>1?TEXT("s"):TEXT(""));
    return Home==511?TEXT("Nine home    /    Network broken"):FString::Printf(TEXT("Free the Borrowed   %d / 9"),Count(Home));
}
}
