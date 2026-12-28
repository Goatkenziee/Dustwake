#include "Forged.h"
#include "Components/MeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/SkeletalMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace Forged {
#include "ForgedMarks.inl"
const FPart* FSet::Find(const TCHAR* Part) const{
    for(int32 i=0;i<Num;i++)if(!FCString::Stricmp(Parts[i].Name,Part))return Parts+i;
    return nullptr;
}
const FSet* Of(const TCHAR* Name){
    for(const FSet& S:Sets)if(!FCString::Stricmp(S.Name,Name))return &S;
    return nullptr;
}
UStaticMesh* Piece(const TCHAR* Set,const TCHAR* Name,bool Left){
    const FString Part(Name),Title=FString::Printf(TEXT("SM_%s_%s%s%s"),Set,*Part.Left(1).ToUpper(),*Part.Mid(1),Left?TEXT("_L"):TEXT(""));
    return LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/World/Forge/%s.%s"),*Title,*Title),nullptr,LOAD_NoWarn|LOAD_Quiet);
}
USkeletalMesh* Body(const TCHAR* Set,const TCHAR* Name){
    const FString Title=FString::Printf(TEXT("SK_%s_%s"),Set,Name);
    auto* Mesh=LoadObject<USkeletalMesh>(nullptr,*FString::Printf(TEXT("/Game/World/Forge/%s.%s"),*Title,*Title),nullptr,LOAD_NoWarn|LOAD_Quiet);
    if(Mesh)for(int32 i=1;i<Mesh->GetLODNum();i++)if(auto* Level=Mesh->GetLODInfo(i))Level->ScreenSize=FPerPlatformFloat(i==1?.42f:.16f);
    return Mesh;
}
UMaterialInstanceDynamic* Skin(UMeshComponent* On){
    if(!On||!On->GetNumMaterials())return nullptr;
    auto* Own=Cast<UMaterialInstanceDynamic>(On->GetMaterial(0));
    return Own?Own:On->CreateDynamicMaterialInstance(0);
}
}
