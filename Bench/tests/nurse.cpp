// What the hands do while they mend: do they reach where they should, do they move like hands, does the cloth really go round the arm?
#include "stage.h"
#include "Raid.h"
#include "Physic.h"
#include "Nurse.h"
#include "Carry.h"
#include "Arsenal.h"
#include <cstdio>
#include <filesystem>
using namespace Stage;
using namespace Physic;
namespace {
struct Bed{
    Raid R{NM_ListenServer,false,TEXT("?Bots=0")};ARunner *M=nullptr,*Other=nullptr;ARelayPilot* P=nullptr;
    explicit Bed(bool Two=false){
        P=R.Join(true);if(Two)R.Join(false);R.Run(.6);M=R.Man(0);M->Enter(0,0,0,1,0,false);M->ThirdPerson=false;P->Page(0);if(Two){Other=R.Man(1);Other->Enter(0,0,0,1,0,false);R.Pilots[1]->Page(0);}
        R.Run(.4);for(auto* S:R.Find<ASentry>())S->Destroy();for(auto* C:R.Find<ABoxCache>())C->Destroy();
        M->SetActorLocation(FVector(-8000,-400,100));P->SetControlRotation(FRotator::ZeroRotator);if(Other)Other->SetActorLocation(FVector(-7860,-400,100));R.Run(1.2);
    }
    void Tick(){R.Run(1/60.-1e-5,1/60.);}
    void Give(int32 K){for(int32 k=0;k<Kinds;k++)M->Satchel[k]=k==K?3:0;M->Invulnerable=0;M->Hp=30;M->Due=0;M->HpDue=0;M->Buffer=0;M->Filling=0;M->PlateDue=0;}
    int32 Id(const TCHAR* Name) const{return M->Arms->GetSkinnedAsset()->GetRefSkeleton().FindBoneIndex(Name);}
    FTransform Mine(const TCHAR* Name) const{return M->Arms->GetComponentSpaceTransforms()[Id(Name)];}                         // in one's own eyes
    FTransform Body(const TCHAR* Name) const{return M->GetMesh()->GetComponentSpaceTransforms()[M->GetMesh()->GetBoneIndex(Name)];}      // as others see it
};
const FTransform Eye(FQuat(FVector::UpVector,HALF_PI),FVector(0,8,163));
FTransform Thing(const FTransform& Hand,int32 Which){return Carry::OnThing(Which).Wrist().Inverse()*Hand;}
double Angle(const FVector& Elbow,const FVector& Wrist,const FVector& P,double& Far){
    const FVector A=(Elbow-Wrist).GetSafeNormal(),U=(FVector::UpVector-A*(A|FVector::UpVector)).GetSafeNormal(),O=A^U,D=P-Wrist-A*((P-Wrist)|A);Far=D.Length();return std::atan2(D|O,D|U);
}
}
// The roll goes round the forearm as often as the clock says, never through it, and the hand is where it wants to be.
TEST(nurse_the_cloth_goes_round){
    std::string All;
    for(int32 K:{Strip,Dressing,Field}){
        Bed T;T.Give(K);T.M->Act(60+K);EXPECT(T.M->Tending==K+1);const auto W=Wind(K);double Sum=0,Last=0,Near=99,Far=0,Miss=0;bool On=false;int Most=0;
        while(T.M->Tending){
            T.Tick();const auto& N=*T.M->Nurse;if(!T.M->Tending)break;const FTransform E=T.Mine(TEXT("lowerarm_r")),H=T.Mine(TEXT("hand_r")),L=T.Mine(TEXT("hand_l"));
            double D=0;const double A=Angle(Eye.InverseTransformPosition(E.GetLocation()),Eye.InverseTransformPosition(H.GetLocation()),Eye.InverseTransformPosition(Thing(L,1).GetLocation()),D);
            if(N.T>.12f&&N.T<.9f&&T.M->Feel.Tend>.98f)Miss=std::max(Miss,FVector::Dist(L.GetLocation(),(N.Left(true,Eye.InverseTransformPosition(E.GetLocation()),Eye.InverseTransformPosition(H.GetLocation()))*Eye).GetLocation()));
            if(N.T>W.From&&N.T<W.To){if(On)Sum+=std::remainder(A-Last,2*PI);On=true;Last=A;Near=std::min(Near,D);Far=std::max(Far,D);}
            Most=std::max(Most,int(N.Laid()));
        }
        const std::string S=Text("%s: %.2f turns, the roll %.1f to %.1f cm from the bone, the hand misses its place by %.1f cm, %d turns laid",TCHAR_TO_UTF8(Of(K).Name),Sum/(2*PI),Near,Far,Miss,Most);printf("  %s\n",S.c_str());All+=(All.empty()?"":"; ")+S;
        EXPECT_NEAR(Sum/(2*PI),W.Turns,.12);EXPECT(Near>7.9);EXPECT(Far<14);EXPECT(Miss<1.6);EXPECT(Most==W.Turns);EXPECT(T.M->Bands==1);
    }
    Note=All;
}
// No hand is faster than a hand, nothing comes so close to the eye that the lens would cut into it, and no finger jumps.
TEST(nurse_they_move_like_hands){
    for(int32 K:{Strip,Dressing,Field,Stim,Spray,Cell}){
        Bed T;T.Give(K);T.M->Act(60+K);const char* Side[2]={"right","left"};const TCHAR* Hand[2]={TEXT("hand_r"),TEXT("hand_l")};const TCHAR* Tip[2]={TEXT("middle_03_r"),TEXT("middle_03_l")};
        FTransform Was[2];FVector Finger[2];double Fast[2]={},Spin[2]={},Jump[2]={},Face=99,At[2]={};bool On=false;std::string Where;
        for(int32 i=0;i<230;i++){
            T.Tick();const auto& All=T.M->Arms->GetComponentSpaceTransforms();if(!T.M->Arms->IsVisible())continue;
            for(int k=0;k<2;k++){
                const FTransform H=T.Mine(Hand[k]);const FVector F=H.InverseTransformPosition(T.Mine(Tip[k]).GetLocation());
                if(On){const double V=FVector::Dist(H.GetLocation(),Was[k].GetLocation());if(V>Fast[k]){Fast[k]=V;At[k]=T.M->Nurse->T;}Spin[k]=std::max(Spin[k],FMath::RadiansToDegrees(H.GetRotation().AngularDistance(Was[k].GetRotation())));Jump[k]=std::max(Jump[k],FVector::Dist(F,Finger[k]));}
                Was[k]=H;Finger[k]=F;
            }
            On=true;if(T.M->Tending)for(const TCHAR* Name:{TEXT("hand_r"),TEXT("hand_l"),TEXT("middle_03_l"),TEXT("index_01_l"),TEXT("lowerarm_twist_01_l")})if(const int32 b=T.Id(Name);b>=0)Face=std::min(Face,FVector::Dist(All[b].GetLocation(),FVector(0,8,163)));
        }
        for(int k=0;k<2;k++){printf("  %-14s %-5s %.1f cm in a sixtieth (at %.2f), turns %.0f degrees, fingers %.1f cm\n",TCHAR_TO_UTF8(Of(K).Name),Side[k],Fast[k],At[k],Spin[k],Jump[k]);EXPECT(Fast[k]<8);EXPECT(Spin[k]<34);EXPECT(Jump[k]<3.2);}
        printf("  %-14s nothing closer to the eye than %.1f cm\n",TCHAR_TO_UTF8(Of(K).Name),Face);EXPECT(Face>10);
    }
}
// Others see the same thing, in front of the chest, and both arms are long enough for it.
TEST(nurse_as_others_see_it){
    for(int32 K:{Dressing,Stim,Spray,Cell}){
        Bed T;T.Give(K);T.M->Act(60+K);double Miss=0,Close=99,High=-999,Low=999;
        for(int32 i=0;i<150&&T.M->Tending;i++){
            T.Tick();const auto& N=*T.M->Nurse;if(T.M->Feel.Tend<.98f||(K!=Spray&&(N.T<.14f||N.T>.88f)))continue;
            const FVector S=T.Body(TEXT("spine_04")).GetLocation(),Neck=T.Body(TEXT("neck_01")).GetLocation(),L=T.Body(TEXT("hand_l")).GetLocation(),E=T.Body(TEXT("lowerarm_r")).GetLocation(),H=T.Body(TEXT("hand_r")).GetLocation();
            High=std::max(High,L.Z-Neck.Z);Low=std::min(Low,L.Z-Neck.Z);Close=std::min(Close,FVector::Dist2D(L,S));(void)E;(void)H;
            // The wound: does the roll go round this arm as well?
            if(K==Dressing&&N.T>.25f&&N.T<.78f){double D=0;const FQuat Q=T.M->GetMesh()->GetComponentQuat();(void)Q;Angle(E,H,Thing(T.Body(TEXT("hand_l")),1).GetLocation(),D);Miss=std::max(Miss,std::fabs(D-11.3));}
        }
        printf("  %-14s the left hand from %.0f to %.0f cm above the neck, %.0f cm from the spine at least, %.1f cm off its way round the arm\n",TCHAR_TO_UTF8(Of(K).Name),Low,High,Close,Miss);EXPECT(Close>14);EXPECT(High<14);EXPECT(Miss<2.4);
    }
}
// Afterwards both hands are at the gun again, and the bandage stays where it is until the raid is over.
TEST(nurse_and_then_back_to_the_gun){
    Bed T;T.Give(Dressing);T.M->Act(60+Dressing);int32 Seen=0;while(T.M->Tending){T.Tick();if(T.M->Tending)Seen=std::max(Seen,T.M->Nurse->Laid());}
    double t=0;for(;t<1&&T.M->Feel.Tend>.35f;t+=1/60.)T.Tick();EXPECT(t<.2);for(int i=0;i<40;i++)T.Tick();
    EXPECT(T.M->ViewGear->IsVisible());EXPECT(T.M->Nurse->Kind<0);EXPECT(Seen==3);
    const FTransform Gun=T.M->ViewGear->GetComponentTransform().GetRelativeTransform(T.M->Arms->GetComponentTransform());
    for(int k=0;k<2;k++){const double D=FVector::Dist(T.Mine(k?TEXT("hand_l"):TEXT("hand_r")).GetLocation(),(k?Carry::OnFore(T.M->GunId()):Carry::OnGrip()).Wrist().GetLocation()*1.+FVector::ZeroVector);(void)D;EXPECT(FVector::Dist(T.Mine(k?TEXT("hand_l"):TEXT("hand_r")).GetLocation(),Gun.TransformPosition((k?Carry::OnFore(T.M->GunId()):Carry::OnGrip()).Wrist().GetLocation()))<1.4);}
    // Somebody interrupts it: the hands come back, and no bandage counts.
    T.Give(Field);T.M->Act(60+Field);for(int i=0;i<70;i++)T.Tick();T.M->Act(69);for(int i=0;i<45;i++)T.Tick();EXPECT(T.M->Bands==1);EXPECT(T.M->Nurse->Kind<0);EXPECT(T.M->Has(Field)==3);
    Note=Text("%.2f s until the gun is ready again",t);
}
// Hands on somebody who lies on the floor: one kneels, both hands go there, and with a spike the left one holds it up until the coil is full.
TEST(nurse_for_somebody_else){
    for(int With:{0,1}){
        Bed T(true);for(int32 k=0;k<Kinds;k++)T.M->Satchel[k]=0;T.M->Satchel[Spike]=uint8(With);T.Other->Invulnerable=0;T.Other->TakeHit(5000,nullptr);T.R.Run(.4);EXPECT(T.Other->Fading>0);
        const FVector To=T.Other->GetActorLocation()-T.M->GetActorLocation();T.P->SetControlRotation(To.Rotation());T.R.Run(.1);
        T.R.Press(T.P,EKeys::E);double Low=999,High=-999;int32 What=-1;double t=0;
        for(;t<6&&T.Other->Fading>0;t+=1/60.){T.Tick();if(T.M->Feel.Tend>.98f){What=T.M->Nurse->Kind;const double Z=T.Mine(TEXT("hand_l")).GetLocation().Z-163;Low=std::min(Low,Z);High=std::max(High,Z);}}
        const bool Knees=T.M->bIsCrouched;T.R.Release(T.P,EKeys::E);printf("  %s: %.1f s, the left hand from %.0f to %.0f cm below the eye, on the knees: %s\n",With?"with a spike":"by hand",t,-High,-Low,Knees?"yes":"no");
        EXPECT(T.Other->Fading<=0);EXPECT(What==(With?FNurse::Heart:FNurse::Hands));EXPECT(Knees);T.R.Run(.8);EXPECT(T.M->Nurse->Kind<0);EXPECT(!T.M->bIsCrouched);
    }
}
// For the workshop: the arms in the middle of a dressing, so that the cloth can be cut and looked at where it is seen (Art/Milestone1/Atelier/meds.cpp).
TEST(nurse_pose_for_the_workshop){
    Bed T;T.Give(Dressing);T.M->Act(60+Dressing);while(T.M->Tending&&T.M->Nurse->T<.86f)T.Tick();
    std::filesystem::create_directories("Saved/Crew");const auto& P=T.M->Arms->GetComponentSpaceTransforms();const auto& Sk=T.M->Arms->GetSkinnedAsset()->GetRefSkeleton();
    if(FILE* F=fopen("Saved/Crew/mend.pose","wb")){
        const int32 H[2]={0,P.Num()+1};fwrite(H,4,2,F);auto Put=[&](const char* Name,const FTransform& X){char N[32]={};strncpy(N,Name,31);const FQuat Q=X.GetRotation();const FVector L=X.GetLocation();const float V[7]={float(Q.X),float(Q.Y),float(Q.Z),float(Q.W),float(L.X),float(L.Y),float(L.Z)};fwrite(N,1,32,F);fwrite(V,4,7,F);};
        for(int32 i=0;i<P.Num();i++)Put(Bench::Narrow(*Sk.GetBoneName(i).ToString()).c_str(),P[i]);Put("gun",FTransform(FVector(0,0,-200)));fclose(F);
    }
    const FTransform Fore=T.Mine(TEXT("lowerarm_r"));const FVector Place=Fore.GetLocation()+(T.Mine(TEXT("hand_r")).GetLocation()-Fore.GetLocation())*.5,To=(FVector(0,8,163)-Place).GetSafeNormal(),In=Fore.InverseTransformVectorNoScale(To);
    Note=Text("from the middle of the forearm the eye is at %.0f degrees round it (y to z), %.0f cm away",FMath::RadiansToDegrees(std::atan2(In.Z,In.Y)),FVector::Dist(FVector(0,8,163),Place));EXPECT(P.Num()>80);
}
