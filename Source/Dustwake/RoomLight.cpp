#include "RoomLight.h"
#include "Palette.h"
#include "Look.h"
#include "Vielle.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/LightComponent.h"
#include "Components/MeshComponent.h"
#include "Engine/PostProcessVolume.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
namespace {
// The bytes hold brightness as a logarithm, so that a dark cellar has as many steps as a yard in the snow (Art/World/light.py).
float Unfold(float Part){return (FMath::Pow(1501.f,Part)-1)*.02f;}
}
FVector3f FDay::On(const FVector3f& N)const
{
	FVector3f V=All+Way[0]*N.X+Way[1]*N.Y+Way[2]*N.Z;
	return FVector3f(FMath::Max(V.X,All.X*.12f),FMath::Max(V.Y,All.Y*.12f),FMath::Max(V.Z,All.Z*.12f));
}
bool FDay::Like(const FDay& O,float Part)const
{
	if(Room!=O.Room)return false;
	const float Most=FMath::Max(Lum(All),.004f)*Part;
	for(int32 k=0;k<3;k++)if(FMath::Abs(All[k]-O.All[k])>Most||FMath::Abs(Way[0][k]-O.Way[0][k])>Most||FMath::Abs(Way[1][k]-O.Way[1][k])>Most||FMath::Abs(Way[2][k]-O.Way[2][k])>Most)return false;
	return true;
}
void FDay::Dim(float Share){All*=Share;for(FVector3f& W:Way)W*=Share;}
void FDay::Move(const FDay& To,float Share)
{
	All+=(To.All-All)*Share;for(int32 k=0;k<3;k++)Way[k]+=(To.Way[k]-Way[k])*Share;Room=To.Room;
}
URoomLight* URoomLight::Of(const UObject* Asker){const UWorld* W=Asker?Asker->GetWorld():nullptr;return W?W->GetSubsystem<URoomLight>():nullptr;}
bool URoomLight::DoesSupportWorldType(const EWorldType::Type Type)const{return Type==EWorldType::Game||Type==EWorldType::PIE;}
TStatId URoomLight::GetStatId()const{RETURN_QUICK_DECLARE_CYCLE_STAT(URoomLight,STATGROUP_Tickables);}
void URoomLight::Deinitialize(){Lit.Empty();Tubes.Empty();Rooms.Empty();Points.Empty();Super::Deinitialize();}
bool URoomLight::Open(const FString& File)
{
	TArray<uint8> Raw;Rooms.Empty();Points.Empty();
	if(!FFileHelper::LoadFileToArray(Raw,*File))return false;
	int32 Head[2];if(Raw.Num()<int32(sizeof(Head)))return false;
	FMemory::Memcpy(Head,Raw.GetData(),sizeof(Head));
	if(Head[0]!=0x314C5744||Head[1]<1||Head[1]>400||Raw.Num()<8+Head[1]*60)return false;
	int64 At=8,Sum=0;TArray<FGrid> All;
	for(int32 i=0;i<Head[1];i++,At+=60){
		int32 N[3];float V[12];FMemory::Memcpy(N,Raw.GetData()+At,12);FMemory::Memcpy(V,Raw.GetData()+At+12,48);
		if(N[0]<1||N[1]<1||N[2]<1||N[0]>2000||N[1]>2000||N[2]>200)return false;
		FGrid& G=All.AddDefaulted_GetRef();G.N=FIntVector(N[0],N[1],N[2]);G.Low=FVector3f(V[0],V[1],V[2]);G.Ball=V[3];G.High=FVector3f(V[4],V[5],V[6]);G.Balls=V[7];G.Mean=V[8];G.Sky=V[9];
		G.First=int32(Sum);Sum+=int64(N[0])*N[1]*N[2];
		if(At+60+Sum*12>Raw.Num())return false;
	}
	if(At+Sum*12!=Raw.Num())return false;
	Points.SetNumUninitialized(int32(Sum*12));FMemory::Memcpy(Points.GetData(),Raw.GetData()+At,Sum*12);Rooms=MoveTemp(All);
	return true;
}
int32 URoomLight::RoomOf(const FVector& P,int32 Was)const
{
	const FVector3f Q(P);auto Out=[&](const FGrid& G){float S=0;for(int32 k=0;k<3;k++){const float E=FMath::Max3(G.Low[k]-Q[k],Q[k]-G.High[k],0.f);S+=E*E;}return S;};
	if(Rooms.IsValidIndex(Was)&&Out(Rooms[Was])<=0)return Was;                                      // no hopping to and fro where two rooms overlap
	int32 Best=INDEX_NONE;float Gap=0,Size=0;
	for(int32 i=0;i<Rooms.Num();i++){
		const FGrid& G=Rooms[i];const float E=Out(G),S=(G.High.X-G.Low.X)*(G.High.Y-G.Low.Y)*(G.High.Z-G.Low.Z);
		if(Best==INDEX_NONE||E<Gap||(E==Gap&&S<Size)){Best=i;Gap=E;Size=S;}
	}
	return Best;
}
FDay URoomLight::At(const FVector& P,int32 Was)const
{
	FDay O;O.Room=RoomOf(P,Was);if(O.Room==INDEX_NONE)return O;
	const FGrid& G=Rooms[O.Room];const int32 N[3]={G.N.X,G.N.Y,G.N.Z};int32 I[3];float F[3];
	for(int32 k=0;k<3;k++){
		const float Lo=G.Low[k]+25,Hi=G.High[k]-25,U=FMath::Clamp((float(P[k])-Lo)/FMath::Max(Hi-Lo,1.f),0.f,1.f)*(N[k]-1);
		I[k]=FMath::Clamp(FMath::FloorToInt(U),0,FMath::Max(N[k]-2,0));F[k]=N[k]>1?U-I[k]:0.f;
	}
	float V[12]={};
	for(int32 c=0;c<8;c++){
		const int32 X=c&1,Y=c>>1&1,Z=c>>2;const float W=(X?F[0]:1-F[0])*(Y?F[1]:1-F[1])*(Z?F[2]:1-F[2]);if(W<=0)continue;
		const uint8* B=Points.GetData()+int64(G.First+((I[2]+Z)*N[1]+I[1]+Y)*N[0]+I[0]+X)*12;for(int32 k=0;k<12;k++)V[k]+=W*B[k];
	}
	O.All=FVector3f(Unfold(V[0]/255),Unfold(V[1]/255),Unfold(V[2]/255));
	for(int32 k=0;k<3;k++)O.Way[k]=FVector3f((V[3+k*3]/255*4-2)*O.All.X,(V[4+k*3]/255*4-2)*O.All.Y,(V[5+k*3]/255*4-2)*O.All.Z);
	return O;
}
void URoomLight::Tell(UPrimitiveComponent* On,const FDay& D,bool Moved)const
{
	if(!On||!Rooms.IsValidIndex(D.Room))return;
	On->SetCustomPrimitiveDataVector4(0,FVector4(D.All.X,D.All.Y,D.All.Z,D.Way[0].X));
	On->SetCustomPrimitiveDataVector4(4,FVector4(D.Way[0].Y,D.Way[0].Z,D.Way[1].X,D.Way[1].Y));
	On->SetCustomPrimitiveDataVector4(8,FVector4(D.Way[1].Z,D.Way[2].X,D.Way[2].Y,D.Way[2].Z));
	if(!Moved)return;
	const FGrid& G=Rooms[D.Room];
	On->SetCustomPrimitiveDataVector4(12,FVector4(G.Low.X,G.Low.Y,G.Low.Z,G.Ball));
	On->SetCustomPrimitiveDataVector4(16,FVector4(G.High.X,G.High.Y,G.High.Z,G.Balls));
	On->SetCustomPrimitiveDataVector4(20,FVector4(G.Mean,G.Sky,0,1));
}
double URoomLight::Glare(const FVector& Eye,const FRotator& Turn,bool Torch,double* High,const AActor* Self)const
{
	// Fifteen glances over the whole picture: what each of them meets shows about a quarter of the light that falls on it.
	// Compared with the meter of the browser preview in 90 places: the exposure agrees within a quarter of a stop in two thirds of them.
	double Sum=0,Top=0;int32 Much=0;if(High)*High=0;FHitResult Hit;
	const int32 Here=At(Eye).Room;if(Here==INDEX_NONE)return .12;
	for(const float Up:{16.f,0.f,-16.f})for(const float Side:{-36.f,-18.f,0.f,18.f,36.f}){
		const FVector Way=Turn.RotateVector(FRotator(Up,Side,0).Vector());
		const double Far=GetWorld()->LineTraceSingleByChannel(Hit,Eye,Eye+Way*2600,ECC_Visibility,FCollisionQueryParams(NAME_None,false,Self))?Hit.Distance:2600;
		double L=.24*FDay::Lum(At(Eye+Way*FMath::Max(Far*.8,Far-25),Here).All);
		if(Torch)L+=2.1*FMath::Exp(-Far/420)*FMath::Exp(-(Up*Up+Side*Side)/420.);
		L=FMath::Max(L,.0008);Sum+=FMath::Loge(L);Top+=L*L*L*L;Much++;
	}
	if(High)*High=FMath::Pow(Top/Much,.25);
	return FMath::Exp(Sum/Much);
}
float URoomLight::Eyelid(double Bright,double High)
{
	// Not all the way: a cellar must stay dark and a yard in the snow must dazzle a little. But what is bright in the picture may not drown in white.
	return float(FMath::Min(FMath::Clamp(.115/FMath::Max(Bright,1e-4)*FMath::Pow(FMath::Max(Bright,1e-4)/.12,.30),.055,3.6),1/FMath::Max(High,1e-4)));
}
float URoomLight::Calm(double Falls,double Bright,bool Mine)
{
	// A thing in the usual light of a picture gets about four times what the picture shows: that stays as it is. In the open door of a dark hall it would be ten times
	// as much, and the own crew would stand there in white. One's own hands are always near and always in the way: they give in earlier. The preview does the same (held, glsl.js).
	const double Q=Falls/FMath::Max(Bright*(Mine?4.8:14.),1e-4);return float(1/FMath::Sqrt(1+Q*Q));
}
float URoomLight::Dying(double Time,int32 Seed)
{
	// Long quiet, then a fit of stutters: every tube has its own time for it.
	FRandomStream Dice(Seed*7919+int32(FMath::FloorToDouble(Time/7.)));const double T=FMath::Fmod(Time,7.),From=Dice.FRandRange(0.f,4.5f),Long=Dice.FRandRange(.5f,2.2f);
	if(Dice.FRand()<.35f||T<From||T>From+Long)return 1.f;
	FRandomStream Fine(Seed*104729+int32(FMath::FloorToDouble(Time*17.)));const float A=Fine.FRand();
	return A<.42f?.06f:A<.6f?.45f:1.f;
}
void URoomLight::Census()
{
	Lit.RemoveAll([](const FLit& L){return !L.Who.IsValid();});
	for(TActorIterator<AActor> I(GetWorld());I;++I){
		const USceneComponent* Root=I->GetRootComponent();if(!Root||Root->Mobility!=EComponentMobility::Movable||I->ActorHasTag(TEXT("Loose")))continue;   // a chair keeps the numbers of its room
		// Whatever stands still for good keeps the numbers the level gave it. The root says nothing about that: Unreal gives an empty actor made in the editor a movable one,
		// and the furniture of a whole room hangs on it.
		TArray<UMeshComponent*> Mesh;I->GetComponents(Mesh);Mesh.RemoveAll([](const UMeshComponent* M){return M->Mobility!=EComponentMobility::Movable;});if(!Mesh.Num())continue;
		FLit* L=Lit.FindByPredicate([&](const FLit& X){return X.Who.Get()==*I;});if(!L){L=&Lit.AddDefaulted_GetRef();L->Who=*I;}
		for(UMeshComponent* M:Mesh)if(M!=L->Blob.Get()&&!L->Parts.ContainsByPredicate([&](const TWeakObjectPtr<UPrimitiveComponent>& P){return P.Get()==M;})){L->Parts.Add(M);L->Fresh=true;}
		L->Parts.RemoveAll([](const TWeakObjectPtr<UPrimitiveComponent>& P){return !P.IsValid();});
	}
	if(Seen)return;
	Seen=true;
	for(TActorIterator<APostProcessVolume> I(GetWorld());I;++I)if(I->bUnbound){Lens=*I;break;}
	TArray<UStaticMeshComponent*> Glass;
	for(TActorIterator<AActor> I(GetWorld());I;++I){
		if(auto* F=I->FindComponentByClass<UExponentialHeightFogComponent>())Air=F;
		TArray<UActorComponent*> All;I->GetComponents(All);
		for(UActorComponent* C:All)if(C->ComponentHasTag(TEXT("Flicker"))){
			if(auto* L=Cast<ULightComponent>(C)){FTube& T=Tubes.AddDefaulted_GetRef();T.Lamp=L;T.Power=L->Intensity;T.Seed=Tubes.Num();}
			else if(auto* M=Cast<UStaticMeshComponent>(C))Glass.Add(M);
		}
	}
	for(UStaticMeshComponent* M:Glass){
		FTube* Mine=nullptr;double Best=300;for(FTube& T:Tubes){const double G=FVector::Dist(T.Lamp->GetComponentLocation(),M->GetComponentLocation());if(G<Best){Best=G;Mine=&T;}}
		if(Mine)for(int32 k=0;k<M->GetNumMaterials();k++)if(auto* D=M->CreateDynamicMaterialInstance(k))Mine->Glass.Add(D);
	}
	UE_LOG(LogTemp,Log,TEXT("LIGHT rooms=%d things=%d tubes=%d lens=%d air=%d"),Rooms.Num(),Lit.Num(),Tubes.Num(),Lens.IsValid()?1:0,Air.IsValid()?1:0);
}
void URoomLight::Ground(FLit& L,const FVector& Feet)
{
	UStaticMeshComponent* B=L.Blob.Get();AActor* Who=L.Who.Get();
	if(!B){
		static bool Lost=false;auto* Dark=Lost?nullptr:LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/World/Forge/M_Blob.M_Blob"));if(!Dark){Lost=true;return;}
		B=NewObject<UStaticMeshComponent>(Who);B->SetStaticMesh(DW::Shape(4));B->SetMaterial(0,Dark);B->SetCollisionEnabled(ECollisionEnabled::NoCollision);B->SetCastShadow(false);B->SetGenerateOverlapEvents(false);
		B->SetupAttachment(Who->GetRootComponent());B->SetAbsolute(true,true,true);B->RegisterComponent();L.Blob=B;
	}
	FHitResult Hit;const bool On=!Who->IsHidden()&&GetWorld()->LineTraceSingleByChannel(Hit,Feet+FVector(0,0,45),Feet-FVector(0,0,150),ECC_Visibility,FCollisionQueryParams(NAME_None,false,Who));
	const double Up=On?FMath::Max(0.,Feet.Z-Hit.ImpactPoint.Z):150;B->SetVisibility(On&&Up<130);if(!On)return;
	const double Size=(Who->IsA<AVielle>()?3.1:Who->IsA<ASentry>()?1.35:1.15)*(1+Up*.006);B->SetWorldLocationAndRotation(Hit.ImpactPoint+Hit.ImpactNormal*1.6,FRotationMatrix::MakeFromZ(Hit.ImpactNormal).Rotator());B->SetWorldScale3D(FVector(Size,Size,1));
}
void URoomLight::Follow(FLit& L,float D,const FVector& Eye)
{
	AActor* Who=L.Who.Get();if(!Who)return;
	auto* Man=Cast<ARunner>(Who);auto* Bell=Cast<ASentry>(Who);const bool Mine=Man&&Man->IsLocallyControlled()&&Man->IsPlayerControlled();
	const double Away=FVector::Dist(Eye,Who->GetActorLocation());
	// One's own hands every frame, who is near ten times a second, the rest now and then. Nobody sees the light creep up on somebody forty metres away.
	// The eye getting used to another brightness changes how everybody near looks, in every frame.
	const bool Turns=Away<1500&&FMath::Abs(Ahead-L.Seen)>.03f;L.Wait-=D;if(!L.Fresh&&!Mine&&!Turns&&L.Wait>0)return;
	const float Went=L.Wait<=0&&!Mine?FMath::Max(D,(Away<1500?.06f:Away<4000?.12f:.35f)):D;L.Wait=Mine?0.f:(Away<1500?.06f:Away<4000?.12f:.35f)*FMath::FRandRange(.8f,1.2f);
	const FVector P=Who->GetActorLocation()+FVector(0,0,Man||Bell?25:12);const FDay Now=At(P,L.Now.Room);if(Now.Room==INDEX_NONE)return;
	const FDay Old=L.Now;const bool First=Old.Room==INDEX_NONE,Moved=L.Fresh||Now.Room!=Old.Room;
	FDay Next=Old;if(First)Next=Now;else Next.Move(Now,1-FMath::Exp(-Went*9));
	L.Now=Next;L.Seen=Ahead;FDay Show=Next;if(Man||Bell||Who->IsA<AVielle>())Show.Dim(Calm(FDay::Lum(Next.All),FMath::Exp(Ahead),Mine));
	if(Moved||!Show.Like(L.Shown,.015f)){
		for(const TWeakObjectPtr<UPrimitiveComponent>& C:L.Parts)if(C.IsValid()){Tell(C.Get(),Show,Moved);Told++;}
		L.Shown=Show;L.Fresh=false;
	}
	if((Man||Bell)&&Away<2600)Ground(L,Man?Man->GetActorLocation()-FVector(0,0,Man->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()):Who->GetActorLocation()-FVector(0,0,92));
	else if(L.Blob.IsValid())L.Blob->SetVisibility(false);
}
void URoomLight::Eye(float D)
{
	auto* PC=GetWorld()->GetFirstPlayerController();if(!PC||!PC->PlayerCameraManager)return;
	const FVector From=PC->PlayerCameraManager->GetCameraLocation();const FRotator Turn=PC->PlayerCameraManager->GetCameraRotation();const auto* Man=Cast<ARunner>(PC->GetPawn());
	if((LidClock-=D)<=0||Lid<-50){LidClock=.1f;double High=0;const double Bright=Glare(From,Turn,Man&&Man->LampOn,&High,Man);Want=FMath::Loge(Eyelid(Bright,High));Middle=FMath::Loge(FMath::Max(Bright,1e-4));}
	Ahead=Ahead<-50?Middle:Ahead+(Middle-Ahead)*(1-FMath::Exp(-D*(Middle>Ahead?3.2f:1.5f)));
	Lid=Lid<-50?Want:Lid+(Want-Lid)*(1-FMath::Exp(-D*(Want<Lid?3.2f:1.5f)));                        // the pupil closes faster than it opens
	const float X=FMath::Exp(Lid);
	// Unreal's film gives back a middle grey as it is; the preview's makes it a shade lighter, and all pictures were judged there.
	if(Lens.IsValid())Lens->Settings.AutoExposureBias=FMath::Log2(X)+::Look::F(TEXT("Hospital.Exposure"),.16f);
	if(Air.IsValid()){
		// Out in the snow the haze must not swallow whoever stands in it.
		const FDay O=At(From);const FVector3f C=O.All*float(::Look::F(TEXT("Hospital.Mist"),.00012f)/(1+.8*FDay::Lum(O.All)));const FLinearColor Now(C.X,C.Y,C.Z);
		if(!Now.Equals(Air->VolumetricFogEmissive,FMath::Max(.02f*FMath::Max3(C.X,C.Y,C.Z),1e-7f)))Air->SetVolumetricFogEmissive(Now);
	}
}
void URoomLight::Flicker()
{
	for(FTube& T:Tubes){
		if(!T.Lamp.IsValid())continue;
		const float On=Dying(GetWorld()->GetTimeSeconds(),T.Seed);T.Lamp->SetIntensity(T.Power*On);
		for(auto& G:T.Glass)if(G.IsValid())G->SetScalarParameterValue(TEXT("Lit"),13.4f*On);
	}
}
void URoomLight::Tick(float D)
{
	Super::Tick(D);Told=0;if(!Site::Hospital||GetWorld()->GetNetMode()==NM_DedicatedServer)return;
	if(!Asked){
		Asked=true;Lid=-99;const FString File=FPaths::ProjectContentDir()/TEXT("Light/Cecilia.dwl");
		if(!Open(File))UE_LOG(LogTemp,Warning,TEXT("LIGHT cannot read %s"),*File);
	}
	if(!Ready())return;
	Look-=D;if(Look<=0){Look=.25f;Census();}
	auto* PC=GetWorld()->GetFirstPlayerController();const FVector From=PC&&PC->PlayerCameraManager?PC->PlayerCameraManager->GetCameraLocation():FVector::ZeroVector;
	Eye(D);for(FLit& L:Lit)Follow(L,D,From);
	Flicker();
}
