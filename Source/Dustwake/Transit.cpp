#include "Foundry.h"
#include "Animation/AnimSequence.h"
#include "Animation/Skeleton.h"
void UTransitMesh::BeginTransition(float Seconds){
    if(!GetWorld())return;
    PreviousPose=GetComponentSpaceTransforms();
    Started=GetWorld()->GetTimeSeconds();BlendSeconds=Seconds;
}

// Blend the two poses in joint space. A chain thus keeps its segment lengths.
void UTransitMesh::Settle(TArray<FTransform>& Pose,const FReferenceSkeleton& Sk){
    const double Now=GetWorld()->GetTimeSeconds();
    if(PreviousPose.Num()!=Pose.Num()||Started<0||Now-Started>=BlendSeconds)return;
    const float W=FMath::SmoothStep(0.f,BlendSeconds,float(Now-Started));
    for(int i=Pose.Num()-1;i>=0;i--){
        const int p=Sk.GetParentIndex(i);
        const FTransform A=p<0?PreviousPose[i]:PreviousPose[i].GetRelativeTransform(PreviousPose[p]);
        const FTransform B=p<0?Pose[i]:Pose[i].GetRelativeTransform(Pose[p]);
        Pose[i].Blend(A,B,W);
    }
    for(int i=1;i<Pose.Num();++i)if(Sk.GetParentIndex(i)>=0)Pose[i]*=Pose[Sk.GetParentIndex(i)];
}
void UTransitMesh::FinalizeBoneTransform(){
    auto* Owner=Cast<ARunner>(GetOwner());
    auto* Host=Cast<ASentry>(GetOwner());
    auto* Asset=GetSkeletalMeshAsset();
    auto& Pose=GetEditableComponentSpaceTransforms();
    if((!Owner&&!Host)||!Asset||!IsInGameThread()||!GetWorld()||Pose.Num()!=Asset->GetRefSkeleton().GetNum()){
        Super::FinalizeBoneTransform();return;
    }
    const FReferenceSkeleton& Sk=Asset->GetRefSkeleton();
    const float Dt=FMath::Clamp(GetWorld()->GetDeltaSeconds(),0.f,.066f);Posed=GetWorld()->GetTimeSeconds();
    if(Host){
        Settle(Pose,Sk);HostPose(Host,Pose,Sk,Dt);
        Super::FinalizeBoneTransform();Host->PinPlace();return;
    }
    Flinch.Step(Dt);
    auto Finish=[&](){
        Flinch.Pose(Pose,Sk,Owner->TravelPhase);HoldGun(Owner,Pose,Sk);
        Super::FinalizeBoneTransform();Owner->PinPlace();
        if(Owner->Held)Owner->FitLoadout();
    };
    if(!Owner->Active){
        const auto* LocalPilot=Cast<ARelayPilot>(Owner->GetController());
        if(LocalPilot&&LocalPilot->Screen==7)Finish();
        else{Super::FinalizeBoneTransform();Owner->PinPlace();}
        return;
    }
    Settle(Pose,Sk);
    const FTransform ToWorld=GetComponentTransform();
    const auto LocalUp=ToWorld.InverseTransformVectorNoScale(FVector::UpVector);
    auto Under=[&](int Bone,int Root){while(Bone>=0&&Bone!=Root)Bone=Sk.GetParentIndex(Bone);return Bone==Root;};
    if(Owner->Fading>0){KneeBlend=ReloadStride=0;Finish();return;}
    // Keep the authored rifle reload from the waist up. Sample the legs by travel distance
    // so a reload no longer freezes the boots.
    if(Owner->Playing==7&&Owner->Clips.IsValidIndex(12)){
        ReloadStride=FMath::Lerp(ReloadStride,FMath::SmoothStep(12.f,154.f,Owner->SpeedBlend),1.f-FMath::Exp(-22.f*Dt));
        const int Sectors[]={1,9,4,10,2,11,3,12};
        const auto V=Owner->GetActorRotation().UnrotateVector(Owner->GetVelocity());
        auto* Jog=Owner->Clips[Sectors[(FMath::RoundToInt(V.Rotation().Yaw/45.)+8)%8]].Get();
        if(Jog&&Jog->GetSkeleton()&&ReloadStride>.002f){
            const int L=GetBoneIndex(TEXT("thigh_l")),R=GetBoneIndex(TEXT("thigh_r"));
            if(LegMap.Num()!=Pose.Num()){
                LegMap.Init(-1,Pose.Num());
                for(int i=1;i<Pose.Num();++i)if((L>=0&&Under(i,L))||(R>=0&&Under(i,R)))
                    LegMap[i]=Jog->GetSkeleton()->GetReferenceSkeleton().FindBoneIndex(Sk.GetBoneName(i));
            }
            const FAnimExtractContext Context(double(FMath::Frac(Owner->TravelPhase)*Jog->GetPlayLength()));
            for(int i=Pose.Num()-1;i>0;--i)if(LegMap[i]>=0){
                FTransform Local=Pose[i].GetRelativeTransform(Pose[Sk.GetParentIndex(i)]);
                FTransform Sample=FTransform::Identity;
                Jog->GetBoneTransform(Sample,FSkeletonPoseBoneIndex(LegMap[i]),Context,false);
                Local.SetRotation(FQuat::Slerp(Local.GetRotation(),Sample.GetRotation(),ReloadStride).GetNormalized());
                Pose[i]=Local;
            }
            for(int i=1;i<Pose.Num();++i)if(LegMap[i]>=0)Pose[i]*=Pose[Sk.GetParentIndex(i)];
        }
    }else ReloadStride=0;
    ApplyMovement(Owner,Pose,Sk,Dt);
    if(Owner->IsRolling()||Owner->SlideBlend>.075f){Finish();return;}
    const bool Grounded=Owner->GetCharacterMovement()->IsMovingOnGround();
    KneeBlend=FMath::FInterpTo(KneeBlend,Owner->bIsCrouched?1.f:0.f,Dt,12.f);
    const int Hip=GetBoneIndex(TEXT("pelvis"));
    const int Feet[]={GetBoneIndex(TEXT("foot_l")),GetBoneIndex(TEXT("foot_r"))};
    if(Hip<0||Feet[0]<0||Feet[1]<0){Finish();return;}
    for(int j=0;j<2;j++){
        const FVector Sole=ToWorld.TransformPosition(Pose[Feet[j]].GetLocation());
        const double Flat=Owner->GetActorLocation().Z-Owner->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
        FHitResult Hit;
        const bool Touch=Grounded&&GetWorld()->LineTraceSingleByChannel(Hit,{Sole.X,Sole.Y,Flat+39},{Sole.X,Sole.Y,Flat-42},ECC_Visibility,FCollisionQueryParams(NAME_None,false,Owner));
        float Rise=Touch?FMath::Clamp(float(Hit.Location.Z+2.-Flat),-21.f,25.f):0.f;
        const float Clock=FMath::Frac(Owner->TravelPhase+.5f*j+.013f);
        const float Contact=FMath::SmoothStep(.0f,.061f,Clock)*(1.f-FMath::SmoothStep(.148f,.311f,Clock));
        if(Touch&&Owner->SpeedBlend>50&&Owner->LandingClock<=0){
            const float Error=FMath::Clamp(float(Hit.Location.Z+13.-Sole.Z),-12.f,9.f);
            Rise=FMath::Lerp(Rise,Error,Contact);
        }
        FloorBias[j]=FMath::FInterpTo(FloorBias[j],Rise,Dt,17.f);
    }
    const double Lower=0.-FMath::Min3(0.f,FloorBias[0],FloorBias[1]);
    if(Lower>.01)for(int i=Hip;i<Pose.Num();i++)if(Under(i,Hip))Pose[i].AddToTranslation(-LocalUp*Lower);
    const FVector Forward=ToWorld.InverseTransformVectorNoScale(Owner->GetActorForwardVector());
    for(int j=0;j<2;j++){
        int End=Feet[j],Mid=Sk.GetParentIndex(End),Top=Mid>0?Sk.GetParentIndex(Mid):-1;
        if(Top<0||FMath::Abs(Lower+FloorBias[j])<.04)continue;
        const FVector A=Pose[Top].GetLocation(),B=Pose[Mid].GetLocation(),C=Pose[End].GetLocation();
        const FVector Goal=C+LocalUp*(Lower+FloorBias[j]);
        const double Thigh=(A-B).Length(),Shin=(C-B).Length();
        if(Thigh<1||Shin<1)continue;
        const FVector Axis=(Goal-A).GetSafeNormal();
        const double Span=FMath::Clamp((Goal-A).Length(),FMath::Abs(Thigh-Shin)+.1,Thigh+Shin-.1);
        const double Reach=(Thigh*Thigh+Span*Span-Shin*Shin)/(2*Span);
        const FVector Bend=(Forward-Axis*FVector::DotProduct(Axis,Forward)).GetSafeNormal();
        const FVector Knee=A+Axis*Reach+Bend*FMath::Sqrt(FMath::Max(0.,Thigh*Thigh-Reach*Reach));
        const FVector Ankle=A+Axis*Span;
        const FQuat Q1=FQuat::FindBetweenNormals((B-A).GetSafeNormal(),(Knee-A).GetSafeNormal());
        const FQuat Q2=FQuat::FindBetweenNormals((C-B).GetSafeNormal(),(Ankle-Knee).GetSafeNormal());
        for(int i=Top;i<Pose.Num();i++){
            if(!Under(i,Top))continue;
            if(Under(i,End)){Pose[i].AddToTranslation(Ankle-C);continue;}
            const bool Low=Under(i,Mid);
            const FQuat Turn=Low?Q2:Q1;
            Pose[i].SetLocation((Low?Knee:A)+Turn.RotateVector(Pose[i].GetLocation()-(Low?B:A)));
            Pose[i].SetRotation((Turn*Pose[i].GetRotation()).GetNormalized());
        }
    }
    Finish();
}

