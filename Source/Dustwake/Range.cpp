#include "Physic.h"
#include "Relay.h"
#include "Raid.h"
#include "Walk.h"
#include "Site.h"
#include "Mind.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "CollisionQueryParams.h"
// The shooting range: the warehouse without anybody in it, all ten guns the way the bench has them, rounds without end, and guards that only stand there.
// What one does to them is counted, so that nobody has to believe a figure on the armoury page.
namespace {
constexpr float Up=2.6f;                                         // seconds until one gets up again
// Room for a body on firm ground, and nothing between it and the eye.
bool Stands(const UWorld* World,FVector& P,const FVector& Eye){
    const FCollisionObjectQueryParams Still(ECC_WorldStatic);const FCollisionQueryParams Q(NAME_None,false);FHitResult H;
    if(!World->LineTraceSingleByObjectType(H,P+FVector(0,0,120),P-FVector(0,0,60),Still,Q)||FMath::Abs(H.ImpactPoint.Z-P.Z)>28)return false;
    P.Z=H.ImpactPoint.Z;
    if(World->SweepSingleByObjectType(H,P+FVector(0,0,62),P+FVector(0,0,150),FQuat::Identity,Still,FCollisionShape::MakeSphere(40),Q))return false;
    for(const double Z:{40.,95.,165.})if(World->LineTraceTestByObjectType(Eye,P+FVector(0,0,Z),Still,Q))return false;
    return true;
}
}
void ARunner::Practise(const URelayProfile& P,int32 Gun,int32 Color){
    if(Active||GetNetMode()!=NM_Standalone)return;
    // The whole rack, and the one in question in the hand.
    Slung.Reset();TunedFor=-1;Slung.Add(P.Build(Gun));for(int32 i=0;i<Arsenal::Count;i++)if(i!=Gun)Slung.Add(P.Build(i));
    Drill=FDrill();Enter(P.Armor,P.Pockets,Color,0,Exercise,false);
}
bool ARelayMode::OpenRange(ARunner* Who,FVector& Start,FRotator& Face){
    if(GetNetMode()!=NM_Standalone)return false;
    for(TActorIterator<ASentry> I(GetWorld());I;++I)I->Destroy();
    for(TActorIterator<ABoxCache> I(GetWorld());I;++I)I->Destroy();
    if(auto* S=ARaidState::Of(this))S->Clear();
    Muster.Reset();Marks.Reset();Range=true;Came=true;
    const FVector Stand=Site::Hospital?FVector(2760,0,0):FVector(-10400,0,0),Eye=Stand+FVector(0,0,159);Start=Stand+FVector(0,0,114);Face=FRotator::ZeroRotator;
    // Seven of them, near to far, and never two behind each other.
    TArray<double> Taken;static constexpr double Far[]={720,1150,1650,2400,3300,4500,6000},Aside[]={0,90,-90,190,-190,300,-300,420,-420,560,-560,720,-720,900,-900};
    for(int32 k=0;k<int32(UE_ARRAY_COUNT(Far));k++){
        bool Done=false;
        for(const double Nudge:{0.,-60.,60.,-140.,140.,-260.,260.,-420.,420.})for(const double Side:Aside){
            const double Y=(k%2?-1:1)*Side;FVector P=Stand+FVector(Far[k]+Nudge,Y,0);const double Way=FMath::RadiansToDegrees(FMath::Atan2(P.Y-Stand.Y,P.X-Stand.X));
            if(Done||Taken.ContainsByPredicate([&](double T){return FMath::Abs(T-Way)<(k<3?6.:3.4);})||!Stands(GetWorld(),P,Eye))continue;
            Done=true;Taken.Add(Way);auto& M=Marks.AddDefaulted_GetRef();M.From=M.To=P;M.Grade=k==4?1:0;
        }
    }
    // And one that walks up and down across the aisle.
    for(double X=1400;X<=4200;X+=100){
        for(const double Wide:{430.,340.,250.,190.}){
            FVector A=Stand+FVector(X,-Wide,0),B=Stand+FVector(X,Wide,0);FHitResult H;
            if(!Stands(GetWorld(),A,Eye)||!Stands(GetWorld(),B,Eye)||GetWorld()->SweepSingleByObjectType(H,A+FVector(0,0,90),B+FVector(0,0,90),FQuat::Identity,FCollisionObjectQueryParams(ECC_WorldStatic),FCollisionShape::MakeSphere(42),FCollisionQueryParams(NAME_None,false)))continue;
            auto& M=Marks.AddDefaulted_GetRef();M.From=A;M.To=B;X=1e6;break;
        }
    }
    UE_LOG(LogTemp,Display,TEXT("RANGE open marks=%d"),Marks.Num());
    return true;
}
void ARelayMode::RangeTick(float D){
    for(auto& M:Marks){
        auto* Man=M.Man.Get();
        if(Man&&Man->Hull<=0&&(M.Down+=D)>Up){Man->Destroy();Man=nullptr;}
        if(Man)continue;
        M.Down=0;const bool Walks=!M.From.Equals(M.To);Man=Post(M.From,Walks?90.f:180.f,M.Grade,0,true);M.Man=Man;
        if(Man){Man->Dummy=true;Man->Lane[0]=M.From;Man->Lane[1]=M.To;Man->Stage=true;}
    }
    for(TActorIterator<ARunner> I(GetWorld());I;++I)if(I->Active&&I->Practises()){I->Reserve=FMath::Max(I->Reserve,I->MagSize()*4);I->TimeLeft=360;I->Hp=I->Maximum;for(int32 k=0;k<I->Satchel.Num();k++)I->Satchel[k]=FMath::Max(I->Satchel[k],Physic::Of(k).First);}
}
// It only stands there, or walks up and down. A round shoves it like any other, and it goes back to its place.
void ASentry::Parade(float D){
    Reels=FMath::Max(0.f,Reels-D);Jam=Charge=Plume=0;Volley=0;Drift*=FMath::Exp(-D*5.f);
    const bool Walks=!Lane[0].Equals(Lane[1]);const FVector To=Lane[Walks?Leg:0]-Feet();FVector V=Drift;
    if(Walks&&To.Size2D()<34)Leg^=1;
    if(Reels<=0&&To.Size2D()>(Walks?34:22))V+=To.GetSafeNormal2D()*(Walks?165:90);
    if(V.SizeSquared2D()>4)SetActorLocation(TakeStep(GetWorld(),this,Feet(),V*D,Girth(),Stand()*2)+FVector(0,0,Stand()+2));
    const float Yaw=Walks?float(To.Rotation().Yaw):180.f;SetActorRotation(FMath::RInterpTo(GetActorRotation(),FRotator(0,Yaw,0),D,Walks?6.f:3.f));
}
// The count starts again with every new one, or after a breath without a hit.
void ARunner::Counted(const ASentry* On,float HowMuch){
    const double Now=GetWorld()->GetTimeSeconds();
    if(Drill.On!=On||Drill.Down||Now-Drill.Last>2.2){Drill=FDrill();Drill.On=On;Drill.First=Now;}
    Drill.Hits++;Drill.Dealt+=HowMuch;Drill.Last=Now;Drill.Far=float(FVector::Dist(On->GetActorLocation(),GetActorLocation()))/100;Drill.Down=On->Hull<=0;
}
