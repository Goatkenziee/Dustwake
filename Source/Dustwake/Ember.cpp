#include "Ember.h"
#include "Relay.h"
#include "Palette.h"
#include "Earshot.h"
#include "EngineUtils.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Actor.h"

UEmber::UEmber(){PrimaryComponentTick.bCanEverTick=true;}
UEmber* UEmber::Strike(AActor* Owner,const FVector& At,float Seconds,bool Sky,bool Green){
    if(!Owner||!Owner->GetRootComponent()||Owner->GetNetMode()==NM_DedicatedServer||!FApp::CanEverRender())return nullptr;
    auto* E=NewObject<UEmber>(Owner);E->SetupAttachment(Owner->GetRootComponent());E->SetAbsolute(true,true,true);E->RegisterComponent();E->SetWorldLocation(At);E->Sky=Sky;E->Verdant=Green;
    E->Star=DW::Bit(E,2,FVector::ZeroVector,FVector(3.4),Green?0xCCFFE0:0xFFD9CC,true);E->Star->SetCastShadow(false);
    auto* L=NewObject<UPointLightComponent>(E);E->Glow=L;L->SetupAttachment(E);L->SetLightColor(DW::C(Green?0x74FFAC:0xFF2C12));L->SetAttenuationRadius(Sky?2600:1500);L->SetSourceRadius(3);L->SetCastShadows(false);L->RegisterComponent();
    E->Again(Seconds);return E;
}
void UEmber::Drop(const FVector& Way,double Ground){Going=Way;Low=Ground;Falls_=Once=true;}
void UEmber::Again(float Seconds){Age=Next=0;Span=Seconds;SetVisibility(true,true);SetComponentTickEnabled(true);Ear::Hiss(GetOwner(),GetComponentLocation(),Hiss,true);}
void UEmber::Quench(){
    Age=Span;if(Glow)Glow->SetIntensity(0);SetVisibility(false,true);SetComponentTickEnabled(false);Ear::Hiss(GetOwner(),GetComponentLocation(),Hiss,false);
}
void UEmber::OnComponentDestroyed(bool Whole){Ear::Hiss(GetOwner(),GetComponentLocation(),Hiss,false);Super::OnComponentDestroyed(Whole);}
// It flares up, burns restlessly, and sinks into itself in the last seconds.
float UEmber::Fierce() const{
    if(!Burns())return 0;
    const float In=FMath::Min(1.f,Age/.22f),Out=FMath::SmoothStep(0.f,1.f,FMath::Min(1.f,(Span-Age)/(Sky?1.2f:5.f)));
    return In*Out*(1+.45f*FMath::Exp(-Age*3.2f))*(.80f+.13f*FMath::Sin(Age*47)+.10f*FMath::Sin(Age*29.3f+1)+.07f*FMath::Sin(Age*83.7f+2));
}
void UEmber::TickComponent(float D,ELevelTick Type,FActorComponentTickFunction* Function){
    Super::TickComponent(D,Type,Function);Age+=D;if(!Burns()){Quench();if(Once)DestroyComponent();return;}
    if(Falls_){
        Going.Z-=981*D;FVector P=GetComponentLocation()+Going*D;
        if(P.Z<=Low){P.Z=Low;if(Going.Z<-150)Going=FVector(Going.X*.45,Going.Y*.45,-Going.Z*.24);else{Going=FVector::ZeroVector;Falls_=false;}}
        SetWorldLocation(P);
    }
    const float F=Fierce();const FVector At=GetComponentLocation();
    Star->SetRelativeScale3D(FVector((Sky?.085f:.034f)*(.7f+.5f*F)));Glow->SetIntensity((Sky?330000.f:Verdant?25000.f:86000.f)*F*Site::Glow());
    Glow->SetRelativeLocation(FVector(2*FMath::Sin(Age*31),2*FMath::Sin(Age*23+1),3));Ear::Hiss(GetOwner(),At,Hiss,true);
    if((Next-=D)>0)return;Next=Sky?.045f:.062f;
    for(TActorIterator<ADistrict> I(GetWorld());I;++I){I->Emit(At,At+FVector(0,0,1),14,Sky?1:Verdant?2:0);break;}
}
