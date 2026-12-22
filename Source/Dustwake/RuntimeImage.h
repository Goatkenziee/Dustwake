#pragma once
#include "Engine/Texture2D.h"
#include "Serialization/MemoryReader.h"

namespace DustwakeImages {
// UE 5.8 queues a resource upload immediately if CreateTransient receives
// initial bytes. Construct the entire mip chain before the single upload.
// Never change a mip array the render thread might already be reading.
inline UTexture2D* Load(FMemoryReader& In,int32 Top,bool Colour,bool Mipped){
    if(!IsInGameThread()||Top<1||Top>2048||!FMath::IsPowerOfTwo(Top))return nullptr;
    const int64 Bytes=Mipped?(int64(Top)*Top*4-1)*4/3:int64(Top)*Top*4;
    if(In.IsError()||In.TotalSize()-In.Tell()<Bytes)return nullptr;
    UTexture2D* Image=UTexture2D::CreateTransient(Top,Top,PF_B8G8R8A8);
    if(!Image)return nullptr;
    auto* Data=Image->GetPlatformData();
    if(!Data||Data->Mips.Num()!=1)return nullptr;
    Image->SRGB=Colour;
    Image->NeverStream=true;
    Image->Filter=Mipped?TF_Trilinear:TF_Bilinear;
    for(int32 Side=Top;Side>0;Side/=2){
        if(Side<Top)Data->Mips.Add(new FTexture2DMipMap(Side,Side,1));
        auto& Level=Data->Mips.Last();
        const int32 N=Side*Side*4;
        auto* Pixels=Level.BulkData.Lock(LOCK_READ_WRITE);
        if(Side<Top)Pixels=Level.BulkData.Realloc(N);
        if(!Pixels){Level.BulkData.Unlock();return nullptr;}
        In.Serialize(Pixels,N);
        Level.BulkData.Unlock();
        if(In.IsError())return nullptr;
        if(!Mipped)break;
    }
    Image->UpdateResource();
    return Image;
}
}
