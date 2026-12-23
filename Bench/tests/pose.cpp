// Writes down how the hands really hold the guns in first person, for the workshop: gloves and sleeves are cut in this pose
// (Art/Milestone1/Atelier/arms_crew.cpp). Saved/Crew/hold.pose: every joint in the space of the arms, and the gun as the last "joint".
#include "stage.h"
#include "Works.h"
#include <cstdio>
#include <filesystem>
using namespace Stage;
TEST(pose_of_the_hands_for_the_workshop){
    Raid R(NM_ListenServer,true);auto* P=R.Join(true);R.Run(.6);P->Pick(0);R.Run(.8);auto* M=R.Man(0);
    for(TActorIterator<ASentry> I(R.W);I;++I)I->Hull=0;
    M->SetActorLocation(FVector(-6300,0,96));P->SetControlRotation(FRotator(0,0,0));R.Run(3);
    EXPECT(M->Arms&&M->ViewGear);
    const auto& T=M->Arms->GetComponentSpaceTransforms();const auto& Sk=M->Arms->GetSkinnedAsset()->GetRefSkeleton();
    EXPECT(T.Num()==Sk.GetNum()&&T.Num()>80);
    std::filesystem::create_directories("Saved/Crew");
    FILE* F=fopen("Saved/Crew/hold.pose","wb");const int32 H[2]={0,T.Num()+1};fwrite(H,4,2,F);
    auto Put=[&](const char* Name,const FTransform& X){char N[32]={};strncpy(N,Name,31);const FQuat Q=X.GetRotation();const FVector L=X.GetLocation();const float V[7]={float(Q.X),float(Q.Y),float(Q.Z),float(Q.W),float(L.X),float(L.Y),float(L.Z)};fwrite(N,1,32,F);fwrite(V,4,7,F);};
    for(int32 i=0;i<T.Num();i++)Put(Bench::Narrow(*Sk.GetBoneName(i).ToString()).c_str(),T[i]);
    const FTransform Gun=M->ViewGear->GetComponentTransform().GetRelativeTransform(M->Arms->GetComponentTransform());Put("gun",Gun);fclose(F);
    const FVector L=T[Sk.FindBoneIndex(TEXT("hand_l"))].GetLocation(),E=T[Sk.FindBoneIndex(TEXT("lowerarm_l"))].GetLocation(),Eye=P->PlayerCameraManager->View_.Location,O=M->Arms->GetComponentTransform().InverseTransformPosition(Eye);
    char B[300];snprintf(B,300,"left wrist %.1f %.1f %.1f, elbow %.1f %.1f %.1f, gun %.1f %.1f %.1f, eye %.1f %.1f %.1f",L.X,L.Y,L.Z,E.X,E.Y,E.Z,Gun.GetLocation().X,Gun.GetLocation().Y,Gun.GetLocation().Z,O.X,O.Y,O.Z);Note=B;
}
