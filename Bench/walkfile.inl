// The walk map as a file: measured once, read by everybody who comes after. Include it where the inside of UWalkMap is open (#define private public).
#pragma once
#include <fstream>
#include <string>
namespace WalkFile{
template<class T> void Pour(std::ofstream& f,const TArray<T>& A){const int32 n=A.Num();f.write((const char*)&n,4);f.write((const char*)A.GetData(),std::streamsize(size_t(n)*sizeof(T)));}
template<class T> void Fetch(std::ifstream& f,TArray<T>& A){int32 n=0;f.read((char*)&n,4);if(!f||n<0||n>200000000){f.setstate(std::ios::failbit);return;}A.SetNumUninitialized(n);f.read((char*)A.GetData(),std::streamsize(size_t(n)*sizeof(T)));}
inline int32 Save(UWalkMap* W,const std::string& Name){
    std::ofstream f(Name,std::ios::binary);const int32 h[6]={0x4B4C4157,W->W,W->H,int32(sizeof(UWalkMap::FNode)),int32(sizeof(UWalkMap::FDoor)),W->DoorsOf.Num()};f.write((const char*)h,24);
    Pour(f,W->Head);Pour(f,W->Count);Pour(f,W->Nodes);Pour(f,W->Doors);Pour(f,W->Table);for(auto& d:W->DoorsOf)Pour(f,d);Pour(f,W->Local);Pour(f,W->Via);for(auto& d:W->Field)Pour(f,d);for(auto& d:W->Isles)Pour(f,d);return f?W->Nodes.Num():0;
}
// The answer: how many places there are, or 0 if the file does not fit. Then the map is as unmeasured as before.
inline int32 Load(UWalkMap* W,const std::string& Name){
    std::ifstream f(Name,std::ios::binary);int32 h[6]={};f.read((char*)h,24);W->Begin();if(!f||h[0]!=0x4B4C4157||h[1]!=W->W||h[2]!=W->H||h[3]!=int32(sizeof(UWalkMap::FNode))||h[4]!=int32(sizeof(UWalkMap::FDoor)))return 0;
    Fetch(f,W->Head);Fetch(f,W->Count);Fetch(f,W->Nodes);Fetch(f,W->Doors);Fetch(f,W->Table);W->DoorsOf.SetNum(h[5]);for(auto& d:W->DoorsOf)Fetch(f,d);Fetch(f,W->Local);Fetch(f,W->Via);W->Field.SetNum(W->Doors.Num()*2);for(auto& d:W->Field)Fetch(f,d);for(auto& d:W->Isles)Fetch(f,d);
    if(!f){W->Part=UWalkMap::Waiting;W->Begin();return 0;}W->Part=UWalkMap::Done;return W->Nodes.Num();
}
}
