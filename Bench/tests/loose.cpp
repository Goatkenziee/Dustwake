// What is not screwed down: how it falls and rolls, how the chain tears it out, holds it and hurls it, and that the building is whole again afterwards.
#include "stage.h"
#include "Raid.h"
#include "Mind.h"
#include "Walk.h"
#include "Haul.h"
#include "Rounds.h"
#include "Chain.h"
#include "Loose.h"
#include "Components/CapsuleComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
using namespace Stage;
namespace {
struct FPiece{UStaticMeshComponent* Heap;FTransform At;int32 Kind;FVector Mid()const{return At.TransformPosition(Heap->GetStaticMesh()->GetBoundingBox().GetCenter());}};
// Every piece in the building that can come loose.
TArray<FPiece> Census(UWorld* W){
    TArray<FPiece> All;for(TActorIterator<AActor> I(W);I;++I){if(I->IsA<ALoose>())continue;TArray<UStaticMeshComponent*> L;I->GetComponents(L);for(auto* C:L)if(const int32 K=Loose::Find(C);K>=0){
        if(auto* H=Cast<UInstancedStaticMeshComponent>(C)){for(int32 i=0;i<H->GetInstanceCount();i++){FTransform T;H->GetInstanceTransform(i,T,true);All.Add({C,T,K});}}else All.Add({C,C->GetComponentTransform(),K});}}
    return All;
}
int32 KindOf(const TCHAR* Name){for(int32 i=0;i<Loose::Num();i++)if(!FCString::Strcmp(Loose::Kind(i).Mesh,Name))return i;return -1;}
// Alone in the building, with the real key.
struct FYard{
    Raid R{NM_ListenServer,true};ARelayPilot* P=nullptr;ARunner* M=nullptr;
    explicit FYard(FVector At=FVector(-6300,0,96),float Yaw=0){
        P=R.Join(true);R.Run(.6);P->Pick(0);R.Run(.8);M=R.Man(0);for(TActorIterator<ASentry> I(R.W);I;++I)I->Destroy();
        R.Mode->Raw=true;Stage::Paths(UWalkMap::Of(R.Mode));M->SetActorLocation(At);P->SetControlRotation(FRotator(0,Yaw,0));R.Run(.3);M->Stamina=100;M->Hp=M->Maximum;
    }
    void Face(const FVector& At){P->SetControlRotation((At-M->ViewOrigin()).Rotation());R.Run(.05);}
    ASentry* Guard(const FVector& Floor,int32 Grade){auto* G=R.Mode->Post(Floor,180,Grade,0,false);G->Stage=true;return G;}
    ARunner* Other(int32 Crew,const FVector& At){auto* C=ACourierMind::Send(R.W,Crew,0);auto* W=Cast<ARunner>(C->GetPawn());R.Run(.3);C->SetActorTickEnabled(false);W->SetActorLocation(At);R.Run(.1);return W;}
    // One of these out of the building, set down where the test wants it.
    ALoose* Give(const TCHAR* Name,const FVector& Floor,float Yaw=0){
        const int32 K=KindOf(Name);for(const auto& Q:Census(R.W))if(Q.Kind==K){auto* L=ALoose::Tear(Q.Heap,Q.At,K);if(!L)return nullptr;L->Body.Turn=FQuat(FVector::UpVector,FMath::DegreesToRadians(double(Yaw)));L->Body.At=Floor+FVector(0,0,L->Body.Half.Z+.6);L->Shove(FVector(0,0,-1),L->Body.At,nullptr);return L;}
        return nullptr;
    }
    // The chain takes it, as if somebody pressed the key.
    bool Hold(ALoose* L){Face(L->Body.At);M->ReelCooldown=0;M->Stamina=100;M->Reel(true);return R.Until(3.,[&]{return L->State==ALoose::Held;});}
};
}
TEST(loose_box_falls_and_rests){
    FYard Y;FTumble B;B.Half=FVector(28,20,33);B.Kilos=18;B.At=FVector(-6000,0,190);B.Turn=FRotator(31,20,44).Quaternion();double T=0,Low=1e9;
    for(;T<8&&!B.Rests();T+=1/30.){B.Step(Y.R.W,1/30.,FCollisionQueryParams());Low=FMath::Min(Low,B.Room().Min.Z);}
    double Up=0;for(const FVector& A:{FVector(1,0,0),FVector(0,1,0),FVector(0,0,1)})Up=FMath::Max(Up,FMath::Abs(B.Turn.RotateVector(A).Z));
    Note=Text("rests after %.2f s, its lowest corner at %.1f, never lower than %.1f, %.1f degrees off",T,B.Room().Min.Z,Low,FMath::RadiansToDegrees(FMath::Acos(Up)));
    EXPECT(T<4);EXPECT(FMath::Abs(B.Room().Min.Z)<2.5);EXPECT(Low>-7);EXPECT(Up>.997);
}
TEST(loose_drum_rolls){
    FYard Y;FTumble B;B.Round=true;B.Half=FVector(29,29,44);B.Kilos=24;B.At=FVector(-6200,0,31);B.Turn=FQuat(FVector(1,0,0),HALF_PI);B.Speed=FVector(320,0,0);double Worst=0;
    for(double T=0;T<2.6;T+=1/30.){B.Step(Y.R.W,1/30.,FCollisionQueryParams());Worst=FMath::Max(Worst,B.At.Z-29);}
    const double Off=B.At.X+6200,Slip=B.Speed.X-B.Spin.Y*29;Note=Text("rolled %.0f cm, now %.0f cm/s, slips %.0f cm/s, lifted %.1f cm at most",Off,B.Speed.X,Slip,Worst);
    EXPECT(Off>330);EXPECT(FMath::Abs(Slip)<30);EXPECT(Worst<14);EXPECT(B.At.Z>20);
}
TEST(loose_never_leaves_the_building){
    FYard Y;FRandomStream D(41);int32 Lost=0,Awake=0;double Deepest=1e9;struct FFrom{FVector At;};const FVector Rooms[]={{-4500,0,140},{5000,0,170},{800,-900,160},{-8000,300,150},{-5400,-3200,150}};
    for(int32 n=0;n<110;n++){
        FTumble B;const auto& K=Loose::Kind(D.RandRange(0,Loose::Num()-1));B.Kilos=K.Kilos;B.Round=K.Round;const double S=8+9*FMath::Sqrt(K.Kilos);B.Half=B.Round?FVector(S*.6,S*.6,S):FVector(S*D.FRandRange(.5f,1),S*D.FRandRange(.5f,1),S*D.FRandRange(.5f,1));
        B.At=Rooms[n%5];B.Turn=D.VRand().Rotation().Quaternion();B.Speed=D.VRand()*Loose::Pace(K.Kilos);B.Spin=D.VRand()*8;
        for(double T=0;T<6&&!B.Rests();T+=1/30.)B.Step(Y.R.W,1/30.,FCollisionQueryParams());
        const auto* Room=Site::RoomAt(B.At);const bool Out=!Room||B.At.Z<Room->Z0-6;Lost+=Out;Awake+=!B.Rests();if(Room)Deepest=FMath::Min(Deepest,B.Room().Min.Z-Room->Z0);if(Out)Note+=Text("%s at %.0f %.0f %.0f; ",Bench::Narrow(FString(K.Mesh).Std_()).c_str(),B.At.X,B.At.Y,B.At.Z);
    }
    Note+=Text("%d lost, %d still moving after six seconds, deepest %.1f under a floor",Lost,Awake,Deepest);EXPECT(Lost==0);EXPECT(Awake<12);
}
TEST(loose_kinds_stand_in_the_hospital){
    FYard Y;TMap<int32,int32> N;for(const auto& Q:Census(Y.R.W))N.FindOrAdd(Q.Kind)++;int32 All=0,Bare=0;
    for(int32 i=0;i<Loose::Num();i++){const int32 n=N.FindRef(i);All+=n;if(!n){Bare++;Note+=Bench::Narrow(FString(Loose::Kind(i).Mesh).Std_())+" ";}EXPECT(Loose::Kind(i).Kilos>.5f&&Loose::Kind(i).Kilos<50);}
    Note+=Text("missing; %d pieces of %d kinds",All,Loose::Num()-Bare);EXPECT(Bare<=2);EXPECT(All>380);
}
// The real key, at the real furniture where it stands.
TEST(loose_chain_tears_out_furniture){
    FYard Y;for(TActorIterator<ABoxCache> I(Y.R.W);I;++I)I->Destroy();int32 Tried=0,Came=0,Missed=0;std::string Names;const FCollisionQueryParams Q(NAME_None,false,Y.M);
    for(const TCHAR* Name:{TEXT("schoolchair"),TEXT("barrel_a"),TEXT("crate_b"),TEXT("bed"),TEXT("wheelchair"),TEXT("carton"),TEXT("stool_a"),TEXT("bin"),TEXT("trolley"),TEXT("h_gurney"),TEXT("bench"),TEXT("h_drip")}){
        const int32 K=KindOf(Name);int32 Done=0;const auto All=Census(Y.R.W);
        for(const auto& S:All){
            if(S.Kind!=K||Done>=2)continue;
            // A place to stand from which one sees it.
            const FVector Mid=S.Mid();bool Stands=false;
            for(int32 a=0;a<16&&!Stands;a++)for(double L:{420.,620.}){
                FHitResult F;const FVector Over=Mid+FRotator(0,a*22.5,0).RotateVector(FVector(L,0,60));if(!Site::Within(Over)||!Y.R.W->LineTraceSingleByChannel(F,Over,Over-FVector(0,0,400),ECC_Visibility,Q)||F.ImpactNormal.Z<.9||F.ImpactPoint.Z>Mid.Z+20)continue;
                const FVector At=FVector(F.ImpactPoint)+FVector(0,0,97);if(Y.R.W->OverlapBlockingTestByChannel(At,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(38,94),Q))continue;
                Y.M->SetActorLocation(At);Y.R.Run(.12);Y.Face(Mid);FHitResult H;const FVector Eye=Y.M->ViewOrigin();
                if(!Y.R.W->LineTraceSingleByChannel(H,Eye,Eye+(Mid-Eye)*1.2,ECC_Visibility,Q)||H.GetComponent()!=S.Heap||!Loose::Can(H))continue;
                Stands=true;break;
            }
            if(!Stands)continue;
            Done++;Tried++;const int32 Before=Census(Y.R.W).Num();Y.M->ReelCooldown=0;Y.M->Stamina=100;Y.M->Reel(true);
            if(Y.M->ChainKind!=Claw::Load){Missed++;Names+=Text("%s kind %d at %.0f %.0f from %.0f %.0f; ",Bench::Narrow(FString(Name).Std_()).c_str(),int(Y.M->ChainKind),Mid.X,Mid.Y,Y.M->GetActorLocation().X,Y.M->GetActorLocation().Y);Y.M->LetGo();continue;}
            const bool Got=Y.R.Until(3.2,[&]{const auto* L=Y.M->Carries();return L&&L->State==ALoose::Held;});Came+=Got;
            const auto* L=Y.M->Carries();if(!Got)Names+=Text("%s %.0f cm away state %d, stood at %.0f %.0f from %.0f %.0f; ",Bench::Narrow(FString(Name).Std_()).c_str(),L?FVector::Dist(L->Body.At,Y.M->ViewOrigin()):-1,L?int(L->State):-1,Mid.X,Mid.Y,Y.M->GetActorLocation().X,Y.M->GetActorLocation().Y);
            else{EXPECT(Census(Y.R.W).Num()<Before);Y.R.Run(.5);EXPECT(FVector::Dist(L->Body.At,L->Post())<60+L->Wide()*.6);}
            if(Y.M->ChainKind)Y.M->Reel(true);             // it may have let go by itself, when the thing stood in the second row. Another pull would throw it again
            Y.R.Run(.2);EXPECT(!Y.M->ChainKind);
        }
    }
    Note=Text("%d tried, %d in the hand, %d not taken. ",Tried,Came,Missed)+Names;EXPECT(Tried>=16);EXPECT(Missed==0);EXPECT(Came>=Tried*.85);
}
TEST(loose_hurled_hurts_once){
    FYard Y;for(const TCHAR* Name:{TEXT("schoolchair"),TEXT("crate_b"),TEXT("barrel_a"),TEXT("h_gurney")}){
        auto* L=Y.Give(Name,FVector(-6300+480,0,0));EXPECT(L!=nullptr);if(!L)continue;Y.R.Run(.3);const bool Got=Y.Hold(L);EXPECT(Got);if(!Got){Note+=Text("%s did not come; ",Bench::Narrow(FString(Name).Std_()).c_str());continue;}
        auto* G=Y.Guard(FVector(-6300+950,0,0),1);G->Hull=5000;Y.R.Run(.25);Y.Face(G->Heart());const float Hull=G->Hull;const float Had=Y.M->Stamina;Y.M->Act(27);EXPECT(!Y.M->ChainKind);EXPECT(Y.M->Stamina<Had);
        const double V=L->Body.Speed.Size();int32 Hits=0;float Last=Hull;const FVector Post=G->GetActorLocation();Y.R.Until(1.6,[&]{if(G->Hull<Last){Hits++;Last=G->Hull;}else if(!Hits)G->SetActorLocation(Post);return false;});      // it stands still: a guard that strolls aside in this moment is simply lucky
        Note+=Text("%s %.0f kg %.0f cm/s: %.0f points, %d times, reels %.2f; ",Bench::Narrow(FString(Name).Std_()).c_str(),L->Sort().Kilos,V,Hull-G->Hull,Hits,G->Reels);
        EXPECT(Hits==1);EXPECT(Hull-G->Hull>50);G->Destroy();L->Destroy();Y.R.Run(.9);
    }
}
TEST(loose_hurled_hurts_a_stranger){
    FYard Y;auto* L=Y.Give(TEXT("crate_b"),FVector(-6300+420,0,0));Y.R.Run(.2);EXPECT(Y.Hold(L));auto* S=Y.Other(3,FVector(-6300+1000,0,96));S->Buffer=0;S->Hp=100;Y.Face(S->GetActorLocation());
    Y.M->Act(27);Y.R.Run(1.2);Note=Text("%d left of 100, jolt %.2f",S->Hp,S->Jolt);EXPECT(S->Hp<=50);EXPECT(S->Hp>0);EXPECT(Y.M->Hp==Y.M->Maximum);
    // One's own crew it goes past.
    auto* F=Y.Other(1,FVector(-6300+800,0,96));F->CrewId=Y.M->CrewId;const int32 Hp=F->Hp;auto* K=Y.Give(TEXT("schoolchair"),FVector(-6300+400,0,0));Y.R.Run(.2);EXPECT(Y.Hold(K));Y.Face(F->GetActorLocation());Y.M->Act(27);Y.R.Run(1);EXPECT(F->Hp==Hp);
}
TEST(loose_held_thing_is_a_shield){
    FYard Y;auto* L=Y.Give(TEXT("crate_a"),FVector(-6300+450,0,0));Y.R.Run(.2);EXPECT(Y.Hold(L));auto* S=Y.Other(3,FVector(-6300+1300,0,96));Y.Face(S->GetActorLocation());Y.R.Run(.4);
    const FVector Eye=S->ViewOrigin(),Way=(Y.M->GetActorLocation()+FVector(0,0,25)-Eye).GetSafeNormal();FFlight::FMet Met;
    const bool Any=FFlight::First(*S,Eye,Way,3000,-1,0,Met);Note=Text("%s at %.0f of %.0f cm, held at %.0f %.0f %.0f state %d; ",Met.Thing.GetComponent()?Bench::Narrow(Cast<UStaticMeshComponent>(Met.Thing.GetComponent())&&Cast<UStaticMeshComponent>(Met.Thing.GetComponent())->GetStaticMesh()?Cast<UStaticMeshComponent>(Met.Thing.GetComponent())->GetStaticMesh()->GetName().Std_():std::wstring(L"?")).c_str():"-",Met.Along,FVector::Dist(Eye,Y.M->GetActorLocation()),L->Body.At.X,L->Body.At.Y,L->Body.At.Z,int(L->State));EXPECT(Any);EXPECT(Met.Wall);EXPECT(Met.Thing.GetActor()==L);
    // Boards stop rounds, but not for ever.
    int32 n=0;for(;n<60&&L->State!=ALoose::Broken;n++){if(!FFlight::First(*S,Eye,Way,3000,-1,0,Met)||Met.Thing.GetActor()!=L)break;Loose::Hit(Met.Thing,Way,1,S);Y.R.Run(.08);}
    Note+=Text("%d rifle rounds, then state %d, chain %d",n,int(L->State),int(Y.M->ChainKind));EXPECT(n>=5&&n<=16);EXPECT(L->State==ALoose::Broken);Y.R.Run(.2);EXPECT(!Y.M->ChainKind);
}
TEST(loose_breath_runs_out){
    FYard Y;auto* L=Y.Give(TEXT("barrel_a"),FVector(-6300+450,0,0));Y.R.Run(.2);EXPECT(Y.Hold(L));const double From=Y.R.W->GetTimeSeconds();EXPECT(Y.R.Until(20,[&]{return !Y.M->ChainKind;}));
    const double T=Y.R.W->GetTimeSeconds()-From;EXPECT(Y.R.Until(6,[&]{return L->State==ALoose::Lies;}));Note=Text("held for %.1f s, lies %.0f cm away",T,FVector::Dist2D(L->Body.At,Y.M->GetActorLocation()));EXPECT(T>8&&T<16);EXPECT(L->Body.Room().Min.Z>-4&&L->Body.Room().Min.Z<4);
}
TEST(loose_goods_from_afar){
    FYard Y;for(TActorIterator<ABoxCache> I(Y.R.W);I;++I)I->Destroy();
    const FTransform T(FRotator(0,180,0),FVector(-6300+1200,30,60));auto* C=Y.R.W->SpawnActorDeferred<ABoxCache>(ABoxCache::StaticClass(),T);C->Tier=3;C->Kind=Haul::Files;C->FinishSpawning(T);Y.R.Run(.2);EXPECT(C->Hidden.Num()>0);
    const int32 All=C->Hidden.Num(),Had=Y.M->Things.Num();int32 Best=0;for(uint8 Id:C->Hidden)Best=FMath::Max(Best,Haul::Worth(Id));Y.Face(C->Hand());EXPECT(Y.R.Until(.5,[&]{return Y.M->HookReady;}));EXPECT(Y.M->HookKind==Claw::Goods);
    Y.M->Reel(true);EXPECT(Y.M->ChainKind==Claw::Goods);Y.R.Run(1.2);Note=Text("%d things in it, %d taken, worth %d of %d, %d lie open",All,Y.M->Things.Num()-Had,Y.M->Things.Num()?Haul::Worth(Y.M->Things.Last()):0,Best,C->Open.Num());
    EXPECT(Y.M->Things.Num()==Had+1);EXPECT(Haul::Worth(Y.M->Things.Last())==Best);EXPECT(C->Open.Num()==All-1);EXPECT(C->Hidden.Num()==0);EXPECT(!Y.M->ChainKind);EXPECT(Y.M->Cargo==Y.M->Things.Num());
}
TEST(loose_bottle_goes_up){
    FYard Y;auto* L=Y.Give(TEXT("propane"),FVector(-6300+900,0,0));EXPECT(L!=nullptr);auto* Chair=Y.Give(TEXT("schoolchair"),FVector(-6300+1010,30,0));auto* G=Y.Guard(FVector(-6300+1050,-60,0),0);Y.R.Run(.6);const float Hull=G->Hull;const FVector Was=Chair->Body.At;
    auto Shoot=[&]{FHitResult H;const FVector Eye=Y.M->ViewOrigin();Y.R.W->LineTraceSingleByChannel(H,Eye,Eye+(L->Body.At-Eye)*1.2,ECC_Visibility,FCollisionQueryParams(NAME_None,false,Y.M));EXPECT(H.GetActor()==L);Loose::Hit(H,(L->Body.At-Eye).GetSafeNormal(),1,Y.M);};
    Shoot();EXPECT(L->Hisses);EXPECT(L->State!=ALoose::Broken);Y.R.Run(.2);Shoot();Y.R.Run(.3);EXPECT(L->State==ALoose::Broken);
    Note=Text("guard %.0f to %.0f, chair flew %.0f cm, %d health at nine metres",Hull,G->Hull,FVector::Dist(Was,Chair->Body.At),Y.M->Hp);EXPECT(G->Hull<=0);EXPECT(FVector::Dist(Was,Chair->Body.At)>60||Chair->Body.Speed.Size()>100);EXPECT(Y.M->Hp==Y.M->Maximum);
    // Left alone with one hole in it, it takes a good second.
    auto* Two=Y.Give(TEXT("propane"),FVector(-6300+900,0,0));Two->Leak(Y.M);const double From=Y.R.W->GetTimeSeconds();EXPECT(Y.R.Until(3,[&]{return Two->State==ALoose::Broken;}));EXPECT_NEAR(Y.R.W->GetTimeSeconds()-From,1.08,.12);
}
TEST(loose_everything_goes_back){
    FYard Y;const auto Before=Census(Y.R.W);int32 n=0;for(const auto& S:Before)if(++n%9==0){if(auto* L=ALoose::Tear(S.Heap,S.At,S.Kind))L->Shove(FVector(0,0,200)*L->Body.Kilos,L->Body.At,nullptr);}
    Y.R.Run(1);int32 Out=0;for(TActorIterator<ALoose> I(Y.R.W);I;++I)Out++;const int32 Left=Census(Y.R.W).Num();EXPECT(Left==Before.Num()-Out);Loose::Restore(Y.R.W);Y.R.Run(.1);const auto After=Census(Y.R.W);
    int32 Same=0;for(const auto& S:Before)for(const auto& Q:After)if(Q.Kind==S.Kind&&FVector::DistSquared(Q.At.GetLocation(),S.At.GetLocation())<.01){Same++;break;}
    Note=Text("%d pieces, %d taken out, %d left, %d back in their places",Before.Num(),Out,Left,Same);EXPECT(Out>=Before.Num()/9);EXPECT(After.Num()==Before.Num());EXPECT(Same==Before.Num());
}
TEST(loose_things_get_out_of_the_way){
    // A bed across the corridor holds nobody up: whoever walks against it shoves it aside.
    FYard Y;auto* L=Y.Give(TEXT("bed"),FVector(-6300+260,0,0),90);Y.R.Run(1.2);EXPECT(L->State==ALoose::Lies);Y.P->SetControlRotation(FRotator(0,0,0));Y.R.Press(Y.P,EKeys::W);Y.R.Run(4.2);Y.R.Release(Y.P,EKeys::W);
    Note=Text("walked %.0f cm, the bed went %.0f",Y.M->GetActorLocation().X+6300,FVector::Dist2D(L->Body.At,FVector(-6300+260,0,0)));EXPECT(Y.M->GetActorLocation().X>-6300+560);EXPECT(FVector::Dist2D(L->Body.At,FVector(-6300+260,0,0))>250);
    // A chair is no obstacle at all, and against a wall one gets through in the end.
    L->Destroy();Y.M->SetActorLocation(FVector(-6300,0,96));auto* C=Y.Give(TEXT("schoolchair"),FVector(-6300+200,0,0));Y.R.Run(1.2);Y.R.Press(Y.P,EKeys::W);Y.R.Run(2.4);Y.R.Release(Y.P,EKeys::W);
    Note+=Text("; with a chair in front %.0f cm in 2.4 s, the chair %.0f",Y.M->GetActorLocation().X+6300,FVector::Dist2D(C->Body.At,FVector(-6300+200,0,0)));EXPECT(Y.M->GetActorLocation().X>-6300+700);
}
