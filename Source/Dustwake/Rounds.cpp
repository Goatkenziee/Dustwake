#include "Rounds.h"
#include "Loose.h"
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
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"

DEFINE_LOG_CATEGORY(LogWeaponDamage);

namespace {
// Where a ray first comes closer to the line A B than R, as centimetres along it, or -1. Off: how far it goes by the line at its closest.
double Rod(const FVector& From,const FVector& Way,const FVector& A,const FVector& B,double R,double& Off_){
    const FVector U=B-A,W=From-A;const double b=Way|U,c=U|U,d=Way|W,e=U|W,Den=c-b*b;
    const double T=FMath::Clamp(Den>1e-6?(e-b*d)/Den:.5,0.,1.);const FVector Near=A+U*T;       // the place on the line that comes closest
    const double Along=(Near-From)|Way,Off=FVector::DistSquared(From+Way*Along,Near);Off_=Along<0?1e9:FMath::Sqrt(Off);
    if(Off>R*R)return -1;const double In=Along-FMath::Sqrt(R*R-Off);return In>=0?In:Along>=0?0:-1;
}
}
const TCHAR* Reason(EVerdict V){
    static const TCHAR* const N[]={TEXT("PASS"),TEXT("NOT_IN_THE_RAID"),TEXT("LINE_UP"),TEXT("DOWN"),TEXT("ROLLING"),TEXT("HELPING"),TEXT("RELOADING"),TEXT("HEALING"),TEXT("TOO_SOON"),TEXT("ON_THE_CHAIN"),TEXT("IN_BURST"),TEXT("NOT_A_NUMBER"),TEXT("EMPTY"),TEXT("ANGLE"),TEXT("GUN_NOT_UP")};
    return N[FMath::Clamp(int32(V),0,int32(EVerdict::Many)-1)];
}
bool FFlight::Exact=false;
// ---- where everybody was
void FWake::Note(double When,const FVector& Feet,float Yaw){
    // Two notes lie at least a hundredth of a second apart, so that the book is long enough for a fast computer.
    if(Num>1){const int32 Before=(Last+Most-1)%Most;if(When-Spots[Before].When<.012&&When>=Spots[Last].When){Spots[Last]={When,Feet,Yaw};return;}}
    Last=(Last+1)%Most;Num=FMath::Min(Num+1,Most);Spots[Last]={When,Feet,Yaw};
}
FWake::FSpot FWake::At(double When) const{
    if(!Num)return {};
    FSpot Later=Spots[Last];if(When>=Later.When)return Later;
    for(int32 k=1;k<Num;k++){
        const FSpot& Early=Spots[(Last+Most-k)%Most];
        if(Early.When<=When){
            // Somebody who was put somewhere else in between has not been on the way there.
            if(FVector::DistSquared(Early.Feet,Later.Feet)>FMath::Square(300.))return When-Early.When<Later.When-When?Early:Later;
            const double Part=FMath::Clamp((When-Early.When)/FMath::Max(1e-6,Later.When-Early.When),0.,1.);
            return {When,FMath::Lerp(Early.Feet,Later.Feet,Part),Early.Yaw+float(FRotator::NormalizeAxis(Later.Yaw-Early.Yaw)*Part)};
        }
        Later=Early;
    }
    return Later;
}
static FVector Soles(const ARunner& Who){return Who.GetActorLocation()-FVector(0,0,Who.GetCapsuleComponent()->GetScaledCapsuleHalfHeight());}
UWakes* UWakes::Of(const UObject* Asker){const auto* World=Asker?Asker->GetWorld():nullptr;return World?World->GetSubsystem<UWakes>():nullptr;}
TStatId UWakes::GetStatId() const{RETURN_QUICK_DECLARE_CYCLE_STAT(UWakes,STATGROUP_Tickables);}
void UWakes::Tick(float D){
    auto* World=GetWorld();if(!World||World->GetNetMode()==NM_Client)return;
    const double Now=World->GetTimeSeconds();TSet<const AActor*> Here;
    for(TActorIterator<ASentry> I(World);I;++I)if(I->Hull>0){All.FindOrAdd(*I).Note(Now,I->Feet(),I->GetActorRotation().Yaw);Here.Add(*I);}
    for(TActorIterator<ARunner> I(World);I;++I)if(I->Active){All.FindOrAdd(*I).Note(Now,Soles(**I),I->GetActorRotation().Yaw);Here.Add(*I);}
    if(All.Num()>Here.Num())for(auto I=All.CreateIterator();I;++I)if(!Here.Contains(I.Key()))I.RemoveCurrent();
}
FWake::FSpot UWakes::At(const AActor* Who,double When) const{const auto* W=All.Find(Who);return W?W->At(When):FWake::FSpot();}
// ---- the body
const TCHAR* Flesh::Name(EPart P){return P==Head?TEXT("HEAD"):P==Trunk?TEXT("TRUNK"):P==Arm?TEXT("ARM"):P==Leg?TEXT("LEG"):TEXT("PLATE");}
Flesh::FShape Flesh::Book(float Tall,float Low){
    // In parts of the standing height. Whoever crouches folds the legs and keeps the trunk.
    FShape S;const double T=Tall,L=Low,Arms=T/180;
    S.Hips=FVector(0,0,T*FMath::Lerp(.52,.27,L));S.Neck=FVector(7*L,0,T*FMath::Lerp(.82,.55,L));S.Skull=FVector(10*L,0,T*FMath::Lerp(.915,.645,L)+.5);
    for(int32 i:{0,1}){
        const double s=i?1:-1;
        S.Shoulder[i]=S.Neck+FVector(0,s*19,0);S.Elbow[i]=S.Neck+FVector(11,s*27,-24*Arms);S.Hand[i]=S.Neck+FVector(42,s*7,-8);      // both arms are on the gun: elbows out, hands in front of the chest
        S.Foot[i]=FVector(18*L*s,s*13,12);S.Knee[i]=(S.Hips+FVector(0,s*10,0)+S.Foot[i])*.5+FVector(14*L,0,0);
    }
    return S;
}
// Reads the joints off a body that has been posed within the last quarter of a second.
static bool Drawn(const USkeletalMeshComponent* Body,const FVector& Feet,float Yaw,float Tall,Flesh::FShape& S){
    const auto* Mesh=Cast<UTransitMesh>(Body);if(!Mesh||!Mesh->GetWorld()||Mesh->Posed<0||Mesh->GetWorld()->GetTimeSeconds()-Mesh->Posed>.25)return false;
    const FRotator Turn(0,Yaw,0);auto At=[&](const TCHAR* Bone){return Turn.UnrotateVector(Mesh->GetSocketLocation(Bone)-Feet);};
    const FTransform Top=Mesh->GetSocketTransform(TEXT("head"));S.Skull=Turn.UnrotateVector(Top.GetLocation()+Top.GetRotation().GetAxisX()*(8.5*Tall)-Feet);
    S.Neck=At(TEXT("neck_01"));S.Hips=At(TEXT("pelvis"));S.Fat=Tall;
    static const TCHAR* const N[5][2]={{TEXT("upperarm_l"),TEXT("upperarm_r")},{TEXT("lowerarm_l"),TEXT("lowerarm_r")},{TEXT("hand_l"),TEXT("hand_r")},{TEXT("calf_l"),TEXT("calf_r")},{TEXT("foot_l"),TEXT("foot_r")}};
    for(int32 i:{0,1}){S.Shoulder[i]=At(N[0][i]);S.Elbow[i]=At(N[1][i]);S.Hand[i]=At(N[2][i]);S.Knee[i]=At(N[3][i]);S.Foot[i]=At(N[4][i]);}
    return S.Skull.SizeSquared()<FMath::Square(320.)&&!S.Skull.ContainsNaN();
}
Flesh::FShape Flesh::Of(const ARunner& Who){
    FShape S;if(Drawn(Who.GetMesh(),Soles(Who),Who.GetActorRotation().Yaw,1,S))return S;
    if(Who.Fading>0||Who.IsRolling()){                                          // on the floor, or a ball
        const double L=Who.Fading>0?78:14,Z=Who.Fading>0?20:44;S=Book(180,1);S.Hips=FVector(-L*.4,0,Z);S.Neck=FVector(L*.6,0,Z);S.Skull=FVector(L,0,Z+4);
        for(int32 i:{0,1}){const double s=i?1:-1;S.Shoulder[i]=S.Neck+FVector(0,s*17,0);S.Elbow[i]=S.Hand[i]=S.Shoulder[i];S.Knee[i]=FVector(-L*.8,s*10,Z*.6);S.Foot[i]=FVector(-L*1.1,s*12,10);}
        return S;
    }
    return Book(180,FMath::Clamp(Who.CrouchBlend+.35f*Who.SlideBlend,0.f,1.2f));
}
Flesh::FShape Flesh::Of(const ASentry& Who){FShape S;if(Drawn(Who.HostBody,Who.Feet(),Who.GetActorRotation().Yaw,Who.Height(),S))return S;S=Book(176*Who.Height(),0);S.Fat=Who.Height();return S;}
Flesh::EPart Flesh::Meets(const FShape& S,const FVector& Feet,float Yaw,const FVector& From,const FVector& Way,double Thick,double& Along){
    // The round is brought to the body, not the body to the round.
    const FRotator Turn(0,Yaw,0);const FVector O=Turn.UnrotateVector(From-Feet),V=Turn.UnrotateVector(Way);
    // What the line itself goes through counts first. Only if that is nothing at all the width of the round decides, and then for whatever it passed most closely.
    double Best=1e18,Least=Thick,By=0;EPart Part=Miss,Near=Miss;
    auto Try=[&](EPart P,const FVector& A,const FVector& B,double Radius){const double R=Radius*S.Fat;double Off=0;const double T=Rod(O,V,A,B,R,Off);if(T>=0){if(T<Best){Best=T;Part=P;}}else if(Off-R<Least){Least=Off-R;By=((A+B)*.5-O)|V;Near=P;}};
    const FVector Up=(S.Skull-S.Neck).GetSafeNormal(),Spine=S.Neck-S.Hips;const double Long=FMath::Max(1.,Spine.Size());
    Try(Head,S.Skull-Up*4.5,S.Skull+Up*4.5,13.5);
    Try(Trunk,S.Hips,S.Hips+Spine*FMath::Max(.3,1-12/Long),21);Try(Trunk,FMath::Lerp(S.Shoulder[0],S.Shoulder[1],.16),FMath::Lerp(S.Shoulder[0],S.Shoulder[1],.84),11);
    for(int32 i:{0,1}){
        const FVector Hip=S.Hips+(S.Shoulder[i]-S.Shoulder[1-i]).GetSafeNormal()*10;
        Try(Leg,Hip,S.Knee[i],12);Try(Leg,S.Knee[i],S.Foot[i],10);Try(Arm,S.Shoulder[i],S.Elbow[i],7.5);Try(Arm,S.Elbow[i],S.Hand[i],6.5);
    }
    if(Part!=Miss){Along=Best;return Part;}
    Along=FMath::Max(0.,By);return Near;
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
void FFlight::Fire(ARunner& Who,const FVector& From,const FVector& Way,float Power,double Seen,int32 Shot,int32 Pellet,float Focus){
    auto& R=Air.AddDefaulted_GetRef();R.At=From;R.Way=Way;R.Power=Power;R.Slot=Who.GunId();R.Speed=Who.Gear().Hand.Speed;R.Focus=Focus;R.End=Arsenal::Fall(R.Slot,Focus).End;R.Seen=Seen;R.Shot=Shot;R.Pellet=Pellet;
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
        for(TActorIterator<ADistrict> I(Who.GetWorld());I;++I){I->Emit(Now.From,Now.To,12,Now.Surface);if(Now.Of==2)I->Emit(Now.From,Now.To,16,2);if(Wall)I->Scar(H.ImpactPoint,H.ImpactNormal,Now.Surface);break;}
    }
}
bool FFlight::First(const ARunner& Who,const FVector& From,const FVector& Way,double Length,double When,double Gone,FMet& Out,float Power){
    auto* World=Who.GetWorld();const auto* Wakes=UWakes::Of(&Who);Out=FMet();Out.Along=Length;
    // Walls and furniture first. Nobody who can be hit stands in this trace, they are asked one by one, each where they stood.
    FCollisionQueryParams Q(NAME_None,false,&Who);
    for(TActorIterator<ASentry> I(World);I;++I)if(I->Hull>0)Q.AddIgnoredActor(*I);
    for(TActorIterator<ARunner> I(World);I;++I)if(*I!=&Who&&I->Active)Q.AddIgnoredActor(*I);
    FHitResult H;if(World->LineTraceSingleByChannel(H,From,From+Way*Length,ECC_Visibility,Q)){Out.Wall=true;Out.Along=FVector::Dist(From,H.ImpactPoint);Out.Where=H.ImpactPoint;Out.Thing=H;}
    // The dot in the middle of the screen covers about a thousandth of the distance. Whoever it touches is hit.
    const double Thick=FMath::Min(16.,.0011*Gone);
    auto Close=[&](const FVector& Middle,double Reach){const double T=FMath::Clamp((Middle-From)|Way,0.,Length);return FVector::DistSquared(From+Way*T,Middle)<Reach*Reach;};
    auto Was=[&](const AActor* A,const FVector& Feet,float Yaw){FWake::FSpot S;if(When>=0&&Wakes)S=Wakes->At(A,When);if(S.When<0){S.When=When;S.Feet=Feet;S.Yaw=Yaw;}return S;};
    FHitResult In;                                      // where in the works of a machine it ends, if that is where it ends
    for(TActorIterator<ASentry> I(World);I;++I){
        if(I->Hull<=0)continue;
        const double High=I->Stand(),Wide=FMath::Max(double(I->Girth()),High)+70;const FVector Feet=I->Feet();if(!Close(Feet+FVector(0,0,High),Wide+520))continue;
        const auto S=Was(*I,Feet,I->GetActorRotation().Yaw);if(!Close(S.Feet+FVector(0,0,High),Wide))continue;
        const FVector Shift=Feet-S.Feet;double T=0;
        if(I->Hard()){
            // The works of a machine stand where they stand now. So the round goes over there instead.
            FHitResult P;if(!I->ActorLineTraceSingle(P,From+Shift,From+Shift+Way*Out.Along,ECC_Visibility,FCollisionQueryParams(NAME_None,false)))continue;
            T=FVector::Dist(From+Shift,P.ImpactPoint);if(T>=Out.Along)continue;
            Out=FMet();Out.Host=*I;Out.Along=T;Out.Where=P.ImpactPoint;Out.Weak=I->Weak(P,Way);In=P;
        }else if(const auto Part=Flesh::Meets(Flesh::Of(**I),S.Feet,S.Yaw,From,Way,Thick,T);Part!=Flesh::Miss&&T<Out.Along){Out=FMet();Out.Host=*I;Out.Part=Part;Out.Along=T;Out.Where=From+Way*T+Shift;}
    }
    for(TActorIterator<ARunner> I(World);I;++I){
        // Rounds of one's own crew do not count, and they do not stop either.
        if(*I==&Who||!I->Active||(Who.CrewId&&I->CrewId==Who.CrewId))continue;
        const FVector Feet=Soles(**I);if(!Close(Feet+FVector(0,0,90),680))continue;
        const auto S=Was(*I,Feet,I->GetActorRotation().Yaw);if(!Close(S.Feet+FVector(0,0,90),160))continue;
        double T=0;const auto Part=Flesh::Meets(Flesh::Of(**I),S.Feet,S.Yaw,From,Way,Thick,T);
        if(Part!=Flesh::Miss&&T<Out.Along){Out=FMet();Out.Other=*I;Out.Part=Part;Out.Along=T;Out.Where=From+Way*T+(Feet-S.Feet);}
    }
    if(Power>0&&Out.Host&&Out.Host->Hard())Out.Host->Touch(In,Power);         // only now: somebody may stand in front of it
    return Out.Wall||Out.Host||Out.Other;
}
#define SHOT_LOG(Format,...) do{if(Told){UE_LOG(LogWeaponDamage,Log,Format,##__VA_ARGS__);}else{UE_LOG(LogWeaponDamage,Verbose,Format,##__VA_ARGS__);}}while(0)
void FFlight::Fly(ARunner& Who,float D,int32 First_){
    if(Air.Num()<=First_)return;
    struct FBill{float Sum=0;bool Keen=false;int32 Slot=0,Shot=0,Rounds=0;FVector At=FVector::ZeroVector,Way=FVector::ZeroVector;uint8 Kind=4;};           // everything that one body got in this moment
    TMap<AActor*,FBill> Bills;const bool Told=Who.Person();
    for(int32 i=Air.Num()-1;i>=First_;i--){
        auto& R=Air[i];const double Step=FMath::Min(R.Speed*100.*D,double(R.End)-R.Gone);
        FMet M;const bool Met=First(Who,R.At,R.Way,Step,R.Seen<0?-1:R.Seen+FMath::Max(0.,R.Age-Fair),R.Gone,M,R.Power);
        if(!Met){
            R.At+=R.Way*Step;R.Gone+=Step;R.Age+=D;if(R.Gone<R.End-.5)continue;
            SHOT_LOG(TEXT("SHOT %d.%d server END RANGE at=%.0fcm=%.1fm flew=%.3fs"),R.Shot,R.Pellet,R.Gone,R.Gone/100,R.Age);
        }else{
            const double Went=R.Gone+M.Along,Flew=R.Age+M.Along/FMath::Max(1.,R.Speed*100.);
            SHOT_LOG(TEXT("SHOT %d.%d server END %s at=%.0fcm=%.1fm flew=%.3fs"),R.Shot,R.Pellet,M.Wall?TEXT("WALL"):TEXT("BODY"),Went,Went/100,Flew);
            if(M.Wall)Loose::Hit(M.Thing,R.Way,R.Power/28*Arsenal::Share(R.Slot,float(Went),R.Focus),&Who);
            else{
                const auto& Gun=Arsenal::Get(R.Slot);AActor* Body=M.Host?static_cast<AActor*>(M.Host):M.Other;const bool Hard=M.Host&&M.Host->Hard(),Keen=Hard?M.Weak>1.3f:M.Part==Flesh::Head;
                const float Fall=Arsenal::Share(R.Slot,float(Went),R.Focus),Place=Hard?M.Weak:Arsenal::Part(R.Slot,M.Part),Coat=M.Other?Gun.Flesh:Hard?Arsenal::Steel(R.Slot):1.f,Raw=R.Power*Fall*Place*Coat;
                SHOT_LOG(TEXT("SHOT %d.%d server DAMAGE base=%.2f in=%.0fcm=%.2fm falloff=%.4f part=%s x%.2f %s x%.3f raw=%.4f"),R.Shot,R.Pellet,R.Power,Went,Went/100,Fall,Flesh::Name(M.Part),Place,M.Other?TEXT("person"):Hard?TEXT("machine"):TEXT("host"),Coat,Raw);
                auto& B=Bills.FindOrAdd(Body);B.Sum+=Raw;B.Keen|=Keen;B.Slot=R.Slot;B.Shot=R.Shot;if(!B.Rounds++){B.At=M.Where;B.Way=R.Way;B.Kind=M.Other?5:Hard||Keen?3:4;}
            }
        }
        Air.RemoveAtSwap(i,1,EAllowShrinking::No);
    }
    for(auto& Pair:Bills){
        const FBill& B=Pair.Value;auto* Host=Cast<ASentry>(Pair.Key);auto* Other=Cast<ARunner>(Pair.Key);
        const uint8 Force=uint8(FMath::Clamp(FMath::RoundToInt(B.Sum/(Other?Arsenal::Get(B.Slot).Flesh:1.f)/28*40),4,255));
        int32 Tell=6;if(!Other)Who.Lands(Pair.Key,B.At,B.Way,B.Kind,Force);
        if(Host){
            const int32 Was=Who.AnimalStage();const float Had=Host->Hull;if(B.Slot==Arsenal::Animal&&Who.Timmy()&&Host->Hull>0)Who.ChargeHits=FMath::Min(24,Who.ChargeHits+B.Rounds);
            Host->Strike(&Who,B.Sum);Tell=Host->Hull<=0?11:B.Keen?10:6;
            SHOT_LOG(TEXT("SHOT %d server APPLY %s grade=%d hull=%.2f>%.2f took=%.2f rounds=%d relevant=%s"),B.Shot,*Host->GetName(),Host->Grade,Had,Host->Hull,Had-Host->Hull,B.Rounds,Host->bAlwaysRelevant?TEXT("always"):TEXT("by distance"));
            if(Was!=Who.AnimalStage())Who.Grown();
        }else if(Other){
            const bool Stood=Other->Active&&Other->Fading<=0;const auto Took=Other->TakeHit(B.Sum,&Who);Who.Lands(Pair.Key,B.At,B.Way,Took.Met>0?Took.Plate>0?6:7:B.Kind,Force);
            if(Took.Why)SHOT_LOG(TEXT("SHOT %d server APPLY %s NOTHING reason=%s raw=%.2f"),B.Shot,*Other->GetName(),Took.Why,B.Sum);
            else SHOT_LOG(TEXT("SHOT %d server APPLY %s plate=%d>%d health=%d>%d raw=%.2f worn=%.2f felt=%.2f rounds=%d relevant=%s"),B.Shot,*Other->GetName(),Took.PlateWas,Took.Plate,Took.HealthWas,Took.Health,B.Sum,Took.Met,Took.Felt,B.Rounds,Other->bAlwaysRelevant?TEXT("always"):TEXT("by distance"));
            if(Took.Why)continue;                                                       // nobody is told of a hit that did nothing
            Tell=(Stood&&(!Other->Active||Other->Fading>0)?11:Took.Met>0?Took.Plate>0?13:12:14)+(B.Keen?64:0);
        }
        Who.Message(TEXT(""),Tell);const int32 Say=Tell&63;SHOT_LOG(TEXT("SHOT %d client HIT kind=%s%s"),B.Shot,Say==11?TEXT("DOWN"):Say==12?TEXT("PLATE_GONE"):Say==13?TEXT("PLATE"):Say==10?TEXT("WEAK_SPOT"):TEXT("BODY"),Tell>=64?TEXT(" HEAD"):TEXT(""));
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
