#include "WorldKit.h"
#if WITH_EDITOR
#include "AssetRegistry/AssetRegistryModule.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "PhysicsEngine/BodySetup.h"
#include "StaticMeshAttributes.h"
#include "UObject/Package.h"

namespace {
	constexpr int32 RoomMagic = 0x4D4F4F52, KitMagic = 0x3154494B, ForgeMagic = 0x32544C46;
	// Colours are stored as bytes along the sRGB curve; undoing it here lets a shader read back exactly what the file said.
	float Undo(float C) { C = FMath::Clamp(C, 0.f, 1.f); return C <= .04045f ? C / 12.92f : FMath::Pow((C + .055f) / 1.055f, 2.4f); }
	// A name that ends in "|L" asks for the mirror image of a forged part: things that come in pairs are only carved once.
	bool Read(const FString& Name, FMeshDescription& Out, TArray<int32>& Used) {
		const bool Left = Name.EndsWith(TEXT("|L")); const FString File = Left ? Name.LeftChop(2) : Name; const float Way = Left ? -1.f : 1.f;
		TArray<uint8> B; if (!FFileHelper::LoadFileToArray(B, *File) || B.Num() < 16) return false;
		const int32* H = reinterpret_cast<const int32*>(B.GetData()); const bool Room = H[0] == RoomMagic, Forged = H[0] == ForgeMagic; if (!Room && !Forged && H[0] != KitMagic) return false;
		const int32 Points = H[1], Faces = H[2], Step = Forged ? 16 : Room ? 14 : 12; if (Points <= 0 || Faces <= 0 || int64(16) + int64(Points) * Step * 4 + int64(Faces) * 16 > B.Num()) return false;
		const float* F = reinterpret_cast<const float*>(B.GetData() + 16); const int32* T = reinterpret_cast<const int32*>(F + int64(Points) * Step);
		FStaticMeshAttributes A(Out); A.Register(); auto Pos = A.GetVertexPositions(); auto Nor = A.GetVertexInstanceNormals(); auto Tan = A.GetVertexInstanceTangents(); auto Sign = A.GetVertexInstanceBinormalSigns(); auto UV = A.GetVertexInstanceUVs(); auto Col = A.GetVertexInstanceColors(); auto Slot = A.GetPolygonGroupMaterialSlotNames();
		UV.SetNumChannels(Room ? 2 : 1); Out.ReserveNewVertices(Points); Out.ReserveNewVertexInstances(Points); Out.ReserveNewTriangles(Faces); TArray<FVertexInstanceID> Id; Id.SetNum(Points);
		for (int32 I = 0; I < Points; I++, F += Step) {
			const FVertexID V = Out.CreateVertex(); Pos[V] = FVector3f(F[0], F[1] * Way, F[2]); const FVertexInstanceID N = Out.CreateVertexInstance(V); Id[I] = N; Nor[N] = FVector3f(F[3], F[4] * Way, F[5]).GetSafeNormal();
			if (Forged) { Tan[N] = FVector3f(F[6], F[7] * Way, F[8]).GetSafeNormal(); Sign[N] = (F[9] < 0.f ? -1.f : 1.f) * Way; Col[N] = FVector4f(1.f, 1.f, 1.f, 1.f); UV.Set(N, 0, FVector2f(F[10], F[11])); continue; }
			Col[N] = FVector4f(Undo(F[6]), Undo(F[7]), Undo(F[8]), FMath::Clamp(F[9], 0.f, 1.f)); UV.Set(N, 0, FVector2f(F[10], F[11])); if (Room) UV.Set(N, 1, FVector2f(F[12], F[13]));
		}
		TMap<int32, FPolygonGroupID> Group; TArray<int32> Order; for (int32 I = 0; I < Faces; I++) Order.AddUnique(T[I * 4 + 3]); Order.Sort(); for (int32 S : Order) { const FPolygonGroupID G = Out.CreatePolygonGroup(); Slot[G] = FName(*FString::Printf(TEXT("S%02d"), S)); Group.Add(S, G); Used.AddUnique(S); }
		for (int32 I = 0; I < Faces; I++, T += 4) { if (T[0] == T[1] || T[1] == T[2] || T[0] == T[2]) continue; const FVertexInstanceID C[3] = { Id[T[0]], Id[T[Left ? 2 : 1]], Id[T[Left ? 1 : 2]] }; Out.CreateTriangle(Group[T[3]], C); }
		return true;
	}
}
#endif

UStaticMesh* UWorldKit::Mesh(const FString& Package, const TArray<FString>& Files, const TArray<UMaterialInterface*>& Slots, const TArray<float>& Keep, const TArray<float>& Sizes, int32 LightMap, int32 Collide, float First) {
#if WITH_EDITOR
	TArray<FMeshDescription> Level; TArray<int32> Used; for (const FString& File : Files) { FMeshDescription D; if (!Read(File, D, Used)) { UE_LOG(LogTemp, Error, TEXT("WORLDKIT cannot read %s"), *File); return nullptr; } Level.Add(MoveTemp(D)); } if (!Level.Num()) return nullptr; Used.Sort();
	const bool Forged = Files[0].Contains(TEXT(".fmd")); // these bring the directions their normal pictures were baked with
	UPackage* Home = CreatePackage(*Package); Home->FullyLoad(); const FString Name = FPackageName::GetShortName(Package); UStaticMesh* M = LoadObject<UStaticMesh>(Home, *Name, nullptr, LOAD_NoWarn | LOAD_Quiet); const bool Fresh = !M; if (Fresh) M = NewObject<UStaticMesh>(Home, *Name, RF_Public | RF_Standalone);
	M->PreEditChange(nullptr); const int32 Levels = Level.Num() + Keep.Num(); M->SetNumSourceModels(0); M->SetNumSourceModels(Levels); M->GetSectionInfoMap().Clear(); M->GetOriginalSectionInfoMap().Clear(); M->SetAutoComputeLODScreenSize(false);
	TArray<FStaticMaterial> Skin; TMap<FName, int32> Where; for (int32 S : Used) { const FName N(*FString::Printf(TEXT("S%02d"), S)); Where.Add(N, Skin.Num()); Skin.Add(FStaticMaterial(Slots.IsValidIndex(S) ? Slots[S] : nullptr, N, N)); } M->SetStaticMaterials(Skin);
	for (int32 L = 0; L < Levels; L++) {
		FStaticMeshSourceModel& S = M->GetSourceModel(L); S.BuildSettings.bRecomputeNormals = false; S.BuildSettings.bRecomputeTangents = !Forged; S.BuildSettings.bUseMikkTSpace = true; S.BuildSettings.bGenerateLightmapUVs = false; S.BuildSettings.bRemoveDegenerates = true; S.BuildSettings.bUseFullPrecisionUVs = Forged || LightMap > 0; S.BuildSettings.DistanceFieldResolutionScale = 0; S.BuildSettings.bUseHighPrecisionTangentBasis = Forged;
		if (L == 0 && First < 1.f) { S.ReductionSettings.PercentTriangles = First; } S.ScreenSize.Default = Sizes.IsValidIndex(L) ? Sizes[L] : L == 0 ? 1.f : .25f / L; if (L >= Level.Num()) { S.ReductionSettings.PercentTriangles = Keep[L - Level.Num()]; S.ReductionSettings.BaseLODModel = 0; continue; }
		FStaticMeshAttributes A(Level[L]); auto Names = A.GetPolygonGroupMaterialSlotNames(); int32 Section = 0; for (const FPolygonGroupID G : Level[L].PolygonGroups().GetElementIDs()) { FMeshSectionInfo I(Where[Names[G]]); I.bEnableCollision = true; I.bCastShadow = true; M->GetSectionInfoMap().Set(L, Section, I); M->GetOriginalSectionInfoMap().Set(L, Section, I); Section++; }
		M->CreateMeshDescription(L, MoveTemp(Level[L])); M->CommitMeshDescription(L);
	}
	M->SetLightMapCoordinateIndex(LightMap > 0 ? 1 : 0); M->SetLightMapResolution(LightMap > 0 ? LightMap : 4); M->LODForCollision = FMath::Clamp(Collide, 0, Levels - 1); if (!M->GetBodySetup()) M->CreateBodySetup();
	if (UBodySetup* Body = M->GetBodySetup()) { Body->AggGeom.EmptyElements(); Body->CollisionTraceFlag = CTF_UseComplexAsSimple; Body->DefaultInstance.SetCollisionProfileName(Collide < 0 ? TEXT("NoCollision") : TEXT("BlockAll")); Body->InvalidatePhysicsData(); }
	M->Build(true); M->PostEditChange(); M->MarkPackageDirty(); if (Fresh) FAssetRegistryModule::AssetCreated(M); return M;
#else
	return nullptr;
#endif
}

UStaticMeshComponent* UWorldKit::Stand(AActor* Owner, UStaticMesh* Mesh, const TArray<FTransform>& At, bool Solid, bool Shadow, float Far) {
#if WITH_EDITOR
	if (!Owner || !Mesh || !At.Num()) return nullptr; if (USceneComponent* Had = Owner->GetRootComponent(); Had && !Had->GetNumChildrenComponents()) Had->SetMobility(EComponentMobility::Static); // the editor makes it movable
	if (!Owner->GetRootComponent()) { USceneComponent* Root = NewObject<USceneComponent>(Owner, TEXT("Root"), RF_Transactional); Root->SetMobility(EComponentMobility::Static); Root->CreationMethod = EComponentCreationMethod::Instance; Owner->SetRootComponent(Root); Owner->AddInstanceComponent(Root); Root->RegisterComponent(); }
	const FName Name = MakeUniqueObjectName(Owner, UActorComponent::StaticClass(), Mesh->GetFName()); UStaticMeshComponent* C; UHierarchicalInstancedStaticMeshComponent* Many = nullptr;
	if (At.Num() > 1) C = Many = NewObject<UHierarchicalInstancedStaticMeshComponent>(Owner, Name, RF_Transactional); else C = NewObject<UStaticMeshComponent>(Owner, Name, RF_Transactional);
	C->CreationMethod = EComponentCreationMethod::Instance; C->SetMobility(EComponentMobility::Static); C->SetStaticMesh(Mesh); C->LightmapType = ELightmapType::ForceVolumetric; C->SetCollisionProfileName(Solid ? TEXT("BlockAll") : TEXT("NoCollision")); C->SetCanEverAffectNavigation(Solid); C->SetCastShadow(Shadow);
	if (Mesh->GetName().StartsWith(TEXT("SM_s_rack"))) C->CanCharacterStepUpOn = ECB_No; // the lowest shelf is as low as a step, and behind it there is no way out
	 C->bCastDynamicShadow = Shadow; C->SetGenerateOverlapEvents(false); C->bReceivesDecals = false;
	if (Many) Many->SetCullDistances(Far > 0 ? int32(Far * .9f) : 0, int32(Far)); else if (Far > 0) C->SetCullDistance(Far); C->SetupAttachment(Owner->GetRootComponent()); if (!Many) C->SetRelativeTransform(At[0]); Owner->AddInstanceComponent(C); C->RegisterComponent(); if (Many) { Many->AddInstances(At, false, true); Many->BuildTreeIfOutdated(false, true); } return C;
#else
	return nullptr;
#endif
}
