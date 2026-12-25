#pragma once
#include "Site.h"
#include "Relay.h"
#include "Engine/World.h"
#include "GameFramework/WorldSettings.h"
#include "Engine/SkeletalMesh.h"
#include "EngineUtils.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/SoundWave.h"
#include "Sound/SoundAttenuation.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Net/UnrealNetwork.h"

namespace DW {
inline FLinearColor C(uint32 Hex,float A=1.f) {
    FLinearColor V=FLinearColor::FromSRGBColor(FColor((Hex>>16)&255,(Hex>>8)&255,Hex&255));
    V.A=A; return V;
}
constexpr int Steel=0x38424A, Tar=0x141B22, Cream=0xE9D3A4, Rust=0xBA4923, Mint=0x51F6CF, Sun=0xFFAA39;
inline int Paint(int i){return i==1?0x167878:i==2?0xE9AC37:0xE85123;}
// What the player reads. Cue() below still names the sound files, which were labelled the other way round.
inline const TCHAR* Device(int i){return i==0?TEXT("CINDER"):i==1?TEXT("VESPERS"):i==3?TEXT("WREN"):TEXT("KNELL");}
inline const TCHAR* Cue(int i){return i==0?TEXT("Cinder"):i==1?TEXT("Knell"):i==3?TEXT("Wren"):TEXT("Vespers");}
inline int MaxMag(int i){ return i==0?24:i==1?6:i==3?30:8; }
inline float Period(int i){return i==0?.128f:i==1?.74f:i==3?.097f:1.05f;}
inline const TCHAR* Optic(int i){return i==0?TEXT("HALO"):i==1?TEXT("SPLIT"):TEXT("NEEDLE");}
// The ways out are counted from 1. First the loud ones: they need a current and ten seconds. Behind them the porters' hatches, and only the hospital has those.
inline int32 Louds(){return Site::Hospital?int32(UE_ARRAY_COUNT(Site::Ways)):2;}
inline int32 Exits(){return Site::Hospital?int32(UE_ARRAY_COUNT(Site::Ways)+UE_ARRAY_COUNT(Site::Hatches)):2;}
inline bool Hatch(int32 i){return i>Louds();}
inline FVector Exit(int32 i){
    if(!Site::Hospital)return i==1?FVector(-1900,9300,0):FVector(9750,-7100,0);
    const int32 n=FMath::Clamp(i,1,Exits())-1;return n<Louds()?Site::Ways[n].At():Site::Hatches[n-Louds()].At();
}
inline FString Job(int i){
    switch(i){
        case 6:return TEXT("Destroy Bellmother and extract");
        case 0:return TEXT("Return a mind or 3 salvage items");
        case 1:return TEXT("Disable 4 hosts and extract");
        case 2:return TEXT("Extract with 350 scrip in your pack");
        case 3:return TEXT("Silence the Warden or Bellmother");
        case 4:return TEXT("Retrieve the archive in the relay hall");
        default:return TEXT("Recover 5 items and defeat 5 machines");
    }
}
inline float Flat(const AActor* A,const FVector& B){return FVector::Dist2D(A->GetActorLocation(),B);}
float Headroom(const AActor* Asker,const FVector& From,float Most);   // how far something can rise here, at most Most
inline UStaticMesh* Shape(int Kind){
    const TCHAR* Names[]={TEXT("Cube"),TEXT("Cylinder"),TEXT("Sphere"),TEXT("Cone"),TEXT("Plane")};
    return LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"),Names[Kind],Names[Kind]));
}
inline UMaterialInstanceDynamic* Surface(UObject* Outer,int Color,int Finish=0,float Tile=1.f){
    // The hospital has no lamps to light a plain part, its light is worked into the materials (Art/Milestone1/forge.py, plain).
    if(Site::Hospital&&(Finish==0||Finish==2||Finish==3))if(auto* Plain=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/World/Forge/M_Plain.M_Plain"),nullptr,LOAD_NoWarn|LOAD_Quiet)){
        auto* D=UMaterialInstanceDynamic::Create(Plain,Outer);D->SetVectorParameterValue(TEXT("Tint"),C(Color));D->SetScalarParameterValue(TEXT("Rough"),Finish?.88f:.46f);D->SetScalarParameterValue(TEXT("Metal"),Finish?0.f:.65f);return D;
    }
    const TCHAR* Names[]={TEXT("Steel"),TEXT("Signal"),TEXT("M_cement"),TEXT("M_road"),TEXT("M_sky")};
    auto* M=LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/Relay/%s.%s"),Names[Finish],Names[Finish]));
    if(!M)return nullptr;
    auto* D=UMaterialInstanceDynamic::Create(M,Outer);
    D->SetVectorParameterValue(TEXT("Tint"),C(Color)*(Finish==1?3.5f:Finish==4?1.45f:1.f));
    if(Finish>=2)D->SetVectorParameterValue(TEXT("Tiles"),FLinearColor(Tile,Tile,1,1));
    return D;
}
inline USceneComponent* Root(AActor* A,USceneComponent* Parent,FVector At=FVector::ZeroVector,FName Socket=NAME_None){
    auto* Base=NewObject<USceneComponent>(A);
    Base->SetupAttachment(Parent,Socket);Base->SetRelativeLocation(At);Base->RegisterComponent();
    return Base;
}
inline UStaticMeshComponent* Bit(USceneComponent* Parent,int Kind,FVector P,FVector Dimensions,int Color,bool Lit=false,FRotator Rotation=FRotator::ZeroRotator){
    auto* B=NewObject<UStaticMeshComponent>(Parent->GetOwner());
    B->SetStaticMesh(Shape(Kind));B->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    B->SetupAttachment(Parent);B->SetRelativeLocationAndRotation(P,Rotation);B->SetRelativeScale3D(Dimensions*.01);
    B->SetMaterial(0,Surface(B,Color,Lit?1:0));B->SetCastShadow(!Lit);B->RegisterComponent();return B;
}
inline void ClearPieces(USceneComponent* Base,USceneComponent* Keep=nullptr){
    TArray<USceneComponent*> All;Base->GetChildrenComponents(true,All);
    for(int i=All.Num()-1;i>=0;--i)if(IsValid(All[i])&&All[i]!=Keep&&(!Keep||!All[i]->IsAttachedTo(Keep)))All[i]->DestroyComponent();
}
inline USoundWave* Audio(const FString& Key){
    return LoadObject<USoundWave>(nullptr,*(TEXT("/Game/Relay/Audio/")+Key+TEXT(".")+Key));
}
inline void At(AActor* Source,FString Key,FVector P,float Gain=1.f,float Pitch=1.f){
    if(!Source||Source->GetNetMode()==NM_DedicatedServer)return;
    USoundWave* W=Audio(Key);if(!W)return;
    auto* PC=UGameplayStatics::GetPlayerController(Source,0); if(!PC||!PC->PlayerCameraManager)return;
    const FVector Ear=PC->PlayerCameraManager->GetCameraLocation();
    const double Dist=FVector::Dist(Ear,P); if(Dist>9200)return;
    FCollisionQueryParams Walls(NAME_None,false,Source);
    if(PC->GetPawn())Walls.AddIgnoredActor(PC->GetPawn());
    const bool Block=Dist>450 && Source->GetWorld()->LineTraceTestByChannel(Ear,P+(Ear-P).GetSafeNormal()*14,ECC_Visibility,Walls);
    UAudioComponent* Player=NewObject<UAudioComponent>(Source->GetWorld()->GetWorldSettings());
    Player->bAutoDestroy=true;Player->bAutoActivate=false;Player->bOverrideAttenuation=true;
    auto& A=Player->AttenuationOverrides;
    A.bSpatialize=true;A.bAttenuate=true;A.AttenuationShapeExtents=FVector(280,0,0);A.FalloffDistance=9000.f;
    A.DistanceAlgorithm=EAttenuationDistanceModel::Logarithmic;
    Player->SetSound(W);Player->SetVolumeMultiplier(Gain*(Block?.4f:1));Player->SetPitchMultiplier(Pitch);
    Player->RegisterComponentWithWorld(Source->GetWorld());Player->SetWorldLocation(P);
    if(Block||Dist>1100){
        Player->SetLowPassFilterEnabled(true);
        Player->SetLowPassFilterFrequency(Block?1250.f:FMath::GetMappedRangeValueClamped(FVector2D(1100,8500),FVector2D(16500,2600),Dist));
    }
    Player->Play();
}
}
