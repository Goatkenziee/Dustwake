#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "WorldKit.generated.h"
class UStaticMesh; class UStaticMeshComponent; class UMaterialInterface;

// The bridge between the offline workshops (Art/World) and the editor. Reads .room, .kit and .fmd files (rooms, pieces, forged things) and stands pieces in a level.
// Only the editor has the code behind it; in a finished game these functions do nothing.
UCLASS()
class UWorldKit : public UBlueprintFunctionLibrary {
	GENERATED_BODY()
public:
	// Files: one per level of detail. Slots: material for every slot number in the file. Keep: share of triangles for extra levels made by reduction.
	// First: share of triangles kept in the finest level (heavy scans). Sizes: screen size at which each level takes over. LightMap: side of the light map, 0 for none. Collide: level used for collision, -1 for none.
	UFUNCTION(BlueprintCallable, Category = "WorldKit") static UStaticMesh* Mesh(const FString& Package, const TArray<FString>& Files, const TArray<UMaterialInterface*>& Slots, const TArray<float>& Keep, const TArray<float>& Sizes, int32 LightMap, int32 Collide, float First = 1.f);
	// Instances of one mesh as a component of Owner. Far: distance in cm at which they vanish, 0 for never.
	UFUNCTION(BlueprintCallable, Category = "WorldKit") static UStaticMeshComponent* Stand(AActor* Owner, UStaticMesh* Mesh, const TArray<FTransform>& At, bool Solid, bool Shadow, float Far);
};
