#include "Foundry.h"
#include "CrownClips.inl"
#include "IntakeGait.inl"

// Retarget source component rotations through the courier's reference hierarchy.
// FK always reconstructs translations from the target limb lengths.
void UTransitMesh::ApplyMovement(ARunner* R,TArray<FTransform>& P,const FReferenceSkeleton& Sk,float Dt)
{
    const int32 Count=P.Num();
    auto Parent=[&](int i){return Sk.GetParentIndex(i);};
    if(Targets.Num()!=Count){
        Targets.Init(-1,Count);Rest.SetNum(Count);LocalFrame.SetNum(Count);
        TArray<FTransform> Ref=Sk.GetRefBonePose();
        for(int i=0;i<Count;i++){
            if(Parent(i)>=0)Ref[i]*=Ref[Parent(i)];
            Rest[i]=Ref[i].GetRotation();
            for(int j=0;j<22;j++)if(Sk.GetBoneName(i)==CrownClips::Names[j])Targets[i]=j;
            if(Sk.GetBoneName(i)==TEXT("spine_04")||Sk.GetBoneName(i)==TEXT("spine_05"))Targets[i]=3;
            if(Sk.GetBoneName(i)==TEXT("neck_02"))Targets[i]=4;
        }
        for(int i=0;i<Count;i++){
            int K=Targets[i];
            const int Sub=K<6?-1:(K-6)%8;
            if(Sub<0||Sub==3||Sub==7)continue;
            int End=GetBoneIndex(CrownClips::Names[K+1]);
            if(End<0)continue;
            const FVector Axis=(Ref[End].GetLocation()-Ref[i].GetLocation()).GetSafeNormal();
            const FVector Goal=Sub<3?FVector(K<14?1:-1,0,0):Sub==6?FVector(0,.875,-.484):FVector(0,0,-1);
            Rest[i]=(FQuat::FindBetweenNormals(Axis,Goal.GetSafeNormal())*Rest[i]).GetNormalized();
        }
        if(FParse::Param(FCommandLine::Get(),TEXT("DustwakeTest")))UE_LOG(LogTemp,Display,TEXT("CROWN rig joints=%d mapped=%d"),Count,Count-Targets.FilterByPredicate([](int32 I){return I<0;}).Num());
    }
    LearnStance(R->Clips.IsValidIndex(0)?R->Clips[0].Get():nullptr,Sk);
    const bool Rolling=R->IsRolling();
    const float RollTime=R->RollPhase();
    const float Bank=Rolling?FMath::SmoothStep(0.f,.077f,RollTime)*(1.f-FMath::SmoothStep(.72f,1.f,RollTime)):0.f;
    auto Blend=[Dt](float A,float B,float K){return FMath::Lerp(A,B,1.f-FMath::Exp(-Dt*K));};
    const bool Ground=R->GetCharacterMovement()->IsMovingOnGround();
    GroundWeight=Blend(GroundWeight,Ground&&R->SpeedBlend>20?1.f:0.f,16.f);
    CrouchWeight=Blend(CrouchWeight,!Rolling&&R->bIsCrouched?1.f:0.f,19.f);
    SprintWeight=Blend(SprintWeight,!Rolling&&Ground?R->RunBlend:0.f,15.f);
    const float Slide=R->SlideBlend*(1.f-Bank);
    const float Low=FMath::Clamp(CrouchWeight*(1.f-Slide),0.f,1.f);
    const float Fast=SprintWeight*(1-Low)*(1.f-Slide)*(1-Bank);
    const float Phase=FMath::Frac(R->TravelPhase);
    const FVector TravelDir=R->GetVelocity().GetSafeNormal2D();
    const float Along=float(TravelDir.Dot(R->GetActorForwardVector()));
    // Weight by distance gait, not the instant sprint key. Preserve directional
    // rifle clips when strafing, backing up, crouching, or in the air.
    const float Running=GroundWeight*FMath::SmoothStep(204.f,393.f,R->SpeedBlend)
        *FMath::SmoothStep(.71f,.96f,Along)*(1-Low)*(1-Slide)*(1-Bank);
    const float Pace=FMath::SmoothStep(397.f,628.f,R->SpeedBlend);
    const auto MeshToWorld=GetComponentTransform();
    const FVector Wanted=MeshToWorld.InverseTransformVectorNoScale(R->DodgeAxis);
    const FQuat Turn(FVector::UpVector,FMath::Atan2(-Wanted.X,Wanted.Y));
    auto Read=[](const int16 Frames[][91],int K,float T){
        const float Key=48*T;
        const int I=FMath::Clamp(int(Key),0,47);
        auto At=[&](int Frame){
            const int16* A=&Frames[Frame][3+4*K];
            return FQuat(A[0]/32000.,A[1]/32000.,A[2]/32000.,A[3]/32000.).GetNormalized();
        };
        return FQuat::Slerp(At(I),At(I+1),Key-I);
    };
    auto Hip=[](const int16 Frames[][91],float T){
        const int I=FMath::Clamp(int(T*48),0,47);
        auto At=[&](int F){return FVector(Frames[F][0],Frames[F][1],Frames[F][2])*.109;};
        return FMath::Lerp(At(I),At(I+1),48*T-I);
    };
    // Spend less time in the dive and more in the supported shoulder roll.
    const float Time=.094f+RollTime*.695f+.082f*FMath::SmoothStep(0.f,.259f,RollTime)*(1.f-FMath::SmoothStep(.31f,.82f,RollTime));
    const float Dir=FMath::Clamp(float(R->Lean)*.7f,-4.f,4.f);
    const float Travel=FMath::SmoothStep(32.f,306.f,R->SpeedBlend);
    const float Lag=R->TurnLoad*(1.f-Slide)*(1.f-Bank);
    const float Swing=FMath::Sin(Phase*2.f*PI);
    const float RestBreath=FMath::Sin(GetWorld()->GetTimeSeconds()*2.41f)*(1.f-Travel);
    const float Ready=(1.f-R->AimEase)*(1.f-Slide)*(1.f-Bank);
    for(int i=0;i<Count;i++){
        const int Par=Parent(i);
        LocalFrame[i]=Par<0?P[i]:P[i].GetRelativeTransform(P[Par]);
    }
    // With the gun up, the arms keep the recorded rifle stance whatever the legs are doing.
    const float Layer=Stance.Num()==Count?R->Feel.Layer*(1.f-Bank):0.f;
    if(Layer>.001f)for(int i=0;i<Count;i++)if(Upper[i])LocalFrame[i].SetRotation(FQuat::Slerp(LocalFrame[i].GetRotation(),Stance[i],Layer).GetNormalized());
    for(int i=0;i<Count;i++){
        int Par=Parent(i),K=Targets[i];
        if(Par>=0)P[i]=LocalFrame[i]*P[Par];
        if(K<0)continue;
        FQuat Q=P[i].GetRotation();
        int Sub=K<6?-1:(K-6)%8;
        bool Arm=Sub>=0&&Sub<4,Leg=Sub>=4;
        if(K==0){
            FVector Pos=P[i].GetLocation();
            if(Running>.001f){
                const auto Pelvis=FMath::Lerp(Hip(IntakeGait::Jog,Phase),Hip(IntakeGait::Fast,Phase),Pace)/1.09;
                Pos=FMath::Lerp(Pos,Pelvis,Running);
            }
            if(Low>.001)Pos=FMath::Lerp(Pos,FMath::Lerp(Hip(CrownClips::Hold,0),Hip(CrownClips::Low,Phase),GroundWeight),Low);
            Pos.Z-=1.65*Fast+7.4*R->Feel.Load+FMath::Abs(R->Feel.Brake)*3.3;
            Pos.X+=(-1.31*Swing*Travel-Dir*.29)*Ready;
            Pos.Y+=Fast*1.7;
            // Carry mass into a turn through the planted leg. Keep the aiming hand independent.
            const float BankShift=FMath::Clamp(R->Feel.Turn*.21f,-2.3f,2.3f)*Travel*(1.f-Slide)*(1.f-Bank);
            Pos+=FVector(BankShift,-R->Feel.Brake*3.9,0.);
            Pos=FMath::Lerp(Pos,FVector(-5,2,24+2.8*FMath::Cos(3.7*R->Skid)),Slide);
            if(Bank>.001){
                FVector Tuck=Hip(CrownClips::Tumble,Time);
                Tuck.Z-=49.*FMath::SmoothStep(.018f,.109f,Time)*(1.-FMath::SmoothStep(.243f,.376f,Time));
                Tuck.Z+=11.*FMath::SmoothStep(.26f,.43f,Time)*(1.-FMath::SmoothStep(.48f,.61f,Time));
                Pos=FMath::Lerp(Pos,Turn.RotateVector(Tuck),Bank);
            }
            P[i].SetLocation(Pos);
        }
        if(Running>.001&&!Arm){
            const auto Delta=FQuat::Slerp(Read(IntakeGait::Jog,K,Phase),Read(IntakeGait::Fast,K,Phase),Pace);
            Q=FQuat::Slerp(Q,Delta*Rest[i],Running*(Leg||!K?1.f:.47f));
        }
        if(Low>.001&&!Arm){
            const auto Delta=FQuat::Slerp(Read(CrownClips::Hold,K,0),Read(CrownClips::Low,K,Phase),GroundWeight);
            Q=FQuat::Slerp(Q,Delta*Rest[i],Low*(Leg||K==0?1.f:.5f));
        }
        if(Slide>.001&&!Arm){
            const bool Lead=K<14;
            double Angle=Sub==4?(Lead?88.:109.):Sub==5?(Lead?71.:-2.):Sub==6?26.:Sub==7?15.:K==0?23.:K<4?12.:-2.;
            FQuat Bend(FVector::RightVector,FMath::DegreesToRadians(Leg?(Lead?-8.:14.):-7.));
            Q=FQuat::Slerp(Q,Bend*FQuat(FVector::ForwardVector,FMath::DegreesToRadians(Angle))*Rest[i],Slide);
        }
        if(K>=1&&K<=3&&Layer>.001f)Q=FQuat::Slerp(Q,StanceBody[i],Layer*.85f*(1.f-.6f*Low)*(1.f-Slide));
        // Weight shifts start at the pelvis. Counter-rotation keeps the sights level.
        if(K==0){
            Q=FQuat(FVector::UpVector,FMath::DegreesToRadians(-Lag*.68f+1.1*Swing*Fast))*Q;
        }
        if(K==1||K==2||K==3){
            const double Twist=.58*R->Feel.YawJolt-.47*R->Feel.Impulse+(.224-.062*R->Brace)*Lag+(1.15*Travel+1.4*Fast)*FMath::Sin(Phase*2.*PI-.66)*Ready;
            const double Forward=(K==1?.94:K==2?1.16:.36)*R->Feel.Impulse-(K<3?.56:.23)*R->Brace+.4*RestBreath-2.1*Fast+R->Feel.Brake*1.93-2.35*R->Feel.Load-.81*Travel*Ready;
            Q=FQuat(FVector::UpVector,FMath::DegreesToRadians(Twist))
             *FQuat(FVector::ForwardVector,FMath::DegreesToRadians(Forward))
             *FQuat(FVector::RightVector,FMath::DegreesToRadians(-Dir*.51-Lag*.21+.5*Swing*Travel*Ready))*Q;
        }
        if(Bank>.001){
            auto Target=Read(CrownClips::Tumble,K,Time)*Rest[i];
            // Fold the leading knee first. Angles are component-space deltas,
            // so a bent shin and thigh pull the boot in opposite directions.
            const float Fold=FMath::SmoothStep(.035f,.177f,Time)*(1.f-FMath::SmoothStep(.292f,.422f,Time));
            const bool Leading=K<14;
            const double Curve=Leg?(Sub==4?(Leading?61.:39.):Sub==5?(Leading?-43.:-58.):-31.):K==4||K==5?-12.:K==3?-5.:0.;
            Target=FQuat(FVector::ForwardVector,FMath::DegreesToRadians(Curve*Fold))*Target;
            Q=FQuat::Slerp(Q,Turn*Target,Bank);
        }
        P[i].SetRotation(Q.GetNormalized());
    }
    if(Bank>.001){
        double Bottom=1.e6;
        for(int i=0;i<Count;i++){
            const int K=Targets[i];if(K<0)continue;
            const int Type=K<6?-1:(K-6)%8;
            if(K>5&&Type<4)continue;
            const double Pad=K==5?17.:K<4?19.:Type==6?10.:Type==7?5.:8.;
            Bottom=FMath::Min(Bottom,MeshToWorld.TransformPosition(P[i].GetLocation()).Z-Pad);
        }
        const double GroundLevel=R->GetActorLocation().Z-R->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
        const double Shift=FMath::Clamp(GroundLevel-Bottom,-25.,23.)*Bank;
        const FVector Offset=MeshToWorld.InverseTransformVectorNoScale(FVector(0,0,Shift));
        for(int i=0;i<Count;i++)P[i].AddToTranslation(Offset);
    }
}
