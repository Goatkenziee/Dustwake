#include "RuntimeImage.h"
#include "Components/DynamicMeshComponent.h"
#include "DynamicMesh/DynamicMesh3.h"
#include "DynamicMesh/DynamicMeshAttributeSet.h"
#include "Serialization/MemoryReader.h"
#include "Misc/FileHelper.h"
#include "Engine/Texture2D.h"
#include "Engine/Texture.h"
#include "Materials/MaterialInstanceDynamic.h"
namespace DustwakeStation {
// Poly Haven glTF positions, normals, tangents and UVs. The cooked UE material
// exposes three map inputs. The source archive keeps the original ARM maps.
inline void Load(ADistrict* Yard,bool Loft=false){
    using namespace UE::Geometry;
    if(!FApp::CanEverRender()||Yard->GetNetMode()==NM_DedicatedServer)return;
    TArray<uint8> Bytes;
    if(!FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/(Loft?TEXT("Wardrobe/Depot.dws"):TEXT("Wardrobe/Station.dws")))))return;
    auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Characters/Mannequins/Materials/M_Mannequin.M_Mannequin"));
    if(!Base){UE_LOG(LogTemp,Warning,TEXT("STATION material unavailable"));return;}
    FMemoryReader In(Bytes);uint32 Tag=0;In<<Tag;if(Tag!=(Loft?0x32474952u:0x31474952u))return;
    int32 Count=5;if(Loft)In<<Count;
    if(Count<1||Count>24)return;
    int Placed=0;
    for(int Id=0;Id<Count;Id++){
        int32 N,M;In<<N<<M;
        if(N<10||M<10||N>110000||M>110000||In.TotalSize()-In.Tell()<N*44+M*12+(Loft?1048572:3145728))return;
        FDynamicMesh3 Shape;Shape.EnableAttributes();
        auto* At=Shape.Attributes();At->EnableTangents();
        for(int i=0;i<N;i++){
            FVector3f V,Normal,Tan;FVector2f UV;
            In.Serialize(&V,12);In.Serialize(&Normal,12);In.Serialize(&Tan,12);In.Serialize(&UV,8);
            if(V.ContainsNaN()||Normal.ContainsNaN()||Tan.ContainsNaN()||UV.ContainsNaN())return;
            Shape.AppendVertex(FVector(V));At->PrimaryNormals()->AppendElement(Normal);
            At->PrimaryUV()->AppendElement(UV);At->PrimaryTangents()->AppendElement(Tan);
            At->PrimaryBiTangents()->AppendElement(Normal.Cross(Tan));
        }
        for(int j=0;j<M;j++){
            int a,b,c;In<<a<<b<<c;
            if(a<0||b<0||c<0||a>=N||b>=N||c>=N)return;
            FIndex3i Tri(a,b,c);int T=Shape.AppendTriangle(Tri);if(T<0)continue;
            At->PrimaryNormals()->SetTriangle(T,Tri);At->PrimaryUV()->SetTriangle(T,Tri);
            At->PrimaryTangents()->SetTriangle(T,Tri);At->PrimaryBiTangents()->SetTriangle(T,Tri);
        }
        int32 Top=512;
        if(Loft){
            In<<Top;
            if((Top!=256&&Top!=512&&Top!=1024)||In.TotalSize()-In.Tell()<(Top*Top*4-1)*4)return;
        }
        auto Map=[&](int K){return DustwakeImages::Load(In,Top,K==0,Loft);};
        auto* Mat=UMaterialInstanceDynamic::Create(Base,Yard);
        Mat->SetTextureParameterValue(TEXT("Base Texture"),Map(0));
        Mat->SetTextureParameterValue(TEXT("BNormal"),Map(1));
        Mat->SetTextureParameterValue(TEXT("MRA"),Map(2));
        Mat->SetVectorParameterValue(TEXT("Paint Tint"),FLinearColor::White);
        Mat->SetScalarParameterValue(TEXT("MetalPaintMetallic"),.18f);
        Mat->SetScalarParameterValue(TEXT("MetalPaintRoughness"),.79f);
        auto Put=[&](double X,double Y,double Z,double Angle,double Scale=1.){
            auto* Model=NewObject<UDynamicMeshComponent>(Yard);
            Model->SetupAttachment(Yard->GetRootComponent());Model->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Model->SetGenerateOverlapEvents(false);Model->SetCanEverAffectNavigation(false);
            Model->SetDeferredCollisionUpdatesEnabled(true,false);
            Model->SetTangentsType(EDynamicMeshComponentTangentsMode::ExternallyProvided);
            Model->SetMesh(FDynamicMesh3(Shape));Model->SetMaterial(0,Mat);
            Model->SetRelativeTransform(FTransform(FRotator(0,Angle,0),FVector(X,Y,Z),FVector(Scale)));
            Model->SetCullDistance(Loft?11800:5520);Model->SetCastShadow(true);Model->RegisterComponent();++Placed;
        };
        if(Loft){Put(0,0,0,0);continue;}
        switch(Id){
        case 0:Put(-8260,407,1,-29); break;
        case 1:Put(-10005,-358,0,33);Put(-9981,-425,0,160);Put(-8319,482,1,-51);Put(-6530,-340,0,80);break;
        case 2:Put(-8614,-481,1,18);break;
        case 3:Put(-8190,438,0,-49);break;
        case 4:Put(-6590,-440,0,71);Put(-7040,546,0,-72);break;
        }
    }
    UE_LOG(LogTemp,Display,TEXT("STATION loft=%d props=%d images=%d bytes=%lld"),int(Loft),Placed,Count*3,In.Tell());
}
}
