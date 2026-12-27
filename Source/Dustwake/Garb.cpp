#include "Relay.h"
#include "Crew.h"
#include "Forged.h"
#include "Components/SkeletalMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

// What a courier has on, in parts (Art/Milestone1/tailor.py cuts them). The coat carries the movement. Every other part is a mesh of its own on the same
// bones and follows it, so there is one pose to work out and not ten. What somebody has bought can be seen from afar:
// the plate on the chest, and for every size of the pack something more on it. The third is wider than the shoulders, the fourth taller than the head.
// The pouches at its sides and the wireless on one of them are always there: nobody sees the cloth under them, so the workshop leaves it out.
namespace{
struct FRag{const TCHAR* Set;const TCHAR* Name;int32 From,To,Plate;};    // with which sizes of the pack it is there, and with which plate (-1: with every one)
const FRag Rags[]={                                        // the sixth to the eleventh are the pack and what is strapped to it: see Lays
    {TEXT("Courier"),TEXT("Head"),0,3,-1},{TEXT("Courier"),TEXT("Sleeves"),0,3,-1},{TEXT("Courier"),TEXT("Trousers"),0,3,-1},{TEXT("Courier"),TEXT("Boots"),0,3,-1},
    {TEXT("Courier"),TEXT("Harness"),0,3,-1},{TEXT("Courier"),TEXT("Pack"),0,3,-1},
    {TEXT("Courier"),TEXT("Pockets"),0,3,-1},{TEXT("Courier"),TEXT("Roll"),1,1,-1},{TEXT("Plates"),TEXT("Mattress"),2,3,-1},{TEXT("Plates"),TEXT("Stretcher"),3,3,-1},{TEXT("Courier"),TEXT("Wireless"),0,3,-1},
    {TEXT("Plates"),TEXT("Light"),0,3,0},{TEXT("Plates"),TEXT("Middle"),0,3,1},{TEXT("Plates"),TEXT("Heavy"),0,3,2},{TEXT("Plates"),TEXT("Bell"),0,3,3}};
// The box of the coat has to hold the whole courier: it decides whether any of the parts is drawn, and how finely.
constexpr float Roomy=3.f,Finer=1.45f;
}
// What somebody leaves behind is their own pack, with the strip of their crew across it and everything they had strapped on. From afar one can tell
// whose it was, and whether it was a big one. It stands where it came to rest, a little crooked.
bool ABoxCache::Lays(USceneComponent* On){
    const int32 Size=FMath::Clamp(Cut/42,0,3);FRandomStream Dice(int32(GetActorLocation().X*7+GetActorLocation().Y*13));
    const FQuat Lean=FRotator(Dice.FRandRange(-5.f,5.f),0,Dice.FRandRange(-7.f,7.f)).Quaternion();const FTransform At(Lean,-Lean.RotateVector(FVector(0,-22,92.5)));
    UMaterialInstanceDynamic* Iron=nullptr;Hide=nullptr;
    for(int32 i=5;i<=10;i++){
        const FRag& Rag=Rags[i];if(Size<Rag.From||Size>Rag.To)continue;
        auto* Model=Forged::Body(Rag.Set,Rag.Name);if(!Model)continue;
        auto* Part=NewObject<USkeletalMeshComponent>(this);Part->SetupAttachment(On);Part->SetSkeletalMeshAsset(Model);Part->SetRelativeTransform(At);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);Part->SetGenerateOverlapEvents(false);Part->SetCanEverAffectNavigation(false);
        Part->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;Part->RegisterComponent();
        if(!FCString::Strcmp(Rag.Set,TEXT("Courier"))){if(Hide)Part->SetMaterial(0,Hide);else{Hide=Forged::Skin(Part);Crew::Dye(Hide,Cut%6,Cut/6%7);}}
        else if(Iron)Part->SetMaterial(0,Iron);else{Iron=Forged::Skin(Part);Crew::Dye(Iron,-1,Cut/6%7);}
        // A small lamp on top of the frame, for whoever comes when the flare has burnt out.
        if(!Lamp){
            DW::Bit(Part,1,{0,-12.6,149.2},{2.5,2.5,2.4},0x6B5A3A);Lamp=DW::Bit(Part,2,{0,-12.6,151},{1.9,1.9,1.9},DW::Sun,true);
            DW::Bit(Part,0,{0,-15.2,118},{25,.6,39},0x1E1C14);      // the side that lies against a back is only painted where one can see it. Now one can
        }
    }
    return Hide!=nullptr;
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
    GetMesh()->SetVisibility(On,false);PinShow(On);if(!Garb.Num())return;
    int32 Size=(Capacity-10)/2,Worn_=Coat;
    // In front of the mirror one sees what one would go in with.
    if(const auto* Pilot=Cast<ARelayPilot>(Controller);Pilot&&!Active&&Pilot->Screen&&Pilot->Profile){Size=Pilot->Profile->Pockets;Worn_=Pilot->Profile->Armor;}
    for(int32 i=0;i<Garb.Num();i++)if(auto* Part=Garb[i].Get()){
        const bool Has=On&&Size>=Rags[i].From&&Size<=Rags[i].To&&(Rags[i].Plate<0||Rags[i].Plate==Worn_);
        if(Part->IsVisible()!=Has)Part->SetVisibility(Has);
    }
}
