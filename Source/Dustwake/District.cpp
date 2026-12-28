#include "Yard.h"
#include "Site.h"
#include "Walk.h"
#include "Vielle.h"
#include "Lineup.h"
#include "Airwave.h"
#include "Foundry.h"
#include "GameFramework/PlayerStart.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/PostProcessVolume.h"
#include "GameFramework/WorldSettings.h"

ARelayMode::ARelayMode(){
    DefaultPawnClass=ARunner::StaticClass();
    PlayerControllerClass=ARelayPilot::StaticClass();
    HUDClass=ARelayHUD::StaticClass();
    GameStateClass=ARaidState::StaticClass();
    PrimaryActorTick.bCanEverTick=true;
}
void ARelayMode::InitGame(const FString& L,const FString& O,FString& Error){
    Super::InitGame(L,O,Error);
    // The scripted tests measure one courier alone. A host can also ask for a raid without the computer.
    Bots=!FParse::Param(FCommandLine::Get(),TEXT("DustwakeTest"))&&UGameplayStatics::GetIntOption(O,TEXT("Bots"),1)!=0;
    FirstGate=UGameplayStatics::GetIntOption(O,TEXT("Gate"),-1);
    Keen=FParse::Param(FCommandLine::Get(),TEXT("DustwakeTest"));
    Gather=float(UGameplayStatics::GetIntOption(O,TEXT("Muster"),FParse::Param(FCommandLine::Get(),TEXT("DustwakeTest"))?0:int32(Lineup::Takes)));
    EveryGun=UGameplayStatics::GetIntOption(O,TEXT("Guns"),FParse::Param(FCommandLine::Get(),TEXT("DustwakeTest"))?1:0)!=0;
    Huntress=UGameplayStatics::GetIntOption(O,TEXT("Vielle"),FParse::Param(FCommandLine::Get(),TEXT("DustwakeTest"))?0:-1);
    if(Site::Hospital){for(const auto& P:Site::Starts)GetWorld()->SpawnActor<APlayerStart>(P.At(112),P.Turn());return;}
    for(int i=0;i<8;i++)GetWorld()->SpawnActor<APlayerStart>(FVector(-10400,0,(float)i*2+112)+FVector(0,((i+1)/2)*(i%2?1:-1)*175,0),FRotator::ZeroRotator);
}
void ARelayMode::BeginPlay(){
    Super::BeginPlay();
    GetWorld()->SpawnActor<ADistrict>();
    Populate();
}
// Saint Cecilia: the generator says which furniture can hold something and who stands guard. Two pieces in three do, and the good ones always.
// Around the six gates every one does: some of them have a handful of places and others twenty, and nobody's raid begins with three minutes of nothing.
void ARelayMode::Furnish(){
    for(const auto& P:Site::Caches){
        bool Door=false;for(const auto& S:Site::Starts)Door|=FMath::Abs(S.Z-P.Z)<260&&FVector::Dist2D(S.At(),P.At())<3000;
        if(P.A<3&&FMath::FRand()<.34f&&!Door)continue;
        const FTransform At(P.Turn(),P.At(P.B?0:5));
        auto* Cache=GetWorld()->SpawnActorDeferred<ABoxCache>(ABoxCache::StaticClass(),At);
        Cache->Kind=uint8(P.B);Cache->Tier=P.A>=5?5:FMath::Min(4,P.A+(FMath::FRand()<.3f?1:0));Cache->FinishSpawning(At);
    }
    int IdMind=0;
    for(const auto& P:Site::Guards){
        // Nobody is received by a guard. Around the six gates it is quiet at first, and whoever is sent later comes from elsewhere.
        bool Near=false;for(const auto& S:Site::Starts)Near|=P.A<2&&FVector::Dist(S.At(),P.At())<2300;
        if(Near)continue;
        const FTransform At(P.Turn(),P.At(P.A==3?165:P.A==2?124:95+P.A*8));
        auto* B=GetWorld()->SpawnActorDeferred<ASentry>(ASentry::StaticClass(),At);
        B->Grade=P.A;B->Mind=P.A==3?8:IdMind++%8;B->FinishSpawning(At);
    }
    Perch();Rolling=0;DrumClock=0;
    // She lies between the small beds, with her face to the door.
    if(Huntress<0){Came=true;Nest(FVector(-3990,-3240,480),64);}
}
void ARelayMode::Populate(){
    if(Site::Hospital){Furnish();return;}
    const FVector Drops[]={{-9600,-175,1},{-7400,570,2},{-5230,-590,1},{-6800,-2400,3},{-7220,2790,1},
        {-3310,2200,2},{-3510,-4990,3},{-8900,7000,1},{-7680,-7000,2},{-2160,7100,1},
        {0,-1400,1},{2670,400,2},{4320,3460,3},{4410,-3290,2},{6380,-5100,1},
        {8420,-450,5},{9040,600,3},{4960,7860,1},{8740,7190,2},{1400,-9300,2},
        {-650,-7400,2},{3380,-5630,1},{9200,-3650,2},{-4210,9330,1},{-9510,4530,2}};
    for(FVector D:Drops){
        const int Tier=D.Z;D.Z=5;
        auto* Cache=GetWorld()->SpawnActorDeferred<ABoxCache>(ABoxCache::StaticClass(),FTransform(D));
        Cache->Tier=Tier==5?5:FMath::Clamp(Tier+FMath::RandRange(0,1),1,4);
        Cache->FinishSpawning(FTransform(D));
    }
    const FVector Guardians[]={{-8750,-76,0},{-5250,-240,0},{-7200,-4620,0},{-4490,4420,0},{-1910,1180,1},{420,-4820,0},
      {1700,2580,0},{4350,5820,1},{9200,-4340,2},{6590,-345,3},{9540,3440,1},{6610,-5670,1},{4390,-7590,0},
      {-2730,7310,0},{3750,9000,1},{-5570,-8680,0},{-9430,5700,0},{8200,7860,0},{2020,-9600,0}};
    int IdMind=0;
    for(FVector D:Guardians){
        const int Grade=D.Z;D.Z=Grade==3?162:98+Grade*13;
        auto* B=GetWorld()->SpawnActorDeferred<ASentry>(ASentry::StaticClass(),FTransform(D));
        B->Grade=Grade;B->Mind=Grade==3?8:IdMind++%8;B->FinishSpawning(FTransform(D));
    }
}
ADistrict::ADistrict(){
    PrimaryActorTick.bCanEverTick=true;PrimaryActorTick.bStartWithTickEnabled=false;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Grid")));
    bReplicates=true;bAlwaysRelevant=true;
}
void ADistrict::BeginPlay(){
    Super::BeginPlay();
    if(!Site::Hospital)BuildCity();   // Saint Cecilia is a finished map, only the effects are ours
    StreamDressing();
    if(auto* Ground=UWalkMap::Of(this))Ground->Begin();
}
void ADistrict::BuildCity(){
    using namespace DW;
    FRandomStream Rand(13947);
    auto R=[&](float a,float b){return Rand.FRandRange(a,b);};
    const FRotator Zero=FRotator::ZeroRotator;
    // Low sun over the far end of the lane, so shafts and long shadows fall back toward the insertion point.
    const FRotator SunAim(Look::F(TEXT("Sun.Pitch"),-17.5f),Look::F(TEXT("Sun.Yaw"),-153.f),0);
    auto Add=[&](int Kind,FVector At,FVector Span,int Color,bool Solid=false,int Finish=0,FRotator Rotation=FRotator::ZeroRotator,int Tiles=1){
        const bool Sheet=Kind==0&&Finish==0&&Span.Z>210&&FMath::Max(Span.X,Span.Y)>250;
        const FString Key=FString::Printf(TEXT("%d.%d.%d.%d.%d"),Kind,Color,Solid,Finish,int(Sheet));
        auto*& Batch=Batches.FindOrAdd(Key);
        if(!Batch){
            const FName Part(*FString::Printf(TEXT("DistrictPart_%03d"),Batches.Num()));
            Batch=NewObject<UInstancedStaticMeshComponent>(this,Part);
            Batch->SetNetAddressable();
            Batch->SetupAttachment(RootComponent);Batch->SetStaticMesh(Shape(Kind));
            UMaterialInterface* Mat=nullptr;
            // 1 light, 2 plaster, 3 ground, 4 sky, 5 poured concrete, 6 precast panels, 7 hall floor, 8 distant blocks.
            const float Form=Kind==1?1.f:Kind==0?0.f:2.f;
            switch(Finish){
                case 1:Mat=Surface(Batch,Color,1);break;
                case 2:Mat=Foundry::Built(Batch,TEXT("B_Plaster"),Color,1.12f,Form);break;
                case 3:Mat=Foundry::Built(Batch,TEXT("M_Earth"));break;
                case 4:
                    Mat=Foundry::Built(Batch,TEXT("M_Heaven"));
                    if(auto* Sky=Cast<UMaterialInstanceDynamic>(Mat))Sky->SetVectorParameterValue(TEXT("Sun"),FLinearColor(-SunAim.Vector()));
                    break;
                case 5:Mat=Foundry::Built(Batch,TEXT("B_Form"),Color,1.5f,Form);break;
                case 6:Mat=Foundry::Built(Batch,TEXT("B_Panel"),Color,1.5f,Form);break;
                case 7:Mat=Foundry::Built(Batch,TEXT("B_Floor"),Color,1.2f,Form);break;
                case 8:Mat=Foundry::Built(Batch,TEXT("R_Tower"),Color,1.5f,Form);break;
                default:Mat=Foundry::Built(Batch,Sheet?TEXT("B_Sheet"):TEXT("B_Paint"),Color,1.25f,Form);
            }
            Batch->SetMaterial(0,Mat);
            Batch->SetCastShadow(Finish!=1&&Finish!=4);
            Batch->SetCollisionProfileName(Solid?TEXT("BlockAll"):TEXT("NoCollision"));
            Batch->SetGenerateOverlapEvents(false);Batch->RegisterComponent();
        }
        Batch->AddInstance(FTransform(Rotation,At,Span*.01));
    };
    auto Box=[&](double X,double Y,double Z,double A,double B,double H,int Color,bool Solid=false,int Finish=0,int Tiles=1){
        Add(0,{X,Y,Z},{A,B,H},Color,Solid,Finish,Zero,Tiles);
    };
    auto Rod=[&](FVector A,FVector B,float Radius,int Color,int Finish=0){
        Add(1,(A+B)*.5,FVector(Radius*2,Radius*2,(A-B).Length()),Color,false,Finish,FRotationMatrix::MakeFromZ(A-B).Rotator());
    };
    auto Cable=[&](FVector A,FVector B,float Dip){
        FVector P=A;
        for(int i=1;i<=14;i++){
            const float T=i/14.f;FVector Q=A+(B-A)*T;Q.Z-=4*Dip*T*(1-T);
            Rod(P,Q,3.2,Tar);P=Q;
        }
    };
    auto Sign=[&](FVector P,const TCHAR* What,int Size,int Color,int Angle=180){
        auto* S=NewObject<UTextRenderComponent>(this);
        S->SetupAttachment(RootComponent);S->SetRelativeLocationAndRotation(P,FRotator(0,Angle,0));
        S->SetHorizontalAlignment(EHTA_Center);S->SetVerticalAlignment(EVRTA_TextCenter);
        S->SetWorldSize(Size);S->SetText(FText::FromString(What));S->SetTextRenderColor(C(Color).ToFColor(true));
        S->SetCastShadow(false);S->RegisterComponent();
    };
    Box(0,0,-47,65000,65000,94,0x776D60,true,3);
    // Perimeter. The two solid slabs per axis are the gameplay boundary. Everything added to them is dressing.
    for(int s:{-1,1})for(int Axis:{0,1}){
        auto Along=[&](double U,double Out,double Z,double Len,double Deep,double H,int Tone,bool Solid,int Finish){
            const double V=s*Out;
            if(Axis)Box(V,U,Z,Deep,Len,H,Tone,Solid,Finish);else Box(U,V,Z,Len,Deep,H,Tone,Solid,Finish);
        };
        auto At=[&](double U,double Out,double Z){return Axis?FVector(s*Out,U,Z):FVector(U,s*Out,Z);};
        Along(0,11500,318,23300,152,636,0xAAA198,true,6);
        Along(0,11404,37,23300,58,74,0x9C958C,false,5);
        Along(0,11500,650,23300,206,30,0xA39C93,false,5);
        for(int k=-11000;k<=11000;k+=1000){
            Along(k,11404,316,112,70,632,0xA59E95,false,5);
            Along(k,11392,664,128,104,58,0x9C958C,false,5);
        }
        for(int k=-11250;k<=11250;k+=500)Rod(At(k,11470,660),At(k,11392,772),3.4,Steel);
        for(int j=0;j<4;j++)Rod(At(-11300,11461-j*21,676+j*31),At(11300,11461-j*21,676+j*31),1.1,Steel);
    }
    // Drains run across the lane. Flush art sits above asphalt without creating a capsule step.
    for(double X:Yard::Grates){
        const double W=Yard::HalfWidth*2.;
        Box(X,0,2.3,280,W,1.6,Tar);
        for(int i=-8;i<=8;i++)Box(X+14*i,0,3.52,8,W,1.1,Steel);
        for(int i=-3;i<=3;i++)Box(X,178*i,4.11,269,8,1.55,Steel);
        for(int s:{-1,1}){
            Box(X+s*134,0,3.4,12,W,2.4,0xD9963E);
            for(int i=-3;i<=3;i++)Box(X+s*134,178*i,5,7,16,1.61,Tar);
        }
        const double H=X<0?725:904;
        Box(X,0,H,42,568,82,0x1E474A);
        Sign({X-23,0,H},X<0?TEXT("MIND INTAKE    03"):TEXT("CORTEX MILL    09"),53,Cream);
        for(double U:{-267.,267.}){
            Box(X-23,U,H,8,16,54,Sun,false,1);
            Rod({X,U,H+41},{X,U,H+82},4,Steel);
        }
    }
    for(int i=0;i<3;i++)Cable({5310.+i*44,-1650.,972.},{5340.+i*51,1650.,983.},187+i*61);
    // Staggered drops from the old traction feed, carried on the transformer poles.
    for(int j=-1;j<=1;j++){
        Cable({-9640.+j*14,-585.,663.+j*3},{-8115.+j*14,863.,667.+j*4},91+j*19);
        Cable({-8115.+j*14,863.,667.+j*4},{-5800.+j*14,-955.,666.+j*4},126+j*15);
    }
    // Haze, a setting sun, and a skyline behind the perimeter.
    Add(2,{0,0,0},{92000,92000,92000},0xFFFFFF,false,4,FRotator(0,155,0));
    auto* Atmos=NewObject<USkyAtmosphereComponent>(this);
    Atmos->SetMobility(EComponentMobility::Movable);
    Atmos->SetupAttachment(RootComponent);
    Atmos->SetRayleighScatteringScale(.035f);
    Atmos->SetMieScatteringScale(.0085f);
    Atmos->SetSkyLuminanceFactor(FLinearColor(.87f,1.f,1.08f));
    Atmos->RegisterComponent();
    auto* Key=NewObject<UDirectionalLightComponent>(this);
    Key->SetMobility(EComponentMobility::Movable);Key->SetupAttachment(RootComponent);
    Key->SetAtmosphereSunLight(true);Key->SetLightSourceAngle(Look::F(TEXT("Sun.Size"),1.1f));
    Key->SetRelativeRotation(SunAim);Key->SetIntensity(Look::F(TEXT("Sun.Power"),24.f));Key->SetVolumetricScatteringIntensity(Look::F(TEXT("Sun.Shafts"),1.6f));
    Key->SetLightColor(Look::V(TEXT("Sun.Colour"),FLinearColor(1.f,.70f,.42f)));Key->ContactShadowLength=.025f;Key->DynamicShadowDistanceMovableLight=9400;Key->DynamicShadowCascades=4;Key->RegisterComponent();
    auto* Fill=NewObject<UDirectionalLightComponent>(this);
    Fill->SetupAttachment(RootComponent);Fill->SetRelativeRotation(FRotator(-44,11,0));Fill->SetIntensity(Look::F(TEXT("Fill.Power"),1.2f));Fill->SetVolumetricScatteringIntensity(0);
    Fill->SetLightColor(C(0xC0DAF1));Fill->SetCastShadows(false);Fill->RegisterComponent();
    auto* Fog=NewObject<UExponentialHeightFogComponent>(this);
    Fog->SetupAttachment(RootComponent);Fog->SetFogDensity(Look::F(TEXT("Fog.Density"),.030f));Fog->SetFogHeightFalloff(Look::F(TEXT("Fog.Falloff"),.17f));
    Fog->SetStartDistance(Look::F(TEXT("Fog.Start"),500.f));Fog->SetFogMaxOpacity(Look::F(TEXT("Fog.Limit"),.93f));
    Fog->SetFogInscatteringColor(Look::V(TEXT("Fog.Colour"),FLinearColor(.30f,.315f,.32f)));
    Fog->SetDirectionalInscatteringColor(Look::V(TEXT("Fog.Sun"),FLinearColor(1.05f,.60f,.28f)));
    Fog->SetDirectionalInscatteringExponent(Look::F(TEXT("Fog.SunFocus"),5.f));Fog->SetDirectionalInscatteringStartDistance(900);
    Fog->SetVolumetricFog(Look::F(TEXT("Fog.Volume"),1.f)>.5f);Fog->SetVolumetricFogDistance(Look::F(TEXT("Fog.Reach"),7800.f));
    Fog->SetVolumetricFogScatteringDistribution(Look::F(TEXT("Fog.Forward"),.52f));Fog->SetVolumetricFogExtinctionScale(Look::F(TEXT("Fog.Thick"),1.f));
    Fog->SetVolumetricFogAlbedo(FColor(250,236,214));
    Fog->RegisterComponent();
    auto* Sky=NewObject<USkyLightComponent>(this);
    Sky->SetupAttachment(RootComponent);Sky->SetMobility(EComponentMobility::Movable);Sky->SetIntensity(Look::F(TEXT("Sky.Power"),2.1f));Sky->SkyDistanceThreshold=24700;
    Sky->SetLightColor(Look::V(TEXT("Sky.Colour"),FLinearColor(.80f,.90f,1.f)));Sky->SetCastShadows(false);Sky->RegisterComponent();Sky->RecaptureSky();
    auto* Post=GetWorld()->SpawnActor<APostProcessVolume>();Post->bUnbound=true;
    auto& FX=Post->Settings;
    FX.bOverride_AutoExposureMethod=FX.bOverride_AutoExposureBias=FX.bOverride_AutoExposureApplyPhysicalCameraExposure=true;
    FX.AutoExposureMethod=AEM_Manual;FX.AutoExposureBias=Look::F(TEXT("Post.Exposure"),.11f);FX.AutoExposureApplyPhysicalCameraExposure=false;
    FX.bOverride_BloomIntensity=FX.bOverride_VignetteIntensity=true;FX.BloomIntensity=Look::F(TEXT("Post.Bloom"),.36f);FX.VignetteIntensity=Look::F(TEXT("Post.Vignette"),.30f);
    FX.bOverride_AmbientOcclusionIntensity=FX.bOverride_AmbientOcclusionRadius=true;
    FX.AmbientOcclusionIntensity=Look::F(TEXT("Post.Occlusion"),.9f);FX.AmbientOcclusionRadius=Look::F(TEXT("Post.OcclusionReach"),110.f);
    FX.bOverride_ColorSaturation=true;FX.ColorSaturation=FVector4(.97,1,1,.76);
    FX.bOverride_ColorContrast=true;FX.ColorContrast=FVector4(1,1,1,1.035);
    FX.bOverride_ColorGainShadows=true;FX.ColorGainShadows=FVector4(.965,1.,1.03,1.);
    FX.bOverride_ColorGainHighlights=true;FX.ColorGainHighlights=FVector4(1.,.987,.95,1.);
    FX.bOverride_ColorGain=true;FX.ColorGain=FVector4(1.015,1.011,1.004,1);
    FX.bOverride_ColorOffsetShadows=true;FX.ColorOffsetShadows=FVector4(.002,.007,.009,.001);
    FX.bOverride_ColorContrast=true;FX.ColorContrast=FVector4(1.,1.,1.,Look::F(TEXT("Post.Contrast"),1.05f));
    FX.bOverride_ScreenSpaceReflectionIntensity=true;FX.ScreenSpaceReflectionIntensity=64.f;
    // Skyline. Authored ruins, hand placed where the lane looks and scattered elsewhere. Every lot still takes its
    // four draws, so everything later in the stream stays where it was.
    TArray<FVector> Lots={{6000,15300,2300},{-14300,-13500,2500}};
    auto Raise=[&](const TCHAR* Id,double Bearing,double Range,double Yaw,double Size,double Room){
        const double A=FMath::DegreesToRadians(Bearing);
        const FVector P(FMath::Cos(A)*Range,FMath::Sin(A)*Range,-30);
        Lots.Add({P.X,P.Y,Room});
        if(GetNetMode()==NM_DedicatedServer)return;
        auto* Model=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/World/Kit/SM_%s.SM_%s"),Id,Id));
        if(!Model){UE_LOG(LogTemp,Warning,TEXT("WORLD missing SM_%s"),Id);return;}
        auto* Block=NewObject<UStaticMeshComponent>(this);
        Block->SetupAttachment(RootComponent);Block->SetStaticMesh(Model);
        Block->SetRelativeTransform(FTransform(FRotator(0,Yaw,0),P,FVector(Size)));
        Block->SetCollisionEnabled(ECollisionEnabled::NoCollision);Block->SetGenerateOverlapEvents(false);
        Block->SetCanEverAffectNavigation(false);Block->SetCastShadow(false);Block->RegisterComponent();
    };
    Raise(TEXT("Works"),-14,20500,-104,1,3300);
    Raise(TEXT("Stack"),-6.5,23500,0,1,500);Raise(TEXT("StackBroken"),-22.5,22500,40,1,600);
    Raise(TEXT("Cooling"),11,24500,0,1,2700);Raise(TEXT("Cooling"),18,28800,130,.96,2700);Raise(TEXT("Cooling"),42,25500,250,1,2700);
    Raise(TEXT("Gasholder"),-35,18800,0,1,2300);
    Raise(TEXT("Crane"),4,18600,160,1,500);Raise(TEXT("Crane"),-48,19800,60,1,500);
    for(int i=0;i<4;i++)Raise(TEXT("Pylon"),100+13*i,18300+700*i,10+13*i,1,450);
    for(int i=0;i<148;i++){
        double A=R(0,6.283),Range=R(16800,28700),X=FMath::Cos(A)*Range,Y=FMath::Sin(A)*Range;
        double W=R(980,2280),Z=R(1600,8000);
        const double Bearing=FMath::RadiansToDegrees(A);
        // Only low blocks may stand in front of the sun.
        const bool Low=Z<3400||FMath::Abs(FMath::FindDeltaAngleDegrees(Bearing,27.))<11.;
        const int Type=Low?0:1+(i*7+int(W))%4;
        static const TCHAR* Names[]={TEXT("EstateLong"),TEXT("EstateSlab"),TEXT("EstatePoint"),TEXT("TowerOffice"),TEXT("TowerFin")};
        static const double Rooms[]={2250.,1400.,900.,1250.,950.};
        const double Room=Rooms[Type];
        if(FMath::Max(FMath::Abs(X),FMath::Abs(Y))<12100+Room)continue;
        if(Lots.ContainsByPredicate([&](const FVector& B){return FVector2D::Distance(FVector2D(X,Y),FVector2D(B.X,B.Y))<B.Z+Room+300;}))continue;
        Raise(Names[Type],Bearing,Range,90*((i*5)%4)+(i*37)%25-12,.92+(W-980)/1300*.26,Room);
    }
    UE_LOG(LogTemp,Display,TEXT("WORLD skyline blocks=%d"),Lots.Num()-2);
    // The receiver horn, spokes and narrowing rings form a distinct district silhouette.
    auto Dish=[&](FVector At,double Size,float Angle){
        const FRotator Rot(34,Angle,0);
        auto Bowl=[&](double a,double q){
            return At+Rot.RotateVector(FVector(Size*.31*q*q,Size*q*FMath::Sin(a),Size*q*FMath::Cos(a)));
        };
        Rod(At,FVector(At.X,At.Y,0),Size*.131,Steel);
        for(int i=0;i<40;i++){
            double a=i*PI/20,b=(i+1)*PI/20;
            for(int k=1;k<=8;k++){
                const double t=k/8.;
                FVector Start=Bowl(a,t),End=Bowl(b,t);
                Rod(Start,End,Size*(k==8?.027:.046),k==8&&i%5==0?Rust:0x726A62);
                if(i%2==0)Rod(Start,Bowl(a,t-.125),Size*.008,Tar);
            }
            if(i%10==0)Rod(Bowl(a,1),At+Rot.Vector()*Size,Size*.011,Tar);
        }
        Rod(At+Rot.Vector()*Size*.88,At+Rot.Vector()*Size*1.06,Size*.091,Rust);
    };
    Dish({9000,-1390,5030},3580,-152);Dish({6000,15300,3200},3100,-90);Dish({-14300,-13500,3600},3300,25);

    Cable({9000,-1390,4230},{-1900,-2770,1550},545);
    Cable({9000,-1390,4020},{-1900,-2770,1490},620);
    // Walk-through relay halls. Both end walls have a central door and the aisle stays clear.
    auto Hall=[&](double X,double Y,double L,double W,double H,int Color,const TCHAR* Title){
        // Porcelain service tiles and a recessed service run along each hall aisle.
        Box(X,Y,1.37,L,W-44,1.27,0x8E8F8B,false,7);
        for(int j=0;j<3;j++){
            const double XX=X+(j-1)*L*.3;
            Rod({XX,Y-155,H-85},{XX,Y-155,H-190},2,Tar);
            Rod({XX,Y+155,H-85},{XX,Y+155,H-190},2,Tar);
            Box(XX,Y,H-190,38,336,18,Tar);
            Box(XX,Y,H-201,23,312,7,0xFFD7A8,false,1);
        }
        for(int i=-4;i<=4;i++)Box(X+L*i*.10,Y,2.18,2.2,W-78,.4,Steel);
        for(int s:{-1,1}){
            for(int j=1;j<5;j++)Box(X,Y+s*W*j*.1,2.21,L,2.2,.46,Steel);
            Box(X,Y+s*216,2.45,L,8,.8,0xDFB873);
            Box(X,Y+s*232,2.51,L,4,.8,Steel);
            Cable({X-L*.31,Y+s*W*.29,H-99},{X+L*.31,Y+s*W*.29,H-99},H*.21);
            Rod({X-L*.48,Y+s*W*.295,H-75},{X+L*.48,Y+s*W*.295,H-75},18,Color);
            Box(X,Y+s*W/2,H/2,L,48,H,0xCBBAA3,true,2,3);
            Box(X,Y+s*W/2,124,L,55,248,Color);
            Box(X,Y+s*W/2,H-166,L,54,79,Color);
            double Door=FMath::Min(520.0,W*.34),Piece=(W-Door)/2;
            for(int end:{-1,1}){
                Box(X+end*L/2,Y+s*(Door+Piece)*.5,H/2,54,Piece,H,0xB5AB9D,true,2,2);
                Box(X+end*L/2,Y+s*(Door+Piece)*.5,114,62,Piece,228,Color);
                Box(X+end*L/2,Y+s*Door/2,167,79,39,334,Steel);
                Box(X+end*L/2+end*41,Y+s*Door/2,201,5,10,224,Sun,false,1);
            }
            Box(X+s*L/2,Y,(H+344)*.5,49,W,H-344,0xAE9E87,true,2,2);
            Box(X+s*L/2,Y,448,94,648,119,Color);
            Sign({X+s*(L/2-54),Y,448},Title,65,Cream,s==-1?0:180);
            for(int h:{-1,1}){
                Box(X+s*(L/2-34),Y+h*501,226,14,277,161,Steel);
                Sign({X+s*(L/2-43),Y+h*501,226},h>0?TEXT("09"):TEXT("B"),109,Sun,s==-1?0:180);
                Rod({X+s*(L/2-56),Y+h*313,0},{X+s*(L/2-56),Y+h*313,H*.73},13,Tar);
            }
            Sign({X+s*(L/2+53),Y,451},Title,75,Cream,s==-1?180:0);
            Box(X+s*(L*.5),Y,337,120,320,13,Sun,false,1);
            for(int i=0;i<6;i++){
                double Q=X+L*(i-2.5)/6;
                Box(Q,Y+s*W/2,H*.5,40,88,H,Steel);
                Box(Q,Y+s*W/2,H*.68,L*.134,67,109,Tar);
                Box(Q,Y+s*W/2,H*.68,9,71,111,Steel);
            }
            for(int i=0;i<4;i++){
                double Q=X+L*(i-1.5)/4;
                Box(Q,Y+s*W*.338,74,161,198,148,Steel,true);
                Box(Q,Y+s*W*.338,128,166,204,27,Color);
                for(int h:{-1,1})Box(Q+h*69,Y+s*W*.338,76,12,207,152,Tar);
                Box(Q,Y+s*W*.338,34,166,204,7,Tar);
                Box(Q,Y+s*(W*.338-104),76,83,5,28,0xE7CB89);
                for(int k=-2;k<=2;++k)Box(Q+13*k,Y+s*(W*.338-108),76,k==0?8:4,4,23,Tar);
            }
        }
        Box(X,Y,H+15,L+150,W+150,62,Steel,true);
        for(int i=0;i<3;i++){
            Box(X+L*(i-1)/3,Y,H-8,56,W,61,Tar);
            Box(X+L*(i-1)/3,Y,H-43,27,339,11,0xFCD7A2,false,1);
        }
        auto* Lamp=NewObject<UPointLightComponent>(this);
        Lamp->SetupAttachment(RootComponent);Lamp->SetRelativeLocation({X,Y,H-132});Lamp->SetMobility(EComponentMobility::Movable);
        Lamp->SetIntensity(28000);Lamp->SetAttenuationRadius(1890);Lamp->SetCastShadows(false);Lamp->SetLightColor(C(0xFFC082));Lamp->RegisterComponent();
        Rod({X-L*.29,Y+W*.4,H},{X-L*.29,Y+W*.4,H+650},12,Tar);
        Box(X-L*.29,Y+W*.4,H+640,19,19,27,Rust,false,1);
    };
    for(const auto& Shop:Yard::Workshops)Hall(Shop.X,Shop.Y,Shop.Length,Shop.Width,Shop.Height,Shop.Colour,Shop.Label);
    for(int k:{-1,1}){
        const int X0=k*1900;
        Box(X0,0,1330,544,29500,104,0xAFA79C,true,5);
        Box(X0-286,0,1320,30,29500,51,Rust);
        for(int j:{-10500,-8100,-5730,-2770,-1080,1100,3640,5660,8750,10600}){
            Box(X0,j,650,237,212,1300,0xB4ACA1,true,5);
            Box(X0,j,332,241,222,125,Rust);
            Box(X0,j,1200,515,292,160,Steel);
            Box(X0-125,j,678,16,196,374,0x214C54);
            Sign({X0-136.,j*1.,693},k==1?TEXT("12"):TEXT("07"),117,Cream);
        }
        for(int j=-11600;j<11800;j+=460){
            Box(X0-252,j,1440,10,10,122,Tar);
            Box(X0-252,j,1500,12,462,11,Tar);
        }
        for(int i=0;i<4;i++){
            int Y0=k*(3370+i*1470);
            Box(X0,Y0,1570,409,1421,360,0xAE9482);Box(X0,Y0,1513,413,1430,98,Rust);
            for(int j=-3;j<=3;j++)Box(X0,Y0+j*185,1642,422,135,105,Tar);
        }
    }
    for(int i=0;i<4;i++)Cable({-7700.,-1370.,858.+i*31.},{-7500.,1410.,1010.+i*31.},180+43*i);
    for(int j=-1;j<=1;j+=2){
        for(int i=0;i<3;i++)Cable({-6800.,j*1770.,886.+i*25},{-1900.,j*1080.,1300.+i*25},228+88*i);
        for(int i=0;i<3;i++)Cable({1900.,j*1100.,1340.+i*26},{4300.,j*2600.,900.+i*21},169+i*61);
    }
    for(auto V:TArray<FVector>{{-3200,-1900,0},{-3600,-3100,0},{-2400,4950,0},{4450,-9700,0},{5940,-9700,0},{7400,5010,0},{6300,5080,0},{-8200,6300,0},{-8400,7680,0},{-370,4150,0},{-410,5400,0}}){
        double X=V.X,Y=V.Y;int Height=Rand.RandRange(760,1430);
        Add(1,{X,Y,Height*.5},{914,914,Height*1.},0x846050,true);
        Add(2,{X,Y,Height*1.},{915,915,291},Steel);
        for(int j=1;j<7;j++)Add(1,{X,Y,Height*j/7.},{936,936,j==5?124.:18.},j==5?0xCF8E40:Steel);
        Rod({X,Y,0},{X,Y,Height+330.},62,Tar);
    }
    for(auto V:TArray<FVector>{{-8390,-629,1},{-6050,720,0},{-4950,3600,1},{-4760,-5610,1},{-3080,510,1},{-2700,2240,0},{-120,-2100,0},{-500,900,1},{3800,1420,1},{3740,-6480,0},{-6320,7790,1},{1230,8750,0},{5770,-1260,1},{9110,-4870,1},{9820,6700,0},{-8450,4900,1},{-4950,-8910,1}}){
        const double X=V.X,Y=V.Y,W=V.Z?890:312,L=V.Z?312:890;
        const int Color=Rand.FRand()>.5?0x376363:0x994426;
        Box(X,Y,155,W,L,310,Color,true);
        for(int j=-10;j<=10;j++)Box(X+(V.Z?j*41:0),Y+(V.Z?0:j*41),159,V.Z?9:W+12,V.Z?L+12:9,284,Steel);
        for(int s:{-1,1}){
            Box(X,Y,155+s*146,W+21,L+21,19,Tar);
            Box(X+s*(W*.5+9),Y,155,21,21,308,Tar);
        }
    }
    // The last three emergency transmitters on the cold-storage line.
    for(int i=0;i<3;++i){
        const FVector Base=Airwave::Towers[i]+FVector(26,-97,0);
        const double X=Base.X,Y=Base.Y,Z=Base.Z;
        Box(X,Y,Z+32,66,99,64,0x233938);
        Box(X-2,Y,Z+34,69,92,43,0xCB8836);
        Sign({X-38,Y,Z+33},i==0?TEXT("07 / A"):i==1?TEXT("07 / B"):TEXT("07 / C"),18,0x151E22);
        Rod(Base,Base+FVector(0,0,259),4,Steel);
        for(int L:{-1,1}){
            const FVector Foot=Base+FVector(0,L*56.,0);
            Rod(Foot,Base+FVector(0,0,109),2,Tar);
            Cable(Foot,Base+FVector(0,0,205),14);
        }
        for(int j=0;j<24;++j){
            auto Ring=[&](double T){return Base+FVector(-6,47*FMath::Cos(T),154+47*FMath::Sin(T));};
            Rod(Ring(PI*j/12.),Ring(PI*(j+1)/12.),3,j%6==0?Tar:0x70EBD1);
        }
        for(int j=0;j<4;j++)Box(X,Y,Z+224+j*10,9,72-13*j,4,j%2?0xC6D0C0:Tar);
        Box(X,Y,Z+260,11,11,19,0x91FFDB);
    }
    // A low maintenance pallet at the yard entrance doubles as a jump route.
    Box(-10040,220,54,210,172,108,0x384C50,true);
    for(int s:{-1,1}){
        Box(-10040,220,54+s*47,214,176,11,0x1D2528);
        Box(-10040+s*74,220,54,12,178,110,0xBB733A);
        Box(-10040,220+s*84,52,115,9,51,0x293331);
        for(int i=-3;i<=3;i++)Box(-10040+i*14,220+s*89,52,7,4,41,0x131E20);
        Box(-10040+s*105,220,51,4,112,48,0xC1B292);
    }
    Sign({-10149,220,51},TEXT("RLY 07"),26,0x122629);
    for(int i=0;i<520;i++){
        double X=R(-11200,11200),Y=R(-11200,11200);
        if(FMath::Abs(Y)<720)continue;
        double R0=R(3,12);
        Add(0,{X,Y,0},{R0,R0*.78,R0*.59},i%3?0x605853:0x9F876A,false,0,FRotator(R(2,50),R(-180,180),24));

    }
    for(int id:{1,2}){
        auto V=Exit(id);
        Cable(V+FVector(-626,id==1?840:-840,954),V+FVector(279,0,842),88);
        for(double S:{-1.,1.})for(int j=0;j<5;++j)
            Box(V.X-465-102*j,V.Y+S*195,1.7,64,12,1.8,0xDFB873);
        Add(1,V+FVector(0,0,4),{1060,1060,16},Mint,false,1);
        Add(1,V+FVector(0,0,12),{1020,1020,10},Steel);
        for(int s:{-1,1}){
            Box(V.X+280,V.Y+s*400,384,49,54,768,Tar);
            Box(V.X+250,V.Y+s*400,388,19,24,758,Mint,false,1);
        }
        Box(V.X+280,V.Y,740,68,937,158,0x154845);
        Sign(V+FVector(238,0,762),id==1?TEXT("EAST  /  LIFT"):TEXT("WEST  /  LIFT"),109,Mint);
        Rod(V+FVector(280,0,815),V+FVector(280,0,4800),11,Mint,1);
    }
    UE_LOG(LogTemp,Display,TEXT("DUSTWAKE district ready, %d instance batches"),Batches.Num());
}
