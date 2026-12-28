#pragma once
#include "CoreMinimal.h"
class UStaticMesh;
class USkeletalMesh;
class UMeshComponent;
class UMaterialInstanceDynamic;
// Things carved, baked and painted in the workshop (Art/Milestone1/Atelier/forge.inl) and brought in by Art/Milestone1/forge.py.
// A set is one thing with one set of pictures. Its parts are separate meshes, each made around its own joint.
namespace Forged {
struct FPart{const TCHAR* Name;FVector At;FQuat Turn;FVector Axis;float Travel,Angle;};     // the joint, what the part moves along or turns about, and how far
struct FSet{
    const TCHAR* Name;FLinearColor Flame;                                                  // the colour of what glows in it
    FVector Eject,Toss,Knob;                                                               // where the spent case leaves, which way, and where a hand takes the bolt
    const FPart* Parts;int32 Num;
    const FPart* Find(const TCHAR* Part) const;
};
const FSet* Of(const TCHAR* Name);
// The mesh of one part, or nothing if it has not been brought in yet. Left: the mirrored one, for things that come in pairs.
UStaticMesh* Piece(const TCHAR* Set,const TCHAR* Name,bool Left=false);
// Something soft of a set, with bones, or nothing if it has not been brought in yet.
USkeletalMesh* Body(const TCHAR* Set,const TCHAR* Name);
// Its own copy of the skin: Core is the colour of the light in it, Power how strong it is, Heat how much the iron glows.
UMaterialInstanceDynamic* Skin(UMeshComponent* On);
}
