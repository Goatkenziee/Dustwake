#include "Flinch.h"
#include "Relay.h"
#include "Carry.h"
#include "Carillon.h"
#include "Components/CapsuleComponent.h"
#include "ReferenceSkeleton.h"

void FFlinch::Hit(const FVector& Way,double High,const FVector& Off,float Force){
    // A blow from the front throws the chest back, one on the shoulder turns it, one on the skull goes to the neck.
    const double Skull=FMath::SmoothStep(.80,.87,High),Lever=FMath::Clamp((High-.36)/.42,-.55,1.),F=FMath::Min(Force,3.4f);
    const FVector Tip(-Way.Y,Way.X,0);const double Twist=FMath::Clamp((Off.X*Way.Y-Off.Y*Way.X)/22.,-1.,1.);
    BendRate+=(Tip*(3.1*Lever*(1-.55*Skull))+FVector(0,0,3.4*Twist*(1-Skull)))*F;
    NodRate+=(Tip*(1.6+8.5*Skull)+FVector(0,0,(2.+6*Skull)*Twist))*F;
    BendRate=BendRate.GetClampedToMaxSize(12.5);NodRate=NodRate.GetClampedToMaxSize(17);
}
void FFlinch::Step(float D){
    // Two springs that swing through once. In small steps, so that a slow picture does not shake it apart.
    for(float Left=FMath::Min(D,.12f);Left>1e-5f;Left-=.008f){
        const double T=FMath::Min(Left,.008f);
        BendRate+=(Bend*-(11.5*11.5)-BendRate*(2*.52*11.5))*T;Bend+=BendRate*T;
        NodRate+=(Nod*-(15.*15.)-NodRate*(2*.46*15.))*T;Nod+=NodRate*T;
    }
}
void FFlinch::Pose(TArray<FTransform>& P,const FReferenceSkeleton& Sk,double Stride) const{
    if(Still())return;
    static const FName Back[]={TEXT("spine_01"),TEXT("spine_02"),TEXT("spine_03"),TEXT("spine_04"),TEXT("spine_05")},Nape[]={TEXT("neck_01"),TEXT("neck_02"),TEXT("head")};
    // Whoever drags a leg falls onto the good one with every second step.
    const FVector Drag=FVector(-.16,.11*FMath::Sin(2*PI*Stride),.05*FMath::Sin(2*PI*Stride+1))*double(Lame),Trunk=Bend+Drag;
    auto Turned=[&](FName Bone,const FVector& By){const int32 i=Sk.FindBoneIndex(Bone);const double A=By.Size();if(i>=0&&A>1e-5)Carry::Turn(P,Sk,i,FQuat(By/A,A));};
    for(int32 i=0;i<5;i++)Turned(Back[i],Trunk*(i<2?.14:.24));
    for(int32 i=0;i<3;i++)Turned(Nape[i],Nod*.333-Drag*.25);
}
void UTransitMesh::Struck(const FVector& At,const FVector& Way,const FVector& Feet,double Tall,float Force){
    const FTransform& T=GetComponentTransform();const FVector Off=T.InverseTransformVectorNoScale(At-Feet);
    Flinch.Hit(T.InverseTransformVectorNoScale(Way),(At.Z-Feet.Z)/FMath::Max(1.,Tall),FVector(Off.X,Off.Y,0),Force);
}
void ASentry::Jar(const FVector& At,const FVector& Way,float Force){
    Blown=Way*Force;
    if(Rig){Rig->Toll(FMath::Clamp(Force*5.f,2.f,9.f)*(StepCount++%2?-1.f:1.f));return;}
    if(auto* Body=Cast<UTransitMesh>(HostBody))Body->Struck(At,Way,Feet(),176*Height(),Force);
}
void ARunner::Jar(const FVector& At,const FVector& Way,float Force){
    if(auto* Body=Cast<UTransitMesh>(GetMesh()))Body->Struck(At,Way,GetActorLocation()-FVector(0,0,GetCapsuleComponent()->GetScaledCapsuleHalfHeight()),176-55*CrouchBlend,Force);
}
