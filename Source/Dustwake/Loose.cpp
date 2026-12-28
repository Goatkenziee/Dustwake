#include "Loose.h"
#include "Relay.h"
#include "Chain.h"
#include "Earshot.h"
#include "Haul.h"
#include "Mind.h"
#include "Rounds.h"
#include "Site.h"
#include "Components/CapsuleComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Net/UnrealNetwork.h"
namespace {
using namespace Loose;
// By the names of the pieces the building is furnished with (Art/World). Whatever is missing here is nailed down. The numbers travel over the network: append, never insert.
constexpr FKind Everything[]={
	{TEXT("barrel_a"),TEXT("OIL DRUM"),24,Drum,true},{TEXT("barrel_b"),TEXT("OIL DRUM"),24,Drum,true},{TEXT("barrel_c"),TEXT("OIL DRUM"),24,Drum,true},
	{TEXT("bin"),TEXT("WASTE BIN"),7,Steel,false},{TEXT("binder"),TEXT("FILE"),1.4f,Soft,false},{TEXT("binder_open"),TEXT("FILE"),1.f,Soft,false},{TEXT("books"),TEXT("BOOKS"),4,Soft,false},
	{TEXT("camera"),TEXT("CAMERA"),3,Frail,false},{TEXT("carton"),TEXT("CARTONS"),6,Soft,false},{TEXT("cart"),TEXT("HAND CART"),26,Steel,false},{TEXT("cement"),TEXT("SACK OF CEMENT"),25,Soft,false},
	{TEXT("chemistry"),TEXT("GLASSWARE"),2,Frail,false},{TEXT("crate_a"),TEXT("CRATE"),18,Wood,false},{TEXT("crate_b"),TEXT("CRATE"),17,Wood,false},{TEXT("crate_c"),TEXT("BOX"),7,Wood,false},
	{TEXT("crate_d"),TEXT("BOX"),7,Wood,false},{TEXT("crate_mil"),TEXT("AMMUNITION CHEST"),21,Wood,false},{TEXT("daybed"),TEXT("DAY BED"),38,Steel,false},{TEXT("bed"),TEXT("BED"),42,Steel,false},
	{TEXT("bench"),TEXT("BENCH"),27,Wood,false},{TEXT("desklamp"),TEXT("DESK LAMP"),2.5f,Frail,false},{TEXT("drill"),TEXT("DRILL"),3,Steel,false},{TEXT("extinguisher"),TEXT("EXTINGUISHER"),8,Gas,true},
	{TEXT("gasmask"),TEXT("GAS MASK"),1,Soft,false},{TEXT("generator"),TEXT("GENERATOR"),46,Steel,false},{TEXT("microscope"),TEXT("MICROSCOPE"),5,Steel,false},{TEXT("plasticchair"),TEXT("CHAIR"),4,Wood,false},
	{TEXT("propane"),TEXT("GAS BOTTLE"),16,Gas,true},{TEXT("schoolchair"),TEXT("CHAIR"),5,Wood,false},{TEXT("stepladder"),TEXT("STEP LADDER"),9,Steel,false},{TEXT("stool_a"),TEXT("STOOL"),6,Steel,false},
	{TEXT("stool_b"),TEXT("STOOL"),4,Wood,false},{TEXT("toolcart"),TEXT("TOOL CART"),36,Steel,false},{TEXT("tote"),TEXT("TOTE"),13,Wood,false},{TEXT("trolley"),TEXT("TROLLEY"),22,Steel,false},
	{TEXT("tv_a"),TEXT("TELEVISION"),14,Frail,false},{TEXT("tv_b"),TEXT("TELEVISION"),14,Frail,false},{TEXT("wetsign"),TEXT("WARNING SIGN"),1.5f,Soft,false},{TEXT("wheelchair"),TEXT("WHEELCHAIR"),17,Steel,false},
	{TEXT("h_gurney"),TEXT("GURNEY"),44,Steel,false},{TEXT("h_drip"),TEXT("DRIP STAND"),6,Steel,false},{TEXT("h_screen"),TEXT("WARD SCREEN"),9,Soft,false},{TEXT("h_carrier"),TEXT("TUBE CARRIER"),1.5f,Steel,false},
	{TEXT("h_tray"),TEXT("INSTRUMENT STAND"),9,Steel,false},{TEXT("h_gas"),TEXT("GAS BOTTLES"),32,Gas,false},{TEXT("h_bed_child"),TEXT("CHILD'S BED"),18,Steel,false},
};
constexpr int32 Many=int32(sizeof(Everything)/sizeof(Everything[0]));
constexpr int32 Most=72;                                                // so many may lie about. After that only what the chain pulls comes loose
int32 Named(FName Mesh)
{
	static const TMap<FName,int32> All=[]{TMap<FName,int32> M;for(int32 i=0;i<Many;i++)M.Add(FName(*(FString(TEXT("SM_"))+Everything[i].Mesh)),i);return M;}();
	const int32* i=All.Find(Mesh);return i?*i:-1;
}
double BounceOf(EStuff S){return S==Drum?.34:S==Wood?.24:S==Soft?.05:S==Frail?.1:.27;}
double RubOf(EStuff S){return S==Soft?.8:S==Wood?.58:.46;}
// Every heap of furniture in the building that can come loose, looked for once.
struct FHouse{TWeakObjectPtr<UWorld> World;TArray<TWeakObjectPtr<UStaticMeshComponent>> Heap;TArray<int32> Kind;};
const FHouse& House(UWorld* W)
{
	static TArray<TSharedPtr<FHouse>> All;All.RemoveAll([](const TSharedPtr<FHouse>& H){return !H->World.IsValid();});
	for(const auto& H:All)if(H->World.Get()==W)return *H;
	auto New=MakeShared<FHouse>();New->World=W;All.Add(New);
	for(TActorIterator<AActor> I(W);I;++I){
		if(I->IsA<ALoose>()||I->IsA<APawn>())continue;
		TArray<UStaticMeshComponent*> Parts;I->GetComponents(Parts);for(auto* C:Parts)if(const int32 K=C->GetStaticMesh()?Named(C->GetStaticMesh()->GetFName()):-1;K>=0){New->Heap.Add(C);New->Kind.Add(K);}
	}
	return *New;
}
template<class F> void Heaps(UWorld* W,F&& Use){const FHouse& H=House(W);for(int32 i=0;i<H.Heap.Num();i++)if(auto* C=H.Heap[i].Get();C&&C->IsVisible())Use(C,H.Kind[i]);}
template<class F> void Each(UStaticMeshComponent* C,F&& Use)              // every single piece of a heap, where it stands
{
	const auto* All=Cast<UInstancedStaticMeshComponent>(C);if(!All){Use(C->GetComponentTransform());return;}
	for(int32 i=0;i<All->GetInstanceCount();i++){FTransform T;if(All->GetInstanceTransform(i,T,true))Use(T);}
}
bool Thin(const UStaticMeshComponent* C){return C->GetCollisionEnabled()==ECollisionEnabled::NoCollision;}
// The number of a piece in its heap changes whenever another one is taken out. Its place does not.
int32 Seek(const UStaticMeshComponent* C,const FVector& At)
{
	const auto* All=Cast<UInstancedStaticMeshComponent>(C);if(!All)return C->IsVisible()&&FVector::DistSquared(C->GetComponentLocation(),At)<9?0:INDEX_NONE;
	for(int32 i=0;i<All->GetInstanceCount();i++){FTransform T;if(All->GetInstanceTransform(i,T,true)&&FVector::DistSquared(T.GetLocation(),At)<9)return i;}
	return INDEX_NONE;
}
int32 Awake(UWorld* W){int32 N=0;for(TActorIterator<ALoose> I(W);I;++I)N+=I->State!=ALoose::Broken;return N;}      // what is broken lies nowhere any more
TArray<float> LightOf(const UPrimitiveComponent* C){const auto& Own=C->GetCustomPrimitiveData().Data;return Own.Num()?Own:C->GetDefaultCustomPrimitiveData().Data;}
}
int32 Loose::Num(){return Many;}
const Loose::FKind& Loose::Kind(int32 i){return Everything[FMath::Clamp(i,0,Many-1)];}
int32 Loose::Find(const UStaticMeshComponent* C){const UStaticMesh* M=C?C->GetStaticMesh():nullptr;return M&&C->IsVisible()?Named(M->GetFName()):-1;}
ABoxCache* Loose::Tag(UWorld* W,const FBox& Around)
{
	const FBox Box=Around.ExpandBy(9);
	for(TActorIterator<ABoxCache> I(W);I;++I)if(!I->Own()&&!I->Person()&&Box.IsInside(I->GetActorLocation()))return *I;
	return nullptr;
}
bool Loose::Can(const FHitResult& Hit)
{
	if(const auto* L=Cast<ALoose>(Hit.GetActor()))return L->State==ALoose::Lies||L->State==ALoose::Flies;
	const auto* C=Cast<UStaticMeshComponent>(Hit.GetComponent());if(Find(C)<0)return false;
	// Whatever carries a tag stays: the tag would hang in the air.
	const double R=C->GetStaticMesh()->GetBoundingBox().GetExtent().GetMax();
	return !Tag(C->GetWorld(),FBox(Hit.ImpactPoint-FVector(R),Hit.ImpactPoint+FVector(R)));
}
int32 Loose::Small(UWorld* W,const FVector& Eye,const FVector& Look,double Far,FVector& End)
{
	int32 Which=-1;double Best=1;const FCollisionQueryParams Q(NAME_None,false,nullptr);
	Heaps(W,[&](UStaticMeshComponent* C,int32 K){
		if(!Thin(C))return;
		const FVector Mid=C->GetStaticMesh()->GetBoundingBox().GetCenter();
		Each(C,[&](const FTransform& T){
			const FVector P=T.TransformPosition(Mid),To=P-Eye;const double L=To|Look;if(L<60||L>Far)return;
			const double Miss=(To-Look*L).Size()/(9+L*.011);if(Miss>=Best)return;
			FHitResult Wall;if(W->LineTraceSingleByObjectType(Wall,Eye,P-To.GetSafeNormal()*14,FCollisionObjectQueryParams(ECC_WorldStatic),Q)||Tag(W,FBox(P,P).ExpandBy(6)))return;
			Best=Miss;Which=K;End=P;
		});
	});
	return Which;
}
void Loose::Quake(UWorld* W,const FVector& At,float Radius,ARunner* By)
{
	for(TActorIterator<ASentry> I(W);I;++I)if(I->Stage||!By||!By->Alias)I->Listen(At,Radius);
	for(TActorIterator<ACourierMind> I(W);I;++I)I->Hear(At,Radius,By);
}
void Loose::Hit(const FHitResult& Met,const FVector& Way,float Force,ARunner* By)
{
	auto* L=Cast<ALoose>(Met.GetActor());
	if(!L){
		if(!Can(Met))return;
		const auto& K=Kind(Find(Cast<UStaticMeshComponent>(Met.GetComponent())));auto* W=Met.GetComponent()->GetWorld();
		// A bed does not care about one round. A bottle does.
		if(K.Stuff!=Gas&&K.Stuff!=Frail&&Force*800<K.Kilos*28)return;
		if(Awake(W)>=Most)return;
		L=ALoose::Take(W,Met);
	}
	if(!L||L->State==ALoose::Broken)return;
	const auto Of=L->Sort().Stuff;L->Shove(Way*(800*Force),Met.ImpactPoint,By);
	if(Of==Frail)L->Shatter();else if(Of==Gas)L->Leak(By);else if(Of==Wood)L->Wear(Force*(L->State==ALoose::Held?.115f:.05f));   // boards stop rounds, but not for ever
}
void Loose::Trample(UWorld* W,float D)
{
	TArray<ALoose*,TInlineAllocator<72>> All;for(TActorIterator<ALoose> I(W);I;++I)if(I->State==ALoose::Lies||(I->State==ALoose::Flies&&I->Stands))All.Add(*I);
	if(!All.Num())return;
	for(TActorIterator<ASentry> I(W);I;++I){
		if(I->Hull<=0)continue;
		const FVector Feet=I->Feet(),Went=I->GetVelocity();const double Wide=I->Girth()+4;
		for(auto* L:All){
			if(L->State!=ALoose::Lies||FVector::DistSquared2D(L->Body.At,Feet)>FMath::Square(Wide+L->Wide())||FMath::Abs(L->Body.At.Z-Feet.Z)>L->Wide()+I->Stand())continue;
			const FVector P=Feet+FVector(0,0,FMath::Clamp(L->Body.At.Z-Feet.Z,20.,I->Stand()*2-20.));if(L->Body.Gap(P)>Wide)continue;
			const FVector Out=((L->Body.At-Feet).GetSafeNormal2D()+Went.GetSafeNormal2D()*.6).GetSafeNormal2D();
			L->Shove((Out*FMath::Max(170.+90*FMath::Min(I->Grade,2),I->Drift.Size2D()*1.1)+FVector(0,0,70))*L->Body.Kilos,FMath::Lerp(L->Body.At,L->Body.Edge(P),.6),nullptr);
		}
	}
	// Couriers shove aside what they walk against, the slower the heavier it is. Whoever runs or slides into something light kicks it away.
	for(TActorIterator<ARunner> I(W);I;++I){
		if(!I->Active||I->Fading>0)continue;
		const FVector Want=I->GetCharacterMovement()->GetCurrentAcceleration().GetSafeNormal2D(),Went=I->GetVelocity();const bool Slides=I->Skid>0&&Went.SizeSquared2D()>FMath::Square(330.);const FVector Way=Slides?Went.GetSafeNormal2D():Want;if(Way.IsNearlyZero())continue;
		const double Half=I->GetCapsuleComponent()->GetScaledCapsuleHalfHeight(),Fast=Went.Size2D();const FVector Feet=I->GetActorLocation()-FVector(0,0,Half);
		for(auto* L:All){
			if(FVector::DistSquared2D(L->Body.At,Feet)>FMath::Square(74+L->Wide())||((L->Body.At-Feet)|Way)<0)continue;
			const FVector P=Feet+FVector(0,0,FMath::Clamp(L->Body.At.Z-Feet.Z,14.,Half*2-20));const double K=L->Body.Kilos;const bool Kicks=Slides||(Fast>500&&K<14);
			if(FMath::Abs(P.Z-L->Body.At.Z)>L->Wide()+20||L->Body.Gap(P)>(Kicks?66:46))continue;
			// What one can step over stays where it is.
			if(!Kicks&&L->Body.Room().Max.Z-Feet.Z<30)continue;
			const FVector At=FMath::Lerp(L->Body.At,L->Body.Edge(P),.35);
			if(!Kicks)L->Walk(Way,At,D);
			else if((L->Body.Speed|Way)<Fast*.5)L->Shove((Way*FMath::Min(Fast*1.15,26000/K)+FVector(0,0,FMath::Min(170.,2600/K)))*K,At,*I);
		}
	}
}
void Loose::Restore(UWorld* W){TArray<ALoose*> All;for(TActorIterator<ALoose> I(W);I;++I)All.Add(*I);for(auto* L:All)L->Destroy();}

// ---------------------------------------------------------------- one of them
ALoose::ALoose()
{
	PrimaryActorTick.bCanEverTick=true;bReplicates=true;bAlwaysRelevant=true;SetNetUpdateFrequency(30);Tags.Add(TEXT("Loose"));
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Middle")));
}
void ALoose::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ALoose,What);DOREPLIFETIME(ALoose,HomeAt);DOREPLIFETIME(ALoose,HomeTurn);DOREPLIFETIME(ALoose,HomeSize);DOREPLIFETIME(ALoose,State);
	DOREPLIFETIME(ALoose,NowAt);DOREPLIFETIME(ALoose,NowTurn);DOREPLIFETIME(ALoose,NowSpeed);DOREPLIFETIME(ALoose,By);DOREPLIFETIME(ALoose,Bitten);DOREPLIFETIME(ALoose,Hisses);DOREPLIFETIME(ALoose,Stands);
}
ALoose* ALoose::Take(UWorld* W,const FHitResult& Hit)
{
	if(auto* L=Cast<ALoose>(Hit.GetActor()))return L->State==Broken?nullptr:L;
	auto* C=Cast<UStaticMeshComponent>(Hit.GetComponent());const int32 K=Loose::Find(C);if(K<0)return nullptr;
	const FBox Box=C->GetStaticMesh()->GetBoundingBox().ExpandBy(5);double Best=1e18;FTransform At;bool Found=false;
	Each(C,[&](const FTransform& T){
		if(!Box.IsInside(T.InverseTransformPosition(Hit.ImpactPoint)))return;
		if(const double D=FVector::DistSquared(T.TransformPosition(Box.GetCenter()),Hit.ImpactPoint);D<Best){Best=D;At=T;Found=true;}
	});
	return Found?Tear(C,At,K):nullptr;
}
ALoose* ALoose::Pick(UWorld* W,const FVector& Near)
{
	double Best=30*30;UStaticMeshComponent* Of=nullptr;FTransform At;int32 K=-1;ALoose* Free=nullptr;
	Heaps(W,[&](UStaticMeshComponent* C,int32 Kind){if(Thin(C))Each(C,[&](const FTransform& T){const double D=FVector::DistSquared(T.TransformPosition(C->GetStaticMesh()->GetBoundingBox().GetCenter()),Near);if(D<Best){Best=D;Of=C;At=T;K=Kind;}});});
	for(TActorIterator<ALoose> I(W);I;++I)if(I->State==Lies||I->State==Flies)if(const double D=FVector::DistSquared(I->Body.At,Near);D<Best){Best=D;Free=*I;}
	return Free?Free:Of?Tear(Of,At,K):nullptr;
}
ALoose* ALoose::Tear(UStaticMeshComponent* From,const FTransform& At,int32 Kind)
{
	const FBox Box=From->GetStaticMesh()->GetBoundingBox();const FTransform Stand(At.GetRotation(),At.TransformPosition(Box.GetCenter()));auto* W=From->GetWorld();
	auto* L=W->SpawnActorDeferred<ALoose>(ALoose::StaticClass(),Stand,nullptr,nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);if(!L)return nullptr;
	L->What=Kind;L->HomeAt=At.GetLocation();L->HomeTurn=At.GetRotation();L->HomeSize=At.GetScale3D();L->House=From;L->NowAt=Stand.GetLocation();L->NowTurn=Stand.GetRotation();
	L->FinishSpawning(Stand);
	// What stood on it has nothing under its feet any more.
	const FBox Was=L->Body.Room();struct FNext{UStaticMeshComponent* C;FTransform T;int32 K;};TArray<FNext> Next;
	Heaps(W,[&](UStaticMeshComponent* C,int32 K){Each(C,[&](const FTransform& T){
		const FVector P=T.GetLocation();if(P.Z>Was.Max.Z-11&&P.Z<Was.Max.Z+8&&P.X>Was.Min.X&&P.X<Was.Max.X&&P.Y>Was.Min.Y&&P.Y<Was.Max.Y)Next.Add({C,T,K});
	});});
	for(const auto& N:Next)if(Seek(N.C,N.T.GetLocation())!=INDEX_NONE)if(auto* On=Tear(N.C,N.T,N.K))On->Shove(FVector(0,0,-10)*On->Body.Kilos,On->Body.At,nullptr);
	for(TActorIterator<ALoose> I(W);I;++I)if(*I!=L&&I->State==Lies){
		const FBox B=I->Body.Room();if(B.Min.Z>Was.Max.Z-11&&B.Min.Z<Was.Max.Z+8&&B.Max.X>Was.Min.X&&B.Min.X<Was.Max.X&&B.Max.Y>Was.Min.Y&&B.Min.Y<Was.Max.Y)I->Shove(FVector(0,0,-10)*I->Body.Kilos,I->Body.At,nullptr);
	}
	return L;
}
void ALoose::BeginPlay()
{
	Super::BeginPlay();
	const auto& K=Sort();UStaticMesh* Mesh=nullptr;TArray<float> Light;
	if(!House.IsValid())Heaps(GetWorld(),[&](UStaticMeshComponent* C,int32 k){if(k==What&&!House.IsValid()&&Seek(C,HomeAt)!=INDEX_NONE)House=C;});
	if(auto* C=House.Get()){Mesh=C->GetStaticMesh();Light=LightOf(C);Out(true);}
	else{const FString Name=FString(TEXT("SM_"))+K.Mesh;for(const TCHAR* Folder:{TEXT("Scan"),TEXT("Kit")})if(!Mesh)Mesh=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Cecilia/%s/%s.%s"),Folder,*Name,*Name));}
	if(Mesh)Dress(Mesh,Light);
	Body.At=NowAt;Body.Turn=NowTurn;Put();OnRep_State();
	if(State==Lies)SetActorTickEnabled(!HasAuthority());
}
void ALoose::EndPlay(const EEndPlayReason::Type Why)
{
	if(Why==EEndPlayReason::Destroyed)Out(false);
	Ear::Moves(this,Sort().Stuff,Body.At,Goes,0,false);
	Super::EndPlay(Why);
}
void ALoose::Out(bool Away)
{
	auto* C=House.Get();if(!C||Away==Gone)return;
	auto* All=Cast<UInstancedStaticMeshComponent>(C);
	if(All){if(!Away)All->AddInstance(FTransform(HomeTurn,HomeAt,HomeSize),true);else if(const int32 i=Seek(C,HomeAt);i!=INDEX_NONE)All->RemoveInstance(i);else return;}
	else{C->SetVisibility(!Away);C->SetCollisionEnabled(Away?ECollisionEnabled::NoCollision:ECollisionEnabled::QueryAndPhysics);}
	Gone=Away;
}
void ALoose::Dress(UStaticMesh* Mesh,const TArray<float>& Light)
{
	const auto& K=Sort();const FBox Box=Mesh->GetBoundingBox();const FVector Size=HomeSize.GetAbs();Middle=Box.GetCenter()*HomeSize;
	Body.Half=(Box.GetExtent()*Size).ComponentMax(FVector(1.5));Body.Kilos=K.Kilos;Body.Bounce=BounceOf(K.Stuff);Body.Rub=RubOf(K.Stuff);
	Body.Round=K.Round&&FMath::Abs(Body.Half.X-Body.Half.Y)<.15*Body.Half.X;
	Shape=NewObject<UStaticMeshComponent>(this);Shape->SetupAttachment(GetRootComponent());Shape->SetStaticMesh(Mesh);Shape->SetRelativeLocation(-Middle);Shape->SetRelativeScale3D(HomeSize);
	Shape->SetCollisionProfileName(TEXT("BlockAllDynamic"));Shape->SetCollisionObjectType(ECC_PhysicsBody);Shape->SetGenerateOverlapEvents(false);
	Shape->RegisterComponent();OnRep_Stands();
	for(int32 i=0;i<Light.Num()&&i<36;i++)Shape->SetCustomPrimitiveDataFloat(i,Light[i]);
}
// The walls know the light of their room, and so does everything that stands in it. A thing that is carried over takes on theirs.
void ALoose::Room()
{
	if(!Site::Hospital||!Shape)return;
	const auto* R=Site::RoomAt(Body.At+FVector(0,0,8));const int32 Now=R?int32(R-Site::Rooms):INDEX_NONE;if(Now==INDEX_NONE||Now==Where)return;
	const bool First=Where==INDEX_NONE;Where=Now;if(First)return;
	static TWeakObjectPtr<UWorld> Known;static TMap<FName,TArray<float>> Lights;
	if(Known.Get()!=GetWorld()){
		Known=GetWorld();Lights.Reset();TSet<FName> Names;for(const auto& Q:Site::Rooms)Names.Add(FName(*(FString(TEXT("SM_"))+Q.Name)));
		for(TActorIterator<AActor> I(GetWorld());I;++I){TArray<UStaticMeshComponent*> All;I->GetComponents(All);for(auto* C:All)if(C->GetStaticMesh()&&Names.Contains(C->GetStaticMesh()->GetFName()))Lights.Add(C->GetStaticMesh()->GetFName(),LightOf(C));}
	}
	if(const auto* L=Lights.Find(FName(*(FString(TEXT("SM_"))+R->Name))))for(int32 i=0;i<L->Num()&&i<36;i++)Shape->SetCustomPrimitiveDataFloat(i,(*L)[i]);
}
void ALoose::OnRep_State()
{
	const bool There=State!=Broken;if(Shape){if(Shape->IsVisible()!=There)Shape->SetVisibility(There);if(!There)Shape->SetCollisionEnabled(ECollisionEnabled::NoCollision);}
	// What everybody hears of it: how it comes out of its place, and how it leaves the chain.
	if(State==Pulled&&Before!=Pulled&&Before!=Held)Ear::Torn(this,Claw(),Sort().Kilos);
	if(State==Flies&&(Before==Pulled||Before==Held)&&By&&(HasAuthority()?Body.Speed:NowSpeed).SizeSquared()>FMath::Square(620)){
		Ear::Heaves(By,Sort().Kilos);if(By->Mine()){By->Feel.ImpulseRate+=26+Sort().Kilos*.7f;By->Feel.YawRate-=30+Sort().Kilos*.8f;By->Feel.Quake=FMath::Max(By->Feel.Quake,.25f+Sort().Kilos*.012f);}
	}
	Before=State;
}
// It is in nobody's way while it moves, and becomes an obstacle again once nobody stands inside it.
void ALoose::Block()
{
	bool Want=(State==Lies||Walks>0)&&Ghost<=0;
	if(Want)for(TActorIterator<ARunner> I(GetWorld());I&&Want;++I)if(I->Active)for(const double Up:{-62.,-20.,22.,64.})if(Body.Gap(I->GetActorLocation()+FVector(0,0,Up))<33){Want=false;break;}
	if(Want!=Stands){Stands=Want;OnRep_Stands();ForceNetUpdate();}
}
void ALoose::OnRep_Stands(){if(Shape)Shape->SetCollisionResponseToChannel(ECC_Pawn,Stands?ECR_Block:ECR_Ignore);}
void ALoose::Walk(const FVector& Way,const FVector& At,float D)
{
	const double Want=520/(1+Body.Kilos*.07),Has=Body.Speed|Way;
	if(State==Lies){SetNetDormancy(DORM_Awake);SetActorTickInterval(0);SetActorTickEnabled(true);State=Before=Flies;Age=0;Met.Reset();By=nullptr;ForceNetUpdate();}
	Walks=.2f;if(Has<Want)Body.Push(Way*((Want-Has)*Body.Kilos*FMath::Min(1.f,14*D)),At);
	// It is stuck behind something, and somebody wants to get through all the same. Nobody is ever locked in by a bed.
	Pressed=Has<30?Pressed+D:0;if(Pressed>.8f){Pressed=0;Ghost=1.7f;}
}
void ALoose::Put()
{
	SetActorLocationAndRotation(Body.At,Body.Turn,false,nullptr,ETeleportType::TeleportPhysics);
	if(HasAuthority()){NowAt=Body.At;NowTurn=Body.Turn;NowSpeed=Body.Speed;}
	Room();
}
static void Stir(ALoose* L){L->SetNetDormancy(DORM_Awake);L->SetActorTickInterval(0);L->SetActorTickEnabled(true);}
FVector ALoose::Post() const
{
	const FRotator View=By->GetControlRotation();const FVector Look=View.Vector(),Side=FRotator(0,View.Yaw,0).RotateVector(FVector::RightVector),High=Look^Side;const double R=Wide();
	return By->ViewOrigin()+Look*(74+R*.92)-Side*(8+R*.12)-High*FMath::Min(16+R*.48,72.);      // its upper edge just under the middle of the view: it covers the chest, and one sees over it
}
void ALoose::Grab(ARunner* Who,const FVector& At)
{
	if(State==Broken)return;
	Stir(this);By=Who;State=Pulled;Bitten=Body.Turn.UnrotateVector(Body.Edge(At)-Body.At);Age=Astray=0;Near=1e9;Yaw=Who->GetControlRotation().Yaw;Met.Reset();Met.Add(Who);Block();ForceNetUpdate();OnRep_State();
}
void ALoose::Drop()
{
	if(State!=Pulled&&State!=Held)return;
	State=Flies;Age=0;Body.Lift=0;Body.Still=0;Met.Reset();Met.Add(By.Get());ForceNetUpdate();OnRep_State();
}
void ALoose::Hurl(const FVector& Way)
{
	if(State!=Pulled&&State!=Held)return;
	auto* Who=By.Get();State=Flies;Age=0;Body.Lift=0;Body.Still=0;Met.Reset();Met.Add(Who);Lit.Reset();      // from here on it is theirs, whoever shot at it before
	// It leaves from where it hangs and meets the point one looks at, not a line beside it.
	const FVector Eye=Who->ViewOrigin();FHitResult Far;FCollisionQueryParams Q(NAME_None,false,this);Q.AddIgnoredActor(Who);
	const FVector Goal=GetWorld()->LineTraceSingleByChannel(Far,Eye,Eye+Way*6000,ECC_Visibility,Q)?FVector(Far.ImpactPoint):Eye+Way*6000;
	const double V=Loose::Pace(Sort().Kilos),Long=FVector::Dist(Goal,Body.At),T=Long/V;const FVector To=FVector::DistSquared(Goal,Eye)>FMath::Square(Wide()*2+90)?(Goal-Body.At)/Long:Way;
	Body.Speed=To*V+FVector(0,0,FMath::Min(490*T,260.))+Who->GetVelocity()*.5;
	Body.Spin=Body.Turn.RotateVector(FVector(FMath::FRandRange(-5.f,5.f),FMath::FRandRange(-5.f,5.f),FMath::FRandRange(-4.f,4.f)))/FMath::Max(1.,FMath::Sqrt(Body.Kilos)*.35);ForceNetUpdate();OnRep_State();
}
void ALoose::Shove(const FVector& Blow,const FVector& At,ARunner* Who)
{
	if(!HasAuthority()||State==Broken)return;
	if(State==Lies){Stir(this);State=Flies;Age=0;Met.Reset();Block();By=Who;}
	else if(State==Flies&&Who)By=Who;
	Body.Push(Blow,At);
}
void ALoose::Haul(float D)
{
	auto* Who=By.Get();if(!Who||!Who->Active){Drop();return;}
	const FVector Goal=Post(),Off=Goal-Body.At;const double Far=Off.Size(),Slow=1+Body.Kilos*.02;Age+=D;
	const float Turned=float(Who->GetControlRotation().Yaw);const double Swing=FMath::FindDeltaAngleDegrees(double(Yaw),double(Turned));Yaw=Turned;
	if(State==Pulled){
		// The chain drags it along by the point it has bitten. Over the last three metres it leaves the floor.
		Body.Lift=Far<330?1:.42;const double Fast=FMath::Min(Far*6.5+140,2150/(1+Body.Kilos*.028));
		const FVector More=(Off/FMath::Max(1.,Far)*Fast-Body.Speed)*(1-FMath::Exp(-10.*D/Slow))*Body.Kilos;Body.Push(More*.62,Body.At);Body.Push(More*.38,Claw());
		if(Far<Near-4){Near=Far;Astray=0;}else Astray+=D;
		if(Far<58||(Far<130&&Age>1)){State=Held;Astray=0;ForceNetUpdate();}
	}else{
		// It hangs in the current. Upright after a moment, a little uneasy, and slow to follow if it is heavy.
		Body.Lift=1;Body.Turn=(FQuat(FVector::UpVector,FMath::DegreesToRadians(Swing*FMath::Min(1.,9.*D/Slow+.25)))*Body.Turn).GetNormalized();
		Body.Speed+=(Off*FMath::Min(13./Slow,.6/FMath::Max(D,.004f))+Who->GetVelocity()-Body.Speed)*(1-FMath::Exp(-17.*D/Slow));
		const FVector Up=Body.Turn.RotateVector(FVector::UpVector),Tilt=Up^FVector::UpVector;const double T=GetWorld()->GetTimeSeconds();
		Body.Spin*=FMath::Exp(-6.*D);Body.Spin+=Tilt*(26.*D)+FVector(FMath::Sin(T*2.1+What),FMath::Sin(T*1.7),FMath::Sin(T*1.3)*.6)*(1.1*D);
		if(Far>190+Wide()*.3)Astray+=D*1.6f;else Astray=0;
	}
}
void ALoose::Tick(float D)
{
	Super::Tick(D);
	if(!HasAuthority()){
		// The others see where the server has it, a blink later and without the jumps.
		const double Share=1-FMath::Exp(-18.*D);Body.Speed=NowSpeed;Body.At+=(NowAt+NowSpeed*.05-Body.At)*(FVector::DistSquared(NowAt,Body.At)>250000?1.:Share);Body.Turn=FQuat::Slerp(Body.Turn,NowTurn,Share).GetNormalized();
		Put();Hum();return;
	}
	if(State==Broken)return;
	Ghost=FMath::Max(0.f,Ghost-D);if(Walks>0||Ghost>0){Walks=FMath::Max(0.f,Walks-D);Block();}
	if(State==Lies&&Hisses)State=Flies;
	if(State==Lies){Block();if(Stands)SetActorTickEnabled(false);return;}
	Hum();
	// Gas that comes out of a hole pushes. The bottle does not wait for its end lying down.
	if(Hisses&&State==Flies&&!Body.Still)Body.Push(Body.Turn.RotateVector(FVector(.22,.09,1))*(Body.Kilos*1300*D),Body.At+Body.Turn.RotateVector(FVector(Body.Half.X*.35,0,-Body.Half.Z*.8)));
	Quiet=FMath::Max(0.f,Quiet-D);const FVector Was=Body.At;if(State==Pulled||State==Held)Haul(D);else Age+=D;
	FHitResult On;const double Hard=Body.Step(GetWorld(),D,FCollisionQueryParams(NAME_None,false,this),&On);
	if(Hard>150)Bang(On,Hard);
	if(State==Broken)return;
	if(State!=Held)Wound(Was);
	if(Fuse>=0&&(Fuse-=D)<=0){Burst();return;}
	if(State==Flies&&!Hisses&&(Body.Rests()||Age>14))Rest();
	// Out of the world is home.
	if(Body.At.Z< -900){Body.At=HomeAt+HomeTurn.RotateVector(Middle);Body.Turn=HomeTurn;Body.Speed=Body.Spin=FVector::ZeroVector;Rest();}
	Put();
}
void ALoose::Rest()
{
	State=Lies;Body.Speed=Body.Spin=FVector::ZeroVector;By=nullptr;Met.Reset();Block();Put();Hum();Before=State;
	if(!Stands)SetActorTickInterval(.2f);else SetActorTickEnabled(false);
	ForceNetUpdate();SetNetDormancy(DORM_DormantAll);
}
// Whoever stands in its way.
void ALoose::Wound(const FVector& Was)
{
	const double Fast=Body.Speed.Size();if(Fast<380)return;
	const auto& K=Sort();auto* Who=By.Get();const int32 Steps=FMath::Clamp(FMath::CeilToInt(float(FVector::Dist(Was,Body.At)/28)),1,8);
	auto Meets=[&](const FVector& Foot,double High,double Wide_,FVector& Point){
		FTumble T=Body;
		for(int32 s=1;s<=Steps;s++){T.At=FMath::Lerp(Was,Body.At,double(s)/Steps);for(int32 k=0;k<5;k++){const FVector P=Foot+FVector(0,0,Wide_+(High-2*Wide_)*k*.25);const FVector E=T.Edge(P);if(FVector::DistSquared(P,E)<Wide_*Wide_){Point=E;return true;}}}
		return false;
	};
	auto Turned=[&](const FVector& From){
		// It gives most of its speed away and springs back a little.
		FVector N=(Body.At-From).GetSafeNormal();const double In=-(Body.Speed|N);if(In>0)Body.Speed+=N*(In*1.22);Body.Speed*=.62;Body.Spin+=FMath::VRand()*4;
	};
	const float Harm=Loose::Harm(K.Kilos,Fast),Weight=float(K.Kilos*Fast/100);FVector P;
	for(TActorIterator<ASentry> I(GetWorld());I;++I){
		if(I->Hull<=0||Met.Contains(*I)||!Who)continue;
		if(FVector::DistSquared(I->Feet(),Body.At)>FMath::Square(Wide()+I->Stand()*2+260)||!Meets(I->Feet(),I->Stand()*2,I->Girth()*.92+3,P))continue;
		Met.Add(*I);const FVector Way=Body.Speed.GetSafeNormal();I->Jar(P,Way,FMath::Min(Harm/16,3.4f));I->Strike(Who,Harm*(I->Grade<2?2.3f:1.7f));
		I->Topple(Weight);
		Who->Message(TEXT(""),6);Turned(I->GetActorLocation());Crash(P,-Way,float(Fast),I->Hard());Quiet=.1f;if(K.Stuff==Loose::Frail){Shatter();return;}
	}
	for(TActorIterator<ARunner> I(GetWorld());I;++I){
		if(!I->Active||Met.Contains(*I)||(Who&&*I!=Who&&Who->CrewId&&I->CrewId==Who->CrewId)||(*I==Who&&Age<.5f))continue;
		const double Half=I->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();const FVector Foot=I->GetActorLocation()-FVector(0,0,Half);
		if(FVector::DistSquared(Foot,Body.At)>FMath::Square(Wide()+460)||!Meets(Foot,Half*2,35,P))continue;
		Met.Add(*I);const FVector Way=Body.Speed.GetSafeNormal();I->TakeHit(FMath::RoundToInt32(Harm),Who&&*I!=Who?static_cast<AActor*>(Who):this);I->Jar(P,Way,FMath::Min(Harm/16,3.f));
		I->Jolt=FMath::Max(I->Jolt,FMath::Clamp(Weight/420,.25f,.9f));I->FastRun=false;if(I->ChainKind&&Weight>200)I->LetGo();
		if(Who&&*I!=Who)Who->Message(TEXT(""),6);
		Turned(I->GetActorLocation());Crash(P,-Way,float(Fast),false);Quiet=.1f;if(K.Stuff==Loose::Frail){Shatter();return;}
	}
}
// It strikes something hard.
void ALoose::Bang(const FHitResult& On,double Hard)
{
	const auto& K=Sort();
	if(Quiet<=0){
		Quiet=.11f;Crash(On.ImpactPoint,On.ImpactNormal,float(Hard),SurfaceOf(On)==2);
		if(Hard>240)Loose::Quake(GetWorld(),Body.At,Loose::Loud(K.Kilos,Hard),By);
	}
	const FVector Blow=-On.ImpactNormal*(Hard*K.Kilos*.6);
	if(auto* L=Cast<ALoose>(On.GetActor())){if(Hard>170)L->Shove(Blow,On.ImpactPoint,By);}
	else if(State==Flies&&Hard*K.Kilos>19000&&Loose::Can(On)&&Awake(GetWorld())<Most)if(auto* N=Take(GetWorld(),On))N->Shove(Blow,On.ImpactPoint,By);
	if(K.Stuff==Loose::Frail&&Hard>470)Shatter();
	else if(K.Stuff==Loose::Wood)Wear(float(FMath::Max(0.,Hard-760)/900));
	else if(K.Stuff==Loose::Gas&&Hard>820&&Fuse<0)Fuse=.10f;
}
void ALoose::Wear(float Much){if((Worn+=Much)>1)Shatter();}
// A drum on its side rolls, a bottle with a hole in it hisses.
void ALoose::Hum()
{
	const bool On=State!=Broken&&State!=Lies,Rolls=On&&State==Flies&&Body.Round&&FMath::Abs(Body.Turn.RotateVector(FVector::UpVector).Z)<.5&&FMath::Abs(Body.Speed.Z)<90&&Body.Spin.SizeSquared()>.5;
	Ear::Moves(this,Sort().Stuff,Body.At,Goes,Rolls?float(Body.Speed.Size()):0.f,On&&Hisses);
}
void ALoose::Leak(ARunner* Who)
{
	// The first round makes it hiss, the second one does not wait.
	if(!HasAuthority()||State==Broken)return;
	// Whoever has it on the chain keeps it there. Whoever made the hole answers for what comes of it.
	if(Who){Lit=Who;if(State!=Pulled&&State!=Held)By=Who;}Fuse=Fuse<0?1.05f:FMath::Min(Fuse,.04f);Hisses=true;Stir(this);if(State==Lies){State=Flies;Before=Flies;}ForceNetUpdate();
}
void ALoose::Shatter()
{
	if(!HasAuthority()||State==Broken)return;
	if(By&&By->ChainPrey==this)By->LetGo();
	State=Broken;OnRep_State();Ends(Body.At,false);Loose::Quake(GetWorld(),Body.At,1500,By);ForceNetUpdate();SetActorTickEnabled(false);
}
void ALoose::Burst()
{
	if(!HasAuthority()||State==Broken)return;
	auto* W=GetWorld();const FVector P=Body.At;if(By&&By->ChainPrey==this)By->LetGo();
	// Who: the one it is owed to, if anybody. A machine only takes a blow that comes from a courier, so there the nearest one stands in for nobody.
	ARunner* const Who=Lit.IsValid()?Lit.Get():By.Get();ARunner* Nearest=Who;
	const bool Big=Sort().Kilos>12;const double Reach_=Big?460:300;State=Broken;OnRep_State();Ends(P,true);
	auto Open=[&](const FVector& To,const AActor* Skip){FCollisionQueryParams Q(NAME_None,false,this);Q.AddIgnoredActor(Skip);FHitResult H;return !W->LineTraceSingleByObjectType(H,P,To,FCollisionObjectQueryParams(ECC_WorldStatic),Q);};
	if(!Who){double Best=1e18;for(TActorIterator<ARunner> I(W);I;++I)if(const double D=FVector::DistSquared(I->GetActorLocation(),P);I->Active&&D<Best){Best=D;Nearest=*I;}}
	for(TActorIterator<ASentry> I(W);I;++I){
		if(I->Hull<=0||!Nearest)continue;
		const FVector C=I->Heart();const double D=FMath::Max(0.,FVector::Dist(C,P)-I->Girth());if(D>Reach_||!Open(C,*I))continue;
		const float Share=1-.8f*float(D/Reach_);I->Jar(C,(C-P).GetSafeNormal(),3.4f*Share);I->Strike(Nearest,(Big?290.f:110.f)*Share);if(I->Grade<2)I->Reels=FMath::Max(I->Reels,1.3f);if(Who)Who->Message(TEXT(""),6);
	}
	for(TActorIterator<ARunner> I(W);I;++I){
		if(!I->Active)continue;
		const FVector C=I->GetActorLocation()+FVector(0,0,12);const double D=FMath::Max(0.,FVector::Dist(C,P)-34);if(D>Reach_||!Open(C,*I))continue;
		const float Share=1-.82f*float(D/Reach_);I->TakeHit(FMath::RoundToInt32((Big?92.f:38.f)*Share),!Who||*I==Who?static_cast<AActor*>(this):Who);I->Jolt=FMath::Max(I->Jolt,.8f*Share);I->Jar(C,(C-P).GetSafeNormal(),3*Share);
	}
	for(TActorIterator<ALoose> I(W);I;++I)if(*I!=this&&I->State!=Broken){
		const double D=FVector::Dist(I->Body.At,P);if(D>Reach_*1.5)continue;
		I->Shove(((I->Body.At-P).GetSafeNormal()+FVector(0,0,.55))*(90000*(1-D/(Reach_*1.6))),I->Body.Edge(P),Who);if(I->Sort().Stuff==Loose::Gas&&D<Reach_)I->Leak(Who);
	}
	Loose::Quake(W,P,Big?5200:3000,Who);ForceNetUpdate();SetActorTickEnabled(false);
}
void ALoose::Crash_Implementation(FVector At,FVector Off,float Hard,bool Metal)
{
	const auto Of=Sort().Stuff;Ear::Crash(this,Of,At,Hard,Sort().Kilos);
	if(Hard>330)for(TActorIterator<ADistrict> I(GetWorld());I;++I){I->Emit(At,At+Off*FMath::Clamp(Hard*.03f,8.f,46.f),18,(Of==Loose::Steel||Of==Loose::Drum||Of==Loose::Gas)&&Metal?3:Of==Loose::Wood?1:Of==Loose::Frail?2:0);break;}
}
void ALoose::Ends_Implementation(FVector At,bool Fire)
{
	const auto Of=Sort().Stuff;const bool Big=Sort().Kilos>12;if(Fire)Ear::Blast(this,At,Big);else Ear::Breaks(this,Of,At);
	for(TActorIterator<ADistrict> I(GetWorld());I;++I){I->Emit(At,At+FVector(Wide(),0,0),18,Fire?(Big?6:7):Of==Loose::Wood?4:5);break;}
}
