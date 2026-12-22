#pragma once
#include "Palette.h"
#include "Look.h"
namespace Foundry {
inline FString Path(const FString& Name){
    return TEXT("/Game/Relay/Foundry/")+Name+TEXT(".")+Name;
}
inline UStaticMesh* Art(const FString& Name){
    return LoadObject<UStaticMesh>(nullptr,*Path(TEXT("SM_")+Name));
}
inline UMaterialInstanceDynamic* Film(UObject* Obj,const FString& Name,int Tone,float Repeat=1.f,float Exposure=1.f){
    auto* Base=LoadObject<UMaterialInterface>(nullptr,*Path(TEXT("M_")+Name));
    if(!Base)return DW::Surface(Obj,Tone);
    auto* Mat=UMaterialInstanceDynamic::Create(Base,Obj);
    Mat->SetVectorParameterValue(TEXT("Tint"),DW::C(Tone)*Exposure);
    if(Repeat!=1)Mat->SetScalarParameterValue(TEXT("Repeat"),Repeat);
    return Mat;
}
// Size-true world surfaces, built by Art/Milestone1/materials.py. Form 0 box, 1 cylinder, 2 sphere, 3 authored mesh.
inline UMaterialInstanceDynamic* Built(UObject* Obj,const TCHAR* Name,int Tone=0xFFFFFF,float Gain=1.f,float Form=0.f){
    auto* Base=LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/World/%s.%s"),Name,Name));
    if(!Base){UE_LOG(LogTemp,Warning,TEXT("WORLD missing surface %s"),Name);return DW::Surface(Obj,Tone);}
    auto* Mat=UMaterialInstanceDynamic::Create(Base,Obj);
    if(Tone!=0xFFFFFF)Mat->SetVectorParameterValue(TEXT("Tint"),DW::C(Tone)*Gain);
    if(Form>0)Mat->SetScalarParameterValue(TEXT("Shape"),Form);
    Look::Skin(Mat,Name);
    return Mat;
}
inline UStaticMeshComponent* Mount(USceneComponent* Parent,const FString& Name,FVector Pos,FRotator Ang=FRotator::ZeroRotator,FVector Scale=FVector::OneVector){
    auto* Mesh=NewObject<UStaticMeshComponent>(Parent->GetOwner());
    Mesh->SetupAttachment(Parent);
    Mesh->SetStaticMesh(Art(Name));Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetRelativeLocationAndRotation(Pos,Ang);Mesh->SetRelativeScale3D(Scale);
    Mesh->SetGenerateOverlapEvents(false);Mesh->RegisterComponent();return Mesh;
}
}
