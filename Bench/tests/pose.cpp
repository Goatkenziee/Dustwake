// Writes down how the hands really hold the guns in first person, for the workshop: gloves and sleeves are cut in this pose
// (Art/Milestone1/Atelier/arms_crew.cpp). Saved/Crew/hold_<gun>.pose: every joint in the space of the arms, and the gun as the last "joint". hold.pose is the first gun.
#include "stage.h"
#include "Works.h"
#include "Carry.h"
#include <cstdio>
#include <filesystem>
using namespace Stage;
static const struct{const char* Set;int32 Act;}Guns[]={{"timmy",13},{"cinder",10},{"vespers",11},{"knell",12},{"wren",15},{"rush",17},{"oxide",18},{"shrike",47},{"tocsin",48},{"litany",49},{"prism",50},{"vigil",51},{"harrow",52},{"compline",53}};
template<class C> static void Write(const std::string& Path,const C& Body,const FTransform& Gun){
    const auto& T=Body.GetComponentSpaceTransforms();const auto& Sk=Body.GetSkinnedAsset()->GetRefSkeleton();
    FILE* F=fopen(Path.c_str(),"wb");const int32 H[2]={0,T.Num()+1};fwrite(H,4,2,F);
    auto Put=[&](const char* Name,const FTransform& X){char N[32]={};strncpy(N,Name,31);const FQuat Q=X.GetRotation();const FVector L=X.GetLocation();const float V[7]={float(Q.X),float(Q.Y),float(Q.Z),float(Q.W),float(L.X),float(L.Y),float(L.Z)};fwrite(N,1,32,F);fwrite(V,4,7,F);};
    for(int32 i=0;i<T.Num();i++)Put(Bench::Narrow(*Sk.GetBoneName(i).ToString()).c_str(),T[i]);
    Put("gun",Gun);fclose(F);
}
TEST(pose_of_the_hands_for_the_workshop){
    Raid R(NM_ListenServer,true);auto* P=R.Join(true);R.Run(.6);P->Pick(0);R.Run(.8);auto* M=R.Man(0);
    for(TActorIterator<ASentry> I(R.W);I;++I)I->Hull=0;
    M->SetActorLocation(FVector(-6300,0,96));P->SetControlRotation(FRotator(0,0,0));
    EXPECT(M->Arms&&M->ViewGear);
    std::filesystem::create_directories("Saved/Crew");
    for(const auto& G:Guns){
        M->Act(G.Act);R.Run(3);
        const auto& T=M->Arms->GetComponentSpaceTransforms();const auto& Sk=M->Arms->GetSkinnedAsset()->GetRefSkeleton();
        EXPECT(T.Num()==Sk.GetNum()&&T.Num()>80);
        const FTransform Gun=M->ViewGear->GetComponentTransform().GetRelativeTransform(M->Arms->GetComponentTransform());
        Write(std::string("Saved/Crew/hold_")+G.Set+".pose",*M->Arms,Gun);if(&G==Guns)Write("Saved/Crew/hold.pose",*M->Arms,Gun);
        const FVector L=T[Sk.FindBoneIndex(TEXT("hand_l"))].GetLocation(),E=T[Sk.FindBoneIndex(TEXT("lowerarm_l"))].GetLocation(),Eye=P->PlayerCameraManager->View_.Location,O=M->Arms->GetComponentTransform().InverseTransformPosition(Eye);
        char B[300];snprintf(B,300,"%s: left wrist %.1f %.1f %.1f, elbow %.1f %.1f %.1f, gun %.1f %.1f %.1f, eye %.1f %.1f %.1f",G.Set,L.X,L.Y,L.Z,E.X,E.Y,E.Z,Gun.GetLocation().X,Gun.GetLocation().Y,Gun.GetLocation().Z,O.X,O.Y,O.Z);Note=B;printf("  %s\n",B);
        // Both hands are closed on this gun: wrists where the workshop found them, and the ends of the fingers at the metal.
        for(int32 Side=0;Side<2;Side++){
            const auto& K=Side?Carry::OnFore(M->GunId()):Carry::OnGrip();const TCHAR* S=Side?TEXT("l"):TEXT("r");
            const FTransform W=T[Sk.FindBoneIndex(FName(*FString::Printf(TEXT("hand_%s"),S)))];
            EXPECT(FVector::Dist(W.GetLocation(),Gun.TransformPosition(K.Wrist().GetLocation()))<1.2);
            for(const TCHAR* Name:{TEXT("middle"),TEXT("ring")}){
                const FVector Tip=Gun.InverseTransformPosition(T[Sk.FindBoneIndex(FName(*FString::Printf(TEXT("%s_03_%s"),Name,S)))].GetLocation());
                const double Off=Side?std::hypot(Tip.Y,Tip.Z-3.):std::hypot(Tip.X-(.75+.27*(Tip.Z+1)),Tip.Y);
                snprintf(B,300,"%s, %s hand: the last joint of the %s finger is %.1f cm from the middle",G.Set,Side?"left":"right",Bench::Narrow(Name).c_str(),Off);Note=B;printf("  %s\n",B);EXPECT(Off<(Side?6.8:4.2));      // the fore-end of the shotgun is a thick one
            }
        }
    }
}
// The whole body as others see it, for the tailor (crew_courier.cpp): standing with the gun across the chest, aiming, on a run, crouched, with empty arms.
TEST(pose_of_the_body_for_the_workshop){
    Raid R(NM_ListenServer,true);auto* P=R.Join(true);R.Run(.6);P->Pick(0);R.Run(.8);auto* M=R.Man(0);for(TActorIterator<ASentry> I(R.W);I;++I)I->Hull=0;
    M->ThirdPerson=true;M->SetActorLocation(FVector(-6300,0,96));P->SetControlRotation(FRotator(0,0,0));M->Act(13);R.Run(3);std::filesystem::create_directories("Saved/Crew");
    auto Keep=[&](const char* Name){
        auto* B=M->GetMesh();Write(std::string("Saved/Crew/")+Name+".pose",*B,M->Held->GetComponentTransform().GetRelativeTransform(B->GetComponentTransform()));const auto& T=B->GetComponentSpaceTransforms();const auto& Sk=B->GetSkinnedAsset()->GetRefSkeleton();
        auto At=[&](const TCHAR* Bone){return T[Sk.FindBoneIndex(Bone)].GetLocation();};const FVector H=At(TEXT("head")),L=At(TEXT("hand_l")),Rr=At(TEXT("hand_r")),A=At(TEXT("foot_l")),C=At(TEXT("foot_r"));printf("  %-8s head %.0f %.0f %.0f, hands %.0f %.0f %.0f and %.0f %.0f %.0f, feet %.0f %.0f %.0f and %.0f %.0f %.0f\n",Name,H.X,H.Y,H.Z,L.X,L.Y,L.Z,Rr.X,Rr.Y,Rr.Z,A.X,A.Y,A.Z,C.X,C.Y,C.Z);EXPECT(H.Z>60);
    };
    Keep("stand");R.Press(P,EKeys::RightMouseButton);R.Run(1.2);Keep("aimed");R.Release(P,EKeys::RightMouseButton);R.Run(.6);
    R.Press(P,EKeys::LeftControl);R.Run(1.);Keep("stoop");R.Release(P,EKeys::LeftControl);R.Run(1.);R.Press(P,EKeys::W);R.Press(P,EKeys::LeftShift);R.Run(.9);Keep("run");R.Run(.16);Keep("run_b");R.Release(P,EKeys::W);R.Release(P,EKeys::LeftShift);R.Run(1.);
    M->Act(23);R.Run(1.6);Keep("empty");
}
// While a magazine is changed the hand never lets the fingers jump: from one picture to the next no fingertip moves on its own by more than a hand can.
TEST(pose_fingers_do_not_jump){
    Raid R(NM_ListenServer,true);auto* P=R.Join(true);R.Run(.6);P->Pick(0);R.Run(.8);auto* M=R.Man(0);
    for(TActorIterator<ASentry> I(R.W);I;++I)I->Hull=0;
    M->SetActorLocation(FVector(-6300,0,96));P->SetControlRotation(FRotator(0,0,0));
    for(const auto& G:Guns){
        M->Act(G.Act);R.Run(2);M->Magazine=1;M->Act(4);
        const auto& Sk=M->Arms->GetSkinnedAsset()->GetRefSkeleton();const int32 Hand=Sk.FindBoneIndex(TEXT("hand_l")),Tip=Sk.FindBoneIndex(TEXT("middle_03_l"));
        FVector Last=FVector::ZeroVector,Wrist=FVector::ZeroVector;double Worst=0,Swing=0;
        for(int32 k=0;k<90;k++){R.Run(1/30.);const auto& T=M->Arms->GetComponentSpaceTransforms();const FVector L=T[Hand].InverseTransformPosition(T[Tip].GetLocation()),W=T[Hand].GetLocation();if(k){Worst=std::max(Worst,FVector::Dist(L,Last));Swing=std::max(Swing,FVector::Dist(W,Wrist));}Last=L;Wrist=W;}
        char B[200];snprintf(B,200,"%s: finger %.1f cm, wrist %.1f cm in one picture",G.Set,Worst,Swing);Note=B;printf("  %s\n",B);
        EXPECT(Worst<3.2);EXPECT(Swing<16);
    }
}
