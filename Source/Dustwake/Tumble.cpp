#include "Tumble.h"
#include "Engine/EngineTypes.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
namespace {
constexpr double Falls=980,Beat=1/120.,Fastest=3400,Whirl=24;
struct FTouch{FVector Arm,Out,Grip=FVector::ZeroVector;double Want=0,Sum=0;};
// The points that can touch something, seen from the middle.
int32 Corners(const FTumble& B,FVector* P)
{
	if(!B.Round){for(int32 i=0;i<8;i++)P[i]=B.Turn.RotateVector(FVector(i&1?B.Half.X:-B.Half.X,i&2?B.Half.Y:-B.Half.Y,i&4?B.Half.Z:-B.Half.Z));return 8;}
	const FVector Axis=B.Turn.RotateVector(FVector::UpVector);const double R=(B.Half.X+B.Half.Y)*.5;int32 N=0;
	for(const FVector& Way:{-B.Bed,B.Speed.GetSafeNormal()}){
		FVector Out=Way-Axis*(Way|Axis);if(!Out.Normalize(.02))continue;
		P[N++]=Axis*B.Half.Z+Out*R;P[N++]=Out*R-Axis*B.Half.Z;
	}
	for(int32 k=0;k<4;k++){const FVector Out=B.Turn.RotateVector(FVector(k==0?R:k==1?-R:0,k==2?R:k==3?-R:0,0));P[N++]=Axis*B.Half.Z+Out;P[N++]=Out-Axis*B.Half.Z;}
	return N;
}
}
FCollisionObjectQueryParams FTumble::Solid(){FCollisionObjectQueryParams O(ECC_WorldStatic);O.AddObjectTypesToQuery(ECC_PhysicsBody);return O;}
FVector FTumble::Back(const FVector& Twist) const
{
	const double X=Half.X*Half.X,Y=Half.Y*Half.Y,Z=Half.Z*Half.Z,R=FMath::Square((Half.X+Half.Y)*.5);
	const FVector I=Round?FVector(R*.25+Z/3,R*.25+Z/3,R*.5)*Kilos:FVector(Y+Z,X+Z,X+Y)*(Kilos/3);
	return Turn.RotateVector(Turn.UnrotateVector(Twist)/I);
}
void FTumble::Push(const FVector& Blow,const FVector& Where)
{
	Speed=(Speed+Blow/Kilos).GetClampedToMaxSize(Fastest);Spin=(Spin+Back((Where-At)^Blow)).GetClampedToMaxSize(Whirl);Still=0;
}
double FTumble::Step(const UWorld* World,double D,const FCollisionQueryParams& Query,FHitResult* Met)
{
	double Hardest=0;const int32 N=FMath::Clamp(FMath::CeilToInt(float(D/Beat)),1,10);const double H=FMath::Min(D/N,1/60.);
	const FCollisionObjectQueryParams What=Solid();
	for(int32 s=0;s<N;s++){
		Speed.Z-=Falls*(1-Lift)*H;Speed*=1-.04*H;Spin*=1-.5*H;
		FVector P[12];const int32 M=Corners(*this,P);TArray<FTouch,TInlineAllocator<12>> T;FHitResult Hit;FVector Under=FVector::ZeroVector;
		for(int32 i=0;i<M;i++){
			const double L=P[i].Size();if(L<1)continue;
			const FVector Way=P[i]/L;if(!World->LineTraceSingleByObjectType(Hit,At,At+P[i]+Way*.5,What,Query))continue;
			FVector Out=Hit.ImpactNormal;if((Out|Way)>0)Out=-Out;
			const double Deep=(Hit.ImpactPoint-At-P[i])|Out,In=-(Rate(At+P[i])|Out);
			if(In>Hardest){Hardest=In;if(Met)*Met=Hit;}
			FTouch& New=T.AddDefaulted_GetRef();New.Arm=P[i];New.Out=Out;New.Want=(In>70?Bounce*In:0)+FMath::Clamp((Deep-.4)*9,0.,110.);Under+=Out;
		}
		// Every point gets the push that it needs, and a few rounds of that until they agree.
		for(int32 Pass=0;Pass<4;Pass++)for(FTouch& C:T){
			const FVector A=C.Arm,U=C.Out;double Give=1/Kilos+(U|(Back(A^U)^A));
			const double Old=C.Sum;C.Sum=FMath::Max(0.,Old+(C.Want-((Speed+(Spin^A))|U))/Give);const FVector J=U*(C.Sum-Old);
			Speed+=J/Kilos;Spin+=Back(A^J);
			FVector Slip=Speed+(Spin^A);Slip-=U*(Slip|U);const double Fast=Slip.Size();if(Fast<.4)continue;
			const FVector S=Slip/Fast;Give=1/Kilos+(S|(Back(A^S)^A));
			const FVector Was=C.Grip;C.Grip=(Was-S*(Fast/Give)).GetClampedToMaxSize(Rub*C.Sum);const FVector F=C.Grip-Was;Speed+=F/Kilos;Spin+=Back(A^F);
		}
		if(T.Num()){Spin*=1-(Round?.32:1.1)*H;if(Under.Normalize())Bed=Under;}
		Speed=Speed.GetClampedToMaxSize(Fastest);Spin=Spin.GetClampedToMaxSize(Whirl);
		// Its middle never goes through anything.
		FVector Go=Speed*H;const double Far=Go.Size();
		if(Far>.5&&World->LineTraceSingleByObjectType(Hit,At,At+Go*(1+3/Far),What,Query)){
			const FVector Out=Hit.ImpactNormal;Go*=FMath::Max(0.,(double(Hit.Distance)-3)/Far);
			if(const double In=-(Speed|Out);In>0){if(In>Hardest){Hardest=In;if(Met)*Met=Hit;}Speed+=Out*(In*(1+Bounce));}
		}
		At+=Go;const FVector W=Spin*H;if(const double A=W.Size();A>1e-7)Turn=(FQuat(W/A,A)*Turn).GetNormalized();
		if(T.Num()&&Speed.SizeSquared()<200&&Spin.SizeSquared()<.16)Still+=float(H);else Still=0;
	}
	return Hardest;
}
FBox FTumble::Room() const
{
	const FVector X=Turn.RotateVector(FVector(Half.X,0,0)).GetAbs(),Y=Turn.RotateVector(FVector(0,Half.Y,0)).GetAbs(),Z=Turn.RotateVector(FVector(0,0,Half.Z)).GetAbs();
	return FBox(At-X-Y-Z,At+X+Y+Z);
}
FVector FTumble::Edge(const FVector& P) const
{
	FVector L=Turn.UnrotateVector(P-At);
	if(Round){const double R=(Half.X+Half.Y)*.5,F=FMath::Max(1.,FMath::Sqrt(L.X*L.X+L.Y*L.Y)/R);L=FVector(L.X/F,L.Y/F,FMath::Clamp(L.Z,-Half.Z,Half.Z));}
	else L=FVector(FMath::Clamp(L.X,-Half.X,Half.X),FMath::Clamp(L.Y,-Half.Y,Half.Y),FMath::Clamp(L.Z,-Half.Z,Half.Z));
	return At+Turn.RotateVector(L);
}
double FTumble::Gap(const FVector& P) const {return FVector::Dist(P,Edge(P));}
