// The clothes from the new workshop, and what one can read from them.
#include "stage.h"
#include "Crew.h"
#include "Forged.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/PoseableMeshComponent.h"
#include <set>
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
    for(int i=0;i<7;i++){auto* M=R.Man(i);EXPECT(M->GetMesh()->GetSkeletalMeshAsset()&&M->GetMesh()->GetSkeletalMeshAsset()->GetName()==TEXT("SK_Courier_Torso"));EXPECT(M->CrewId==Crew[i]);Flag.push_back(Says(M->GetMesh(),L"Band"));Coat.push_back(Says(M->GetMesh(),L"Dye"));All+=Text("%d: %.2f %.2f %.2f  ",M->CrewId,Flag[i].R,Flag[i].G,Flag[i].B);}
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
// The body is made of parts. All of them follow the coat: the same bones, the same skin, the same box, so nothing can drift apart or vanish by itself.
TEST(dress_parts_follow_the_coat){
    Raid R(NM_ListenServer,false,TEXT("?Bots=0"));R.Join(true);R.Join(false);R.Run(.6);R.Man(0)->Enter(0,0,0,1,0,false);R.Man(1)->Enter(0,3,0,2,0,false);R.Run(.4);auto* M=R.Man(1);
    EXPECT(M->Garb.Num()>=9);auto* Lead=M->GetMesh();std::string All;int Found=0;
    for(auto& P:M->Garb)if(P){
        Found++;All+=Bench::Narrow(*P->GetSkeletalMeshAsset()->GetName())+" ";
        EXPECT(P->Bones_()==Lead);EXPECT(P->GetAttachParent()==Lead);EXPECT(P->bUseAttachParentBound);EXPECT(P->GetCollisionEnabled()==ECollisionEnabled::NoCollision);
        EXPECT(P->GetSkinnedAsset()->GetRefSkeleton().GetNum()==Lead->GetSkinnedAsset()->GetRefSkeleton().GetNum());
        for(const TCHAR* Bone:{TEXT("hand_r"),TEXT("foot_l"),TEXT("head")})EXPECT(FVector::Dist(P->GetSocketTransform(Bone).GetLocation(),Lead->GetSocketTransform(Bone).GetLocation())<.001);
        if(P->GetSkeletalMeshAsset()->GetName().StartsWith(TEXT("SK_Courier_")))EXPECT(P->GetMaterial(0)==Lead->GetMaterial(0));
    }
    EXPECT(Found>=9);EXPECT(Lead->BoundsScale>2.7f);Note=All;
}
// Everybody can see how much somebody can carry, and what is on their chest. Whoever looks through the eyes of a courier does not see that courier.
TEST(dress_gear_can_be_seen){
    auto Worn=[](ARunner* M){std::set<std::string> S;for(auto& P:M->Garb)if(P&&P->IsVisible())S.insert(Bench::Narrow(*P->GetSkeletalMeshAsset()->GetName().Mid(3)));return S;};
    Raid R(NM_ListenServer,false,TEXT("?Bots=0"));R.Join(true);for(int i=0;i<4;i++)R.Join(false);R.Run(.6);
    R.Man(0)->Enter(0,3,0,1,0,false);for(int i=1;i<5;i++)R.Man(i)->Enter(i-1,i-1,0,1+i%3,0,false);R.Run(.5);std::string All;
    for(int i=1;i<5;i++){
        const auto S=Worn(R.Man(i));const int Pack=i-1;EXPECT(R.Man(i)->GetMesh()->IsVisible());
        for(const char* Always:{"Courier_Head","Courier_Sleeves","Courier_Trousers","Courier_Boots","Courier_Harness","Courier_Pack","Courier_Pockets","Courier_Wireless"})EXPECT(S.count(Always));     // the pouches cover a hole in the sack, and the wireless one in a pouch
        EXPECT(S.count("Courier_Roll")==size_t(Pack==1));
        EXPECT(S.count("Plates_Mattress")==size_t(Pack>=2));EXPECT(S.count("Plates_Stretcher")==size_t(Pack>=3));       // the blanket makes room for the mattress
        const char* Names[]={"Plates_Light","Plates_Middle","Plates_Heavy","Plates_Bell"};int Plates=0;for(auto* Name:Names)Plates+=int(S.count(Name));EXPECT(Plates==1);EXPECT(S.count(Names[i-1]));
        All+=Text("size %d: %d parts, %d plate; ",Pack,int(S.size()),Plates);
    }
    R.Man(0)->ThirdPerson=false;R.Run(1);EXPECT(!R.Man(0)->GetMesh()->IsVisible());EXPECT(Worn(R.Man(0)).empty());      // the one at the keyboard looks out of the hood
    R.Man(0)->ThirdPerson=true;R.Run(1);EXPECT(R.Man(0)->GetMesh()->IsVisible());EXPECT(Worn(R.Man(0)).size()>=9);R.Man(0)->ThirdPerson=false;R.Run(1);EXPECT(Worn(R.Man(0)).empty());
    R.Man(2)->Finish(false);R.Run(.2);EXPECT(Worn(R.Man(2)).empty());                    // and whoever has left leaves no boots behind
    Note=All;
}
// In front of the mirror one sees what one owns now, not what one wore last time.
TEST(dress_mirror_shows_what_one_owns){
    Raid R(NM_ListenServer,false,TEXT("?Bots=0"));auto* P=R.Join(true);R.Run(.6);auto* M=R.Man(0);P->Profile->Pockets=0;P->Profile->Armor=0;P->Page(7);R.Run(.5);
    auto Has=[&](const TCHAR* Name){for(auto& G:M->Garb)if(G&&G->GetSkeletalMeshAsset()->GetName()==Name)return G->IsVisible();return false;};
    EXPECT(M->GetMesh()->IsVisible());EXPECT(Has(TEXT("SK_Courier_Boots")));EXPECT(!Has(TEXT("SK_Courier_Roll")));
    P->Profile->Pockets=1;R.Run(.2);EXPECT(Has(TEXT("SK_Courier_Pockets")));EXPECT(Has(TEXT("SK_Courier_Roll")));EXPECT(!Has(TEXT("SK_Plates_Mattress")));
    P->Profile->Pockets=3;R.Run(.2);EXPECT(!Has(TEXT("SK_Courier_Roll")));EXPECT(Has(TEXT("SK_Plates_Mattress")));EXPECT(Has(TEXT("SK_Plates_Stretcher")));EXPECT(Has(TEXT("SK_Courier_Wireless")));
    P->Page(1);R.Run(.3);EXPECT(!Has(TEXT("SK_Courier_Boots")));
}
// The strip of paint on the plate has the colour of the crew, for whichever of the four somebody wears. The coat's dye does not touch it.
TEST(dress_plate_has_the_colour_of_the_crew){
    Raid R(NM_ListenServer,false,TEXT("?Bots=0"));R.Join(true);for(int i=0;i<8;i++)R.Join(false);R.Run(.6);
    for(int i=1;i<9;i++)R.Man(i)->Enter((i-1)%4,(i-1)%4,i%3,1+(i-1)/4*2,0,false);R.Run(.5);std::string All;
    for(int i=1;i<9;i++){
        auto* M=R.Man(i);const auto Arm=Says(M->GetMesh(),L"Band");EXPECT(Arm.R>0);int Seen=0;
        for(auto& P:M->Garb)if(P&&P->IsVisible()&&P->GetSkeletalMeshAsset()->GetName().StartsWith(TEXT("SK_Plates_"))){
            const auto On=Says(P,L"Band");Seen++;EXPECT(Apart(Arm,On)<.001f);EXPECT(Forged::Skin(P)!=Forged::Skin(M->GetMesh()));
            All+=Text("%s crew %d %.2f %.2f %.2f; ",Bench::Narrow(*P->GetSkeletalMeshAsset()->GetName().Mid(10)).c_str(),M->CrewId,On.R,On.G,On.B);
        }
        const int Size=(i-1)%4;EXPECT(Seen==1+int(Size>=2)+int(Size>=3));
    }
    Note=All;
}
