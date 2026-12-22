#pragma once
#include "CoreMinimal.h"
class ARelayPilot;
class ARelayHUD;
struct FDWDesk {
    uint8 Track[9]={1,1,0,1,1,0,0,0,0};
    uint8 Stars[54]={},Fav[54]={},Rank=0,Look=0,Pack=0;
    int Row=0,Index=1,Pin=-1,Sounding=-1,Mode=0,Style=0,Carry=0;
    float RoomClock=0,Spin=0,Focus=0,Zoom=0;
    bool Dirty=false;
    FString File;
    void Load(const FString& Slot,bool Testing);
    bool Save();
    void Play(ARelayPilot* P,int Take);
    void Click(ARelayPilot* P,int Id);
    void Test(ARelayPilot* P);
    static void Paint(ARelayHUD* Hud);
};


#include "FeelState.h"
