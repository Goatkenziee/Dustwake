// Bench: the handles a test uses to run the game without a screen.
#pragma once
#include "ue/Actors.h"
namespace Bench{
struct Settings{ std::wstring Root=L".",Line,Travel,Play=L"any"; UWorld* Now=nullptr; bool Screen=false,Quit=false,Trap=false,DiskFull=false; long long Power=-1; /* bytes that still reach the disk before the light goes out; -1: it never does */ int Loud=3; double Step=1/60.; int64 Clock=0; };
extern Settings Set; extern std::vector<std::wstring> Logs; extern int Broke,Ensures; extern std::map<std::string,int> CallCount; extern std::map<std::wstring,int> Missing;
bool Known(const std::wstring& Path); size_t Count(); void Begin(AActor* A); bool Edge(const ACharacter* C); std::vector<UActorComponent*>& Loose(); UClass* SaveClass(const TCHAR* Name); uint64 Queries(const UWorld* W); void Clear(UWorld* W); bool Hospital(UWorld* W); void Skeleton(FReferenceSkeleton& R); void Learn(UAnimSequence* A,const std::string& Name); const std::vector<FTransform>& Unbind(const USkinnedAsset* A); struct Sub{Sub(UClass*(*f)());}; std::vector<UClass*(*)()>& Subs(); std::string Svg(const std::vector<Ink>& L,int W,int H,const char* Back);
}
