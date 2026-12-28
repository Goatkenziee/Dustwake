#include "Yard.h"
#include "Site.h"
#include "DistrictWind.h"
#include "Station.inl"
#include "Foundry.h"
#include "ChoirMix.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/BoxComponent.h"

namespace { const FVector Roadblocks[]={{-9020,380,0},{-5400,-491,0},{-3680,-370,0},{-850,513,0},{3010,-572,0},{6510,310,0},{-5960,5410,0},{-3040,-7210,0},{4660,6370,0},{6590,-7460,0},{9360,2200,0}}; }
void ADistrict::StreamDressing(){
    // Network collision uses fixed names and exists before visual streaming completes.
    auto Footprint=[&](int Id,FVector P,FVector Ext,float Yaw){
        auto* Vol=NewObject<UBoxComponent>(this,FName(*FString::Printf(TEXT("TransitCover%d"),Id)));
        Vol->SetupAttachment(RootComponent);Vol->SetNetAddressable();Vol->SetBoxExtent(Ext);
        Vol->SetRelativeLocationAndRotation(P,FRotator(0,Yaw,0));Vol->SetCollisionProfileName(TEXT("BlockAll"));
        Vol->SetGenerateOverlapEvents(false);Vol->RegisterComponent();
    };
    if(Site::Hospital){
        // The ambulance bay and the loading dock have no wall to the outside. Nobody walks out there, but eyes and rounds pass.
        for(int k=0;k<2;k++){
            auto* Stop=NewObject<UBoxComponent>(this,FName(k?TEXT("DockEnd"):TEXT("BayEnd")));Stop->SetupAttachment(RootComponent);Stop->SetNetAddressable();
            Stop->SetBoxExtent(k?FVector(2520,12,420):FVector(12,1020,420));Stop->SetRelativeLocation(k?FVector(6500,-4716,400):FVector(-10516,0,400));
            Stop->SetCollisionProfileName(TEXT("BlockAll"));Stop->SetCollisionObjectType(ECC_WorldDynamic);Stop->SetCollisionResponseToAllChannels(ECR_Ignore);Stop->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
            Stop->SetGenerateOverlapEvents(false);Stop->RegisterComponent();
        }
    }
    if(!Site::Hospital){
    // Broken evacuation lane along the approach to the Choir. Keep the firing lane clear.
    Footprint(6,{4940,751,66},{181,81,66},-33);
    Footprint(7,{4570,-966,62},{186,84,62},29);
    int Next=10;
    for(FVector P:Roadblocks)Footprint(Next++,P+FVector(0,0,56),{46,281,56},0);
    Footprint(1,{-9330,647,62},{191,83,62},14);
    Footprint(2,{-9200,-940,69},{167,88,69},-36);
    Footprint(3,{-6940,-747,60},{188,76,60},11);
    Footprint(4,{-7460,1178,65},{170,80,65},-8);
    Footprint(5,{-5100,914,62},{175,85,62},34);
    Footprint(30,{-9640,-585,339},{9,9,339},0);
    Footprint(31,{-8115,863,339},{9,9,339},0);
    Footprint(32,{-5800,-955,339},{9,9,339},0);
    }
    if(GetNetMode()==NM_DedicatedServer)return;
    TArray<FSoftObjectPath> Files;
    if(!Site::Hospital)for(const TCHAR* N:{TEXT("Shroud"),TEXT("Wreck"),TEXT("Post"),TEXT("MeshFence"),TEXT("Cart"),TEXT("Rack"),TEXT("Trash"),TEXT("Return"),
        TEXT("Tyre"),TEXT("Breaker"),TEXT("Tamarisk"),TEXT("Nettle"),TEXT("Gorse"),TEXT("Brush"),TEXT("Reed"),TEXT("Tuft"),
        TEXT("Bush"),TEXT("Boulder"),TEXT("Hydrant"),TEXT("Tin"),TEXT("Case"),TEXT("Pole"),TEXT("Sodium"),TEXT("Riser"),TEXT("Bend"),
        TEXT("Valve"),TEXT("Clerestory"),TEXT("Hopper"),TEXT("HeatPump"),TEXT("Catwalk"),TEXT("Truss"),TEXT("Manifold"),TEXT("Spall"),TEXT("Fixture")})
        Files.Emplace(Foundry::Path(FString(TEXT("SM_"))+N));
    for(const TCHAR* K:{TEXT("M_Plume"),TEXT("M_Flake"),TEXT("M_Sunburst"),TEXT("M_Soot")})Files.Emplace(Foundry::Path(K));
    ChoirMix::Dress(Files);
    StreetLoad=UAssetManager::GetStreamableManager().RequestAsyncLoad(Files,FStreamableDelegate::CreateUObject(this,&ADistrict::DressStreet),10,false,false,TEXT("Choir street"));
}

void ADistrict::DressStreet(){
    PrimeVfx();
    if(Site::Hospital)return;
    Gale=MakeShared<FDistrictWind>();
    SetActorTickEnabled(true);
    DustwakeStation::Load(this);
    DustwakeStation::Load(this,true);
    FRandomStream Rng(7359);
    auto R=[&](float Min,float Max){return Rng.FRandRange(Min,Max);};
    TMap<FString,UHierarchicalInstancedStaticMeshComponent*> Groups;
    int Count=0;
    auto Put=[&](const TCHAR* Id,double X,double Y,double Z,double Yaw,FVector Size=FVector::OneVector,double Roll=0,double Pitch=0){
        FString K=Id;
        // Reserve the tyre paths for bare ground. Keep the stream of layout
        // draws unchanged so gameplay objects and roadblocks stay put.
        if(X<-5600. && FMath::Abs(Y)<1200.){
            const bool Shoot=K==TEXT("Tuft")||K==TEXT("Brush")||K==TEXT("Nettle");
            if(Shoot||K==TEXT("Gorse")||K==TEXT("Reed")||K==TEXT("Bush")){
                const double Edge=FMath::Abs(Y);
                const double Pocket=FMath::Sin(X*.019+Y*.004)+.79*FMath::Cos(Y*.047-X*.005);
                const double Room=FMath::SmoothStep(226.,514.,Edge+Pocket*73.);
                if(Room<.065)return;
                const double Depth=FMath::Clamp(.81+.29*Pocket,.41,1.14);
                const double Scale=(Shoot?.57:.87)*Depth*(.38+.62*Room);
                Size*=FVector(Scale,Scale,Scale*(.85+.29*Room));
                if(K==TEXT("Tuft")&&Pocket<.02)K=TEXT("Reed");
                if(K==TEXT("Brush")&&Pocket>.77)K=TEXT("Gorse");
                Z=FMath::Max(Z,-1.63);
            }
        }
        // Keep background foliage in hierarchical static batches. Animate windward
        // stems, with extra density along the exposed approach to the lift.
        if((FMath::Abs(Y)<710.||Count%4==0)&&(K==TEXT("Reed")||K==TEXT("Tuft")||K==TEXT("Brush")||K==TEXT("Gorse")||K==TEXT("Nettle"))){
            auto& Patch=Gale->Patches.FindOrAdd(K);
            if(!Patch.Mesh){
                auto* Model=Foundry::Art(K);if(!Model)return;
                auto* Grass=Patch.Mesh=NewObject<UInstancedStaticMeshComponent>(this);
                Grass->SetupAttachment(RootComponent);Grass->SetMobility(EComponentMobility::Movable);
                Grass->SetStaticMesh(Model);Grass->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Grass->SetGenerateOverlapEvents(false);Grass->SetCanEverAffectNavigation(false);
                Grass->SetCullDistances(3200,4200);Grass->SetCastShadow(false);Grass->RegisterComponent();
                Patch.Bend=K==TEXT("Brush")?.54f:K==TEXT("Gorse")?.37f:1.f;
            }
            auto Pose=FTransform(FRotator(Pitch,Yaw,Roll),FVector(X,Y,Z),Size);
            Patch.Roots.Add(Pose);Patch.Mesh->AddInstance(Pose);Count++;return;
        }
        auto*& H=Groups.FindOrAdd(K);
        if(!H){
            auto* Model=Foundry::Art(K);if(!Model)return;
            H=NewObject<UHierarchicalInstancedStaticMeshComponent>(this);
            H->SetupAttachment(RootComponent);H->SetStaticMesh(Model);H->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            H->SetGenerateOverlapEvents(false);H->bAutoRebuildTreeOnInstanceChanges=false;
            const bool Grass=K==TEXT("Tuft")||K==TEXT("Gorse")||K==TEXT("Nettle")||K==TEXT("Brush")||K==TEXT("Reed");
            const bool Small=Grass||K==TEXT("Boulder")||K==TEXT("Trash");
            H->SetCullDistances(0,Grass?3800:Small?5200:K==TEXT("Tamarisk")?10900:K==TEXT("Truss")?19500:13300);
            if(Grass||K==TEXT("Boulder"))H->SetCastShadow(false);
            H->RegisterComponent();
        }
        H->AddInstance(FTransform(FRotator(Pitch,Yaw,Roll),FVector(X,Y,Z),Size));Count++;
    };
    // A stalled evacuation, struck service vehicle, slack perimeter fence and spilt maintenance kit.
    for(FVector P:Roadblocks){
        for(int j=-1;j<=1;j++){
            Put(TEXT("Breaker"),P.X+j*2,P.Y+j*187,-2,90+j*2,FVector(1.19,1.8,1.03),j*.65);
        }
        Put(TEXT("Spall"),P.X-88,P.Y+141,2,78,FVector(1.22,1.14,.43));
    }
    Put(TEXT("Shroud"),-9330,647,-3,-76);
    Put(TEXT("Wreck"),-9200,-940,-11,-36,FVector(1),-6,3);
    Put(TEXT("Shroud"),-6940,-747,-3,-79,FVector(.96));
    Put(TEXT("Wreck"),-7460,1178,-21,172,FVector(1),13,1);
    Put(TEXT("Shroud"),-5100,914,-4,-56,FVector(.96));
    Put(TEXT("Tyre"),-9431,-705,32,64,FVector(1.27),87);
    Put(TEXT("Tyre"),-9461,-744,33,33,FVector(.97),85);
    Put(TEXT("Tin"),-9495,-674,3,123,FVector(1.17));
    Put(TEXT("Case"),-9453,410,0,13);
    Put(TEXT("Cart"),-9612,623,1,-71);
    Put(TEXT("Hydrant"),-8650,793,0,-42,FVector(1.28));
    Put(TEXT("Cart"),-8070,-1035,0,71);
    Put(TEXT("Breaker"),-10061,564,-6,23,FVector(1.47,1.15,.93));
    Put(TEXT("Breaker"),-10090,-682,-2,77,FVector(1.86,1.3,.98));
    for(int j=0;j<7;j++){
        const double X=-10370+j*194.;
        Put(TEXT("MeshFence"),X,-1308,-2,0,FVector(1.02,1,1),j<4?2:9);
        Put(TEXT("Post"),X-96,-1308,-3,-5);
        if(j<5)Put(TEXT("Trash"),X+54,-1212,1,R(0,360),FVector(R(.91,1.7)));
    }
    for(int j=0;j<5;j++){
        Put(TEXT("MeshFence"),-10630+j*189,1160,-6,0,FVector(1),-6);
        Put(TEXT("Post"),-10724+j*189,1160,-5,0);
    }
    for(int i=0;i<2;i++){
        double S=i?1:-1;
        for(int j=0;j<4;j++){
            double X=-9710+j*2150+i*593,Y=S*(939+j*60);
            Put(TEXT("Pole"),X,Y,-24,i?140:18,FVector(1.48),i?-2:1);
            if(j==3)Put(TEXT("Sodium"),X+379,Y*.93,3,i?180:0,FVector(1.53));
        }
    }
    for(int j=0;j<3;j++){
        Put(TEXT("Truss"),-7660,-1060+1060*j,785,90,FVector(1.79,1.42,1.19));
        Put(TEXT("Catwalk"),-7660,-1040+j*1040,866,90,FVector(2.08,.96,.92));
    }
    Put(TEXT("Truss"),-6400,-997,865,0,FVector(3.5,1.48,1.24));
    Put(TEXT("Truss"),-6380,1115,929,0,FVector(3.61,1.48,1.24));
    for(int s:{-1,1}){
        Put(TEXT("Riser"),-7670,1062*s,0,0,FVector(3.19,3.19,4.3));
        Put(TEXT("Valve"),-7670,1062*s,149,53,FVector(3));
        Put(TEXT("Manifold"),-7630,1100*s,0,s*90,FVector(1.41));
    }
    Put(TEXT("Wreck"),4940,751,-13,-33,FVector(1.07),-5,3);
    Put(TEXT("Shroud"),4570,-966,-8,-61,FVector(1),1,-4);
    Put(TEXT("Tyre"),4705,556,24,15,FVector(1.05),86);
    Put(TEXT("Hydrant"),5283,913,-5,70,FVector(1.17));
    Put(TEXT("Manifold"),6390,1559,-4,-110,FVector(1.88));
    Put(TEXT("Pole"),5463,-858,-26,45,FVector(1.46),-8);
    Put(TEXT("Tamarisk"),4930,-1254,-4,35,FVector(1.7),4);
    Put(TEXT("Tamarisk"),6965,1075,-4,85,FVector(1.37),-11);
    Put(TEXT("Sodium"),6630,895,-3,195,FVector(1.7));
    Put(TEXT("Rack"),6067,-1006,1,30,FVector(1.08));
    for(int j=0;j<5;j++){
        Put(TEXT("MeshFence"),5115+j*188,1231,-6,0,FVector(1.02,1,1),j==0?-10:3);
        Put(TEXT("Post"),5021+j*188,1231,-4,-4);
    }
    FRandomStream Drift(8735);
    for(int j=0;j<46;j++){
        double X=Drift.FRandRange(4160,7280),Y=(j%2?1:-1)*Drift.FRandRange(452,1260);
        Put(j%3?TEXT("Spall"):TEXT("Trash"),X,Y,1,Drift.FRandRange(0,360),FVector(1,1,.49));
        if(j%4==0)Put(TEXT("Bush"),X,Y,-4,17*j,FVector(1.69));
        for(int i=0;i<6;i++)Put(i%2?TEXT("Brush"):TEXT("Tuft"),X+Drift.FRandRange(-76,74),Y+Drift.FRandRange(-64,75),-2,Drift.FRandRange(0,360),FVector(Drift.FRandRange(.95,2.51)));
        Put(TEXT("Boulder"),X,Y*.51,-1,10*j,FVector(.5,.47,.22));
    }
    // Each production hall is wrapped in measured facade modules. Its original door and collision remain.
    auto Hall=[&](double X,double Y,double L,double W,double H,int Style){
        const int Bays=int(FMath::RoundToInt(L/490.));
        for(int s:{-1,1}){
            for(int j=0;j<Bays;j++){
                double Q=X-L/2.+(j+.5)*L/Bays;
                if(!(X==-6900&&Y*s<0))Put((j+Style)%3?TEXT("Clerestory"):TEXT("Hopper"),Q,Y+s*(W*.5+62),-5,s==1?0:180,FVector(L/(Bays*481.),1.29,H/661.));
                if(j%3==0){
                    Put(TEXT("Riser"),Q-77,Y+s*(W*.5+123),0,0,FVector(1.6,1.6,H/195.));
                    Put(TEXT("Valve"),Q-77,Y+s*(W*.5+125),155,90,FVector(2.14));
                    Put(TEXT("Fixture"),Q,Y+s*(W*.5+122),291,s==1?0:180,FVector(1.58));
                }
                if(j%2==0)Put(TEXT("Rack"),Q,Y+s*(W*.5-82),0,R(-8,8),FVector(1.55));
            }
            const double Side=(W-540.)*.5;
            for(int v:{-1,1})for(int j=0;j<2;j++){
                double Q=Y+v*(270.+Side*(.25+.5*j));
                Put(j==Style%2?TEXT("Clerestory"):TEXT("Hopper"),X+s*(L*.5+56),Q,-5,s==1?-90:90,FVector(Side/965.,1.15,H/660.));
            }
            Put(TEXT("Catwalk"),X+s*(L*.5+92),Y,495,s==1?-90:90,FVector(1.76,1,.73));
            Put(TEXT("HeatPump"),X+s*(L*.35),Y+W*.34,H+50,-38+s*48,FVector(1.54));
            Put(TEXT("HeatPump"),X+s*(L*.27),Y-W*.36,H+50,s==1?8:172,FVector(1.91));
            Put(TEXT("Manifold"),X+s*(L*.5+147),Y-505,0,s==1?180:0,FVector(1.24));
            Put(TEXT("Fixture"),X+s*(L*.5+68),Y+235,280,s==1?-90:90,FVector(1.5));
            Put(TEXT("Cart"),X+s*L*.27,Y+s*W*.25,2,R(-161,163),FVector(1.08));
            // Anchor the storage lanes to the same footprints as the gameplay cover.
            for(int i=0;i<4;i++){
                const double Q=X+L*(i-1.5)/4.,Lane=Y+s*W*.338;
                const int Bay=(i+FMath::Abs(int(Y/50))+int(s==1))%4;
                if(Bay==1||Bay==3)Put(TEXT("Case"),Q-29,Lane-24,149,90*s+i*11,FVector(1.03));
                if(Bay==2)Put(TEXT("Tin"),Q,Lane+57,149,42*s,FVector(1.03));
                if(Bay==0)Put(TEXT("HeatPump"),Q,Lane,151,90*s,FVector(.78));
                Put(Bay%2?TEXT("Spall"):TEXT("Trash"),Q-11,Lane-s*160,2,41*i,FVector(1.06,.97,.52));
                if(Bay<2)Put(TEXT("Tyre"),Q+117,Lane-32,5,21*s,FVector(.89));
            }
            Put(TEXT("Manifold"),X+s*(L*.5-142),Y-s*W*.296,2,s==-1?0:180,FVector(1.26));
            Put(TEXT("Fixture"),X+s*(L*.5-50),Y-s*424,312,s==-1?90:-90,FVector(1.42));
            Put(TEXT("Valve"),X+s*(L*.5-57),Y+s*313,118,s==1?175:0,FVector(1.39));
            Put(TEXT("Spall"),X+s*(L*.5-38),Y+s*229,2,31,FVector(.87,.63,.48));
            Put(TEXT("Reed"),X+s*(L*.5-88),Y+s*231,2,59,FVector(1.45));
            if(Style)Put(TEXT("Tyre"),X+s*(L*.5-143),Y-s*375,12,21,FVector(1.02));
            else Put(TEXT("Case"),X+s*(L*.5-114),Y-s*372,2,-79,FVector(1.04));
            Put(TEXT("Riser"),X+s*L*.25,Y-s*W*.33,0,70,FVector(2,2,H/198));
            Put(TEXT("Bend"),X+s*L*.25,Y-s*W*.33,H-85,72,FVector(2));
        }
        for(int i=0;i<3;i++)Put(TEXT("Truss"),X+(i-1)*L*.3,Y,H-144,90,FVector(W/607.,.84,.85));
    };
    for(const auto& Shop:Yard::Workshops)Hall(Shop.X,Shop.Y,Shop.Length,Shop.Width,Shop.Height,Shop.Style);
    for(FVector V: TArray<FVector>{{-9700,932,1.31},{-9440,-1164,1.53},{-8710,1404,1.78},{-8050,-1376,1.05},{-7340,729,.77},{-5730,-887,1.47},{-5000,1211,1.34},{-3900,-615,1.09},{-1750,870,1.87},{-11130,-1280,1.7},{-11100,1270,1.99},{-8520,4200,1.44},{-3900,9020,1.17},{-9200,7190,1.53},{-9200,5322,1.24}}){
        Put(TEXT("Tamarisk"),V.X,V.Y,-11,R(0,360),FVector(V.Z),R(-8,8));
    }
    for(int i=0;i<235;i++){
        double X=R(-10820,-3140),Y=(i%2?-1:1)*R(545,1330);
        if(i>174){X=R(-10400,9900);Y=(i%2?-1:1)*R(790,10480);}
        if(i<27){X=R(-10600,-7850);Y=(i%2?-1:1)*R(258,733);}
        if(i%5==0)Put(TEXT("Spall"),X,Y,1,R(0,360),FVector(R(.52,1.42),R(.73,1.45),R(.4,1.02)));
        if(i%3==0)Put(TEXT("Bush"),X,Y,-5,R(0,360),FVector(R(.95,2.44)));
        if(i%14==0)Put(TEXT("Trash"),X,Y,0,R(0,360),FVector(R(.93,1.49)));
        for(int j=0;j<9;j++){
            double xx=X+R(-88,88),yy=Y+R(-63,63);
            const TCHAR* Plants[]={TEXT("Reed"),TEXT("Brush"),TEXT("Tuft"),TEXT("Gorse"),TEXT("Nettle")};
            const double F=R(.9,3.51);
            Put(Plants[Rng.RandRange(0,4)],xx,yy,-1,R(0,360),FVector(F,F,F*R(.64,1.28)),R(-12,12));
            if(j<3)Put(TEXT("Boulder"),xx+26,yy-17,-3,R(0,360),FVector(R(.38,1.86)));
        }
    }
    for(int i=0;i<138;i++){
        double X=R(-10900,-5000),Y=R(-635,635);
        Put(TEXT("Boulder"),X,Y,.35,R(0,360),FVector(R(.1,.44),R(.1,.4),R(.09,.23)));
        if(i%13==0)Put(TEXT("Tuft"),X+16,Y,-3,R(0,360),FVector(.78));
    }
    // Weeds run along the cold joints. Leave the access lane and the courier cache open.
    for(int q=0;q<63;++q){
        double X=R(-10800,-7300),Y=(q%2==0?1:-1)*R(440,970);
        if(q%6==0)Put(TEXT("Bush"),X,Y,-4,R(0,360),FVector(R(1.6,2.9)));
        for(int j=0;j<8;j++)Put(j%3==0?TEXT("Brush"):TEXT("Tuft"),X+R(-71,71),Y+R(-46,46),-2,R(0,360),FVector(R(1.2,4.5)));
    }
    Put(TEXT("Manifold"),-8300,-1515,0,92,FVector(1.45));
    Put(TEXT("Truss"),-6970,2140,1180,0,FVector(3.47,1.15,1.68));
    Put(TEXT("Hopper"),-6220,2230,942,0,FVector(1.66,1.2,.78));
    Put(TEXT("Hopper"),-7480,2360,941,0,FVector(1.21,1.2,.71));
    Put(TEXT("HeatPump"),-7920,2650,950,90,FVector(2.11));
    Put(TEXT("Manifold"),-6370,-2250,754,-11,FVector(2.65));
    Put(TEXT("Tamarisk"),-9510,-978,-6,66,FVector(2.47),11);
    Put(TEXT("Tamarisk"),-8370,1135,-14,-27,FVector(2.68),-7);
    // The broken inspection lane. Keep the road between the barriers passable.
    Put(TEXT("Tyre"),-10047,-504,14,104,FVector(1.17),4);
    Put(TEXT("Case"),-10083,-416,2,161,FVector(1.21));
    Put(TEXT("Spall"),-10129,-466,3,32,FVector(1.37,.97,.39));
    Put(TEXT("Trash"),-10094,-361,1,-56,FVector(1.4));
    Put(TEXT("Sodium"),-9940,-746,-13,11,FVector(1.48),-9);
    Put(TEXT("Manifold"),-9910,830,-4,-118,FVector(1.35));
    Put(TEXT("Spall"),-9886,464,3,-33,FVector(1.45,1.33,.43));
    Put(TEXT("Boulder"),-9780,377,-7,34,FVector(1.52));
    Put(TEXT("Hydrant"),-9940,598,-1,67,FVector(1.15));
    Put(TEXT("Tuft"),-9977,555,-1,124,FVector(4.08));
    Put(TEXT("Bush"),-10069,436,-4,-34,FVector(2.14));
    Put(TEXT("Reed"),-10001,414,-1,7,FVector(3.17));
    // Walkway to the incinerator. Utility line has a different profile from the entry bridge.
    for(int j=-1;j<=1;++j)Put(TEXT("Truss"),5320,1248*j,966,90,FVector(2.09,1.69,1.06));
    for(int k:{-1,1}){
        Put(TEXT("Riser"),5320,k*1650,0,38,FVector(3.65,3.65,4.93));
        Put(TEXT("Valve"),5320,k*1650,197,k*45,FVector(2.74));
        Put(TEXT("Manifold"),5330,k*1682,0,k*71,FVector(1.43));
    }
    // One freight handoff and one relief station. Everything stays outside the ring.
    for(int n:{1,2}){
        const auto P=DW::Exit(n);
        const double X=P.X,Y=P.Y;
        const double Side=n==1?1.:-1.;
        Put(TEXT("Truss"),X+308,Y,661,90,FVector(1.54,.99,1.2));
        Put(TEXT("Catwalk"),X+366,Y,826,90,FVector(1.96,.84,.7));
        for(double S:{1.,-1.}){
            Put(TEXT("Manifold"),X+336,Y+S*527,0,S*45,FVector(1.13));
            Put(TEXT("Riser"),X+315,Y+S*409,0,91,FVector(2.3,2.3,3.73));
            Put(TEXT("Fixture"),X+222,Y+S*411,276,-90,FVector(1.73));
            Put(TEXT("Spall"),X+158,Y+S*548,3,147*S,FVector(1.59,.94,.36));
            Put(TEXT("Tuft"),X+174,Y+S*533,-2,90*S,FVector(3.32));
        }
        Put(n==1?TEXT("Cart"):TEXT("Rack"),X-80,Y+Side*713,0,Side*37,FVector(1.24));
        Put(TEXT("Pole"),X-626,Y+Side*840,-9,Side*28,FVector(1.63),Side*3);
        Put(TEXT("Tamarisk"),X-340,Y+Side*1268,-17,51,FVector(1.92));
        Put(TEXT("Case"),X-181,Y+Side*650,0,Side*12,FVector(1.11));
        Put(TEXT("Tin"),X-158,Y+Side*561,2,Side*154,FVector(1.2));
        Put(TEXT("Sodium"),X-45,Y-Side*762,0,-18,FVector(1.39));
        for(int i=0;i<23;++i){
            const double T=6.283*i/23.;
            const double U=X+FMath::Cos(T)*R(532,717),V=Y+FMath::Sin(T)*R(532,717);
            if(FMath::Abs(Y-V)<267)continue;
            Put(i%4==0?TEXT("Brush"):TEXT("Tuft"),U,V,-1,R(0,360),FVector(R(1.18,3.19)));
            Put(TEXT("Boulder"),U+22,V+16,-2,18*i,FVector(.71,.79,.43));
        }
    }
    // Bellmother's lane, a ruptured water main opposite a stripped vehicle.
    // Stay outside the clear path along the centre of the roadway.
    Put(TEXT("Manifold"),4550,-798,-9,-38,FVector(1.61));
    Put(TEXT("Riser"),4695,-847,-6,37,FVector(2.5,2.5,2.9));
    Put(TEXT("Valve"),4695,-847,134,55,FVector(1.85));
    Put(TEXT("Spall"),4478,-645,0,78,FVector(1.67,1.13,.43));
    Put(TEXT("Sodium"),4838,-912,-7,-36,FVector(1.61),-13);
    Put(TEXT("Rack"),5126,1058,0,9,FVector(1.43));
    Put(TEXT("Cart"),4769,949,0,47,FVector(1.06));
    Put(TEXT("Trash"),4892,543,0,-27,FVector(1.1));
    Put(TEXT("Tyre"),4774,585,22,-50,FVector(.92),86);
    Put(TEXT("Tin"),4744,503,2,-10,FVector(1.32));
    Put(TEXT("Boulder"),4581,-533,-10,41,FVector(1.24,1.35,.64));
    Put(TEXT("Tamarisk"),5107,1336,-14,116,FVector(1.89));
    Put(TEXT("Bush"),4290,-1022,-15,-50,FVector(2.2));
    Put(TEXT("Reed"),4354,-654,-6,187,FVector(3.51));
    Put(TEXT("Brush"),4501,-480,-3,72,FVector(1.66));
    Put(TEXT("Spall"),4900,426,0,152,FVector(.96,.85,.27));
    Put(TEXT("Spall"),4972,492,-2,71,FVector(1.12,1.27,.38));
    Put(TEXT("Case"),4721,758,0,51,FVector(1.16));
    // A pump crew left their tools behind at intake.
    Put(TEXT("Rack"),-8740,1086,0,174,FVector(1.1));
    Put(TEXT("Trash"),-8867,880,0,73);
    Put(TEXT("Manifold"),-8873,1030,0,41,FVector(1.23));
    Put(TEXT("Case"),-8722,685,1,-27,FVector(1.17));
    Put(TEXT("Spall"),-8712,533,-1,177,FVector(1.22,.88,.25));
    Put(TEXT("Tyre"),-8958,-711,20,24,FVector(1.04),78);
    Put(TEXT("Tin"),-8994,-665,0,47);
    Put(TEXT("Sodium"),-9014,-818,-5,120,FVector(1.36),-12);
    for(FVector Base:{FVector(4450,-621,0),FVector(4870,558,0),FVector(-8625,699,0),FVector(-9106,-712,0)}){
        for(int i=0;i<15;i++){
            const double X=Base.X+R(-201,232),Y=Base.Y+R(-97,158);
            Put(i%5==0?TEXT("Brush"):TEXT("Tuft"),X,Y,-3,R(-180,180),FVector(R(1.1,3.48)));
            if(i%3==0)Put(TEXT("Boulder"),X+21,Y+11,-3,R(0,360),FVector(.53,.42,.25));
        }
    }
    // Weeds gather on the narrow strip between concrete apron and the lane.
    FRandomStream Verge(3731);
    for(FVector Strip:{FVector(-10031,-365,0),FVector(-8684,-395,0),FVector(-8381,432,0),FVector(-6954,475,0),FVector(-6410,-422,0)}){
        for(int j=0;j<17;j++)Put(j%4?TEXT("Tuft"):TEXT("Brush"),Strip.X+Verge.FRandRange(-150,150),Strip.Y+Verge.FRandRange(-68,68),-3,Verge.FRandRange(0,360),FVector(Verge.FRandRange(1.3,3.0)));
    }
    for(auto& Pair:Groups)if(Pair.Value){
        Pair.Value->bAutoRebuildTreeOnInstanceChanges=true;
        Pair.Value->BuildTreeIfOutdated(true,true);
    }
    UE_LOG(LogTemp,Display,TEXT("CHOIR streamed %d groups, %d placements"),Groups.Num(),Count);
}

