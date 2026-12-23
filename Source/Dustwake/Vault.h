#pragma once
#include "Relay.h"
#include "Misc/Crc.h"
#include "Kismet/GameplayStatics.h"
// Keeps a courier's progress. The save before the last one stays beside it. A file that cannot be read is put aside, never written over.
// The file is an ordinary Unreal save with eight bytes behind it: a mark and a checksum. Older builds of the game skip those bytes.
namespace Vault {
enum EState{Fresh,Good,Restored,Broken};
constexpr uint32 Seal=0x4B525744;
inline FString Before(const FString& Slot){return Slot+TEXT("-previous");}
inline FString Aside(const FString& Slot){return Slot+TEXT("-unreadable");}
inline URelayProfile* Read(const FString& Slot,TArray<uint8>& Raw){
    Raw.Reset();
    if(!UGameplayStatics::DoesSaveGameExist(Slot,0)||!UGameplayStatics::LoadDataFromSlot(Raw,Slot,0)||Raw.Num()<24)return nullptr;
    uint32 Tail[2]={0,0};
    FMemory::Memcpy(Tail,Raw.GetData()+Raw.Num()-8,8);
    TArray<uint8> Body=Raw;
    if(Tail[0]==Seal){
        Body.SetNum(Raw.Num()-8);
        if(FCrc::MemCrc32(Body.GetData(),Body.Num())!=Tail[1])return nullptr;
    }else{
        // From before the checksum. A whole one starts with GVAS and ends with the name None; half a file does not.
        bool Ends=false;
        for(int i=Raw.Num()-4;i>=Raw.Num()-20&&!Ends;i--)Ends=!FMemory::Memcmp(Raw.GetData()+i,"None",4);
        if(FMemory::Memcmp(Raw.GetData(),"GVAS",4)||!Ends)return nullptr;
    }
    return Cast<URelayProfile>(UGameplayStatics::LoadGameFromMemory(Body));
}
inline URelayProfile* Open(const FString& Slot,EState& State){
    TArray<uint8> Raw,Old;
    if(auto* P=Read(Slot,Raw)){State=Good;return P;}
    const bool Was=UGameplayStatics::DoesSaveGameExist(Slot,0);
    if(Raw.Num()){
        FString Name=Aside(Slot);
        for(int i=2;i<20&&UGameplayStatics::DoesSaveGameExist(Name,0);i++)Name=Aside(Slot)+FString::FromInt(i);
        UGameplayStatics::SaveDataToSlot(Raw,Name,0);
        UE_LOG(LogTemp,Warning,TEXT("VAULT %s cannot be read. It is kept as %s"),*Slot,*Name);
    }
    if(auto* P=Read(Before(Slot),Old)){State=Restored;return P;}
    State=Was?Broken:Fresh;
    return NewObject<URelayProfile>();
}
inline bool Keep(URelayProfile* P,const FString& Slot){
    TArray<uint8> Next,Now,Back;
    if(!P||!UGameplayStatics::SaveGameToMemory(P,Next)||!Next.Num())return false;
    const uint32 Tail[2]={Seal,FCrc::MemCrc32(Next.GetData(),Next.Num())};
    Next.Append(reinterpret_cast<const uint8*>(Tail),8);
    // Only a save that reads back may push out the one before it.
    if(Read(Slot,Now)&&Now!=Next&&!UGameplayStatics::SaveDataToSlot(Now,Before(Slot),0))return false;
    return UGameplayStatics::SaveDataToSlot(Next,Slot,0)&&UGameplayStatics::LoadDataFromSlot(Back,Slot,0)&&Back==Next;
}
}
