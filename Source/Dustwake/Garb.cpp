#include "Relay.h"
#include "Crew.h"
#include "Forged.h"
#include "Components/SkeletalMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

// What a courier has on, in parts (Art/Milestone1/tailor.py cuts them). The coat carries the movement. Every other part is a mesh of its own on the same
// bones and follows it, so there is one pose to work out and not ten. What somebody has bought can be seen from afar:
// the plate on the chest, and for every size of the pack something more on it. The third is wider than the shoulders, the fourth taller than the head.
namespace{
struct FRag{const TCHAR* Set;const TCHAR* Name;int32 From,To,Plate;};    // with which sizes of the pack it is there, and with which plate (-1: with every one)
const FRag Rags[]={
    {TEXT("Courier"),TEXT("Head"),0,3,-1},{TEXT("Courier"),TEXT("Sleeves"),0,3,-1},{TEXT("Courier"),TEXT("Trousers"),0,3,-1},{TEXT("Courier"),TEXT("Boots"),0,3,-1},
    {TEXT("Courier"),TEXT("Harness"),0,3,-1},{TEXT("Courier"),TEXT("Pack"),0,3,-1},
    {TEXT("Courier"),TEXT("Pockets"),1,3,-1},{TEXT("Courier"),TEXT("Roll"),1,1,-1},{TEXT("Plates"),TEXT("Mattress"),2,3,-1},{TEXT("Plates"),TEXT("Stretcher"),3,3,-1},{TEXT("Courier"),TEXT("Wireless"),3,3,-1},
    {TEXT("Plates"),TEXT("Light"),0,3,0},{TEXT("Plates"),TEXT("Middle"),0,3,1},{TEXT("Plates"),TEXT("Heavy"),0,3,2},{TEXT("Plates"),TEXT("Bell"),0,3,3}};
// The box of the coat has to hold the whole courier: it decides whether any of the parts is drawn, and how finely.
constexpr float Roomy=3.f,Finer=1.45f;
}
void ARunner::PutOn(){
    auto* Lead=GetMesh();Garb.Reset();
    auto* Main=Forged::Body(TEXT("Courier"),TEXT("Torso"));
    if(!Main){                                               // not brought in yet: the older body, in one piece
        Main=Forged::Body(TEXT("Courier"),TEXT("Body"));if(!Main)Main=Crew::Body(TEXT("Courier"));
        Lead->SetSkeletalMeshAsset(Main);return;
    }
    for(int32 i=1;i<Main->GetLODNum();i++)if(auto* Level=Main->GetLODInfo(i))Level->ScreenSize=FPerPlatformFloat((i==1?.42f:.16f)*Finer);
    Lead->SetSkeletalMeshAsset(Main);Lead->SetBoundsScale(Roomy);
    auto* Skin=Forged::Skin(Lead);UMaterialInstanceDynamic* Iron=nullptr;int32 Found=0;
    for(const FRag& Rag:Rags){
        auto* Model=Forged::Body(Rag.Set,Rag.Name);USkeletalMeshComponent* Part=nullptr;
        if(Model){
            Part=NewObject<USkeletalMeshComponent>(this);Part->SetupAttachment(Lead);Part->SetSkeletalMeshAsset(Model);
            Part->bUseAttachParentBound=true;Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);Part->SetGenerateOverlapEvents(false);Part->SetCanEverAffectNavigation(false);
            Part->RegisterComponent();Part->SetLeaderPoseComponent(Lead);Found++;
            if(!FCString::Strcmp(Rag.Set,TEXT("Courier"))){if(Skin)Part->SetMaterial(0,Skin);}      // one skin for all of them: colour of the crew, lamp, dirt
            else if(Iron)Part->SetMaterial(0,Iron);else Iron=Forged::Skin(Part);                    // and one for what is worn over the coat
        }
        Garb.Add(Part);
    }
    if(Found<int32(UE_ARRAY_COUNT(Rags)))UE_LOG(LogTemp,Display,TEXT("GARB parts=%d of %d"),Found,int32(UE_ARRAY_COUNT(Rags)));
}
// The body can be seen or not, and with it whatever is worn.
void ARunner::Reveal(bool On){
    GetMesh()->SetVisibility(On,false);if(!Garb.Num())return;
    int32 Size=(Capacity-10)/2,Worn_=Coat;
    // In front of the mirror one sees what one would go in with.
    if(const auto* Pilot=Cast<ARelayPilot>(Controller);Pilot&&!Active&&Pilot->Screen&&Pilot->Profile){Size=Pilot->Profile->Pockets;Worn_=Pilot->Profile->Armor;}
    for(int32 i=0;i<Garb.Num();i++)if(auto* Part=Garb[i].Get()){
        const bool Has=On&&Size>=Rags[i].From&&Size<=Rags[i].To&&(Rags[i].Plate<0||Rags[i].Plate==Worn_);
        if(Part->IsVisible()!=Has)Part->SetVisibility(Has);
    }
}
