#include "Showcase.h"
#include "Relay.h"
#include "Crew.h"
#include "Forged.h"
#include "Arsenal.h"
#include "Palette.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

// The workshop is the boiler house: warm, dark, and nobody asks what one does there.
void FShowcase::Shot(FVector& At,FRotator& Turn,float& Lens){
    if(Site::Hospital){At=FVector(-2130,3080,158);Turn=FRotator(4,156,0);}
    else{At=FVector(0,0,14000);Turn=FRotator::ZeroRotator;}
    Lens=46;
}
void FShowcase::Build(ARelayPilot& Me){
    APawn* Who=Me.GetPawn();if(!Who)return;
    Root=NewObject<USceneComponent>(Who);Root->SetupAttachment(Who->GetRootComponent());Root->SetAbsolute(true,true,true);Root->RegisterComponent();
    for(int32 i=0;i<3;i++){
        auto* L=NewObject<USpotLightComponent>(Who);Lamps[i]=L;L->SetupAttachment(Who->GetRootComponent());L->SetAbsolute(true,true,true);
        L->SetIntensityUnits(ELightUnits::Candelas);L->SetAttenuationRadius(420);L->SetInnerConeAngle(i==1?26.f:22.f);L->SetOuterConeAngle(i==1?48.f:42.f);
        L->SetSourceRadius(i==0?16.f:9.f);L->SetVolumetricScatteringIntensity(0);L->SetLightColor(DW::C(i==0?0xFFDDB4:i==1?0xA9C8E6:0xFFC98A));L->SetIntensity(0);L->RegisterComponent();
    }
    if(!Site::Hospital){
        Wall=NewObject<UStaticMeshComponent>(Who);Wall->SetupAttachment(Who->GetRootComponent());Wall->SetAbsolute(true,true,true);
        Wall->SetStaticMesh(DW::Shape(0));Wall->SetCollisionEnabled(ECollisionEnabled::NoCollision);Wall->SetMaterial(0,DW::Surface(Who,0x35332F,2,6));Wall->RegisterComponent();
        FVector At;FRotator Turn;float Lens;Shot(At,Turn,Lens);Wall->SetWorldLocationAndRotation(At+Turn.RotateVector(FVector(330,0,0)),Turn);Wall->SetWorldScale3D(FVector(.2,16,11));
    }
}
void FShowcase::Dress(int32 Which){
    Gun=Which;Since=0;int32 n=0;const auto* Set=Forged::Of(Arsenal::Set(Which));const bool Fine=Set&&Forged::Piece(Set->Name,TEXT("Body"));
    auto Put=[&](UStaticMesh* Mesh,const FTransform& At)->UStaticMeshComponent*{
        if(!Mesh)return nullptr;
        if(!Parts.IsValidIndex(n)){auto* New=Crew::Hang(Root,nullptr);Parts.Add(New);}
        auto* P=Parts[n++];P->EmptyOverrideMaterials();P->SetStaticMesh(Mesh);P->SetRelativeTransform(At);P->SetVisibility(true);return P;
    };
    if(Fine){
        for(int32 i=0;i<Set->Num;i++){
            const auto& P=Set->Parts[i];auto* On=Put(Forged::Piece(Set->Name,P.Name),FTransform(P.Turn,P.At));
            if(On&&(!FCString::Strcmp(P.Name,TEXT("Witness"))||!FCString::Strcmp(P.Name,TEXT("Body"))))if(auto* Skin=Forged::Skin(On)){Skin->SetVectorParameterValue(TEXT("Core"),Set->Flame);Skin->SetScalarParameterValue(TEXT("Power"),1.f);}
        }
    }else{
        Put(Crew::Piece(Arsenal::Get(Which).Body),FTransform::Identity);Put(Crew::Piece(Arsenal::Get(Which).Mag),FTransform(Arsenal::Well));Put(Crew::Piece(TEXT("GunBolt")),FTransform(FRotator(0,180,0),Arsenal::Knob));
    }
    for(int32 i=n;i<Parts.Num();i++)Parts[i]->SetVisibility(false);
}
void FShowcase::Show(bool On){
    if(!Root)return;
    if(!On){for(auto* P:Parts)P->SetVisibility(false);Gun=-1;}
    for(auto* L:Lamps)if(L)L->SetVisibility(On);
    if(Wall)Wall->SetVisibility(On);
}
void FShowcase::Tick(ARelayPilot& Me,float D){
    const auto* R=Cast<ARunner>(Me.GetPawn());const bool On=Me.Screen==11&&R&&!R->Active;
    if(!On){if(Gun>=0)Show(false);return;}
    if(!Root)Build(Me);
    if(!Root)return;
    if(Gun!=Me.Looked){if(Gun<0)Show(true);Dress(Me.Looked);}
    Since+=D;
    // It hangs a good metre before the eye, barrel to the left, so that one looks at the side with the works. The hand turns it a little.
    FVector Eye;FRotator Turn;float Lens;Shot(Eye,Turn,Lens);
    float X=0,Y=0;int32 Wide=0,High=0;Me.GetViewportSize(Wide,High);
    const bool Hand=!Me.Pad&&!Me.Thumbs&&Wide>0&&High>0&&Me.GetMousePosition(X,Y);
    Lean=FMath::FInterpTo(Lean,Hand?FMath::Clamp(X/float(Wide)-.5f,-.5f,.5f):0.f,D,3.f);Tip=FMath::FInterpTo(Tip,Hand?FMath::Clamp(Y/float(High)-.5f,-.5f,.5f):0.f,D,3.f);
    const auto& G=Arsenal::Get(Gun);const float In=1-FMath::Pow(1-FMath::Clamp(Since/.5f,0.f,1.f),3.f);
    // The middle of the gun, stock and all, lies in the middle of what the list and the figures leave free, and every gun fills that. A long one is hung
    // up smaller, not further away: that looks the same, and there is no wall in the way.
    const double Front=G.Muzzle+6,Back=-31,Long=Front-Back,Far=150,Broad=2*Far*FMath::Tan(FMath::DegreesToRadians(Lens*.5)),Size=FMath::Min(1.,Broad*.41/Long);const FVector Middle((Front+Back)*.5,0,3.5);
    const FRotator Pose(-3+7*Tip+1.2f*FMath::Sin(Since*.43f),-90+(-16+15*FMath::Sin(Since*.31f)+64*Lean)*In+(1-In)*46,0);
    const FQuat Q=Turn.Quaternion()*Pose.Quaternion();
    const FVector At=Eye+Turn.RotateVector(FVector(Far,-.049*Broad,.070*Broad-(1-In)*7));
    Root->SetWorldLocationAndRotation(At-Q.RotateVector(Middle*Size),Q);Root->SetWorldScale3D(FVector(Size));
    const FVector From[]={FVector(-74,-62,96),FVector(66,84,70),FVector(-40,96,-46)};const float Power[]={62.f,58.f,16.f};
    for(int32 i=0;i<3;i++){const FVector P=At+Turn.RotateVector(From[i]);Lamps[i]->SetWorldLocationAndRotation(P,(At-P).Rotation());Lamps[i]->SetIntensity(Power[i]*(.25f+.75f*In)*Site::Glow());}
}
