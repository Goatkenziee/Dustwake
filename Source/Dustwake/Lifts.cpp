#include "Lifts.h"
#include "Relay.h"
#include "Raid.h"
#include "Palette.h"
#include "Components/CapsuleComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Stats/Stats.h"
namespace {
// The measures of the workshop, see Art/World/Kit/s_exits.cpp and s_furnace.cpp.
constexpr double Pit=-392;                                              // so deep the cage of the hoist waits: then its rope and its roof are under the floor too
constexpr double Mast=2150,Shoe=1212,Head=357,Wall=5350,RopeStart=282;      // the ropeway: where the lattice mast stands, how high the ropes lie on it and in the station, where they go into the hall, where they begin
constexpr double Away=2600,Twin=3720;                                   // where its car waits, and where the other one hangs while the first is in the station
constexpr double Roof=900;                                              // so high the platform of the goods lift goes
constexpr double Pitch=288,Radius=64,Crest=780,Ring=Pitch*9,Climb=(Ring-2*PI*Radius)/2,Foot=Crest-Climb;      // the chain of the paternoster with its nine cabins
constexpr double Rest=92;                                               // without power a cabin hangs there, too high to step in
// From standing still, evenly faster, and then no faster than Most.
double Gone(double T,double Pull,double Most){if(T<=0)return 0;const double Up=Most/Pull;return T<Up?.5*Pull*T*T:Most*(T-.5*Up);}
double Wrap(double V,double By){V=FMath::Fmod(V,By);return V<0?V+By:V;}
TArray<float> LightOf(const UPrimitiveComponent* C){const auto& Own=C->GetCustomPrimitiveData().Data;return Own.Num()?Own:C->GetDefaultCustomPrimitiveData().Data;}
}
// ---------------------------------------------------------------- the four machines and the ladder, as sums
float Ferry::Long(int32 Way,int32 Seat)
{
	switch(Way){case 1:return 3.2f;case 2:return 5.6f;case 3:return 3.5f;case 4:return 4.3f;case 5:case 6:return 1.9f+.5f*Seat;default:return 0;}
}
float Ferry::Dark(int32 Way,int32 Seat,float Age)
{
	const float End=Long(Way,Seat);
	switch(Way){
		case 1:return FMath::SmoothStep(1.75f,2.5f,Age);        // when the floor of the boiler house comes up to one's eyes
		case 3:return FMath::SmoothStep(2.3f,3.3f,Age);         // when the lintel comes down
		case 2:case 4:return FMath::SmoothStep(End-1.f,End-.1f,Age);
		case 5:case 6:return FMath::SmoothStep(End-1.f,End-.25f,Age);
		default:return 0;
	}
}
FVector Ferry::Rope(double X)
{
	// Two spans that sag: from the station up to the mast, and from there to the hall. In the station the car hangs on a rail.
	double Z=Head;
	if(X>RopeStart&&X<=Mast){const double T=(X-RopeStart)/(Mast-RopeStart);Z=FMath::Lerp(Head,Shoe,T)-58*4*T*(1-T);}
	else if(X>Mast){const double T=FMath::Min(1.,(X-Mast)/(Wall-Mast));Z=FMath::Lerp(Shoe,1236.,T)-96*4*T*(1-T);}
	return FVector(X,0,Z);
}
FVector Ferry::Loop(double Along)
{
	const double A=Wrap(Along,Ring),B=A-Climb,C=B-PI*Radius,E=C-Climb;
	if(B<0)return FVector(-Radius,0,Foot+A);
	if(C<0)return FVector(-Radius*FMath::Cos(B/Radius),0,Crest+Radius*FMath::Sin(B/Radius));
	if(E<0)return FVector(Radius,0,Crest-C);
	return FVector(Radius*FMath::Cos(E/Radius),0,Foot-Radius*FMath::Sin(E/Radius));
}
FVector Ferry::Moves(int32 Way,int32 Seat,float Age)
{
	switch(Way){
		case 1:return FVector(0,0,-Gone(Age-1.,150,210));
		case 2:{const double X=Gone(Age-1.,120,560);return Rope(X)-Rope(0);}
		case 3:return FVector(0,0,Gone(Age-.9,70,110));
		case 4:return FVector(0,0,Gone(Age-1.,110,260));
		case 5:case 6:return FVector(0,0,-Gone(Age-.55-.5*Seat,260,110));      // one after the other down the ladder
		default:return FVector::ZeroVector;
	}
}
FVector Ferry::Place(int32 Way,int32 Seat)
{
	const double A=Seat&1?1:-1,B=Seat&2?1:0;
	switch(Way){
		case 1:return FVector(46*A,224+76*B,8);
		case 2:return FVector(-44+88*B,-225+22*A,72);
		case 3:return FVector(-Radius+21*A,246+58*B,5);
		case 4:return FVector(80*A,-60+130*B,2);
		default:return FVector(0,0,1);
	}
}
// Whoever steps into a lift turns round. The hoist and the cabin are open towards the hall, from the ropeway one looks ahead over the court, from the platform into the long hall.
FRotator Ferry::Sights(int32 Way,const FRotator& Now)
{
	switch(Way){case 1:return FRotator(-4,-90,0);case 2:return FRotator(-9,-12,0);case 3:return FRotator(-6,-90,0);case 4:return FRotator(-14,142,0);default:return FRotator(2,Now.Yaw,0);}
}
bool Ferry::Inside(int32 Way,const FVector& From){return Way==4&&FMath::Abs(From.X)<185&&FMath::Abs(From.Y)<165;}

// ---------------------------------------------------------------- the pieces of the building that move
ULifts* ULifts::Of(const UObject* Asker){const UWorld* W=Asker?Asker->GetWorld():nullptr;return W?W->GetSubsystem<ULifts>():nullptr;}
bool ULifts::DoesSupportWorldType(const EWorldType::Type Type)const{return Type==EWorldType::Game||Type==EWorldType::PIE;}
TStatId ULifts::GetStatId()const{RETURN_QUICK_DECLARE_CYCLE_STAT(ULifts,STATGROUP_Tickables);}
void ULifts::Deinitialize(){Holder=nullptr;Cabins.Empty();Super::Deinitialize();}
bool ULifts::Has(int32 Way)const
{
	switch(Way){
		case 1:return Cage.Body.IsValid();case 2:return Car.Body.IsValid();case 3:return Cabins.Num()==9;case 4:return Platform.Body.IsValid();
		case 5:case 6:return Leaves[Way-5][0].Body.IsValid();default:return false;
	}
}
double ULifts::Off(int32 Way)const
{
	if(Way==3){const double L=Wrap(Chain+Foot,Pitch);return FMath::Min(L,Pitch-L);}
	return Way>4&&Way<7?1-Run[Way].Gate:Way>0&&Way<7?FMath::Abs(Run[Way].P):1e9;
}
// The Nth piece of this kind that stands at this way out, counted from west to east, comes out of the building and gets a body of its own.
ULifts::FPiece ULifts::Part(const TCHAR* Mesh,int32 Way,int32 Nth)
{
	struct FSeen{UStaticMeshComponent* C;FTransform T;};TArray<FSeen> Seen;const FName Name(*(FString(TEXT("SM_"))+Mesh));const FVector Near=DW::Exit(Way);
	for(TActorIterator<AActor> I(GetWorld());I;++I){
		if(*I==Holder.Get())continue;
		TArray<UStaticMeshComponent*> All;I->GetComponents(All);
		for(auto* C:All){
			if(!C->GetStaticMesh()||C->GetStaticMesh()->GetFName()!=Name||!C->IsVisible())continue;
			auto Keep=[&](const FTransform& T){if(FVector::Dist2D(T.GetLocation(),Near)<(Way==2?4200:420))Seen.Add({C,T});};
			if(const auto* Many=Cast<UInstancedStaticMeshComponent>(C)){for(int32 i=0;i<Many->GetInstanceCount();i++){FTransform T;if(Many->GetInstanceTransform(i,T,true))Keep(T);}}
			else Keep(C->GetComponentTransform());
		}
	}
	Seen.Sort([](const FSeen& A,const FSeen& B){return A.T.GetLocation().X<B.T.GetLocation().X;});
	FPiece Out;if(!Seen.IsValidIndex(Nth)||!Holder)return Out;
	auto* C=Seen[Nth].C;Out.Home=Seen[Nth].T;const auto Light=LightOf(C);
	if(auto* Many=Cast<UInstancedStaticMeshComponent>(C)){
		for(int32 i=Many->GetInstanceCount()-1;i>=0;i--){FTransform T;if(Many->GetInstanceTransform(i,T,true)&&FVector::DistSquared(T.GetLocation(),Out.Home.GetLocation())<1){Many->RemoveInstance(i);break;}}
	}else{C->SetVisibility(false);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);}
	auto* B=NewObject<UStaticMeshComponent>(Holder);B->SetMobility(EComponentMobility::Movable);B->SetupAttachment(Holder->GetRootComponent());B->SetStaticMesh(C->GetStaticMesh());
	B->SetCollisionProfileName(TEXT("BlockAllDynamic"));B->SetCollisionEnabled(ECollisionEnabled::NoCollision);B->SetGenerateOverlapEvents(false);B->SetCanEverAffectNavigation(false);
	B->RegisterComponent();B->SetWorldTransform(Out.Home);
	for(int32 i=0;i<Light.Num()&&i<36;i++)B->SetCustomPrimitiveDataFloat(i,Light[i]);
	Out.Body=B;Empty.Add(Out.Home.GetLocation());return Out;
}
void ULifts::Look()
{
	if(Looked)return;
	Looked=true;if(!Site::Hospital)return;
	FActorSpawnParameters Free;Free.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Holder=GetWorld()->SpawnActor<AActor>(FVector::ZeroVector,FRotator::ZeroRotator,Free);if(!Holder)return;
	auto* Root=NewObject<USceneComponent>(Holder);Holder->SetRootComponent(Root);Root->RegisterComponent();
	Holder->Tags.Add(TEXT("Loose"));                  // its pieces are made of the building's own materials and keep the numbers of their room (RoomLight.cpp)
	Cage=Part(TEXT("s_hoistcage"),1);Doors[0]=Part(TEXT("s_liftgate_b"),1);Doors[1]=Part(TEXT("s_liftgate_b"),1);
	Car=Part(TEXT("s_ropecar"),2);Other=Part(TEXT("s_ropecar"),2);
	for(int32 i=0;i<9;i++)if(const auto C=Part(TEXT("s_patercab"),3);C.Body.IsValid())Cabins.Add(C);
	Doors[2]=Part(TEXT("s_liftgate"),3);Doors[3]=Part(TEXT("s_liftgate"),3);
	Platform=Part(TEXT("s_liftcage"),4);
	for(int32 i=0;i<2;i++){Leaves[i][0]=Part(TEXT("s_hatchleaf_a"),5+i);Leaves[i][1]=Part(TEXT("s_hatchleaf_b"),5+i);}
	Run[1].P=Pit;Run[2].P=Away;Chain=Rest-Foot;
	FString Lacks;for(int32 i=1;i<7;i++)if(!Has(i))Lacks+=FString::Printf(TEXT(" %d"),i);
	UE_LOG(LogTemp,Display,TEXT("LIFTS moving pieces=%d without:%s"),Empty.Num(),Lacks.IsEmpty()?TEXT(" none"):*Lacks);
}
void ULifts::Set(const FPiece& Of,const FTransform& Moved)
{
	if(auto* B=Of.Body.Get();B&&!B->GetComponentTransform().Equals(Moved,.002))B->SetWorldTransform(Moved);
}
// Evenly faster, evenly slower, and still when it is there.
void ULifts::Glide(FRun& R,double To,double Most,double Hard,float D)
{
	for(float Left=D;Left>0;Left-=.02f){
		const double T=FMath::Min(.02f,Left),L=To-R.P,Want=FMath::Sign(L)*FMath::Min(Most,FMath::Sqrt(1.8*Hard*FMath::Abs(L)));
		R.V+=FMath::Clamp(Want-R.V,-Hard*T*1.4,Hard*T*1.4);R.P+=R.V*T;
		if(FMath::Abs(To-R.P)<.6&&FMath::Abs(R.V)<Hard*.05+4){R.P=To;R.V=0;return;}
	}
}
void ULifts::Tick(float D)
{
	if(!Looked)Look();
	if(!Holder||D<=0)return;
	// What the couriers say: who has called, who is on the way out, and for how long.
	float Asked[7],Ago[7];bool Own[7]={};for(int32 i=0;i<7;i++)Asked[i]=Ago[i]=-1;
	for(TActorIterator<ARunner> I(GetWorld());I;++I){
		if(!I->Active)continue;
		if(const int32 n=I->Rides&7;n&&n<7){
			// Whoever looks at it stands in it: their own clock counts, so that the floor does not slip away under them.
			if(I->Mine()){Own[n]=true;Ago[n]=I->RideAge;}else if(!Own[n])Ago[n]=FMath::Max(Ago[n],I->RideAge);
		}
		else if(I->Lift>0)if(const int32 k=I->LiftHere();k>0&&k<7)Asked[k]=FMath::Max(Asked[k],(DW::Hatch(k)?4.f:10.f)-I->Lift);
	}
	for(int32 i=1;i<7;i++){
		auto& R=Run[i];const bool Began=Ago[i]>=0&&R.Age<0;R.Called=Asked[i];R.Age=Ago[i];R.After=R.Age>=0?0:R.After+D;
		if(R.Age>=0&&i<5&&i!=3){
			// They ride: the machine is exactly where its floor is. If it was a hand's breadth late on this machine it catches up while they step in.
			const FVector Went=Ferry::Moves(i,0,R.Age);const double To=i==2?Went.X:Went.Z;if(Began)R.Late=R.P-To;
			const double Now=To+R.Late*(1-FMath::SmoothStep(0.f,Ferry::Steps,R.Age));R.V=(Now-R.P)/D;R.P=Now;
		}
		else if(i==1){Glide(R,R.Called>=.4f?0:Pit,58,40,D);if(R.P<Pit){R.P=Pit;R.V=0;}}
		else if(i==2){Glide(R,R.Called>=.3f?0:Away,520,200,D);if(R.P>Away){R.P=Away;R.V=0;}}
		else if(i==4){const bool Up=R.Called<0&&R.After<9&&R.P>0;Glide(R,Up?Roof:0,Up?260:R.Called>=0?240:170,120,D);if(R.P<0)R.P=R.V=0;}
		// The gates and the leaves of a hatch.
		const bool Open=i==1?(R.Age<0?R.Called>=8&&FMath::Abs(R.P)<3:R.Age<.75f):i==3?(R.Age<0?R.Called>=9:R.Age<.65f):i>4?R.Called>=1.9f||R.Age>=0||(R.After<.8f&&R.Gate>.5):false;
		R.Gate=FMath::Clamp(R.Gate+(Open?1:-1)*D*(i>4?(Open?.8:1.5):2.),0.,1.);
	}
	// The paternoster never hurries. As soon as it has power it runs, and when somebody calls it changes its pace so that a cabin is level with the floor when they may step in.
	{
		auto& R=Run[3];const auto* State=ARaidState::Of(this);
		if(R.Age>=0){
			if(Aim<0||R.After<0)Aim=Chain;
			const double To=Aim+Ferry::Moves(3,0,R.Age).Z;Fast=(To-Chain)/D;Chain=To;
		}else if(R.Called>=0){
			const double Left=10-R.Called;if(Aim<0){double Next=Wrap(-Foot-Chain,Pitch);if(Next<Left*14)Next+=Pitch;Aim=Chain+Next;}
			const double Want=Left>.05?(Aim-Chain)/Left:0;Fast+=FMath::Clamp(Want-Fast,-60.*D,60.*D);Chain=Left>.05?FMath::Min(Aim,Chain+Fast*D):Aim;
		}else{Aim=-1;const double Want=State&&State->Open(3)?26:0;Fast+=FMath::Clamp(Want-Fast,-40.*D,40.*D);Chain+=Fast*D;}
		if(Chain>Ring*4&&Aim<0)Chain-=Ring*4;
		for(int32 i=0;i<Cabins.Num();i++)Set(Cabins[i],FTransform(Cabins[i].Home.GetRotation(),DW::Exit(3)+Ferry::Loop(Chain+i*Pitch),Cabins[i].Home.GetScale3D()));
	}
	auto Moved=[](const FPiece& Of,const FVector& By){FTransform T=Of.Home;T.AddToTranslation(By);return T;};
	Set(Cage,Moved(Cage,FVector(0,0,Run[1].P)));
	{
		// It swings a little, the more the faster it goes.
		const double X=Run[2].P,Sway=1.5*FMath::Sin(X*.016)*FMath::Min(1.,FMath::Abs(Run[2].V)/160);
		FTransform A=Moved(Car,Ferry::Rope(X)-Ferry::Rope(0)),B=Moved(Other,Ferry::Rope(Twin-X)-Ferry::Rope(Twin));A.SetRotation(FRotator(Sway,0,0).Quaternion()*A.GetRotation());B.SetRotation(FRotator(-Sway,0,0).Quaternion()*B.GetRotation());
		Set(Car,A);Set(Other,B);
	}
	{
		// The engine is running, so the platform trembles before it lifts them.
		const double T=GetWorld()->GetTimeSeconds();const bool Hums=Run[4].Called>.5f||(Run[4].Age>=0&&Run[4].Age<1.4f);Set(Platform,Moved(Platform,FVector(0,0,Run[4].P+(Hums?.22*FMath::Sin(T*53)+.14*FMath::Sin(T*31):0))));
	}
	for(int32 i=0;i<4;i++)if(auto* B=Doors[i].Body.Get()){
		const double Gate=i<2?Run[1].Gate:i==2?Run[3].Gate:0;FTransform T=Doors[i].Home;const FVector Size=T.GetScale3D();T.SetScale3D(FVector(Size.X*FMath::Lerp(1.,.17,FMath::SmoothStep(0.,1.,Gate)),Size.Y,Size.Z));Set(Doors[i],T);
		const auto Solid=Gate<.4?ECollisionEnabled::QueryAndPhysics:ECollisionEnabled::NoCollision;if(B->GetCollisionEnabled()!=Solid)B->SetCollisionEnabled(Solid);
	}
	for(int32 h=0;h<2;h++)for(int32 s=0;s<2;s++){
		const double Turn=FMath::SmoothStep(0.,1.,Run[5+h].Gate)*108;FTransform T=Leaves[h][s].Home;T.SetRotation(T.GetRotation()*FQuat(FVector(0,1,0),FMath::DegreesToRadians(s?-Turn:Turn)));Set(Leaves[h][s],T);
	}
}

// ---------------------------------------------------------------- the ride of one courier
bool ARunner::Bound()const{return Rides||Waits();}
// The server: this one is on the way out. From now on nobody can do anything to them, and they can do nothing either.
void ARunner::Boards(int32 Way,int32 Seat)
{
	const auto* Moving=ULifts::Of(this);
	if(!Moving||!Moving->Has(Way)||Ferry::Long(Way,Seat)<=0){Finish(true);return;}
	StopDigging();BreakLink();StopTending();Lift=Reload=0;FastRun=Aiming=false;
	Rides=uint8(Way|(Seat&31)<<3);RideAge=0;RideFrame=GFrameCounter;SetReplicateMovement(false);ForceNetUpdate();
	UE_LOG(LogTemp,Display,TEXT("RIDE way=%d seat=%d seconds=%.1f"),Way,Seat,Ferry::Long(Way,Seat));
}
// Every machine: they stand where the floor of the machine is.
void ARunner::RideTick(float D)
{
	if(!Rides||!Active){RideAge=0;return;}
	if(HasAuthority()&&GFrameCounter==RideFrame)return;
	const int32 Way=Rides&7,Seat=Rides>>3;const FVector From=DW::Exit(Way);const double Half=GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	if(RideAge<=0){
		RideFrom=GetActorLocation();auto* Move=GetCharacterMovement();Move->StopMovementImmediately();Move->DisableMovement();Move->SetComponentTickEnabled(false);SetActorEnableCollision(false);
		RideTurn=Mine()&&Controller?(Ferry::Sights(Way,Controller->GetControlRotation())-Controller->GetControlRotation()).GetNormalized():FRotator::ZeroRotator;
	}
	RideAge+=D;
	if(Mine()&&Controller&&!RideTurn.IsZero()){
		// The part of the turn that belongs to this picture comes on top of what the mouse does.
		auto Part=[](float Age){return FMath::SmoothStep(.25f,1.35f,Age);};const float By=Part(RideAge)-Part(RideAge-D);
		if(By>0){FRotator Eye=Controller->GetControlRotation();Eye.Yaw+=RideTurn.Yaw*By;Eye.Pitch=FMath::Clamp(FRotator::NormalizeAxis(Eye.Pitch)+RideTurn.Pitch*By,-85.f,85.f);Controller->SetControlRotation(Eye);}
	}
	FVector To=From+Ferry::Place(Way,Seat)+FVector(0,0,Half);if(Ferry::Inside(Way,RideFrom-From)){To.X=RideFrom.X;To.Y=RideFrom.Y;}
	SetActorLocation(FMath::Lerp(RideFrom,To,double(FMath::SmoothStep(0.f,Ferry::Steps,RideAge)))+Ferry::Moves(Way,Seat,RideAge),false);
	if(HasAuthority()&&RideAge>=Ferry::Long(Way,Seat))Finish(true);
}
