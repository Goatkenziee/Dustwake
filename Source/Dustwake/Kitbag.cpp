#include "Kitbag.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "MeshDescription.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "StaticMeshAttributes.h"
#include "StaticMeshResources.h"
#include "UObject/Package.h"

namespace {
struct FPart{int32 Slot,First,Count;};
struct FLevel{const uint8* Points=nullptr;const uint16* Faces=nullptr;int32 Num=0;TArray<FPart> Parts;};
struct FPiece{FVector3f Low,Span;TArray<FLevel> Levels;};
struct FBag{TArray<uint8> Raw;TMap<FString,FPiece> All;};
// The order of the materials is the order in which the workshop numbers them.
const TCHAR* const Skins[]={TEXT("Canvas"),TEXT("Trouser"),TEXT("Enamel"),TEXT("Brass"),TEXT("Web"),TEXT("Leather"),TEXT("Rubber"),TEXT("Visor"),TEXT("Lamp"),TEXT("Jar"),
    TEXT("Steel"),TEXT("Paint"),TEXT("Glove"),TEXT("Rag"),TEXT("Bone"),TEXT("Oxide"),TEXT("Gunmetal"),TEXT("Walnut"),TEXT("Ember")};
constexpr int32 Wide=12;                                    // bytes of a point: 3 x 16 bits of place, 3 bytes of normal, 3 of colour

const FBag& Bag(){
    static FBag B;static bool Opened=false;
    if(Opened)return B;
    Opened=true;
    const FString File=FPaths::ProjectContentDir()/TEXT("Wardrobe/Kitbag.dwm");
    if(!FFileHelper::LoadFileToArray(B.Raw,*File)){UE_LOG(LogTemp,Warning,TEXT("KITBAG missing"));return B;}
    // Every number is checked against the size of the file before it is used.
    int64 At=0;const int64 End=B.Raw.Num();bool Good=true;
    auto Take=[&](int64 Bytes)->const uint8*{if(!Good||Bytes<0||At+Bytes>End){Good=false;return nullptr;}const uint8* P=B.Raw.GetData()+At;At+=Bytes;return P;};
    auto Number=[&]{int32 N=0;if(const uint8* P=Take(4))FMemory::Memcpy(&N,P,4);return N;};
    if(Number()!=0x314D5744)Good=false;
    const int32 Pieces=Number();
    for(int32 i=0;i<Pieces&&Good;i++){
        ANSICHAR Name[25]={};if(const uint8* P=Take(24))FMemory::Memcpy(Name,P,24);
        const int32 Levels=Number();FPiece One;
        if(const uint8* P=Take(24)){FMemory::Memcpy(&One.Low,P,12);FMemory::Memcpy(&One.Span,P+12,12);}
        for(int32 l=0;l<Levels&&l<8&&Good;l++){
            FLevel L;L.Num=Number();const int32 Faces=Number(),Parts=Number();
            if(L.Num<=0||L.Num>65535||Faces<=0||Faces>200000||Parts<=0||Parts>32){Good=false;break;}
            L.Points=Take(int64(L.Num)*Wide);
            for(int32 k=0;k<Parts;k++){const FPart Q{Number(),Number(),Number()};if(Q.Slot<0||Q.Slot>=int32(UE_ARRAY_COUNT(Skins))||Q.First<0||Q.Count<0||Q.First+Q.Count>Faces)Good=false;L.Parts.Add(Q);}
            L.Faces=reinterpret_cast<const uint16*>(Take((int64(Faces)*6+3)/4*4));
            if(Good)for(int32 k=0;k<Faces*3;k++)if(L.Faces[k]>=L.Num){Good=false;break;}
            One.Levels.Add(L);
        }
        if(Good)B.All.Add(ANSI_TO_TCHAR(Name),One);
    }
    if(!Good)UE_LOG(LogTemp,Warning,TEXT("KITBAG damaged, %d pieces read"),B.All.Num());
    return B;
}
// Colours are kept as bytes along the sRGB curve; undoing it here lets a shader read back exactly what the file said.
float Undo(uint8 Byte){const float C=Byte/255.f;return C<=.04045f?C/12.92f:FMath::Pow((C+.055f)/1.055f,2.4f);}

void Fill(FMeshDescription& Out,const FPiece& Of,const FLevel& L){
    FStaticMeshAttributes A(Out);A.Register();
    auto Pos=A.GetVertexPositions();auto Nor=A.GetVertexInstanceNormals();auto Tan=A.GetVertexInstanceTangents();auto Sign=A.GetVertexInstanceBinormalSigns();
    auto Col=A.GetVertexInstanceColors();auto UV=A.GetVertexInstanceUVs();auto Slot=A.GetPolygonGroupMaterialSlotNames();
    UV.SetNumChannels(1);Out.ReserveNewVertices(L.Num);Out.ReserveNewVertexInstances(L.Num);
    TArray<FVertexInstanceID> Id;Id.Reserve(L.Num);
    for(int32 i=0;i<L.Num;i++){
        const uint8* B=L.Points+int64(i)*Wide;uint16 Q[3];FMemory::Memcpy(Q,B,6);
        const int8* D=reinterpret_cast<const int8*>(B+6);const uint8* C=B+9;
        const FVector3f P(Of.Low.X+Of.Span.X*Q[0]/65535.f,Of.Low.Y+Of.Span.Y*Q[1]/65535.f,Of.Low.Z+Of.Span.Z*Q[2]/65535.f);
        const FVector3f N=FVector3f(D[0],D[1],D[2]).GetSafeNormal();
        const FVertexID V=Out.CreateVertex();Pos[V]=P;
        const FVertexInstanceID W=Out.CreateVertexInstance(V);Id.Add(W);
        Nor[W]=N;Tan[W]=FVector3f::CrossProduct(FMath::Abs(N.Z)<.8f?FVector3f(0,0,1):FVector3f(1,0,0),N).GetSafeNormal();Sign[W]=1.f;
        Col[W]=FVector4f(Undo(C[0]),Undo(C[1]),Undo(C[2]),1.f);UV.Set(W,0,FVector2f(P.X*.01f+P.Y*.013f,P.Z*.01f+P.Y*.007f));
    }
    for(const FPart& Q:L.Parts){
        const FPolygonGroupID G=Out.CreatePolygonGroup();Slot[G]=FName(Skins[Q.Slot]);
        for(int32 k=Q.First*3;k<(Q.First+Q.Count)*3;k+=3){const FVertexInstanceID C[3]={Id[L.Faces[k]],Id[L.Faces[k+1]],Id[L.Faces[k+2]]};Out.CreateTriangle(G,C);}
    }
}
}

UStaticMesh* Kitbag::Piece(const TCHAR* Name,int32 Level){
    if(!FApp::CanEverRender())return nullptr;               // a game without a screen needs no shapes, and Unreal stops it when it makes one
    static TMap<FString,UStaticMesh*> Made;                 // they stay for as long as the program runs
    const FString Title=Level<0?FString::Printf(TEXT("SM_%s"),Name):FString::Printf(TEXT("SM_%s_%d"),Name,Level);
    if(auto* Known=Made.Find(Title))return *Known;
    auto*& Mesh=Made.Add(Title,nullptr);
    const FPiece* One=Bag().All.Find(Name);if(!One||(Level>=0&&!One->Levels.IsValidIndex(Level)))return nullptr;
    if(auto* Old=FindObject<UStaticMesh>(GetTransientPackage(),*Title)){Mesh=Old;return Mesh;}
    TArray<FMeshDescription> Shapes;TArray<int32> Used;
    for(int32 l=0;l<One->Levels.Num();l++)if(Level<0||l==Level){Fill(Shapes.AddDefaulted_GetRef(),*One,One->Levels[l]);for(const FPart& Q:One->Levels[l].Parts)Used.AddUnique(Q.Slot);}
    TArray<FStaticMaterial> Skin;
    for(int32 s:Used){
        const bool Glows=s==8||s==9||s==18;const FString Look=FString::Printf(TEXT("S_%s%s"),Skins[s],Glows?TEXT(""):TEXT("_N"));
        FStaticMaterial M(LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/World/%s.%s"),*Look,*Look)),FName(Skins[s]));M.UVChannelData=FMeshUVChannelInfo(100.f);      // how fine the pictures lie on it: Unreal asks as soon as it streams them
#if WITH_EDITORONLY_DATA
        M.ImportedMaterialSlotName=M.MaterialSlotName;
#endif
        Skin.Add(M);
    }
    auto* New=NewObject<UStaticMesh>(GetTransientPackage(),FName(*Title),RF_Public|RF_Transient);
    New->AddToRoot();New->SetStaticMaterials(Skin);
    TArray<const FMeshDescription*> Each;for(const auto& D:Shapes)Each.Add(&D);
    UStaticMesh::FBuildMeshDescriptionsParams How;How.bFastBuild=true;How.bMarkPackageDirty=false;How.bBuildSimpleCollision=false;
    if(!New->BuildFromMeshDescriptions(Each,How)||!New->GetRenderData()){New->RemoveFromRoot();UE_LOG(LogTemp,Warning,TEXT("KITBAG cannot build %s"),*Title);return nullptr;}
    // How large it is on screen when the next level takes over.
    for(int32 l=1;l<Each.Num();l++)New->GetRenderData()->ScreenSize[l].Default=l==1?.10f:.035f;
    Mesh=New;return Mesh;
}
