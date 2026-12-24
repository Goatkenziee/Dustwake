#include "Rounds.h"
#include "Arsenal.h"
#include "Earshot.h"
#include "Foundry.h"
#include "Site.h"
#include "CollisionQueryParams.h"
#include "EngineUtils.h"
#include "Engine/StaticMesh.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "Materials/Material.h"

namespace {
// Where a ray first comes closer to the line A B than R, as centimetres along it, or -1.
double Rod(const FVector& From,const FVector& Way,const FVector& A,const FVector& B,double R){
    const FVector U=B-A,W=From-A;const double b=Way|U,c=U|U,d=Way|W,e=U|W,Den=c-b*b;
    const double T=FMath::Clamp(Den>1e-6?(e-b*d)/Den:.5,0.,1.);const FVector Near=A+U*T;       // the place on the line that comes closest
    const double Along=(Near-From)|Way,Off=FVector::DistSquared(From+Way*Along,Near);
    if(Off>R*R)return -1;const double In=Along-FMath::Sqrt(R*R-Off);return In>=0?In:Along>=0?0:-1;
}
}
Flesh::EPart Flesh::Meets(const FVector& Feet,float Yaw,float Tall,float Low,const FVector& From,const FVector& Way,FVector& At){
    // In parts of the standing height. Whoever crouches folds the legs and keeps the trunk.
    const FVector Up(0,0,Tall),Side=FRotator(0,Yaw,0).RotateVector(FVector::RightVector),Ahead=FRotator(0,Yaw,0).Vector();
    const double Hip=FMath::Lerp(.52,.27,double(Low)),Neck=FMath::Lerp(.82,.55,double(Low)),Crown=FMath::Lerp(.915,.645,double(Low));
    const FVector Hips=Feet+Up*Hip,Shoulders=Feet+Up*Neck+Ahead*(7*Low);
    double Best=1e18;EPart Part=Miss;auto Try=[&](EPart P,const FVector& A,const FVector& B,double R){const double T=Rod(From,Way,A,B,R);if(T>=0&&T<Best){Best=T;Part=P;}};
    const FVector Skull=Feet+Up*Crown+Ahead*(10*Low);Try(Head,Skull-FVector(0,0,4),Skull+FVector(0,0,5),13.5);
    Try(Trunk,Hips,Shoulders-FVector(0,0,12),21);Try(Trunk,Shoulders-Side*13,Shoulders+Side*13,11);
    for(int32 s:{-1,1}){
        Try(Leg,Hips+Side*(s*10.),Feet+Side*(s*13.)+Ahead*(18*Low*s)+FVector(0,0,12),12);
        // Both arms are on the gun: elbows out, hands in front of the chest.
        const FVector Elbow=Shoulders+Side*(s*27.)+Ahead*11-FVector(0,0,24*(Tall/180));Try(Arm,Shoulders+Side*(s*19.),Elbow,7.5);Try(Arm,Elbow,Shoulders+Side*(s*7.)+Ahead*42-FVector(0,0,8),6.5);
    }
    At=From+Way*(Part==Miss?0:Best);return Part;
}
Flesh::EPart Flesh::Meets(const ARunner& Who,const FVector& From,const FVector& Way,FVector& At){
    const FVector Here=Who.GetActorLocation(),Feet=Here-FVector(0,0,Who.GetCapsuleComponent()->GetScaledCapsuleHalfHeight());const float Yaw=Who.GetActorRotation().Yaw;
    if(Who.Fading>0||Who.IsRolling()){                                          // on the floor, or a ball
        const FVector Along=FRotator(0,Yaw,0).Vector()*(Who.Fading>0?78.:14.);const double T=Rod(From,Way,Feet+FVector(0,0,Who.Fading>0?20:44)-Along,Feet+FVector(0,0,Who.Fading>0?20:44)+Along,Who.Fading>0?24:36);
        At=From+Way*FMath::Max(0.,T);return T>=0?Trunk:Miss;
    }
    return Meets(Feet,Yaw,180,FMath::Clamp(Who.CrouchBlend+.35f*Who.SlideBlend,0.f,1.2f),From,Way,At);
}
int32 SurfaceOf(const FHitResult& Hit){
    if(!Hit.bBlockingHit)return 0;
    auto* C=Hit.GetComponent();auto* M=C?C->GetMaterial(0):nullptr;
    const FString Name=M&&M->GetMaterial()?M->GetMaterial()->GetName():FString();
    if(!Site::Hospital)return Name.Contains(TEXT("cement"))||Name.Contains(TEXT("road"))||Name.Contains(TEXT("Slab"))||Name.Contains(TEXT("Tarmac"))?1:2;
    // The rooms are plaster, tile and brick, only the great halls are sheet iron above the plinth. Of the furniture half is iron.
    const auto* S=Cast<UStaticMeshComponent>(C);const FString Mesh=S&&S->GetStaticMesh()?S->GetStaticMesh()->GetName():FString();
    static const TCHAR* Iron[]={TEXT("lock"),TEXT("cabinet"),TEXT("bed"),TEXT("trolley"),TEXT("rack"),TEXT("pipe"),TEXT("radiator"),TEXT("boiler"),TEXT("belt"),TEXT("rail"),TEXT("lamp"),TEXT("tank"),TEXT("drum"),TEXT("gate"),TEXT("cage"),TEXT("shutter"),
        TEXT("sort"),TEXT("lift"),TEXT("stack"),TEXT("boxcar"),TEXT("truss"),TEXT("girder"),TEXT("column"),TEXT("walk"),TEXT("stair"),TEXT("fan"),TEXT("duct"),TEXT("chair"),TEXT("steel"),TEXT("metal"),TEXT("iron"),TEXT("barrel"),TEXT("run")};
    if(!Mesh.IsEmpty())for(const TCHAR* W:Iron)if(Mesh.Contains(W))return 2;
    const auto* Room=Site::RoomAt(Hit.ImpactPoint);
    return Room&&(Room->Style==16||Room->Style==17||Room->Style==19)&&FMath::Abs(Hit.ImpactNormal.Z)<.5&&Hit.ImpactPoint.Z-Room->Z0>240?2:1;
}
void FFlight::Fire(ARunner& Who,const FVector& From,const FVector& Way,float Power){
    auto& R=Air.AddDefaulted_GetRef();R.At=From;R.Way=Way;R.Power=Power;R.Slot=Who.GunId();
}
void FFlight::Stopped(const FVector& At){
    int32 Best=-1;double Least=60;
    for(int32 i=0;i<Marks.Num();i++){const auto& M=Marks[i];const FVector Way=(M.To-M.From).GetSafeNormal();const double Off=((At-M.From)-Way*((At-M.From)|Way)).Size();if(Off<Least&&((At-M.From)|Way)<FVector::Dist(M.From,M.To)+40){Least=Off;Best=i;}}
    if(Best>=0)Marks.RemoveAt(Best);
}
void FFlight::Settle(ARunner& Who,float D){
    for(int32 i=Marks.Num()-1;i>=0;i--){
        auto& M=Marks[i];if((M.Left-=D)>0)continue;
        const FMark Now=M;Marks.RemoveAt(i);
        const FVector Way=(Now.To-Now.From).GetSafeNormal();FHitResult H;
        const bool Wall=Who.GetWorld()->LineTraceSingleByObjectType(H,Now.To-Way*30,Now.To+Way*14,FCollisionObjectQueryParams(ECC_WorldStatic),FCollisionQueryParams(NAME_None,false,&Who));
        for(TActorIterator<ADistrict> I(Who.GetWorld());I;++I){I->Emit(Now.From,Now.To,12,Now.Surface);if(Wall)I->Scar(H.ImpactPoint,H.ImpactNormal,Now.Surface);break;}
    }
}
void FFlight::Fly(ARunner& Who,float D){
    if(Air.IsEmpty())return;
    struct FBill{float Sum=0;bool Keen=false;int32 Slot=0;int32 Rounds=0;FVector At,Way;uint8 Kind=4;};           // everything that one body got in this moment
    TMap<AActor*,FBill> Bills;auto* World=Who.GetWorld();
    for(int32 i=Air.Num()-1;i>=0;i--){
        auto& R=Air[i];const auto& Gun=Arsenal::Get(R.Slot);double Step=Arsenal::Handle(R.Slot).Speed*100.*D;bool Done=false;
        for(int32 k=0;k<4&&!Done&&Step>.5;k++){
            FCollisionQueryParams Q(NAME_None,false,&Who);for(const AActor* A:R.Past)Q.AddIgnoredActor(A);
            FHitResult H;const FVector To=R.At+R.Way*Step;
            if(!World->LineTraceSingleByChannel(H,R.At,To,ECC_Visibility,Q)){R.At=To;R.Gone+=Step;break;}
            auto* Host=Cast<ASentry>(H.GetActor());auto* Other=Host?nullptr:Cast<ARunner>(H.GetActor());
            const double Went=FVector::Dist(R.At,H.ImpactPoint);float Share=1;bool Keen=false;FVector At=H.ImpactPoint;
            if(Other||(Host&&!Host->Hard())){
                // Close by is not a hit. The cylinder one bumps into is wider than the person in it.
                const auto Part=Other?Flesh::Meets(*Other,R.At,R.Way,At):Flesh::Meets(Host->Feet(),Host->GetActorRotation().Yaw,176*Host->Height(),0,R.At,R.Way,At);
                if(Part==Flesh::Miss){R.Past.Add(H.GetActor());R.Gone+=Went;Step-=Went;R.At=H.ImpactPoint;continue;}
                Share=Flesh::Share(Part);Keen=Part==Flesh::Head;if(Host&&Keen)Share=1.75f;
            }else if(Host){Share=Host->Weak(H,R.Way);Keen=Share>1.3f;}
            if(Host||Other){
                const float Power=R.Power*FMath::Lerp(1.f,Gun.Floor,FMath::Clamp((float(R.Gone+Went)-Gun.Near)/(Gun.Far-Gun.Near),0.f,1.f));
                auto& B=Bills.FindOrAdd(H.GetActor());B.Sum+=Power*Share;B.Keen|=Keen;B.Slot=R.Slot;if(!B.Rounds++){B.At=At;B.Way=R.Way;B.Kind=Other?5:Host->Hard()||Keen?3:4;}
                if(Host)Host->Touch(H,Power);
            }
            Done=true;
        }
        if(Done||R.Gone>20100)Air.RemoveAtSwap(i,1,EAllowShrinking::No);
    }
    for(auto& Pair:Bills){
        const FBill& B=Pair.Value;Who.Lands(Pair.Key,B.At,B.Way,B.Kind,uint8(FMath::Clamp(FMath::RoundToInt(B.Sum/28*40),4,255)));
        if(auto* Host=Cast<ASentry>(Pair.Key)){
            const int32 Was=Who.AnimalStage();if(B.Slot==Arsenal::Animal&&Who.Timmy()&&Host->Hull>0)Who.ChargeHits=FMath::Min(24,Who.ChargeHits+B.Rounds);
            Host->Strike(&Who,B.Sum);Who.Message(TEXT(""),Host->Hull<=0?11:B.Keen?10:6);
            if(Was!=Who.AnimalStage())Who.Grown();
        }else if(auto* Other=Cast<ARunner>(Pair.Key)){
            const bool Stood=Other->Active&&Other->Fading<=0,Plated=Other->Buffer>0;Other->TakeHit(B.Sum*Arsenal::Get(B.Slot).Flesh,&Who);
            Who.Message(TEXT(""),Stood&&(!Other->Active||Other->Fading>0)?11:Plated&&Other->Buffer<=0?12:B.Keen?10:6);
        }
    }
}
// Something soft or something with a shell was in the way, here and now.
void ARunner::Lands_Implementation(AActor* Met,FVector At,FVector Way,uint8 Kind,uint8 Force){
    if(GetNetMode()==NM_DedicatedServer)return;
    if(auto* Host=Cast<ASentry>(Met))Host->Jar(At,Way,Force/40.f);else if(auto* Other=Cast<ARunner>(Met))Other->Jar(At,Way,Force/40.f);
    if(Flight)Flight->Stopped(At);
    for(TActorIterator<ADistrict> I(GetWorld());I;++I){I->Cut(At);I->Emit(At-Way*90,At+Way*8,12,Kind);break;}
    Ear::Lands(this,At,Way,Kind);
}
