// Searching and carrying. The furniture of the building holds things, the hands need time to find them, and everybody nearby hears it.
// What is in a drawer is known to the server alone until somebody has really looked.
#include "Haul.h"
#include "Palette.h"
#include "Ember.h"
#include "Foundry.h"
#include "Physic.h"
#include "Loose.h"
#include "Earshot.h"
#include "Reclaim.h"
#include "Mind.h"
#include "Airwave.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Net/UnrealNetwork.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "CollisionQueryParams.h"

// ---------------------------------------------------------------- what is searched
ABoxCache::ABoxCache(){
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
    bReplicates=true;bAlwaysRelevant=true;SetNetUpdateFrequency(8);
    NetDormancy=DORM_DormantAll;                            // more than a hundred of them, and most never change
}
void ABoxCache::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ABoxCache,Tier);DOREPLIFETIME(ABoxCache,Kind);DOREPLIFETIME(ABoxCache,Open);DOREPLIFETIME(ABoxCache,Left);
    DOREPLIFETIME(ABoxCache,Rounds);DOREPLIFETIME(ABoxCache,Meds);DOREPLIFETIME(ABoxCache,Bare);DOREPLIFETIME(ABoxCache,Whose);DOREPLIFETIME(ABoxCache,Medals);DOREPLIFETIME(ABoxCache,Cut);
}
bool ABoxCache::Own() const{return Kind==Haul::Case||Kind>=Haul::Bag;}
FVector ABoxCache::Hand() const{return GetActorLocation()+(Person()?FVector(0,0,71):Kind>=Haul::Bag?FVector(0,0,26):Own()?FVector(0,0,60):GetActorForwardVector()*4);}
FVector ABoxCache::Spot() const{return GetActorLocation()+(Own()||Person()?FVector::ZeroVector:GetActorForwardVector()*62);}
FString ABoxCache::Label() const{
    if(Person())return FString::Printf(TEXT("Rescue %s"),Reclaim::Identity(Tier-6));
    return Kind==Haul::Bag&&!Whose.IsEmpty()?Whose+(Rounds||Open.Num()||Meds.Num()||Left||Medals.Num()!=1?TEXT("'S BAG"):TEXT("'S BADGE")):FString(Haul::Kind(Kind).Name);
}
void ABoxCache::Stock(FRandomStream& Dice){
    Haul::Fill(Dice,Kind,Tier,Hidden);Left=uint8(Hidden.Num());
    const auto& K=Haul::Kind(Kind);Rounds=Dice.FRand()<K.Rounds;Meds.Reset();
    for(int32 n=int32(Dice.FRand()<K.Patch)+int32(Tier==3||Tier==4)+int32(Kind==Haul::Medicine&&Dice.FRand()<.45f);n>0;n--)Meds.Add(Physic::Draw(Dice,Kind,Tier));
}
void ABoxCache::BeginPlay(){
    using namespace DW;
    Super::BeginPlay();
    if(HasAuthority()&&!Person()&&!Left&&!Open.Num()&&!Rounds&&!Meds.Num()&&!Medals.Num()){FRandomStream Dice(FMath::Rand());Stock(Dice);}
    auto* B=GetRootComponent();const bool Only=Kind==Haul::Bag&&Medals.Num()==1&&!Left&&!Open.Num()&&!Rounds&&!Meds.Num();
    if(Person()){
        Foundry::Mount(B,TEXT("Case"),{0,0,0},FRotator(0,90,0),FVector(.48));
        for(int i=-1;i<=1;i++)Bit(B,1,{0.,i*6.,27.},{3,3,26.-FMath::Abs(i)*12.},0x63FFC5,true);
    }else if(Only){
        // Nothing but a badge, torn off together with the rag it was tied on with. A light beside it, or one would walk past.
        Bit(B,1,{0,0,.4},{19,16,.8},0x3B2A1D,false,FRotator(0,31,0));Lamp=Bit(B,2,{-11,6,1.2},{1.9,1.9,1.9},Sun,true);
    }else if(Kind==Haul::Bag){
        // Their own pack, where they fell.
        if(!Lays(B)){Foundry::Mount(B,TEXT("Rucksack"),{0,0,13},FRotator(0,24,82));Lamp=Bit(B,1,{17,9,29},{2.4,2.4,5},Sun,true,FRotator(70,20,0));}
        // Whoever stays there gets a red flare. The whole house sees it, and it says two things: somebody died here, and what they carried lies next to it.
        Bit(B,1,{-21,-15,3.4},{2.6,2.6,17},0x8E2418,false,FRotator(76,218,0));UEmber::Strike(this,GetActorLocation()+GetActorRotation().RotateVector(FVector(-27,-20,8.5)),26);
    }else if(Kind==Haul::Hoard){
        // A box out of the nursery, and a red thread round it.
        Foundry::Mount(B,TEXT("Case"),{0,0,0},FRotator(0,8,0),FVector(.62,.62,.44));
        Bit(B,0,{0,0,15},{64,1.2,31},0xA32A1C);Bit(B,0,{0,0,15},{1.2,46,31},0xA32A1C);
        Lamp=Bit(B,2,{0,0,33},{3.4,3.4,3.4},0xFF5A32,true);
    }else if(Kind==Haul::Wreck){
        // The machine itself lies there. One small lamp in it still burns.
        Lamp=Bit(B,2,{0,0,30},{2.2,2.2,2.2},Sun,true);
    }else if(Own()){
        Foundry::Mount(B,TEXT("Salvage"),{0,0,-3},FRotator(0,90,0),FVector(1.55));
        Lamp=Bit(B,0,{0,0,45},{19,4,2},Tier==5?0xF64128:Sun,true);
    }else{
        // The couriers mark furniture that is worth a look: an enamel tag on a wire and a bulb the size of a thumbnail. Dark means somebody was here first.
        Bit(B,0,{.2,0,0},{.35,7.4,4.6},0xD9D2BE);Bit(B,0,{.45,0,-1.5},{.2,6.2,.5},Tier>=3?0xA8321F:0x3F5148);
        Bit(B,0,{0,-2.6,4.4},{.3,.25,4.6},0x55534E,false,FRotator(0,0,14));Bit(B,0,{0,2.6,4.4},{.3,.25,4.6},0x55534E,false,FRotator(0,0,-14));
        Bit(B,1,{1.2,0,2.9},{1.7,1.7,1.2},0x6B5A3A,false,FRotator(90,0,0));
        Lamp=Bit(B,2,{2.1,0,2.9},{1.35,1.35,1.35},Tier>=3?0xFF7A3C:Sun,true);
    }
    // Whose badge is in there lies there for everybody to see. In front of the bag, a little larger than it is, or nobody would find it.
    if(Kind==Haul::Bag&&GetNetMode()!=NM_DedicatedServer)for(int32 i=0;i<Medals.Num()&&i<3;i++){
        const auto Of=Badge::FBadge::Of(Medals[i]);if(!Of.Real())continue;
        Coins.Add(Badge::Pinned(B,&Of.Look,FTransform(FRotator(84,Only?12:-20+i*44,0),Only?FVector(0,0,1.9):FVector(31+i*2,-14+i*13,1.6),FVector(.55,1.5,1.5))));
    }
    OnRep_State();
}
void ABoxCache::OnRep_State(){
    if(Lamp)Lamp->SetVisibility(!Bare);
    if(Hide){Hide->SetVectorParameterValue(TEXT("Core"),FLinearColor(1,.05f,.02f));Hide->SetScalarParameterValue(TEXT("Power"),Bare?0.f:1.1f);}
    for(int32 i=0;i<Coins.Num();i++)if(Coins[i]){Coins[i]->SetVisibility(i<Medals.Num());if(i<Medals.Num())if(const auto Of=Badge::FBadge::Of(Medals[i]);Of.Real())Coins[i]->SetStaticMesh(Badge::Minted(&Of.Look,true));}      // somebody may have taken the first of them
}
void ABoxCache::Changed(){
    Left=uint8(Hidden.Num());Bare=Touched&&!Left&&!Open.Num()&&!Rounds&&!Meds.Num()&&!Medals.Num();
    OnRep_State();ForceNetUpdate();
}

// ---------------------------------------------------------------- whoever searches it
static int32 Best(const TArray<uint8>& All){int32 W=-1;for(int32 i=0;i<All.Num();i++)if(W<0||Haul::Worth(All[i])>Haul::Worth(All[W]))W=i;return W;}
static int32 Least(const TArray<uint8>& All){int32 W=-1;for(int32 i=0;i<All.Num();i++)if(All[i]!=Haul::Archive&&(W<0||Haul::Worth(All[i])<Haul::Worth(All[W])))W=i;return W;}
bool ARunner::Room() const{return Cargo<Capacity;}
bool ARunner::Better(const ABoxCache* C) const{
    const int32 A=C?Best(C->Open):-1,B=Least(Things);
    return A>=0&&B>=0&&Haul::Worth(C->Open[A])>Haul::Worth(Things[B]);
}
// Is there anything in it for this courier? People and the archive weigh nothing. Everything else needs a place in the pack.
bool ARunner::Fits(const ABoxCache* C) const{
    if(!C||C->Bare)return false;
    if(C->Person()||C->Left||C->Rounds||C->Medals.Num()||Uses(C))return true;
    return C->Open.Num()&&(Room()||C->Open.Contains(uint8(Haul::Archive))||Better(C));
}
// Whoever can still take something wants that. With a full pack they want to go home, and once the lift is called there is time to look.
bool ARunner::LiftFirst(const ABoxCache* C) const{const int32 Way=LiftHere();return Way&&Lift<=0&&!(DW::Hatch(Way)&&C&&!HasKey())&&!(Fits(C)&&(C->Person()||Room()||C->Open.Contains(uint8(Haul::Archive))));}
ABoxCache* ARunner::Near() const{
    if(Roped())return nullptr;
    const FVector Here=GetActorLocation(),Eye=ViewOrigin(),Look=GetBaseAimRotation().Vector();
    float Top=1e9f;ABoxCache* Which=nullptr;
    for(TActorIterator<ABoxCache> I(GetWorld());I;++I){
        if(I->Bare)continue;
        const FVector At=I->Hand();const float D=FVector::Dist2D(Here,At);const bool Own=I->Own()||I->Person();
        if(D>(Own?303.f:196.f)||FMath::Abs(Here.Z-(Own?I->GetActorLocation().Z:At.Z))>(Own?200.f:135.f))continue;
        if(!Own&&((Here-At)|I->GetActorForwardVector())<8)continue;               // from behind there is only wood
        // The one in front of the eyes, not the one behind the back. A person always comes first.
        const float Turn=(At-Eye).GetSafeNormal()|Look,S=D*(1.5f-.75f*Turn)*(I->Person()&&D<244?.17f:1.f);
        // The look ends a hand's breadth in front of the drawer: the wood itself may stand out a little further than its handle.
        if(S>=Top||GetWorld()->LineTraceTestByChannel(Own?Here:Eye,Own?At:At+I->GetActorForwardVector()*11,ECC_Visibility,FCollisionQueryParams(NAME_None,false,this)))continue;
        Top=S;Which=*I;
    }
    return Which;
}
void ARunner::StopDigging(){if(Digging){Digging=nullptr;Dig=0;ForceNetUpdate();}}
void ARunner::StartDigging(ABoxCache* C){
    if(Digging==C)return;
    if(!C->Left&&!C->Rounds&&!C->Medals.Num()&&!Uses(C)&&C->Touched&&!Room()&&C->Open.Num()&&!C->Open.Contains(uint8(Haul::Archive))){      // the archive needs no room, and it is never changed for anything
        // Both have been looked through: change the poorest thing in the pack for the best one in there.
        if(!Better(C)){Message(TEXT("The pack is full, and nothing in here is better."),1);return;}
        const int32 A=Best(C->Open),B=Least(Things);const uint8 In=C->Open[A],Out=Things[B];
        C->FlushNetDormancy();C->Open[A]=Out;Things[B]=In;Value+=Haul::Worth(In)-Haul::Worth(Out);
        Found(Out,3);Found(In,1);C->Changed();SendNoise(300);return;
    }
    Digging=C;Dig=0;DigFrom=GetActorLocation();DigAct=0;DigSpan=C->Touched?.12f:Haul::Kind(C->Kind).Open;ForceNetUpdate();
}
void ARunner::DigTick(float D){
    auto* C=Digging.Get();if(!C)return;
    // It takes both hands and it takes standing still.
    if(C->Bare||Heal>0||Reload>0||IsRolling()||Skid>0||Roped()||FVector::Dist(GetActorLocation(),DigFrom)>74){StopDigging();return;}
    if((Dig+=D/DigSpan)<1)return;
    Dig=0;C->FlushNetDormancy();                            // awake before anything in it changes, or the others never hear of it
    if(DigAct==0){
        if(!C->Touched)SendNoise(Haul::Kind(C->Kind).Loud);
        C->Touched=true;
        Pouch(C);
    }else if(DigAct==1&&C->Hidden.Num()){
        const uint8 Id=C->Hidden[0];C->Hidden.RemoveAt(0);C->Open.Add(Id);Found(Id,Room()||Id==Haul::Archive?0:2);SendNoise(430);
    }else if(DigAct==2){
        int32 A=C->Open.Find(uint8(Haul::Archive));if(A<0&&Room())A=Best(C->Open);
        if(A>=0){
            const uint8 Id=C->Open[A];C->Open.RemoveAt(A);Things.Add(Id);Value+=Haul::Worth(Id);
            if(Id==Haul::Archive)Archive=true;else Cargo++;
            Found(Id,1);
        }
    }
    C->Changed();
    if(C->Open.Num()&&(Room()||C->Open.Contains(uint8(Haul::Archive)))){DigAct=2;DigSpan=.2f;}
    else if(C->Hidden.Num()){DigAct=1;DigSpan=Haul::Span(C->Hidden[0]);}
    else{
        if(C->Open.Num())Message(Better(C)?TEXT("The pack is full. Again to swap."):TEXT("The pack is full."),1);
        else if(C->Meds.Num())Message(TEXT("You cannot carry more of those."),1);
        StopDigging();
    }
}
// Ammunition and patches go straight into the pouches, for every gun they carry.
void ARunner::Pouch(ABoxCache* C){
    Rummage(C);
    if(C->Rounds){
        C->Rounds=0;Reserve+=MagSize();
        for(int32 i=0;i<Arsenal::Count;i++)if(i!=Chamber())Stock[i]+=Arsenal::Rounds(i);
        Found(Haul::RoundsFound,1);
    }
    for(int32 i=C->Meds.Num()-1;i>=0;i--)if(const uint8 K=C->Meds[i];Stows(K)){C->Meds.RemoveAt(i);Found(uint8(Physic::Found+K),1);}
}
// The claw goes through the lid. That is quick, and nobody in the building misses it. Everything lies open afterwards, and the best of it comes back with the chain.
void ARunner::Snatch(ABoxCache* C){
    C->FlushNetDormancy();C->Touched=true;Loose::Quake(GetWorld(),C->Hand(),FMath::Min(Haul::Kind(C->Kind).Loud*1.5f+500,3200.f),this);
    Pouch(C);C->Open.Append(C->Hidden);C->Hidden.Reset();
    int32 A=C->Open.Find(uint8(Haul::Archive));if(A<0&&Room())A=Best(C->Open);
    if(A>=0){
        const uint8 Id=C->Open[A];C->Open.RemoveAt(A);Things.Add(Id);Value+=Haul::Worth(Id);if(Id==Haul::Archive)Archive=true;else Cargo++;
        if(Parcel>=0)Found(uint8(Parcel),1);Parcel=Id;ParcelIn=.42f+float(FVector::Dist(C->Hand(),GetActorLocation()))*.00013f;
    }else if(C->Open.Num())Message(TEXT("The pack is full."),1);
    C->Changed();ForceNetUpdate();
}
// Whoever falls leaves everything where it happened. The nine they carried roll out of it.
// The guns stay with whoever fell, and with them whatever the bench had screwed onto them. The two that are lent to everybody nobody picks up.
void ARunner::Leaves(TArray<uint8>& Out) const{
    for(int32 Code:Slung){
        const auto B=Smith::FBuild::Of(Code);if(!Smith::Lent(B.Gun))Out.Add(uint8(Haul::Guns+B.Gun));
        for(uint8 k:B.Part)if(k)Out.Add(uint8(Smith::First+k-1));
    }
}
void ARunner::DropBag(){
    const FVector Feet=GetActorLocation()-FVector(0,0,GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
    auto Put=[&](FVector P,int32 Tier,uint8 Kind)->ABoxCache*{
        FHitResult Floor;const FCollisionQueryParams Not(NAME_None,false,this);
        if(!GetWorld()->LineTraceSingleByObjectType(Floor,P+FVector(0,0,60),P-FVector(0,0,900),FCollisionObjectQueryParams(ECC_WorldStatic),Not))return nullptr;
        const FTransform At(FRotator(0,GetActorRotation().Yaw+FMath::FRandRange(-60.f,60.f),0),Floor.ImpactPoint+FVector(0,0,Kind==Haul::Bag?0:5));
        auto* C=GetWorld()->SpawnActorDeferred<ABoxCache>(ABoxCache::StaticClass(),At,nullptr,nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
        if(!C)return nullptr;
        C->Tier=Tier;C->Kind=Kind;
        if(Kind==Haul::Bag){C->Cut=uint8(FMath::Clamp(SuitColor,0,5)+6*FMath::Clamp(CrewId,0,6)+42*FMath::Clamp((Capacity-10)/2,0,3));C->Open=Things;Leaves(C->Open);C->Rounds=1;
            // What is left in the satchel, the good things first.
            for(int32 r=2;r>=0;r--)for(int32 k=Physic::Kinds-1;k>=0;k--)if(Physic::Of(k).Rank==r)for(int32 n=Has(k);n>0&&C->Meds.Num()<4;n--)C->Meds.Add(uint8(k));
            C->Whose=Alias?FString(ACourierMind::Name(Alias)).ToUpper():Emblem.Number>0?Emblem.Owner:FString();
            // Their badge lies on top, and under it the ones they had picked up themselves. A guest's is only lent.
            if(Emblem.Real()&&Emblem.Number>0)C->Medals.AddUnique(Crest);for(const auto& M:Medals)C->Medals.AddUnique(M);}
        C->FinishSpawning(At);return C;
    };
    Put(Feet,1,Haul::Bag);
    int32 N=0;for(int32 i=0;i<9;i++)if(Carried>>i&1){const float A=2.1f*N+++GetActorRotation().Yaw*.01745f;Put(Feet+FVector(FMath::Cos(A),FMath::Sin(A),0)*74,6+i,Haul::Case);}
    if(auto* By=Cast<ARunner>(HurtBy.Get());By&&By!=this&&By->Active)By->Message(TEXT("They are gone. Their bag is not."),2);
    UE_LOG(LogTemp,Display,TEXT("HAUL bag things=%d worth=%d minds=%d"),Things.Num(),Haul::Worth(Things),N);
}
void ARunner::Found_Implementation(uint8 Id,uint8 How){
    auto* PC=Cast<ARelayPilot>(GetController());if(!PC)return;
    PC->Feed.Insert(FHaulNote{Id,How,0.f},0);if(PC->Feed.Num()>7)PC->Feed.SetNum(7);
    if(Ear::Of(this)){Ear::Found(this,Haul::Real(Id)?int32(Haul::Thing(Id).Rank):-1,Physic::Is(Id)?1:How);}
    else if(Id>=Physic::Found)PC->PlayLocal(TEXT("Seal"),.2f,Physic::Is(Id)?1.2f:.92f);
    else{
        const int32 R=Haul::Thing(Id).Rank;
        if(How==0||How==2)PC->PlayLocal(TEXT("Field2"),.26f+.05f*R,.94f+.09f*R);else PC->PlayLocal(TEXT("Find"),.17f,How==3?.82f:1.f);
    }
}
