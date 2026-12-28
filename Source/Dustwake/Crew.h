#pragma once
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Kitbag.h"
#include "Palette.h"
// Characters, guns and machine parts sculpted in Art/Milestone1/Atelier and imported by Art/Milestone1/cast.py.
namespace Crew {
inline USkeletalMesh* Body(const TCHAR* Name){
    auto* Mesh=LoadObject<USkeletalMesh>(nullptr,*FString::Printf(TEXT("/Game/World/Cast/SK_%s.SK_%s"),Name,Name));
    if(!Mesh){UE_LOG(LogTemp,Warning,TEXT("CREW missing %s"),Name);return nullptr;}
    // The workshop cuts the farther levels itself; these are the sizes on screen at which they take over.
    for(int i=1;i<Mesh->GetLODNum();i++)if(auto* Level=Mesh->GetLODInfo(i))Level->ScreenSize=FPerPlatformFloat(i==1?.42f:.16f);
    return Mesh;
}
inline UStaticMesh* Piece(const TCHAR* Name){
    auto* Mesh=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/World/Cast/SM_%s.SM_%s"),Name,Name),nullptr,LOAD_NoWarn|LOAD_Quiet);
    if(!Mesh)Mesh=Kitbag::Piece(Name);
    if(!Mesh&&FApp::CanEverRender())UE_LOG(LogTemp,Warning,TEXT("CREW missing piece %s"),Name);
    return Mesh;
}
// A loose piece with no collision of its own, hung on whatever carries it.
inline UStaticMeshComponent* Hang(USceneComponent* Parent,UStaticMesh* Mesh,const FTransform& At=FTransform::Identity,FName Socket=NAME_None){
    auto* Part=NewObject<UStaticMeshComponent>(Parent->GetOwner());
    Part->SetupAttachment(Parent,Socket);Part->SetStaticMesh(Mesh);Part->SetRelativeTransform(At);
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);Part->SetGenerateOverlapEvents(false);
    Part->SetCanEverAffectNavigation(false);Part->RegisterComponent();
    return Part;
}
// Characters have named slots. Loose pieces are found by the material in them: S_Brass, or S_Brass_N without street dust.
inline int Slot(UMeshComponent* Mesh,FName Name){
    if(!Mesh)return INDEX_NONE;
    const int Named=Mesh->GetMaterialIndex(Name);
    if(Named!=INDEX_NONE)return Named;
    const FString Want=TEXT("S_")+Name.ToString();
    for(int i=0;i<Mesh->GetNumMaterials();i++){
        UMaterialInterface* M=Mesh->GetMaterial(i);
        if(auto* Own=Cast<UMaterialInstanceDynamic>(M))M=Own->Parent;
        if(M&&(M->GetName()==Want||M->GetName()==Want+TEXT("_N")))return i;
    }
    return INDEX_NONE;
}
inline UMaterialInstanceDynamic* Skin(UMeshComponent* Mesh,FName Name){
    const int Index=Slot(Mesh,Name);
    if(Index==INDEX_NONE)return nullptr;
    auto* Own=Cast<UMaterialInstanceDynamic>(Mesh->GetMaterial(Index));
    return Own?Own:Mesh->CreateDynamicMaterialInstance(Index);
}
// The forged clothes: the dye of the coat (0 to 5) and the strip of the crew (0 to 6, 0 is nobody's).
void Dye(UMaterialInstanceDynamic* Skin,int32 Suit,int32 Of);
inline void Tint(UMeshComponent* Mesh,FName Name,FLinearColor Color){if(auto* M=Skin(Mesh,Name))M->SetVectorParameterValue(TEXT("Tint"),Color);}
inline void Glow(UMeshComponent* Mesh,FName Name,FLinearColor Core,FLinearColor Rim,float Power){
    if(auto* M=Skin(Mesh,Name)){M->SetVectorParameterValue(TEXT("Core"),Core);M->SetVectorParameterValue(TEXT("Rim"),Rim);M->SetScalarParameterValue(TEXT("Power"),Power);}
}
}
