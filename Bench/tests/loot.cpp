// Looking for things: what lies where, how long the hands need, and what happens to the pack of somebody who falls.
#include "stage.h"
#include <set>
#include <algorithm>
#include "Haul.h"
#include "Strain.h"
#include "Smith.h"
#include "Walk.h"
#include "Reclaim.h"
using namespace Stage;
static ABoxCache* Put(Raid& R,FVector At,int Tier,int Kind=Haul::Case,float Yaw=0){const FTransform T(FRotator(0,Yaw,0),At);auto* C=R.W->SpawnActorDeferred<ABoxCache>(ABoxCache::StaticClass(),T);C->Tier=Tier;C->Kind=uint8(Kind);C->FinishSpawning(T);return C;}
static ARunner* In(Raid& R,int Crew,FVector At){R.Join(R.Pilots.empty());R.Run(.1);auto* M=R.Man(int(R.Pilots.size())-1);M->Enter(0,0,0,Crew,0,false);M->TeleportTo(At,FRotator::ZeroRotator);if(auto* C=M->GetController())C->SetControlRotation(FRotator::ZeroRotator);R.Run(.3);return M;}
static const FVector Yard(-9000,-400,100);
static void Quiet(Raid& R){for(auto* G:R.Find<ASentry>())G->Destroy();for(auto* C:R.Find<ABoxCache>())C->Destroy();R.Run(.1);}
TEST(loot_lies_where_it_belongs){
    // Ten thousand cabinets: only things that fit, better places pay better, and the relics stay rare.
    FRandomStream Dice(99);double Pay[5]={};int Relics=0,All=0,Guns=0;TArray<uint8> Out;
    for(int k=0;k<Haul::Kinds;k++)for(int t=1;t<=4;t++)for(int i=0;i<2500;i++){Haul::Fill(Dice,k,t,Out);EXPECT(Out.Num()>=1&&Out.Num()<=3+Out.ContainsByPredicate([](uint8 Id){return Haul::IsGun(Id);})+Out.Contains(uint8(Haul::Key)));
        for(uint8 Id:Out){EXPECT(Haul::Real(Id));if(Haul::IsGun(Id)){Guns++;EXPECT(t>=2);EXPECT(k==Haul::Case||k==Haul::Crate||k==Haul::Wardrobe);EXPECT(!Smith::Lent(Id-Haul::Guns));continue;}if(Id==Haul::Key){EXPECT(k==Haul::Files||k==Haul::Desk||k==Haul::Wardrobe||k==Haul::Post);continue;}EXPECT(Haul::Things[Id].In>>k&1);EXPECT(Id!=Haul::Archive);Pay[t]+=Haul::Worth(Id);All++;Relics+=Haul::Things[Id].Rank==4;}}
    const double N=2500.*Haul::Kinds;for(int t=1;t<=4;t++)Pay[t]/=N;
    EXPECT(Pay[1]>30&&Pay[1]<65);EXPECT(Pay[2]>Pay[1]*1.4);EXPECT(Pay[3]>Pay[2]*1.4);EXPECT(Pay[4]>Pay[3]*1.3);
    bool Seen[Haul::Count]={};for(int k=0;k<Haul::Kinds;k++)for(int i=0;i<Haul::Count;i++)Seen[i]|=Haul::Things[i].In>>k&1;
    for(int i=0;i<Haul::Count;i++)EXPECT(Seen[i]!=(i==Haul::Archive||i==Haul::Tooth||i==Haul::Roll||i==Haul::Face||i==Haul::Key));      // the archive has a place of its own, three things only the hunter has, and the key has its own dice
    Haul::Fill(Dice,1,5,Out);EXPECT(Out.Contains(uint8(Haul::Archive)));
    Note=Text("a place of the first kind holds %.0f SC, then %.0f, %.0f and %.0f; one thing in %.0f is a relic, one place in %.0f holds a gun",Pay[1],Pay[2],Pay[3],Pay[4],double(All)/FMath::Max(1,Relics),2500.*4*Haul::Kinds/FMath::Max(1,Guns));
}
TEST(loot_takes_time_and_noise){
    Raid R(NM_ListenServer);Quiet(R);auto* M=In(R,1,Yard);auto* C=Put(R,Yard+FVector(120,0,-95),3);R.Run(.1);
    const TArray<uint8> Inside=C->Hidden;EXPECT(Inside.Num()>=2);EXPECT(C->Left==Inside.Num());EXPECT(C->Open.Num()==0);
    EXPECT(M->Near()==C);const int Rounds=M->Reserve;M->Act(1);EXPECT(M->Digging==C);EXPECT(M->Cargo==0);R.Run(.3);EXPECT(M->Cargo==0);
    double T=.3;while(M->Digging&&T<20){R.Run(.1);T+=.1;}
    EXPECT(T>1.5&&T<9);EXPECT(M->Cargo==Inside.Num());EXPECT(M->Value==Haul::Worth(Inside));EXPECT(C->Bare);EXPECT(M->Reserve>Rounds);EXPECT(M->Near()==nullptr);EXPECT(!M->Fits(C));
    EXPECT(R.Pilots[0]->Feed.Num()>0);
    Note=Text("%d things in %.1f s, worth %d SC",Inside.Num(),T,M->Value);
}
TEST(loot_stops_when_somebody_walks_off_or_shoots){
    Raid R(NM_ListenServer);Quiet(R);auto* M=In(R,1,Yard);auto* C=Put(R,Yard+FVector(120,0,-95),4);R.Run(.1);const int All=C->Hidden.Num();
    M->Act(1);while(!C->Touched)R.Run(.05);R.Run(.1);M->SetActorLocation(Yard+FVector(-90,0,0));R.Run(.1);EXPECT(!M->Digging);EXPECT(C->Open.Num()+C->Hidden.Num()+M->Cargo==All);EXPECT(!C->Bare);
    // back again: nothing is lost, and what lies open already is quickly taken
    M->SetActorLocation(Yard);R.Run(.1);M->Act(1);EXPECT(M->Digging==C);R.Pilots[0]->SetControlRotation(FRotator(0,170,0));M->SetActorRotation(FRotator(0,170,0));M->Trigger(FRotator(0,170,0),false,false);EXPECT(!M->Digging);
    R.Pilots[0]->SetControlRotation(FRotator::ZeroRotator);R.Run(.1);M->Act(1);R.Run(12);EXPECT(M->Cargo==All);EXPECT(C->Bare);
    // a hit takes the hands out of it as well
    auto* D=Put(R,Yard+FVector(120,0,-95),4);R.Run(.1);M->Act(1);EXPECT(M->Digging==D);M->TakeHit(40,nullptr);EXPECT(!M->Digging);
}
TEST(loot_a_full_pack_can_swap){
    Raid R(NM_ListenServer);Quiet(R);auto* M=In(R,1,Yard);
    for(int i=0;i<M->Capacity;i++){M->Things.Add(uint8(i%2?18:9));M->Cargo++;M->Value+=Haul::Worth(M->Things.Last());}
    auto* C=Put(R,Yard+FVector(120,0,-95),4);C->Hidden={34,43};C->Changed();R.Run(.1);
    M->Act(1);R.Run(8);EXPECT(!M->Digging);EXPECT(M->Cargo==M->Capacity);EXPECT(C->Open.Num()==2);EXPECT(!C->Bare);EXPECT(M->Fits(C));EXPECT(M->Better(C));
    const int Was=M->Value+Haul::Worth(C->Open);M->Act(1);EXPECT(M->Things.Contains(uint8(43)));EXPECT(M->Cargo==M->Capacity);EXPECT(M->Value+Haul::Worth(C->Open)==Was);
    M->Act(1);EXPECT(M->Things.Contains(uint8(34)));EXPECT(!M->Fits(C));EXPECT(M->Value==Haul::Worth(M->Things));const int Now=M->Value;M->Act(1);EXPECT(M->Value==Now);
    // the archive weighs nothing
    auto* A=Put(R,Yard+FVector(0,130,-95),5,Haul::Case,-90);A->Hidden={uint8(Haul::Archive)};A->Changed();R.Pilots[0]->SetControlRotation(FRotator(0,90,0));R.Run(.1);EXPECT(M->Near()==A);M->Act(1);R.Run(6);EXPECT(M->Archive);EXPECT(M->Cargo==M->Capacity);EXPECT(M->Things.Num()==M->Capacity+1);
}
TEST(loot_the_fallen_leave_a_bag){
    Raid R(NM_ListenServer);Quiet(R);auto* A=In(R,1,Yard);auto* B=In(R,2,Yard+FVector(260,0,0));
    A->Things={25,36,7};A->Cargo=3;A->Value=Haul::Worth(A->Things)+95;A->Carried=1<<4;A->Spent=true;const int32 k=Strain::Pocket(A->Things);EXPECT(k>=0);const uint8 Sewn=A->Things[FMath::Max(0,k)];      // that one stays in the lining of whoever fell
    while(A->Active)A->TakeHit(30,B);R.Run(.2);
    auto Bags=R.Find<ABoxCache>();ABoxCache *Bag=nullptr,*Jar=nullptr;for(auto* C:Bags)(C->Person()?Jar:Bag)=C;EXPECT(Bags.size()==2);EXPECT(Bag);EXPECT(Jar);if(!Bag||!Jar)return;
    EXPECT(Bag->Kind==Haul::Bag);EXPECT(Bag->Open.Num()==2);EXPECT(!Bag->Open.Contains(Sewn));EXPECT(Jar->Tier==10);EXPECT(FVector::Dist2D(Bag->GetActorLocation(),Yard)<30);EXPECT(Bag->GetActorLocation().Z<30);
    // whoever comes by gets all of the rest, without having to look for it first
    auto* C=In(R,3,Yard+FVector(900,900,0));EXPECT(C->Active);B->TeleportTo(Bag->GetActorLocation()+FVector(-90,0,96),FRotator::ZeroRotator);R.Pilots[1]->SetControlRotation(FRotator(-30,0,0));R.Run(.2);
    for(int i=0;i<6&&(B->Cargo<2||!(B->Carried>>4&1));i++){B->Act(1);double T=0;while(B->Digging&&T<5){R.Run(.1);T+=.1;}R.Run(.1);}
    EXPECT(B->Cargo==2);EXPECT(B->Carried==1<<4);EXPECT(Bag->Bare);EXPECT(B->Value==Haul::Worth(B->Things)+95);
    // whoever got out leaves nothing behind
    const size_t N=R.Find<ABoxCache>().size();B->Finish(true);R.Run(.1);EXPECT(R.Find<ABoxCache>().size()==N);
}
// What lies there is their own pack: as large as it was, in the colour of their crew, standing on the floor, with a lamp until it is empty.
TEST(loot_the_fallen_leave_their_own_pack){
    Raid R(NM_ListenServer);Quiet(R);std::string All;In(R,6,Yard+FVector(900,1200,0));      // somebody stays, or the house is swept
    for(int Size=0;Size<4;Size++){
        auto* A=In(R,1+Size,Yard+FVector(Size*400,0,0));A->Capacity=10+2*Size;A->SuitColor=Size+1;A->CrewId=Size+2;A->Things={25};A->Cargo=1;const FVector Feet=A->GetActorLocation()-FVector(0,0,A->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
        auto Was=R.Find<ABoxCache>();A->Finish(false);R.Run(.1);ABoxCache* Bag=nullptr;for(auto* C:R.Find<ABoxCache>())if(C->Kind==Haul::Bag&&std::find(Was.begin(),Was.end(),C)==Was.end())Bag=C;EXPECT(Bag);if(!Bag)return;
        std::set<std::string> S;TArray<USkeletalMeshComponent*> Parts;Bag->GetComponents(Parts);double Low=1e9;
        for(auto* P:Parts){S.insert(Bench::Narrow(*P->GetSkeletalMeshAsset()->GetName().Mid(3)));EXPECT(P->GetCollisionEnabled()==ECollisionEnabled::NoCollision);Low=FMath::Min(Low,P->GetComponentTransform().TransformPosition(FVector(0,-22,92.5)).Z);}
        EXPECT(S.count("Courier_Pack")&&S.count("Courier_Pockets")&&S.count("Courier_Wireless"));EXPECT(S.count("Courier_Roll")==size_t(Size==1));EXPECT(S.count("Plates_Mattress")==size_t(Size>=2));EXPECT(S.count("Plates_Stretcher")==size_t(Size==3));EXPECT(!S.count("Courier_Harness"));
        EXPECT_NEAR(Low,Feet.Z,3);EXPECT(Bag->Cut==Size+1+6*(Size+2)+42*Size);EXPECT(Bag->Hide);EXPECT(Bag->Lamp&&Bag->Lamp->IsVisible());
        Bag->Touched=true;Bag->Open.Reset();Bag->Rounds=0;Bag->Meds.Reset();Bag->Medals.Reset();Bag->Changed();EXPECT(Bag->Bare);EXPECT(!Bag->Lamp->IsVisible());All+=Text("%d parts, ",int(S.size()));
    }
    Note=All;
}
TEST(loot_comes_home_into_the_locker){
    Raid R(NM_Standalone);Quiet(R);auto* M=In(R,1,Yard);auto* P=R.Pilots[0]->Profile.Get();P->Store.Reset();P->Shelf=0;P->Bank=0;P->Asked={-1,-1,-1};P->Leaves(false);M->Booked=P->Raid;const int Was=P->Scrip;
    M->Things={25,25,44};M->Cargo=3;M->Value=Haul::Worth(M->Things);M->Finish(true);R.Run(.1);
    EXPECT(P->Store.Num()==Haul::Count);EXPECT(P->Store[25]==2);EXPECT(P->Store[44]==1);EXPECT(P->Shelf==((int64(1)<<25)|(int64(1)<<44)));EXPECT(P->Bank==Haul::Worth(25)*2+Haul::Worth(44));EXPECT(P->Scrip>Was);EXPECT(R.Pilots[0]->Brought.Num()==3);
    P->Asked={-1,-1,-1};R.Run(.5);R.Pilots[0]->Pick(9);EXPECT(P->Bank==0);int Left=0;for(int32 n:P->Store)Left+=n;EXPECT(Left==0);EXPECT(P->Shelf!=0);
}
// Somebody who was put into the building by a script has no number in the book: the run ends like any other, and nothing is paid.
TEST(loot_without_a_number_pays_nothing){
    Raid R(NM_Standalone);Quiet(R);auto* M=In(R,1,Yard);auto* P=R.Pilots[0]->Profile.Get();const int Was=P->Scrip,Pile=P->Bank,Runs=P->Runs;
    M->Things={25,25,44};M->Cargo=3;M->Value=Haul::Worth(M->Things);M->Finish(true);R.Run(.1);EXPECT(R.Pilots[0]->Screen==4);EXPECT(R.Pilots[0]->Success);EXPECT(P->Scrip==Was);EXPECT(P->Bank==Pile);EXPECT(P->Runs==Runs);
}
TEST(loot_every_place_in_the_hospital_can_be_searched){
    Raid R(NM_ListenServer,true);auto* Map=R.W->GetSubsystem<UWalkMap>();Stage::Paths(Map);for(auto* G:R.Find<ASentry>())G->Destroy();for(auto* C:R.Find<ABoxCache>())C->Destroy();
    R.Join(true);auto* M=R.Man(0);M->Enter(0,0,0,1,0,false);R.Run(.2);int Good=0,Far=0;std::string Bad;
    for(const auto& P:Site::Caches){
        auto* C=Put(R,P.At(P.B?0:5),P.A,P.B,float(P.Yaw));const int n=Map->At(C->Spot(),38);
        if(n<0){Bad+=Text(" (%.0f,%.0f,%.0f kind %d: nowhere to stand)",P.X,P.Y,P.Z,P.B);C->Destroy();continue;}
        const FVector Stand=Map->Spot(n)+FVector(0,0,96);M->SetActorLocation(Stand);M->TimeLeft=600;M->Things.Reset();M->Cargo=0;
        const FRotator Face=(C->Hand()-M->ViewOrigin()).Rotation();R.Pilots[0]->SetControlRotation(Face);M->SetActorRotation(FRotator(0,Face.Yaw,0));
        const bool Ok=M->Near()==C;Good+=Ok;if(!Ok)Bad+=Text(" (%.0f,%.0f,%.0f kind %d tier %d, stands %.0f away)",P.X,P.Y,P.Z,P.B,P.A,FVector::Dist2D(Stand,C->Hand()));
        if(Map->Far(Map->Spot(n),Site::Starts[0].At())>1e8)Far++;C->Destroy();
    }
    const int All=UE_ARRAY_COUNT(Site::Caches);Note=Text("%d of %d places, %d cut off%s",Good,All,Far,Bad.c_str());EXPECT(Good==All);EXPECT(Far==0);EXPECT(All>110);
}
