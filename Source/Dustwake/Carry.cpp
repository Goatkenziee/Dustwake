#include "Carry.h"
#include "Nurse.h"
#include "Parley.h"
#include "Works.h"
#include "Foundry.h"
#include "Animation/AnimSequence.h"
#include "Animation/Skeleton.h"

namespace Carry {
#include "Grasp.inl"
const FGrasp& OnGrip(){return RightGrip;}
const FGrasp& OnFore(int32 Gun){return LeftFore[FMath::Clamp(Gun,0,Arsenal::Count-1)];}
const FGrasp& OnMagazine(int32 Gun){return LeftMagazine[FMath::Clamp(Gun,0,Arsenal::Count-1)];}
const FGrasp& OnThing(int32 Thing){return LeftThing[FMath::Clamp(Thing,0,5)];}
void Close(TArray<FTransform>& P,const FReferenceSkeleton& Sk,const TArray<int32>& Digits,bool Left,const FGrasp& Grasp,double Hold,double Slack,double Pull){
    if(Digits.Num()<30)return;
    const auto& Rest=Sk.GetRefBonePose();
    // Joint after joint, from the knuckle outwards: every one hangs on the one before it.
    FTransform Was[15];
    for(int32 k=0;k<15;k++){const int32 i=Digits[(Left?15:0)+k];if(i<0)return;Was[k]=P[i].GetRelativeTransform(P[Sk.GetParentIndex(i)]);}
    for(int32 k=0;k<15;k++){
        const int32 i=Digits[(Left?15:0)+k],Up=Sk.GetParentIndex(i);
        FQuat Bent=Grasp.Joint(k);
        if(Pull>0&&(k==4||k==5))Bent=FQuat(FVector::UpVector,FMath::DegreesToRadians(-(k==4?9.:7.)*Pull))*Bent;
        const FQuat Base=Rest[i].GetRotation(),Local=FQuat::Slerp(FQuat::Slerp(Was[k].GetRotation(),Base*Bent,Hold),Base,Slack).GetNormalized();
        P[i]=FTransform(Local,Rest[i].GetLocation())*P[Up];
    }
}
void Turn(TArray<FTransform>& P,const FReferenceSkeleton& Sk,int Root,const FQuat& Q){
    if(Root<0)return;
    const FVector At=P[Root].GetLocation();
    for(int i=Root;i<P.Num();i++)if(Under(Sk,i,Root)){
        P[i].SetLocation(At+Q.RotateVector(P[i].GetLocation()-At));
        P[i].SetRotation((Q*P[i].GetRotation()).GetNormalized());
    }
}
void Limb(TArray<FTransform>& P,const FReferenceSkeleton& Sk,const FArm& Arm,const FTransform& Goal,const FVector* Pole){
    if(!Arm.Good())return;
    const FVector A=P[Arm.Top].GetLocation(),B=P[Arm.Mid].GetLocation(),C=P[Arm.End].GetLocation();
    const double U=(B-A).Length(),L=(C-B).Length();
    const FVector Span=Goal.GetLocation()-A;
    if(U<1||L<1||Span.SizeSquared()<1)return;
    const FVector Axis=Span.GetSafeNormal();
    const double D=FMath::Clamp(Span.Length(),FMath::Abs(U-L)+.2,U+L-.15),Along=(U*U+D*D-L*L)/(2*D);
    auto Side=[&](FVector Way){return Way-Axis*Axis.Dot(Way);};
    FVector Bend=Side(Pole?*Pole:(B-A)/U);
    if(Bend.SizeSquared()<.0016)Bend=Side(FVector(0,-.2,-1));
    Bend=Bend.GetSafeNormal();
    const FVector Elbow=A+Axis*Along+Bend*FMath::Sqrt(FMath::Max(0.,U*U-Along*Along)),Wrist=A+Axis*D;
    const FQuat Upper=FQuat::FindBetweenNormals((B-A)/U,(Elbow-A).GetSafeNormal());
    const FQuat Lower=FQuat::FindBetweenNormals((C-B)/L,(Wrist-Elbow).GetSafeNormal());
    const FQuat Palm=Goal.GetRotation()*P[Arm.End].GetRotation().Inverse();
    TArray<int,TInlineAllocator<4>> Roll;
    for(int i=Arm.Top;i<P.Num();i++){
        if(!Under(Sk,i,Arm.Top))continue;
        const int Part=Under(Sk,i,Arm.End)?2:Under(Sk,i,Arm.Mid)?1:0;
        const FQuat& Q=Part==2?Palm:Part?Lower:Upper;
        P[i].SetLocation((Part==2?Wrist:Part?Elbow:A)+Q.RotateVector(P[i].GetLocation()-(Part==2?C:Part?B:A)));
        P[i].SetRotation((Q*P[i].GetRotation()).GetNormalized());
        if(Part==1&&Sk.GetParentIndex(i)==Arm.Mid&&i!=Arm.End&&Sk.GetBoneName(i).ToString().StartsWith(TEXT("lowerarm_twist")))Roll.Add(i);
    }
    if(Roll.Num()){
        // Without this the whole roll of the wrist happens at the cuff and wrings the sleeve like a sweet wrapper.
        const auto& Bind=Sk.GetRefBonePose();
        const FQuat Fore=P[Arm.Mid].GetRotation();
        const double Twist=((Fore.Inverse()*P[Arm.End].GetRotation())*Bind[Arm.End].GetRotation().Inverse()).GetNormalized().GetTwistAngle(FVector::ForwardVector);
        const double Full=FMath::Max(1.,FMath::Abs(Bind[Arm.End].GetLocation().X));
        for(int i:Roll)P[i].SetRotation((Fore*FQuat(FVector::ForwardVector,FMath::UnwindRadians(Twist)*FMath::Clamp(FMath::Abs(Bind[i].GetLocation().X)/Full,0.,1.))*Bind[i].GetRotation()).GetNormalized());
    }
}
}
using namespace Carry;

void UTransitMesh::Study(const FReferenceSkeleton& Sk){
    if(Bind.Num()==Sk.GetNum())return;
    Bind=Sk.GetRefBonePose();
    for(int i=0;i<Bind.Num();i++)if(Sk.GetParentIndex(i)>=0)Bind[i]*=Bind[Sk.GetParentIndex(i)];
    Digits.Reset();
    static const TCHAR* Finger[]={TEXT("thumb"),TEXT("index"),TEXT("middle"),TEXT("ring"),TEXT("pinky")};
    for(int32 Side=0;Side<2;Side++)for(auto* Name:Finger)for(int32 k=1;k<4;k++)Digits.Add(Sk.FindBoneIndex(FName(*FString::Printf(TEXT("%s_%02d_%s"),Name,k,Side?TEXT("l"):TEXT("r")))));
}
// The recorded aiming stance, joint by joint. The upper body borrows it whenever the gun is up, whatever the legs do.
bool UTransitMesh::LearnStance(UAnimSequence* Aim,const FReferenceSkeleton& Sk){
    if(Stance.Num()==Sk.GetNum())return true;
    if(!Aim||!Aim->GetSkeleton())return false;
    Stance.SetNum(Sk.GetNum());StanceBody.SetNum(Sk.GetNum());Upper.Init(0,Sk.GetNum());
    const auto& Source=Aim->GetSkeleton()->GetReferenceSkeleton();
    const auto& Local=Sk.GetRefBonePose();
    const FAnimExtractContext Start(0.);
    const int Waist=GetBoneIndex(TEXT("spine_01"));
    for(int i=0;i<Sk.GetNum();i++){
        const int Id=Source.FindBoneIndex(Sk.GetBoneName(i)),Up=Sk.GetParentIndex(i);
        FTransform Sample=Local[i];
        if(Id>=0)Aim->GetBoneTransform(Sample,FSkeletonPoseBoneIndex(Id),Start,false);
        Stance[i]=Sample.GetRotation().GetNormalized();
        StanceBody[i]=Up<0?Stance[i]:(StanceBody[Up]*Stance[i]).GetNormalized();
        const FString Name=Sk.GetBoneName(i).ToString();
        Upper[i]=Waist>=0&&Under(Sk,i,Waist)&&!Name.StartsWith(TEXT("spine_0"))&&!Name.StartsWith(TEXT("neck_0"))&&Name!=TEXT("head");
        if(Name.StartsWith(TEXT("spine_0"))&&Name.Len()>8)Upper[i]=1;
    }
    return true;
}

void UTransitMesh::HoldGun(ARunner* R,TArray<FTransform>& P,const FReferenceSkeleton& Sk){
    if(R->Fading>0)return;
    auto Id=[this](const TCHAR* Name){return GetBoneIndex(FName(Name));};
    const FArm Rt{Id(TEXT("upperarm_r")),Id(TEXT("lowerarm_r")),Id(TEXT("hand_r"))},Lt{Id(TEXT("upperarm_l")),Id(TEXT("lowerarm_l")),Id(TEXT("hand_l"))};
    const int Ribs=Id(TEXT("spine_04")),Chest=Id(TEXT("spine_05")),Neck=Id(TEXT("neck_01")),Hips=Id(TEXT("pelvis"));
    if(!Rt.Good()||!Lt.Good()||Ribs<0||Chest<0||Neck<0||Hips<0)return;
    Study(Sk);
    auto& F=R->Feel;
    const FTransform Body=GetComponentTransform().GetRelativeTransform(R->GetActorTransform());
    const FQuat Out=Body.GetRotation(),In=Out.Inverse(); // component to actor, and back
    FRotator Look=FRotator::ZeroRotator;
    if(R->Active){
        Look=((R->Mine()?R->HeldAim():R->GetBaseAimRotation())-R->GetActorRotation()).GetNormalized();
        Look.Pitch=FMath::Clamp(Look.Pitch,-80.,80.);Look.Yaw=FMath::Clamp(Look.Yaw,-50.,50.);Look.Roll=0;
    }
    const double Roll=R->IsRolling()?Ease(0,.12,R->RollPhase())*(1-Ease(.7,.97,R->RollPhase())):0;
    const double Raise=F.Raise*(1-Roll),Calm=F.Rest*(1-Roll),T=R->LoadPhase();
    const bool Loading=R->Reload>0;

    // The back follows the eyes: most of it while aiming, a little of it the rest of the time.
    static const TCHAR* Back[]={TEXT("spine_01"),TEXT("spine_02"),TEXT("spine_03"),TEXT("spine_04"),TEXT("spine_05")};
    const double Share=FMath::Lerp(.045,.14,Raise)*(1-Roll);
    for(int i=0;i<5;i++){
        const double Tip=Look.Pitch*Share+(i==2?4*Calm*(1-Raise):0);
        if(FMath::Abs(Tip)>.01)Turn(P,Sk,Id(Back[i]),FQuat(FVector::ForwardVector,FMath::DegreesToRadians(Tip)));
    }
    const double Watch=(1-Roll)*(Loading?.35:.85);
    const FQuat View=In*FRotator(FMath::Clamp(Look.Pitch*.9,-64.,64.)-3*Raise,Look.Yaw,7*Raise).Quaternion()*Out;
    static const TCHAR* Nape[]={TEXT("neck_01"),TEXT("neck_02"),TEXT("head")};
    for(int i=0;i<3;i++){
        const int Bone=Id(Nape[i]);
        if(Bone<0)continue;
        const FQuat Now=P[Bone].GetRotation();
        Turn(P,Sk,Bone,FQuat::Slerp(Now,View*Bind[Bone].GetRotation(),Watch*(i==2?1:.4))*Now.Inverse());
    }

    const FQuat Trunk=FRotationMatrix::MakeFromZY(P[Neck].GetLocation()-P[Hips].GetLocation(),P[Rt.Top].GetLocation()-P[Lt.Top].GetLocation()).ToQuat(); // x ahead, y right, z up
    auto OnChest=[&](FRotator Q,FVector At){return FTransform(Trunk*Q.Quaternion(),P[Ribs].GetLocation()+Trunk.RotateVector(At));};
    const double Time=GetWorld()->GetTimeSeconds();
    const FTransform Clip=InHand()*P[Rt.End],Palm=P[Lt.End].GetRelativeTransform(Clip);
    F.ClipTurn=Out*Clip.GetRotation();
    FTransform Gun=Clip;
    if(Calm>.001){
        FTransform Low=Ready()*P[Ribs];
        // Breath, side load, and a heavy muzzle that arrives a moment after the body does.
        Low.AddToTranslation(In.RotateVector(FVector(0,-2.2*R->StrafeLoad,.3*FMath::Sin(Time*1.9)-1.4*F.Load)));
        Low=FTransform(FRotator(-1.1*R->LandOffset+.5*FMath::Sin(Time*1.9-.7),-.55*F.Turn,4*R->StrafeLoad))*Low;
        Gun.BlendWith(Low,Calm);
    }
    if(Raise>.001){
        const FQuat Sight=In*FRotator(Look.Pitch,Look.Yaw,0).Quaternion();
        const FVector Butt=P[Chest].GetLocation()+In.RotateVector(FRotator(Look.Pitch*.7,Look.Yaw,0).RotateVector(FVector(-8.58,14.28,8.32)));
        Gun.BlendWith(FTransform(Sight,Butt+Sight.RotateVector(FVector(29,0,-3.5))),Raise);
    }
    const double Run=R->RunBlend*(1-Raise)*(1-Calm)*(Loading?.4:1);
    if(Run>.001){
        const double S=FMath::Sin(R->Step),C=FMath::Sin(2*R->Step-.9);
        Gun=FTransform(FRotator(2.4*C*Run,4.2*S*Run,5.5*S*Run),FVector(0,1.8*S*Run,1.3*C*Run))*Gun;
    }
    // Mending. With both hands busy the gun hangs across the belly on its strap; with one the other keeps it, low and out of the way.
    auto* Nurse=R->Nurse.Get();const double Nursed=Nurse&&Nurse->Works()?FMath::SmoothStep(0.,1.,double(F.Tend)):0.;const bool Slung=Nursed>.001&&Nurse->Slung();
    if(Nursed>.001)Gun.BlendWith(Slung?OnChest(FRotator(-62,-34,-12),FVector(15,10,-22)):OnChest(FRotator(-44,-26,-14),FVector(19,15,-15)),Nursed);
    if(R->ReelBlend>.001)Gun.BlendWith(OnChest(FRotator(-40,-12,-24),FVector(21,22,-23)),FMath::Min(1.f,R->ReelBlend)*(1-.94f*R->Cling));      // whoever hangs on the chain has it up again
    if(Roll>.001){
        FTransform Hug=OnChest(FRotator(-31,-48,6),FVector(13,9,3));
        Hug.AddToTranslation(Hug.TransformVectorNoScale(FVector(14.3,2.5,-2.9)));
        Gun.BlendWith(Hug,Roll);
    }
    const double Dip=R->Active?Ease(0,.33,R->DrawPulse):0;
    if(Dip>.001)Gun=FTransform(FRotator(-34*Dip,9*Dip,-12*Dip),FVector(-2*Dip,0,-12*Dip))*Gun;
    // Over the right shoulder and down the back. The right hand takes it there, the left one lets go first.
    const double Over=Ease(0,.62,R->StowBlend),Let=Ease(.46,.94,R->StowBlend);
    if(Over>.001){Gun.BlendWith(OnBack(false)*P[Ribs],Over);Gun.AddToTranslation(Trunk.RotateVector(FVector(-5,17,24))*FMath::Sin(PI*Over));}
    // The gun goes back into the shoulder and the muzzle climbs. The body's own answer is in ApplyMovement.
    Gun=FTransform(FRotator(3*R->Kick+.6*F.Impulse,.8*F.YawJolt,1.4*F.YawJolt),FVector(-2.2*R->Kick-1.2*F.Impulse,0,.3*R->Kick))*Gun;

    FTransform Grip=OnFore(R->GunId()).Wrist();
    double Firm=1,Take=0,Shut=0;                              // Shut: the fingers start earlier and let go later than the wrist
    if(Loading){
        Firm=1-Ease(.03,.10,T)+(R->GunId()==Arsenal::Box?Ease(.590,.670,T):Ease(.80,.90,T));      // the left hand of the VIGIL goes back to the lever: that is its bolt
        FTransform Busy=Palm;
        // The clip knows the way of a magazine, the grasp knows how a hand lies on this one.
        Take=Ease(.105,.150,T)*(1-Ease(.482,.535,T));Shut=Ease(.065,.150,T)*(1-Ease(.482,.580,T));
        if(Take>0)Busy.BlendWith(OnMagazine(R->GunId()).Wrist()*(Carry::Magazine()*Palm),Take);
        Busy.BlendWith(Grip,Firm);Grip=Busy;
    }
    if(R->Works){Grip.AddToTranslation(FVector(-R->Works->Pumped(*R)*Firm,0,0));if(Firm>.5)Grip=R->Works->Pulled(*R,Grip);}      // the pump of the shotgun, the lever of the VIGIL
    const FTransform Hold=R->Works?R->Works->Palm(*R):OnGrip().Wrist();
    if(F.ClipTime>0){
        const double S=1-F.ClipTime/.59,Touch=Ease(.02,.33,S)*(1-Ease(.75,1,S)),Away=1-R->CoilSeat();
        Grip.BlendWith(FTransform(Grip.GetRotation(),Arsenal::Coil+FVector(-9,-11,-21)*Away+FVector(-7,-6.5,-3.5)),Touch);
    }
    // Pull the gun into the reach of both shoulders before either wrist is solved. The easing band keeps a little bend in the elbows.
    const double Free=FMath::Min(1.,double(R->ReelBlend));
    for(int Pass=0;Pass<2;Pass++)for(int k=0;k<2;k++){
        if(k&&(Firm<.5||Free>.5))continue;
        if(Nursed>.35&&(k||Slung))continue;
        const FArm& A=k?Lt:Rt;
        const FVector Delta=Gun.TransformPosition(k?Grip.GetLocation():Hold.GetLocation())-P[A.Top].GetLocation();
        const double Dist=Delta.Length(),Excess=Dist-(Reach(P,A)-.56),Soft=Pass?0.:2.7;
        if(Dist<1||Excess<=-Soft)continue;
        Gun.AddToTranslation(-Delta*((1-Over)*(Excess>=Soft?Excess:FMath::Square(Excess+Soft)/(4*Soft))/Dist));
    }
    // Hands that hold nothing swing against the legs: straight and slow on a walk, bent and high on a run, out to the sides in the air.
    const double Fast=R->RunBlend,Going=Ease(40,360,R->SpeedBlend),Loft=F.Loft;
    auto Loose=[&](int k){
        const double Q=k?-1:1,Fore=FMath::Cos(R->Step)*Q,Up=FMath::Max(0.,Fore);
        FVector At=FMath::Lerp(FVector(4+13*Fore*Going,Q*4.5,-52.5+2.5*FMath::Abs(Fore)*Going),FVector(13+20*Fore,Q*(3-6*Up),-28+13*Fore),Fast);
        FVector Way=FMath::Lerp(FVector(.12+.26*Fore*Going,-.05*Q,-1),FVector(.80,-.16*Q,.05+.62*Fore),Fast),Out_=FMath::Lerp(FVector(.32,Q,0),FVector(.05,Q,.12),Fast);
        const double Low=FMath::Max(double(R->CrouchBlend)*(1-Fast),double(R->SlideBlend));
        At=FMath::Lerp(At,FVector(17,Q*9,-37),Low);Way=FMath::Lerp(Way,FVector(.75,-.1*Q,-.6),Low);
        At=FMath::Lerp(At,FVector(11,Q*23,-31),Loft);Way=FMath::Lerp(Way,FVector(.6,Q*.45,-.35),Loft);Out_=FMath::Lerp(Out_,FVector(-.1,Q*.5,.8),Loft);
        return FTransform(Trunk*Open(k!=0,Way.GetSafeNormal(),Out_.GetSafeNormal()),P[(k?Lt:Rt).Top].GetLocation()+Trunk.RotateVector(At));
    };
    // The palm on the edge. With nothing in the hands both of them take it.
    auto OnLip=[&](int k){
        const FTransform World=GetComponentTransform();const FVector Way=(R->ReelGoal-R->ReelOrigin).GetSafeNormal2D(),Goal=World.InverseTransformPosition(R->Lip+FVector(0,0,4)+FVector(Way.Y,-Way.X,0)*(k?17:-17));
        const FArm& A=k?Lt:Rt;const FVector Along=(Goal-P[A.Top].GetLocation()).GetSafeNormal();const double Far=FMath::Min(Reach(P,A)-1.2,FVector::Dist(Goal,P[A.Top].GetLocation()));
        return FTransform(Open(k!=0,World.InverseTransformVectorNoScale(Way),World.InverseTransformVectorNoScale(FVector::UpVector)),P[A.Top].GetLocation()+Along*Far);
    };
    auto Elbow=[&](int k){const FArm& A=k?Lt:Rt;return FMath::Lerp((P[A.Mid].GetLocation()-P[A.Top].GetLocation()).GetSafeNormal(),Trunk.RotateVector(FVector(-1,k?-.35:.35,-.15)),Let);};
    const double Bare=Let*(R->ArmOut?0.:FMath::Min(1.,double(R->ReelBlend)));
    FTransform Main=Hold*Gun;
    if(Let>.001){Main.BlendWith(Loose(0),Let);if(Bare>.001)Main.BlendWith(OnLip(0),Bare);}
    const FTransform Eyes(Trunk,P[Neck].GetLocation()+Trunk.RotateVector(FVector(8,0,13)));          // where the hands of somebody who mends take their bearings
    if(Slung)Main.BlendWith(Nurse->Right(false)*Eyes,Nursed);
    {const FVector Pole=Slung?FMath::Lerp(Elbow(0),Trunk.RotateVector(FNurse::Pole(false)),Nursed):Elbow(0);Limb(P,Sk,Rt,Main,Let>.001||Slung?&Pole:nullptr);}
    FTransform Hand=Grip*Gun;
    if(Let>.001)Hand.BlendWith(Loose(1),Let);
    if(R->ReelBlend>.001&&!R->ArmOut)Hand.BlendWith(OnLip(1),FMath::Min(1.f,R->ReelBlend));
    else if(R->ReelBlend>.001){
        // The chain: the arm points down it.
        const FTransform World=GetComponentTransform();
        const FVector Goal=World.InverseTransformPosition(R->ArmAim);FVector Along=(Goal-P[Lt.Top].GetLocation()).GetSafeNormal();
        if(Along.Y<.3){Along.Y=.3;Along.Normalize();}            // nobody can point an arm through their own back
        // The shot throws it back and up, the bite tears it out straight.
        Along=(Along+FVector(0,0,FMath::Clamp(-F.Shove*.017,-.12,.34))).GetSafeNormal();
        const double Far=FMath::Min(Reach(P,Lt)*FMath::Clamp(.925+F.Shove*.0125,.62,.985),FVector::Dist(Goal,P[Lt.Top].GetLocation()));
        Hand.BlendWith(FTransform(FRotationMatrix::MakeFromXY(Along,World.InverseTransformVectorNoScale(FVector::UpVector)).ToQuat(),P[Lt.Top].GetLocation()+Along*Far),FMath::Min(1.f,R->ReelBlend));
    }
    if(const double Up=Parley::Raised(*R);Up>.001&&R->Cling<.1f){
        // The bell: the arm goes up, the palm shows to the front, and the wrist turns twice.
        const FQuat Wave=FQuat(Trunk.RotateVector(FVector::ForwardVector),FMath::DegreesToRadians(24*Parley::Flick(*R)))*(Trunk*Open(true,FVector(.10,-.10,1).GetSafeNormal(),FVector(-1,0,.1).GetSafeNormal()));
        Hand.BlendWith(FTransform(Wave,P[Lt.Top].GetLocation()+Trunk.RotateVector(FVector(22,-15,31))),Up);
    }
    if(Nursed>.001)Hand.BlendWith(Nurse->Left(false,Eyes.InverseTransformPosition(P[Rt.Mid].GetLocation()),Eyes.InverseTransformPosition(P[Rt.End].GetLocation()))*Eyes,Nursed);
    {const FVector Pole=Elbow(1);Limb(P,Sk,Lt,Hand,Let>.001?&Pole:nullptr);}
    // A hand that lets go opens first. After that it hangs half closed, is a fist on a run and flat on an edge.
    const double Slip=Ease(0,.5,Let),Loosely=FMath::Lerp(1.,FMath::Lerp(FMath::Lerp(.62,.08,Fast),1.,FMath::Max(Bare,double(Loft)*.8)),Ease(.5,1,Let));
    const double Halfway=FMath::Min(1.,Nursed*2);                      // open first, then round the other thing
    if(Slung&&Nursed>.5)Close(P,Sk,Digits,false,OnThing(0),1,FMath::Lerp(1.,double(Nurse->Slack(false)),Nursed*2-1));
    else if(Let<.5)Close(P,Sk,Digits,false,OnGrip(),1,FMath::Max3(Slip,R->Works?.55*R->Works->Bolting(*R):0.,Slung?Halfway:0.),R->Works?R->Works->Pull*(1-Let):0.);
    else Close(P,Sk,Digits,false,OnThing(0),1,Loosely);
    if(R->Cling>.4f)Close(P,Sk,Digits,true,OnThing(0),1,FMath::Lerp(.9f,.10f,R->Cling));                       // round the chain it hangs on
    else if(Parley::Raised(*R)>.5f)Close(P,Sk,Digits,true,OnThing(0),1,1);                        // an open hand
    else if(Nursed>.5)Close(P,Sk,Digits,true,OnThing(Nurse->Thing()),1,FMath::Lerp(1.,double(Nurse->Slack(true)),Nursed*2-1));
    else if(Let<.5)Close(P,Sk,Digits,true,Shut>Firm?OnMagazine(R->GunId()):OnFore(R->GunId()),FMath::Max(Shut,Firm)*(1-Free),FMath::Max3(Free*.8,Slip,Halfway));
    else Close(P,Sk,Digits,true,OnThing(0),1,FMath::Lerp(Loosely,.8,Free));
    F.Gun=Gun*Body;F.Left=P[Lt.End].GetRelativeTransform(Gun);F.Right=P[Rt.End].GetRelativeTransform(Gun);F.Firm=Firm;
    static const bool Track=FParse::Param(FCommandLine::Get(),TEXT("TrackGrips"));
    if(Track&&R->Active)UE_LOG(LogTemp,Display,TEXT("BIND right=%.3f left=%.3f raise=%.2f rest=%.2f load=%.2f roll=%.2f"),
        FVector::Dist(P[Rt.End].GetLocation(),(Hold*Gun).GetLocation()),FVector::Dist(P[Lt.End].GetLocation(),Hand.GetLocation()),Raise,Calm,R->Reload,Roll);
}

// The borrowed walk with a person's clips and something else's attention: the head finds you first, then the gun.
void UTransitMesh::HostPose(ASentry* H,TArray<FTransform>& P,const FReferenceSkeleton& Sk,float Dt){
    if(H->Hull<=0)return;
    auto Id=[this](const TCHAR* Name){return GetBoneIndex(FName(Name));};
    const FArm Rt{Id(TEXT("upperarm_r")),Id(TEXT("lowerarm_r")),Id(TEXT("hand_r"))},Lt{Id(TEXT("upperarm_l")),Id(TEXT("lowerarm_l")),Id(TEXT("hand_l"))};
    const int Ribs=Id(TEXT("spine_04")),Chest=Id(TEXT("spine_05"));
    if(!Rt.Good()||!Lt.Good()||Ribs<0||Chest<0)return;
    Study(Sk);
    const bool Jammed=H->Jam>0,Hunting=!Jammed&&(H->Charge>0||H->Plume>0||H->Chasing);
    const FQuat Out=GetComponentTransform().GetRelativeTransform(H->GetActorTransform()).GetRotation(),In=Out.Inverse();
    const FVector To=H->TargetPoint-H->GetActorLocation();
    Lift=FMath::FInterpTo(Lift,Hunting?FMath::Clamp(float(To.Rotation().Pitch),-50.f,50.f):0.f,Dt,8.f);
    Arms=FMath::FInterpTo(Arms,Hunting?1.f:0.f,Dt,Hunting?6.5f:3.f);
    Slump=FMath::FInterpTo(Slump,Jammed?1.f:0.f,Dt,9.f);
    const double Side=H->StepCount%2?1.:-1.,Fit=Slump*FMath::Sin(H->Phase*19.);
    const double Strain=H->Charge>0?FMath::Clamp(1.3-H->Charge,0.,1.)*.9:0.;
    auto Deg=[](double A){return FMath::DegreesToRadians(A);};
    static const TCHAR* Back[]={TEXT("spine_01"),TEXT("spine_02"),TEXT("spine_03"),TEXT("spine_04"),TEXT("spine_05")};
    for(int i=0;i<5;i++)Turn(P,Sk,Id(Back[i]),FQuat(FVector::UpVector,Deg(1.2*Fit))
        *FQuat(FVector::ForwardVector,Deg(Lift*.13*Arms-5.5*Slump-(1-Arms)*1.6)));
    Flinch.Lame=FMath::FInterpTo(Flinch.Lame,H->LimpRead,Dt,3.f);Flinch.Step(Dt);
    // Heads that hang and sweep until they hear something. Then they do not move at all.
    const double Idle=(1-Arms)*(1-Slump);
    const FRotator Gaze(Lift*Arms-24*Slump-9*Idle+3*Idle*FMath::Sin(H->Phase*2.3),34*Idle*FMath::Sin(H->Phase*.9)*FMath::Abs(FMath::Sin(H->Phase*.37))+7*Fit,-11*Arms*Side*.6+22*Slump+9*Fit);
    const FQuat View=In*Gaze.Quaternion()*Out;
    static const TCHAR* Nape[]={TEXT("neck_01"),TEXT("neck_02"),TEXT("head")};
    for(int i=0;i<3;i++){
        const int Bone=Id(Nape[i]);
        if(Bone<0)continue;
        const FQuat Now=P[Bone].GetRotation();
        Turn(P,Sk,Bone,FQuat::Slerp(Now,View*Bind[Bone].GetRotation(),i==2?.9:.38)*Now.Inverse());
    }
    Flinch.Pose(P,Sk,H->StepPhase);
    FTransform Gun=InHand()*P[Rt.End];
    Gun.BlendWith(Ready()*P[Ribs],(1-Arms)*.92f);
    if(Arms>.001){
        // The gun goes along with the shoulder it lies in.
        const FQuat Jerk=Flinch.Bend.IsNearlyZero(1e-4)?FQuat::Identity:FQuat(Flinch.Bend.GetSafeNormal(),Flinch.Bend.Size()*.8),Sight=Jerk*(In*FRotator(Lift,0,0).Quaternion());
        const FVector Butt=P[Chest].GetLocation()+In.RotateVector(FRotator(Lift*.7,0,0).RotateVector(FVector(-8.58,14.28,8.32)));
        Gun.BlendWith(FTransform(Sight,Butt+Sight.RotateVector(FVector(29,0,-3.5))),Arms);
    }
    Gun=FTransform(FRotator(H->RecoilTime*66+Strain*FMath::Sin(H->Phase*61.)-20*Slump,Strain*FMath::Sin(H->Phase*47.),9*Fit),FVector(-H->RecoilTime*50,0,-3*Slump))*Gun;
    const FTransform Grip=Carry::Left(28);
    for(int k=0;k<2;k++){
        const FArm& A=k?Lt:Rt;
        const FVector Delta=Gun.TransformPosition(k?Grip.GetLocation():Right().GetLocation())-P[A.Top].GetLocation();
        const double Dist=Delta.Length(),Excess=Dist-(Reach(P,A)-.6);
        if(Dist>1&&Excess>0)Gun.AddToTranslation(-Delta*(Excess/Dist));
    }
    Limb(P,Sk,Rt,Right()*Gun);Limb(P,Sk,Lt,Grip*Gun);
}
