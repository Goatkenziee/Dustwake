#include "Foundry.h"
#include "DistrictWind.h"
#include "ChoirMix.h"
#include "Earshot.h"
#include "Ember.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "CollisionQueryParams.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
static void ChoirFragment(UWorld* World,FVector Spot,float Width){
    if(!World||!FApp::CanEverRender())return;
    static TWeakObjectPtr<UNiagaraSystem> Flecks;
    if(!Flecks.IsValid())Flecks=LoadObject<UNiagaraSystem>(nullptr,TEXT("/Game/Variant_Combat/VFX/NS_Damage.NS_Damage"));
    if(Flecks.IsValid()){
        auto* Cloud=UNiagaraFunctionLibrary::SpawnSystemAtLocation(World,Flecks.Get(),Spot,FRotator(72,0,0),FVector(Width),true,true,ENCPoolMethod::AutoRelease,false);
        if(FParse::Param(FCommandLine::Get(),TEXT("DustwakeTest")))UE_LOG(LogTemp,Display,TEXT("CHOIR fragments=%d"),int(Cloud!=nullptr));
    }
}

void ADistrict::PrimeVfx(){
    if(!FApp::CanEverRender()||GetNetMode()==NM_DedicatedServer)return;
    // Load the pooled emitter while the district streams, away from play.
    // Keep the first machine destruction from blocking on Niagara setup.
    ChoirFragment(GetWorld(),FVector(-10400,10,-2600),.08f);
    Emit(FVector::ZeroVector,FVector::ZeroVector,0,0);
}
void ADistrict::LightAt(FVector Where,FLinearColor Color,float Strength,float Radius,float Life)
{
    if(!FApp::CanEverRender()||GetNetMode()==NM_DedicatedServer)return;
    int Slot=LightSlot++%6;
    if(!LightPool[Slot]){
        auto* L=NewObject<UPointLightComponent>(this);
        L->SetupAttachment(RootComponent);L->SetMobility(EComponentMobility::Movable);
        L->SetCastShadows(false);L->RegisterComponent();LightPool[Slot]=L;
    }
    // The flashes were made for a street under an open sky. Eyes that are used to a few candela, or stand next to it, get less of them.
    if(Site::Hospital){Strength*=.2f;Radius=FMath::Min(Radius,1500.f);}
    if(auto* Cam=UGameplayStatics::GetPlayerCameraManager(this,0)){const float Near=float(FVector::Dist(Cam->GetCameraLocation(),Where))/320.f;Strength*=FMath::Clamp(Near*Near,.12f,1.f);}
    auto* L=LightPool[Slot].Get();
    L->SetWorldLocation(Where);L->SetLightColor(Color);
    L->SetAttenuationRadius(Radius);L->SetIntensity(Strength*Site::Glow());
    LightLife[Slot]=Life;
    SetActorTickEnabled(true);
}

float DW::Headroom(const AActor* Asker,const FVector& From,float Most){
    if(!Site::Hospital||!Asker)return Most;
    FHitResult Hit;FCollisionQueryParams Skip;Skip.AddIgnoredActor(Asker);
    const FVector Foot=From+FVector(0,0,70);                                  // only the building counts, not the one who is just falling there
    return Asker->GetWorld()->LineTraceSingleByObjectType(Hit,Foot,Foot+FVector(0,0,Most),FCollisionObjectQueryParams(ECC_WorldStatic),Skip)?FMath::Max(60.f,float(Hit.ImpactPoint.Z-From.Z)-45.f):Most;
}

void ADistrict::GreenSignal_Implementation(FVector At,bool Royal)
{
    if(GetNetMode()==NM_DedicatedServer)return;
    const float Rise=DW::Headroom(this,At,Royal?2560.f:1550.f);
    if(Rise<620){
        // Under a roof nothing goes up. The chest bursts open, and a green flare falls out of it and burns where it lands.
        Emit(At,At,3,8);LightAt(At,DW::C(0xFFC27A),60000,420,.09f);
        TArray<UEmber*> Others;GetComponents(Others);if(Others.Num()>3)Others[0]->DestroyComponent();       // four lights of this kind are enough
        FHitResult Hit;FCollisionQueryParams Skip;Skip.AddIgnoredActor(this);const double Low=GetWorld()->LineTraceSingleByObjectType(Hit,At,At-FVector(0,0,900),FCollisionObjectQueryParams(ECC_WorldStatic),Skip)?Hit.ImpactPoint.Z+3:At.Z-93;
        const FVector Side=FRotator(0,FMath::FRandRange(0.f,360.f),0).Vector();
        if(auto* Lit=UEmber::Strike(this,At+Side*22+FVector(0,0,24),Royal?11.f:7.5f,false,true))Lit->Drop(Side*78+FVector(0,0,120),Low);
        ChoirMix::Signal(this,At,false,false,Royal);
        if(!Ear::Of(this))DW::At(this,TEXT("Down"),At,.68f,Royal?.58f:.9f);
        if(FParse::Param(FCommandLine::Get(),TEXT("DustwakeTest")))UE_LOG(LogTemp,Display,TEXT("CROWN green signal royal=%d at=%s"),Royal,*At.ToString());
        return;
    }
    if(Flights.Num()>=12)Flights.RemoveAt(0);
    Flights.Add({At,0.f,Royal,Rise});
    Emit(At,At,3,2);
    ChoirFragment(GetWorld(),At,Royal?3.35f:1.75f);
    if(Royal)for(int S:{-1,1}){ChoirFragment(GetWorld(),At+FVector(0,S*137,48),1.6f);Emit(At+FVector(0,S*137,0),At,7,0);}
    LightAt(At,DW::C(0x68FF90),490000,1080,.38f);
    ChoirMix::Signal(this,At,false,false,Royal);
    if(!Ear::Of(this))DW::At(this,TEXT("Down"),At,.68f,Royal?.58f:.9f);
    if(FParse::Param(FCommandLine::Get(),TEXT("DustwakeTest")))UE_LOG(LogTemp,Display,TEXT("CROWN green signal royal=%d at=%s"),Royal,*At.ToString());
}

void ADistrict::Emit(FVector A,FVector B,int Effect,int Surface)
{
    if(GetNetMode()==NM_DedicatedServer||!FApp::CanEverRender())return;
    if(!Shards[0]){
        static const int Tint[]={0xD99A54,0xB4B9B0,0xE57F45,0xAA9988,0xFFF8BE,0x25FF76,0xFF9D22,0xFF3404,0x443F3A,0x23FF7F,0xFFB456,0xFFAF32,0x3E0605,0x191613,0x9C9488,0x8F8C86,0x7FE6FF,0xFF7E22,0xB9CFC8,0xFFB53C,0xFFE9CC,0x2BFF78,0xFF8426};
        const TCHAR* Cards[]={TEXT("Plume"),TEXT("Plume"),TEXT("Soot"),TEXT("Sunburst"),TEXT("Sunburst"),TEXT("Flake")};
        // 12 dark drops, 13 to 15 what a round leaves in a wall: the hole, the plaster around it, bare metal. 16 and 17 splinters of a plate that holds and of one that breaks. 18 the mist of a healing can. 19 light that stands in the air, and its splinters. 20 dust in the beam of a lamp. 21 the flame of the green flare. 22 fire: tongues that fly, tear and burn out (Art/Milestone1/Shaders/flame.hlsl).
        auto* Fire=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/World/Forge/M_Flame.M_Flame"));
        for(int k=0;k<23;k++){
            auto* M=Shards[k]=NewObject<UInstancedStaticMeshComponent>(this);
            M->SetupAttachment(RootComponent);
            M->SetStaticMesh(DW::Shape(k==18||k>=20?4:k>=16?0:k>=12?2:k>=6?4:k==3?0:2));
            if(Fire&&k>=21){
                auto* Mat=UMaterialInstanceDynamic::Create(Fire,M);Mat->SetVectorParameterValue(TEXT("Tint"),DW::C(Tint[k])*(k==21?1.1f:1.5f));M->SetMaterial(0,Mat);
            }else if((k>=6&&k<12)||k==18||k>=20){
                auto* Mat=Foundry::Film(M,Cards[k>=21?1:k==20?3:k==18?2:k-6],Tint[k],1,k>=21?1.32f:k==20?.55f:k==18?1.5f:k==8?1.f:k==7?1.32f:k==6?2.6f:6.5f);
                M->SetMaterial(0,Mat);
            }else M->SetMaterial(0,DW::Surface(M,Tint[k],k==3||k==12||k==15?0:k>12&&k<16?2:1));
            M->SetCastShadow(false);M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            M->SetGenerateOverlapEvents(false);M->SetCanEverAffectNavigation(false);
            M->SetMobility(EComponentMobility::Movable);M->RegisterComponent();
        }
        Cinders.Reserve(480);
    }
    if(Effect<0)return;
    SetActorTickEnabled(true);
    const FVector Ray=B-A;
    auto Add=[this](FVector Point,FVector V,float Life,float Size,int Kind){
        if(Cinders.Num()<478)Cinders.Add({Point,V,0.f,Life,Size,uint8(Kind)});
    };
    if(Effect==9){
        // The claw of a live chain goes in: thin red sparks back along the way it came, and dust if it was a wall.
        const FVector Way=Ray.GetSafeNormal();
        for(int k=0;k<22;k++)Add(B,(FMath::VRand()*.85-Way*.6+FVector(0,0,.32))*FMath::FRandRange(180.f,1150.f),FMath::FRandRange(.15f,.52f),FMath::FRandRange(.35f,.95f),k%5?2:4);
        if(Surface){Add(B-Way*6,-Way*52+FVector(0,0,20),.5f,26.f,8);for(int k=0;k<6;k++)Add(B,(FMath::VRand()*.7-Way*.7+FVector(0,0,.3))*FMath::FRandRange(90.f,330.f),FMath::FRandRange(.3f,.6f),FMath::FRandRange(.8f,2.2f),3);}
        return;
    }
    if(Effect==10){
        // Steel on her: a short shower along the way of whatever hit. 1 brings copper green with it, 2 is cloth and dust off a person.
        const FVector Way=Ray.GetSafeNormal();
        for(int k=0;k<26;k++)Add(B,(FMath::VRand()*.9+Way*.55+FVector(0,0,.35))*FMath::FRandRange(160.f,Surface==2?520.f:1250.f),FMath::FRandRange(.14f,.5f),FMath::FRandRange(.35f,Surface==2?1.6f:1.05f),Surface==2?(k%3?1:3):Surface==1?(k%2?5:2):k%4?2:4);
        if(Surface==2)Add(B,Way*46+FVector(0,0,14),.42f,24.f,8);
        else LightAt(B,DW::C(Surface==1?0x55F0B0:0xFFB46A),52000,300,.07f);
        return;
    }
    if(Effect==11){
        // A tooth of her wheel, flying: a short bright line, and what it does where it lands.
        const float Span=FMath::Max(1.f,float(Ray.Size())),T=FMath::Clamp(Span/5200.f,.02f,.5f);
        for(int k=0;k<3;k++)Add(A-Ray/Span*(k*16),Ray/T,T,1.5f-.35f*k,2);
        for(int k=0;k<7;k++)Add(B,(FMath::VRand()*.8-Ray/Span*.6)*FMath::FRandRange(120.f,700.f),T+FMath::FRandRange(.1f,.34f),FMath::FRandRange(.3f,.8f),k%3?2:1);
        return;
    }
    if(Effect==12&&Surface==5){
        // A person: threads of the coat, and a few dark drops along the way of the round.
        const FVector Way=Ray.GetSafeNormal();
        for(int k=0;k<9;k++)Add(B,(FMath::VRand()*.55+Way*FMath::FRandRange(.3f,1.3f)+FVector(0,0,.25))*FMath::FRandRange(90.f,430.f),FMath::FRandRange(.22f,.5f),FMath::FRandRange(.35f,1.15f),12);
        for(int k=0;k<4;k++)Add(B,(FMath::VRand()*.8-Way*.5+FVector(0,0,.3))*FMath::FRandRange(60.f,220.f),FMath::FRandRange(.3f,.6f),FMath::FRandRange(.5f,1.2f),1);
        Add(B-Way*4,-Way*30+FVector(0,0,16),.26f,15.f,8);
        return;
    }
    if(Effect==12&&(Surface==6||Surface==7)){
        // The plate under somebody's coat. While it holds it throws thin cold splinters back at whoever shot; the round that breaks it brings the hot ones.
        const FVector Way=Ray.GetSafeNormal();const bool Gone=Surface==7;
        for(int k=0;k<(Gone?12:7);k++)Add(B,(FMath::VRand()*.85-Way*.62+FVector(0,0,.32))*FMath::FRandRange(150.f,Gone?760.f:520.f),FMath::FRandRange(.22f,Gone?.72f:.46f),FMath::FRandRange(.7f,Gone?2.9f:1.9f),Gone&&k%4?17:16);
        for(int k=0;k<3;k++)Add(B,(FMath::VRand()*.9-Way*.5)*FMath::FRandRange(500.f,1100.f),FMath::FRandRange(.05f,.1f),FMath::FRandRange(.35f,.7f),Gone?17:16);
        if(Gone)Add(B-Way*8,-Way*44+FVector(0,0,24),.4f,30.f,8);
        LightAt(B-Way*14,DW::C(Gone?0xFF8A34:0x7FE6FF),Gone?42000.f:15000.f,Gone?420.f:240.f,Gone?.1f:.05f);
        return;
    }
    if(Effect==19){
        const FVector Way=Ray.GetSafeNormal();const double Size=Ray.Size();
        if(Surface==1){Add(A,Way,.075f,float(Size),10);return;}          // a lens that looks at whoever sees it
        // A note out of an organ pipe: a bell of cold air at its mouth, rings of dust shaken loose all along the way, and a wall that lets go of its plaster.
        for(int k=0;k<14;k++)Add(A+Way*FMath::FRandRange(4.f,40.f),(Way+FMath::VRand()*.42)*FMath::FRandRange(300.f,1500.f),FMath::FRandRange(.16f,.46f),FMath::FRandRange(12.f,30.f),18);
        const int Rings=FMath::Clamp(int(Size/210),2,18);
        for(int j=0;j<Rings&&Cinders.Num()<420;j++){
            const FVector P=A+Ray*((j+.5)/Rings),X=FVector(-Way.Y,Way.X,0).GetSafeNormal(),Y=Way^X;
            for(int k=0;k<4;k++){const float T0=PI*.5f*k+FMath::FRandRange(0.f,1.5f);const FVector Out=X*FMath::Cos(T0)+Y*FMath::Sin(T0);Add(P+Out*9,Out*FMath::FRandRange(90.f,190.f)+Way*FMath::FRandRange(120.f,360.f),FMath::FRandRange(.22f,.52f),FMath::FRandRange(8.f,17.f),k%4?18:8);}
        }
        for(int k=0;k<7;k++)Add(B-Way*8,-Way*FMath::FRandRange(40.f,260.f)+FMath::VRand()*170,FMath::FRandRange(.4f,.95f),FMath::FRandRange(26.f,60.f),8);
        for(int k=0;k<15&&Cinders.Num()<470;k++)Add(B-Way*3,(FMath::VRand()-Way*.8)*FMath::FRandRange(120.f,560.f),FMath::FRandRange(.35f,1.1f),FMath::FRandRange(.7f,2.8f),k%3?14:3);
        return;
    }
    if(Effect==14){
        // A flare that burns: a red star, smoke with its light in it, grey smoke above that, sparks that fall. Surface 1 hangs in the sky and is larger, 2 is the green one of a machine that had somebody in it.
        if(Cinders.Num()>400)return;const float L=Surface==1?2.3f:Surface==2?.8f:1.f;const int Hot=Surface==2?21:7;
        Add(A,FVector(0,0,10),.10f,FMath::FRandRange(12.f,18.f)*L,Hot);
        Add(A+FVector(0,0,5*L),FMath::VRand()*14+FVector(0,0,FMath::FRandRange(55.f,95.f)*L),.42f,9.f*L,Hot);
        if(FMath::RandBool())Add(A+FVector(0,0,12*L),FMath::VRand()*18+FVector(8,0,FMath::FRandRange(60.f,105.f)),FMath::FRandRange(1.3f,2.1f),17.f*L,8);
        for(int k=0;k<2;k++)Add(A,(FMath::VRand()+FVector(0,0,.9))*FMath::FRandRange(60.f,240.f),FMath::FRandRange(.25f,.8f),FMath::FRandRange(.3f,.75f),k?4:Surface==2?5:2);
        return;
    }
    if(Effect==15){
        // Cold mist out of a healing can. It comes out thin and fast, and hangs for a moment where it went.
        if(Cinders.Num()>420)return;const FVector Way=Ray.GetSafeNormal();
        for(int k=0;k<3;k++)Add(A+Way*(2+5*k),Way*FMath::FRandRange(70.f,170.f)+FMath::VRand()*18,FMath::FRandRange(.28f,.62f),FMath::FRandRange(4.f,8.f)+3*k,18);
        return;
    }
    if(Effect==16){
        // The PRISM. 0 and 1: out of the glass, amber splinters in every direction the shutter leaves open, no smoke. 2: where the light meets a wall it breaks a second time.
        const FVector Way=Ray.GetSafeNormal();const bool Out=Surface<2;const double Close=Surface==1?.18:.62;
        for(int k=0;k<(Surface==0?16:Surface==1?9:3);k++)Add(Out?A+Way*2:B-Way*3,(FMath::VRand()*(Out?Close:.9)+Way*(Out?1.:-.55)+FVector(0,0,Out?.05:.3))*FMath::FRandRange(Out?380.f:140.f,Out?1150.f:560.f),FMath::FRandRange(.14f,Out?.42f:.5f),FMath::FRandRange(.5f,Out?1.7f:1.3f),19);
        if(Out){
            Add(A+Way*3,Way*40,.05f,Surface?34.f:52.f,10);LightAt(A+Way*60,DW::C(0xFFAE3A),Surface?90000.f:130000.f,Surface?700.f:1050.f,.10f);
            // The line lights the room it goes through, and what it meets bursts.
            if(Surface==1){
                const double Long=Ray.Size();if(Long>900)LightAt(A+Ray*.45,DW::C(0xFFAE3A),70000.f,900.f,.16f);
                LightAt(B-Way*30,DW::C(0xFFC060),95000.f,760.f,.18f);Add(B-Way*6,Way*-30,.09f,float(FMath::Clamp(26+Long*.006,26.,70.)),10);
                for(int k=0;k<12;k++)Add(B-Way*4,(FMath::VRand()-Way*.7+FVector(0,0,.35))*FMath::FRandRange(160.f,620.f),FMath::FRandRange(.22f,.7f),FMath::FRandRange(.6f,1.6f)*float(1+Long*.0003),19);
            }
        }
        else if(FMath::RandBool())LightAt(B-Way*20,DW::C(0xFFAE3A),26000.f,320.f,.08f);
        return;
    }
    if(Effect==17){
        // Copper that burns. Surface as Arsenal::Burns: a small flame, one that lights a room, one that leaves a line in the air. A star at the muzzle, a tongue
        // ahead of it, drops of burning metal that fall and bounce no more, and green light on everything around.
        const FVector Way=Ray.GetSafeNormal();const float L=Surface>=3?1.f:Surface==2?.70f:.40f;
        Add(A+Way*6,Way*50,.030f+.030f*L,FMath::FRandRange(46.f,62.f)*L,9);
        Add(A+Way*(8+15*L),Way*520*L,.036f+.032f*L,FMath::FRandRange(24.f,34.f)*L,9);
        for(int k=0,N=int(3+15*L);k<N;k++)Add(A+Way*4,(FMath::VRand()*FMath::FRandRange(.12f,.62f)+Way*FMath::FRandRange(.5f,1.5f)+FVector(0,0,.10))*FMath::FRandRange(260.f,1150.f)*(.55f+.45f*L),FMath::FRandRange(.09f,.18f+.34f*L),FMath::FRandRange(.30f,.62f+.6f*L),k%4?5:4);
        if(Surface>1){Add(A+Way*14,Way*120+FVector(0,0,44),.30f+.22f*L,8+13*L,8);for(int k=0;k<2;k++)Add(A+Way*10,FMath::VRand()*60+Way*70+FVector(0,0,52),.5f+.3f*L,6+8*L,8);}
        LightAt(A+Way*(30+30*L),DW::C(0x3CFF88),(Surface>=3?150000.f:Surface==2?88000.f:30000.f),(Surface>=3?1150.f:Surface==2?860.f:460.f),.045f+.055f*L);
        return;
    }
    if(Effect==18){
        // A thing strikes something, or ends. 0 dust, 1 wood, 2 glass, 3 iron on something hard; 4 boards burst, 5 glass bursts; 6 a gas bottle goes up, 7 a cloud of powder.
        const FVector Way=Ray.GetSafeNormal();const double Size=Ray.Size();
        if(Surface==8){
            // The winch fires: cold air out of the bottle, a few red sparks, and the light of them on the arm.
            for(int k=0;k<8;k++)Add(A+Way*FMath::FRandRange(1.f,8.f),(Way+FMath::VRand()*.34)*FMath::FRandRange(70.f,430.f),FMath::FRandRange(.13f,.34f),FMath::FRandRange(3.f,8.f),18);
            for(int k=0;k<9;k++)Add(A,(Way+FMath::VRand()*.42)*FMath::FRandRange(240.f,900.f),FMath::FRandRange(.08f,.24f),FMath::FRandRange(.25f,.6f),k%4?2:4);
            LightAt(A+Way*12,DW::C(0xFF4A22),52000.f,300.f,.06f);
            return;
        }
        if(Surface==10){
            // The boiler lets go: white and loud, and the fire behind it makes it green.
            for(int k=0;k<4&&Cinders.Num()<440;k++)Add(A+FMath::VRand()*2,(Way+FMath::VRand()*.22)*FMath::FRandRange(260.f,900.f),FMath::FRandRange(.35f,.95f),FMath::FRandRange(6.f,13.f),18);
            if(Cinders.Num()<430&&FMath::FRandRange(0.f,1.f)<.3f)Add(A+Way*12,(Way+FMath::VRand()*.5)*FMath::FRandRange(60.f,170.f),FMath::FRandRange(.14f,.34f),FMath::FRandRange(.10f,.22f),5);      // small and slow: it is an arm's length from the eye
            LightAt(A+Way*20,DW::C(0x6CFFAE),24000.f,340.f,.07f);
            return;
        }
        if(Surface==9){
            // A hot muzzle smokes on for a while: one thin thread, wisp behind wisp.
            if(Cinders.Num()<430)Add(A+FMath::VRand()*.5,Ray+FMath::VRand()*3.5,FMath::FRandRange(.55f,1.05f),FMath::FRandRange(.7f,1.35f),18);
            return;
        }
        if(Surface==6||Surface==7){
            const bool Fire=Surface==6;
            if(Fire){
                Add(A,FVector(0,0,20),.07f,420.f,10);for(int k=0;k<4;k++)Add(A+FMath::VRand()*30,FMath::VRand()*150+FVector(0,0,120),FMath::FRandRange(.14f,.24f),FMath::FRandRange(210.f,300.f),22);
                for(int k=0;k<9;k++)Add(A+FMath::VRand()*20,(FMath::VRand()+FVector(0,0,.25))*FMath::FRandRange(240.f,760.f),FMath::FRandRange(.18f,.44f),FMath::FRandRange(80.f,170.f),22);
                for(int k=0;k<26;k++)Add(A,(FMath::VRand()+FVector(0,0,.3))*FMath::FRandRange(500.f,1900.f),FMath::FRandRange(.25f,1.1f),FMath::FRandRange(.8f,2.4f),k%3?2:4);
                for(int k=0;k<8;k++)Add(A,(FMath::VRand()+FVector(0,0,.5))*FMath::FRandRange(260.f,900.f),FMath::FRandRange(.7f,1.5f),FMath::FRandRange(2.f,5.f),3);
                LightAt(A+FVector(0,0,40),DW::C(0xFF9A3C),900000.f,2300.f,.34f);
            }else LightAt(A,DW::C(0xE8F0FF),60000.f,600.f,.08f);
            // The ring over the floor, and what hangs in the air afterwards. The powder is white and stays longer.
            for(int k=0;k<(Fire?14:22)&&Cinders.Num()<460;k++){const float T0=2*PI*k/(Fire?14:22);const FVector Out(FMath::Cos(T0),FMath::Sin(T0),FMath::FRandRange(0.f,.5f));Add(A+Out*20,Out*FMath::FRandRange(Fire?420.f:160.f,Fire?900.f:420.f),FMath::FRandRange(Fire?.6f:.9f,Fire?1.3f:2.f),FMath::FRandRange(Fire?70.f:60.f,Fire?130.f:120.f),Fire?8:18);}
            return;
        }
        if(Surface==4||Surface==5){
            const bool Glass=Surface==5;for(int k=0;k<(Glass?26:22);k++)Add(A+FMath::VRand()*FMath::Min(Size*.6,34.),(FMath::VRand()+FVector(0,0,.45))*FMath::FRandRange(120.f,620.f),FMath::FRandRange(.45f,1.2f),FMath::FRandRange(Glass?.6f:1.2f,Glass?2.2f:5.4f),Glass?16:k%3?3:0);
            for(int k=0;k<4;k++)Add(A+FMath::VRand()*16,FMath::VRand()*70+FVector(0,0,50),FMath::FRandRange(.4f,.8f),FMath::FRandRange(24.f,44.f),8);
            if(Glass)LightAt(A,DW::C(0x9FD8FF),26000.f,260.f,.05f);
            return;
        }
        // Size of the ray: how hard it was.
        const int N=FMath::Clamp(int(Size*.32),2,13);
        for(int k=0;k<N;k++)Add(A+Way*2,(FMath::VRand()*.9+Way*.8+FVector(0,0,.25))*FMath::FRandRange(90.f,Surface==3?760.f:380.f),FMath::FRandRange(.16f,Surface==3?.5f:.9f),FMath::FRandRange(.5f,Surface==1?2.6f:Surface==3?1.1f:1.5f),Surface==1?(k%3?3:0):Surface==2?16:Surface==3?(k%2?4:2):0);
        for(int k=0;k<(Surface==0?4:2);k++)Add(A+Way*4,Way*FMath::FRandRange(20.f,90.f)+FMath::VRand()*40+FVector(0,0,22),FMath::FRandRange(.35f,.7f),FMath::FRandRange(16.f,30.f)+float(Size)*.4f,8);
        if(Surface==3)LightAt(A+Way*8,DW::C(0xFFB060),float(Size)*1100,260.f,.05f);
        return;
    }
    if(Effect==13){
        // Behind the heel of somebody who slides: dust, chips, on iron a few sparks, snow in snow. The surface is Ear::EFloor.
        const bool Iron=Surface==3||Surface==4,Snow=Surface==5;const FVector Back=Ray*.35;
        if(!Snow)Add(A+FMath::VRand()*6,Back+FVector(0,0,34)+FMath::VRand()*30,.42f,22.f,8);
        for(int k=0;k<(Iron||Snow?5:3);k++)Add(A,Back*FMath::FRandRange(.5f,1.9f)+FVector(0,0,FMath::FRandRange(40.f,190.f))+FMath::VRand()*70,FMath::FRandRange(.18f,.42f),FMath::FRandRange(.4f,Iron?.8f:1.7f),Iron?(k%2?4:2):Snow?1:3);
        return;
    }
    if(Effect==5){
        // The forward velocity and the lifetime end the fire at the actual blocking trace.
        if(Cinders.Num()>334)return;
        const float Span=Ray.Length();
        if(Span<1)return;
        const float T=FMath::Clamp(Span/4100.f,.063f,.49f);
        for(int i=0;i<4;i++){
            const FVector V=Ray/T+FMath::VRand()*FMath::FRandRange(40.f,210.f);
            Add(A,V,T*FMath::FRandRange(.84f,1.f),FMath::FRandRange(44.f,96.f),22);
        }
        Add(A,Ray/T+FMath::VRand()*60,T*.5f,30,22);                 // the hot core
        Add(B,FVector(0,0,157)+FMath::VRand()*100,.62f,125,8);
        Add(B,FVector(0,0,190)+FMath::VRand()*210,FMath::FRandRange(.20f,.38f),FMath::FRandRange(90.f,150.f),22);      // it spreads over what it meets and climbs
        Add(B,FVector(0,0,242)+FMath::VRand()*265,.44f,2.6f,0);
        return;
    }
    if(Effect==6){
        Add(B,FVector(0,0,7),.155f,67,11);
        return;
    }
    if(Effect==7){
        for(int j=0;j<3;j++)Add(A,FVector(0,0,42)+FMath::VRand()*85,.41f,57,8);
        return;
    }
    if(Effect==8){
        // A ring that rolls outward along the ground. Surface 1: the small one of a kettledrum.
        const float Long=Surface==1?.46f:1.f;
        for(int j=0;j<34&&Cinders.Num()<470;j++){
            const float T0=2*PI*j/34+FMath::FRandRange(-.06f,.06f);
            const FVector Way(FMath::Cos(T0),FMath::Sin(T0),0);
            Add(A+Way*70,Way*FMath::FRandRange(1130.f,1290.f)+FVector(0,0,FMath::FRandRange(6.f,46.f)),FMath::FRandRange(.62f,.86f)*Long,FMath::FRandRange(38.f,64.f)*(Surface==1?.8f:1.f),8);
            if(j%3==0)Add(A+Way*50,Way*FMath::FRandRange(700.f,1500.f)+FVector(0,0,FMath::FRandRange(120.f,420.f)),.6f,FMath::FRandRange(1.f,2.6f),j%2?3:0);
        }
        return;
    }
    const bool Mark=Effect==12,Burst=Effect>=3&&!Mark;                  // 12: only what happens where it lands
    if(!Burst&&!Mark&&Ray.Size()>2){
        const float Time=Effect==2?.085f:.032f;
        if(Effect==2)Add(A,Ray/Time,Time,1.28f,Effect);
        else if(Ray.Size()>220){
            const FVector Exit=Ray.GetSafeNormal();
            // Short exposure of expanding gas, followed by a detached slow wisp.
            // Every accepted shot gets one hot frame even on a slow renderer.
            const float Puff=(Effect==1?1.44f:1.f)*FMath::FRandRange(.54f,.95f);
            const auto Port=A+Exit*4.5;
            Add(Port,Exit*207.+FVector(0,FMath::FRandRange(-54.f,54.f),25),.019f,9.8f*Puff,6);
            Add(Port+Exit*5.,Exit*273.+FVector(0,FMath::FRandRange(-83.f,83.f),64),.029f,15.7f*Puff,7);
            Add(A+Exit*12.,Exit*114.+FVector(0,FMath::FRandRange(-17.f,22.f),53),.277f,10.8f*Puff,8);
        }
    }
    if(!Surface&&!Burst)return;
    const FVector Point=Burst?A:B-Ray.GetSafeNormal()*8.;
    const bool Steel=Surface==3;
    if(Surface==4&&!Burst){
        // A robe takes the round: dust beaten out of old cloth, and a few embers from what burns inside.
        const FVector Way=Ray.GetSafeNormal();
        Add(Point,-Way*70+FVector(0,0,34),.34f,34.f,8);Add(Point+Way*22,Way*190+FVector(0,0,26),.42f,30.f,8);
        for(int j=0;j<7;j++)Add(Point,(FMath::VRand()*.8-Way*.5+FVector(0,0,.5))*FMath::FRandRange(120.f,460.f),FMath::FRandRange(.2f,.5f),FMath::FRandRange(.5f,1.5f),4);
        LightAt(Point,DW::C(0xFF7A30),9000.f,150.f,.06f);
        return;
    }
    if(Steel){
        Add(Point,FVector::ZeroVector,.106f,103,10);
        Add(Point,FVector(0,0,8),.158f,67,11);
        Add(Point,FVector(12,-4,85),.56f,114,8);
        // Light beyond the bright lens. Throw hot fragments across the surface, then down.
        FVector Across,Along;
        const FVector Front=Ray.GetSafeNormal();
        Front.FindBestAxisVectors(Across,Along);
        const float Spin=FMath::FRandRange(-PI,PI);
        for(int j=0;j<7;j++){
            const float A0=Spin+2*PI*j/7+FMath::FRandRange(-.29f,.29f);
            const FVector Eject=Across*FMath::Cos(A0)+Along*FMath::Sin(A0);
            const FVector V=Eject*FMath::FRandRange(777.f,1490.f)-Front*FMath::FRandRange(203.f,481.f);
            Add(Point-Front*11.,V,FMath::FRandRange(.148f,.286f),FMath::FRandRange(9.f,17.f),10);
        }
        LightAt(Point,DW::C(0xFFA339),140000,490,.085f);
        if(FParse::Param(FCommandLine::Get(),TEXT("CrownTest")))UE_LOG(LogTemp,Display,TEXT("CROWN armor hit sparks"));
    }
    if(!Burst&&Surface&&!Steel&&Cinders.Num()<455){
        auto Push=Ray.GetSafeNormal();
        if(Surface==1){
            Add(Point+FVector(0,0,8),FVector(0,0,64)-Push*16,.53f,49.f,8);
            Add(Point+FVector(0,0,9),FVector(0,FMath::FRandRange(-51.f,51.f),109)+Push*69,.32f,35.f,8);
        }else if(Surface==2){
            Add(Point-Push*5,FVector(0,0,49)-Push*19,.36f,25.f,8);
            Add(Point-Push*4,FVector::ZeroVector,.047f,27.f,10);
            FVector Across,Along;
            Push.FindBestAxisVectors(Across,Along);
            for(int j=0;j<4;j++){
                const float Angle=FMath::FRandRange(-PI,PI);
                const auto Dir=Across*FMath::Cos(Angle)+Along*FMath::Sin(Angle);
                Add(Point-Push*5,Dir*FMath::FRandRange(516.f,935.f)-Push*214+FVector(0,0,138),.084f+j*.026f,FMath::FRandRange(8.f,16.f),10);
            }
            LightAt(Point-Push*12,DW::C(0xFFAF61),23500.f,173.f,.068f);
        }
    }
    if(Effect==3&&Surface==8){
        // A guard bursts indoors: one flash in its chest, embers that fall and go out, ash and steam that stay in the air.
        Add(A,FVector::ZeroVector,.07f,64,10);
        for(int i=0;i<5;i++)Add(A+FMath::VRand()*12,FMath::VRand()*70+FVector(0,0,48),FMath::FRandRange(.7f,1.3f),FMath::FRandRange(34.f,62.f),8);
        for(int i=0;i<2;i++)Add(A,FMath::VRand()*40+FVector(0,0,90),.6f,44,18);
        for(int k=0;k<34;k++)Add(A,(FMath::VRand()+FVector(0,0,.5))*FMath::FRandRange(90.f,620.f),FMath::FRandRange(.25f,.95f),FMath::FRandRange(.35f,1.1f),k%4?2:k%8?4:3);
        return;
    }
    if(Burst){
        if(Effect!=4||Surface!=1)Add(A,FVector::ZeroVector,.215f,Effect==4?210:366,10);         // not in the eyes of whoever it happens to
        for(int i=0;i<7;i++)Add(A,FMath::VRand()*264+FVector(0,0,98),.88f,207,8);
    }
    for(int k=0;k<(Burst?44:Steel?12:Surface==2?8:4);++k){
        FVector V=(FMath::VRand()+FVector(0,0,.39)-(Burst?FVector::ZeroVector:Ray.GetSafeNormal()*.54))*FMath::FRandRange(139.f,Burst?912.f:Steel?1150.f:364.f);
        const bool Stone=Surface==1?k>1:!Steel&&k%5==0;
        int Type=Effect==4?k%4?17:16:Stone?3:Steel&&k%3==1?4:0;
        Add(Point,V,FMath::FRandRange(.14f,Burst?.79f:Steel?.46f:.32f),FMath::FRandRange(.39f,Stone?2.3f:Steel?2.7f:1.04f),Type);
    }
}

// The rounds themselves: a short bright line that really travels from the muzzle to where it lands.
void ADistrict::Streak(FVector From,FVector To,float Speed,int Kind,float Stay){
    if(GetNetMode()==NM_DedicatedServer||!FApp::CanEverRender()||Speed<=0)return;
    const FVector Ray=To-From;const float Long=float(Ray.Size());if(Long<(Stay>0?60:260)||Streaks.Num()>90)return;
    if(!Shards[0])Emit(FVector::ZeroVector,FVector::ZeroVector,0,0);
    Streaks.Add({From,Ray/Long,Long,Speed,0.f,uint8(Kind),Stay});SetActorTickEnabled(true);
}
// What a round leaves in a wall. The oldest marks go when there are too many.
void ADistrict::Scar(FVector At,FVector Normal,int Surface){
    if(GetNetMode()==NM_DedicatedServer||!FApp::CanEverRender()||!Shards[13])return;
    const FQuat Out=FRotationMatrix::MakeFromZ(Normal).ToQuat()*FQuat(FVector::UpVector,FMath::FRandRange(0.f,6.28f));const float Size=FMath::FRandRange(.8f,1.25f);
    auto Press=[&](int Kind,double Wide,double Long,double Deep){
        auto* M=Shards[Kind];const int32 i=ScarSlot[Kind-13]++%110;const FTransform Pose(Out,At+Normal*.05,FVector(Wide,Long,Deep)*Size*.01);
        if(i>=M->GetInstanceCount())M->AddInstance(Pose,true);else M->UpdateInstanceTransform(i,Pose,true,true,true);
    };
    // A flat dome sits on the wall like chipped plaster, a darker one in it like a hole.
    if(Surface==2){Press(15,3.4,3.1,.22);Press(13,1.5,1.4,.34);}else{Press(14,6.4,5.2,.26);Press(13,2.1,1.9,.42);}
}
void ADistrict::Cut(FVector At){
    FStreak* Best=nullptr;double Least=70;
    for(auto& S:Streaks){const double Along=(At-S.From)|S.Way,Off=FVector::Dist(S.From+S.Way*Along,At);if(Along>0&&Along<S.Long&&Off<Least){Least=Off;Best=&S;}}
    if(Best)Best->Long=float((At-Best->From)|Best->Way);
}
void ADistrict::Dust(FVector Lamp,FVector Way,float Light)
{
    if(GetNetMode()==NM_DedicatedServer||!FApp::CanEverRender())return;
    if(!Shards[0])Emit(FVector::ZeroVector,FVector::ZeroVector,-1,0);                 // only the pool
    DustLamp=Lamp;DustWay=Way;DustLight=Light;SetActorTickEnabled(true);
}
void ADistrict::Tick(float Delta)
{
    Super::Tick(Delta);
    bool ActiveLight=false;
    for(int j=0;j<6;j++)if(LightLife[j]>0){
        auto* Lamp=LightPool[j].Get();
        const float Old=LightLife[j];
        LightLife[j]=FMath::Max(0.f,Old-Delta);
        Lamp->SetIntensity(Lamp->Intensity*LightLife[j]/Old);
        ActiveLight=true;
    }
    if(!Shards[0])return;
    int Used[23]={};
    auto* Cam=UGameplayStatics::GetPlayerCameraManager(this,0);
    FVector Eye=Cam?Cam->GetCameraLocation():FVector::ZeroVector;
    if(Gale)Gale->Update(Delta,GetWorld()->GetTimeSeconds(),Eye);
    auto Draw=[&](int Kind,FVector P,FRotator Turn,FVector Scale){
        auto* M=Shards[Kind];const int i=Used[Kind]++;
        const FTransform Pose(Turn,P,Scale*.01);
        if(i==M->GetInstanceCount())M->AddInstance(Pose,true);
        else M->UpdateInstanceTransform(i,Pose,true,false,true);
    };
    auto Card=[&](int Kind,FVector P,float Size,float Angle){
        // Smoke that drifts into the eye thins out instead of blinding it. The mist of a healing can is made at arm's length and may come closer.
        const bool Own=Kind==18;const float Off=float(FVector::Dist(Eye,P)),Room=FMath::Clamp((Off-(Own?13.f:24.f))/(Own?12.f:40.f+Size*.55f),0.f,1.f);
        if(Room<=.02f)return;
        Size*=Room;
        FQuat Facing=FQuat::FindBetweenNormals(FVector::UpVector,(Eye-P).GetSafeNormal());
        Draw(Kind,P,(Facing*FQuat(FVector::UpVector,Angle)).Rotator(),FVector(Size,Size,1.));
    };
    // A tongue of fire looks at the eye and lies along its flight. The third size of the card is free, so it carries what the material has to know: which tongue it is, and how old.
    auto Tongue=[&](int Kind,FVector P,const FVector& Fly,float Wide,float Long,float Old,int Which){
        const FVector To=Eye-P;const float Off=float(To.Size()),Room=FMath::Clamp((Off-24.f)/(40.f+Wide*.55f),0.f,1.f);
        if(Room<=.02f)return;
        const FVector Face=To/Off,Flat=Fly-Face*(Fly|Face);const double Speed=Fly.Size(),Seen=Speed>1?Flat.Size()/Speed:0;      // flying at the eye it is as round as it is wide
        const FQuat Facing=FQuat::FindBetweenNormals(FVector::UpVector,Face);const FVector Own=Facing.UnrotateVector(Flat);
        Draw(Kind,P,(Facing*FQuat(FVector::UpVector,Seen>.02?FMath::Atan2(Own.Y,Own.X):0.)).Rotator(),FVector(FMath::Lerp(double(Wide),double(Long),Seen)*Room,Wide*Room,(Which+.05+.9*FMath::Clamp(Old,0.f,1.f))*100));
    };
    for(int n=Flights.Num()-1;n>=0;n--){
        auto& F=Flights[n];float Start=F.Time;F.Time+=Delta;
        const float T=F.Time,H=F.Rise,Drift=FMath::Min(1.f,H/1500.f);
        if(T>5.8f){Flights.RemoveAtSwap(n);continue;}
        auto Place=[&](float S){
            float A=FMath::Clamp(S/1.27f,0.f,1.f);
            return F.Origin+FVector(43.*S*Drift,24.*FMath::Sin(2.7*S)*Drift,H*(2*A-A*A)-FMath::Max(0.f,S-1.27f)*86.f*Drift);
        };
        const auto Core=Place(T);
        const float Life=FMath::Min(1.f,(5.8f-T)*1.6f),Size=(F.Royal?39:20)*Life;
        Draw(5,Core,FRotator::ZeroRotator,FVector(Size));
        Card(9,Core,Size*(4.2+.5*FMath::Sin(10*T)),T*1.7f);
        for(int j=1;j<=21;j++){
            float Past=T-.022f*j;
            if(Past<0)break;
            FVector P=Place(Past),Path=Place(Past+.022f)-P;
            double D=Size*(1.-j/22.)*.39;
            Draw(5,P+.5*Path,Path.Rotation(),FVector(Path.Size()*1.37+D,D,D));
        }
        if(int(T*32)!=int(Start*32)&&Cinders.Num()<464){
            Cinders.Add({Core,FMath::VRand()*125+FVector(0,0,-74),.0f,.68f,5.5f,5});
            Cinders.Add({Core,FVector(64,21,16),.0f,1.31f,86.f,8});
        }
        if(T>=1.27f&&Start<1.27f){
            ChoirMix::Signal(this,Core,true,false,F.Royal);
            LightAt(Core,DW::C(0x55FFB3),F.Royal?2400000.f:1150000.f,H+900.f,.43f);
            for(int i=0;i<9&&Cinders.Num()<430;i++){
                Cinders.Add({Core,FMath::VRand()*205+FVector(80,0,86),0,1.7f,82,8});
            }
            for(int j=0;j<38&&Cinders.Num()<475;j++){
                auto V=FMath::VRand()*FMath::FRandRange(540.f,975.f);
                Cinders.Add({Core,V,0,.98f,12.f,5});
                Cinders.Add({Core,V,0,.68f,92.f,9});
            }
        }
    }
    for(int n=Streaks.Num()-1;n>=0;n--){
        // As long as the shutter was open: what one sees of a round is the way it went in a hundredth of a second.
        auto& S=Streaks[n];
        if(S.Stay>0){
            // Light that stands: at once from end to end, white in the middle, and it dies thinner and thinner.
            const double Left=1-S.Age/S.Stay;
            if(Left<=0){
                // The long line does not fade, it breaks: along its whole length splinters of light stand in the air for a blink, and fall like glass.
                if(S.Stay>.2f)for(double d=FMath::FRandRange(50.,90.);d<S.Long&&Cinders.Num()<400;d+=FMath::Clamp(d*.05,26.,240.)*FMath::FRandRange(.7,1.3))
                    Cinders.Add({S.From+S.Way*d+FMath::VRand()*2.5,FMath::VRand()*FMath::FRandRange(15.f,85.f)+S.Way*55,0,FMath::FRandRange(.42f,1.05f),FMath::FRandRange(.55f,1.5f)*float(1+d*.0006)*(S.Kind==5?.62f:1.f),uint8(S.Kind==5?5:19)});
                Streaks.RemoveAtSwap(n,1,EAllowShrinking::No);continue;
            }
            S.Age+=Delta;
            if(S.Kind==5){
                // Burning copper is no ray: a crooked thread that frays and wanders apart while it dies.
                FVector Across,Over;S.Way.FindBestAxisVectors(Across,Over);const int N=FMath::Clamp(int(S.Long/170),3,22);FVector Was=S.From;
                for(int j=1;j<=N;j++){
                    const double T=double(j)/N,Loose=j==N?0.:(1.1+11*(1-Left))*FMath::Min(1.,3.5*T);
                    const FVector Now=S.From+S.Way*(S.Long*T)+Across*(Loose*FMath::Sin(j*12.9898+S.From.X))+Over*(Loose*FMath::Sin(j*7.233+S.From.Y)+7*(1-Left)*(1-Left)*T);
                    const FVector Piece=Now-Was,Mid=(Now+Was)*.5;const double Away=FVector::Dist(Eye,Mid),Wide=FMath::Clamp(Away*.0016,.42,3.6)*FMath::Pow(Left,1.3)*FMath::Min(1.,Away/60);
                    Draw(5,Mid,Piece.Rotation(),FVector(Piece.Size()*1.02,Wide,Wide));if(Left>.45)Draw(4,Mid,Piece.Rotation(),FVector(Piece.Size()*.9,Wide*.34,Wide*.34));Was=Now;
                }
                continue;
            }
            const FVector P=S.From+S.Way*(S.Long*.5);const double Off=FMath::Max(60.,((Eye-S.From)-S.Way*((Eye-S.From)|S.Way)).Size()),Wide=FMath::Clamp(S.Long*.0011,.9,4.5)*FMath::Pow(Left,1.6)*FMath::Min(1.,Off/14);
            Draw(19,P,S.Way.Rotation(),FVector(S.Long,Wide,Wide));Draw(4,P,S.Way.Rotation(),FVector(S.Long,Wide*.42,Wide*.42));continue;
        }
        const double Head=double(S.Speed)*(S.Age+.004),Tail=FMath::Max(50.,Head-S.Speed*.0085);
        if(Tail>=S.Long){Streaks.RemoveAtSwap(n,1,EAllowShrinking::No);continue;}
        const double End=FMath::Min(double(S.Long),Head),Span=End-Tail;S.Age+=Delta;if(Span<4)continue;
        const FVector P=S.From+S.Way*(Tail+Span*.5);const double Off=FVector::Dist(P,Eye),Wide=FMath::Clamp(Off*.0011,.55,5.);
        Draw(S.Kind,P,S.Way.Rotation(),FVector(Span,Wide,Wide));
    }
    for(int n=Cinders.Num()-1;n>=0;n--){
        auto& C=Cinders[n];
        float T=C.Age;
        if(T>=C.Duration){Cinders.RemoveAtSwap(n,1,EAllowShrinking::No);continue;}
        double Fade=1.-T/C.Duration;
        FVector P=C.Origin+C.Speed*T,V=C.Speed;
        if(C.Kind==22){
            // Narrow where it comes out, wide and torn where it ends. Hot gas climbs.
            const float Old=T/C.Duration,Wide=C.Size*(.20f+.80f*FMath::Pow(Old,.7f));P.Z+=T*T*190.;
            Tongue(22,P,C.Speed+FVector(0,0,T*380.),Wide,Wide*float(FMath::Clamp(1.2+C.Speed.Size()*.00045,1.2,3.)),Old,1+int(FMath::Abs(C.Origin.X*7.13+C.Speed.Y*3.7+C.Speed.Z*1.9))%9);
        }else if(C.Kind==21){
            const float Old=T/C.Duration;Tongue(21,P,C.Speed,C.Size*(.75f+.5f*Old),C.Size*(1.25f+.9f*Old),Old,1+int(FMath::Abs(C.Origin.X*7.13+C.Speed.X*5.1+C.Speed.Y*3.7))%9);
        }else if(C.Kind==18){                                        // mist: it loses its speed at once and sinks
            // Only the thread from a hot muzzle goes up, and curls.
            const bool Wisp=C.Size<1.4f;
            P=C.Origin+C.Speed*((1.-FMath::Exp(-5.*T))*.2);if(Wisp){P.Z+=T*34;P.Y+=1.3*T*FMath::Sin(T*7+C.Origin.X);P.X+=1.1*T*FMath::Cos(T*5+C.Origin.Y);}else P.Z-=T*T*60;Card(18,P,C.Size*float(FMath::Sqrt(Fade)*(.7+2.4*(1.-Fade))),T*1.6f+C.Speed.Y*.05f);
        }else if(C.Kind>=6&&C.Kind<12){
            float S=C.Size*FMath::Pow(float(Fade),.47f);
            if(C.Kind==10&&C.Speed.SizeSquared()>10000){
                P.Z-=T*T*799.;
                const FVector Axis=C.Speed-FVector(0,0,T*1598.);
                const FVector Tail=Axis*.047*Fade;
                Draw(0,P-Tail*.5,Axis.Rotation(),FVector(Tail.Length(),S*.112,S*.112));
            }
            if(C.Kind==8){P.Y+=T*T*(93.+195.*FDistrictWind::Force(GetWorld()->GetTimeSeconds()));P.X-=T*T*57.;}
            if(C.Kind<=8){
                if(C.Duration<.036f)S*=1.17f;
                else {S*=.45f+3.1f*(1.f-Fade);P.Z+=T*T*182.;}
            }
            Card(C.Kind,P,S,T*2.7f+C.Speed.Y*.09f);
        }else{
            const bool Beam=C.Duration<.13f,Splint=C.Kind>=16&&!Beam,Chip=C.Kind==3||Splint;
            if(!Beam){P.Z-=T*T*575;V.Z-=T*1150;}
            double Width=C.Size*(Beam?1.:FMath::Sqrt(Fade));
            double L=Beam?FMath::Min(C.Kind==2?260.:163.,V.Length()*(C.Duration-T)):Splint?Width*2.7:Chip?Width*1.3:Width+V.Length()*.061*Fade;
            if(Beam)P+=V.GetSafeNormal()*L*.5;
            FRotator Turn=V.Rotation();
            if(Chip){Turn.Roll+=T*612;Turn.Yaw+=T*377;}
            Draw(C.Kind,P,Turn,FVector(L,Width,Splint?Width*.2:Chip?Width*.58:Width));
        }
        C.Age+=Delta;
    }
    const bool Dusty=DustLight>.02f;
    if(Dusty){
        // Every speck has its place in a box of air that repeats itself, four metres wide. So it stays where it is while one walks past it, and sinks and sways a little by itself.
        const double Wide=400,Now=GetWorld()->GetTimeSeconds();const FVector Mid=DustLamp+DustWay*195;
        auto Fold=[&](double V,double M){V=FMath::Fmod(V-M+Wide*.5,Wide);return M-Wide*.5+(V<0?V+Wide:V);};
        for(int k=0;k<1000;k++){
            const double Own=k*2.39996;FVector P(Fold(k*.7548777*Wide*37+Now*2.1,Mid.X),Fold(k*.5698403*Wide*41-Now*1.3,Mid.Y),Fold(k*.8191725*Wide*43-Now*(1.4+1.1*FMath::Frac(k*.317)),Mid.Z));
            FVector To=P-DustLamp;double Far=To|DustWay;if(Far<26||To.SizeSquared()>Far*Far*1.2)continue;      // most of them are in the dark
            P+=FVector(9*FMath::Sin(Now*.21+Own),9*FMath::Cos(Now*.17+Own*1.7),6*FMath::Sin(Now*.13+Own*.6));
            To=P-DustLamp;Far=To|DustWay;if(Far<26)continue;
            const double Side=FMath::Sqrt(FMath::Max(0.,To.SizeSquared()-Far*Far))/Far;if(Side>.44)continue;
            const FVector In=(P-Mid).GetAbs();const double Edge=1-FMath::SmoothStep(.36,.5,FMath::Max3(In.X,In.Y,In.Z)/Wide);
            // A speck turns: for a moment its flat side answers the lamp.
            const double Turn=.45+.55*FMath::Pow(.5+.5*FMath::Sin(Now*(.7+1.3*FMath::Frac(k*.713))+Own*3),3.),Light=DustLight*Edge*Turn*(1-FMath::SmoothStep(.17,.44,Side))*FMath::Min(1.5,26000/(Far*Far+9000));
            if(Light>.03)Card(20,P,float((.8+1.3*FMath::Pow(FMath::Frac(k*.531),3.))*FMath::Sqrt(Light)*(1+Far*.0042)),float(Own));
        }
        DustLight=0;                                             // the lamp says it again with the next picture
    }
    for(int k=0;k<23;k++){
        if(k>=13&&k<16)continue;                                 // the marks in the walls stay
        auto* M=Shards[k];int Old=M->GetInstanceCount();
        if(Old>Used[k]){TArray<int32> Drop;for(int j=Old-1;j>=Used[k];j--)Drop.Add(j);M->RemoveInstances(Drop,true);}
        if(Used[k])M->MarkRenderStateDirty();
    }
    if(!Gale&&!Dusty&&!ActiveLight&&!Cinders.Num()&&!Flights.Num()&&!Streaks.Num())SetActorTickEnabled(false);
}
