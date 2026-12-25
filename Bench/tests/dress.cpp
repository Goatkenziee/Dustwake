// The clothes from the new workshop, and what one can read from them.
#include "stage.h"
#include "Crew.h"
#include "Forged.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/PoseableMeshComponent.h"
using namespace Stage;
namespace{
FLinearColor Says(UMeshComponent* On,const wchar_t* What){auto* S=Forged::Skin(On);if(!S)return{-1,-1,-1,-1};auto It=S->Vectors_.find(What);return It==S->Vectors_.end()?FLinearColor(-1,-1,-1,-1):It->second;}
float Strong(UMeshComponent* On){auto* S=Forged::Skin(On);auto It=S->Scalars_.find(L"Power");return It==S->Scalars_.end()?-1.f:It->second;}
float Apart(FLinearColor A,FLinearColor B){return FMath::Max3(FMath::Abs(A.R-B.R),FMath::Abs(A.G-B.G),FMath::Abs(A.B-B.B));}
}
// Everybody wears the new coat. Crew mates have the same colour on the arm and on the pack, every other crew has another one. The coat itself is one's own choice.
TEST(dress_says_which_crew){
    Raid R(NM_ListenServer,false,TEXT("?Bots=0"));R.Join(true);for(int i=0;i<6;i++)R.Join(false);R.Run(.6);
    const int Crew[]={1,1,2,3,4,5,6};for(int i=0;i<7;i++)R.Man(i)->Enter(0,0,i%3,Crew[i],0,false);R.Run(.5);
    std::string All;std::vector<FLinearColor> Flag,Coat;
    for(int i=0;i<7;i++){auto* M=R.Man(i);EXPECT(M->GetMesh()->GetSkeletalMeshAsset()&&M->GetMesh()->GetSkeletalMeshAsset()->GetName()==TEXT("SK_Courier_Body"));EXPECT(M->CrewId==Crew[i]);Flag.push_back(Says(M->GetMesh(),L"Band"));Coat.push_back(Says(M->GetMesh(),L"Dye"));All+=Text("%d: %.2f %.2f %.2f  ",M->CrewId,Flag[i].R,Flag[i].G,Flag[i].B);}
    for(int i=0;i<7;i++)for(int k=0;k<i;k++){const float D=Apart(Flag[i],Flag[k]);if(Crew[i]==Crew[k])EXPECT(D<.001f);else EXPECT(D>.35f);if(i%3!=k%3)EXPECT(Apart(Coat[i],Coat[k])>.1f);else EXPECT(Apart(Coat[i],Coat[k])<.001f);}
    EXPECT(Apart(Says(R.Man(0)->Arms,L"Dye"),Coat[0])<.001f);                 // one's own sleeves are of the same cloth
    Note=All;
}
// The lamp on the pack: amber while its owner is well, red when they are hurt, and stronger with every jar.
TEST(dress_the_lamp_tells){
    Raid R(NM_ListenServer,false,TEXT("?Bots=0"));R.Join(true);R.Join(false);R.Run(.6);R.Man(0)->Enter(0,0,0,1,0,false);R.Man(1)->Enter(0,0,0,2,0,false);R.Run(.4);auto* M=R.Man(1);
    const auto Well=Says(M->GetMesh(),L"Core");const float Empty=Strong(M->GetMesh());M->Hp=20;R.Run(.1);const auto Hurt=Says(M->GetMesh(),L"Core");M->Hp=100;M->Carried=3;R.Run(.1);const float Two=Strong(M->GetMesh());const auto Again=Says(M->GetMesh(),L"Core");
    EXPECT(Well.G>.4f);EXPECT(Hurt.G<.2f);EXPECT(Hurt.R>.9f);EXPECT(Apart(Well,Again)<.001f);EXPECT(Two>Empty+1);
    Note=Text("well %.2f %.2f %.2f, hurt %.2f %.2f %.2f, empty %.2f, two jars %.2f",Well.R,Well.G,Well.B,Hurt.R,Hurt.G,Hurt.B,Empty,Two);
}
// The lamp one carries sits on the strap, not inside the chest and not in the air: in front of the coat, left of the middle, below the chin.
TEST(dress_the_torch_sits_on_the_strap){
    Raid R(NM_ListenServer,false,TEXT("?Bots=0"));R.Join(true);R.Join(false);R.Run(.6);R.Man(0)->Enter(0,0,0,1,0,false);R.Man(1)->Enter(0,0,0,2,0,false);R.Run(.4);auto* M=R.Man(1);
    const FTransform Chest=M->GetMesh()->GetSocketTransform(TEXT("spine_05"));const FVector At=Chest.TransformPosition(FVector(0,25,-10.4)),L=M->GetActorTransform().InverseTransformPosition(At);const double High=L.Z+M->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    EXPECT(L.X>14&&L.X<38);EXPECT(High>118&&High<150);EXPECT(FMath::Abs(L.Y)<22);
    Note=Text("ahead %.1f, right %.1f, %.1f above the ground",L.X,L.Y,High);
}
