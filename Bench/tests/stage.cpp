#include "stage.h"
#include "GameFramework/PlayerInput.h"
#include "GameFramework/PlayerStart.h"
namespace Stage{
Raid::Raid(ENetMode Net,bool Hospital,const TCHAR* Options,const TCHAR* Line){
    Bench::Set.Root=L".";Bench::Set.Line=Line;Bench::Set.Travel.clear();Bench::Set.Quit=false;Bench::Set.Screen=Net!=NM_DedicatedServer;Bench::Logs.clear();Bench::CallCount.clear();FMath::RandInit(7);
    W=NewObject<UWorld>();W->Mode_=Net;W->Map_=Hospital?TEXT("Cecilia"):TEXT("Choir");
    W->Birth_();
    if(!GEngine)GEngine=NewObject<UEngine>();GEngine->GameViewport=NewObject<UGameViewportClient>();
    Mode=W->SpawnActor<ARelayMode>();W->Game_=Mode;FString Error;const FString Asked(Options);Mode->InitGame(W->Map_,Asked+(Asked.Contains(TEXT("Bots"))?TEXT(""):TEXT("?Bots=0"))+(Asked.Contains(TEXT("Muster"))?TEXT(""):TEXT("?Muster=0"))+(Asked.Contains(TEXT("Guns"))?TEXT(""):TEXT("?Guns=1")),Error);Mode->GameState=W->State_=static_cast<AGameStateBase*>(W->Spawn_(Mode->GameStateClass.Get()?Mode->GameStateClass.Get():AGameStateBase::StaticClass(),FTransform::Identity,FActorSpawnParameters(),false));
    if(Hospital&&!Bench::Hospital(W))throw std::runtime_error("Saved/Bench/cecilia.soup is missing: python3 Bench/hospital.py");W->bBegunPlay_=true;W->Start_();for(size_t i=0;i<W->All_.size();i++)Bench::Begin(W->All_[i]);
}
Raid::~Raid(){for(size_t i=0;i<W->All_.size();i++)if(!W->All_[i]->Dead_)W->All_[i]->Destroy();Bench::Clear(W);}
ARelayPilot* Raid::Join(bool Local){
    auto* P=W->SpawnActor<ARelayPilot>();P->Local_=Local;P->PlayerCameraManager=W->SpawnActor<APlayerCameraManager>();P->PlayerCameraManager->PCOwner=P;P->PlayerInput=NewObject<UPlayerInput>(P);
    P->PlayerState=W->SpawnActor<APlayerState>();P->PlayerState->PlayerId_=int32(Pilots.size())+1;P->PlayerState->PlayerName_=FString::Printf(TEXT("Courier %d"),int32(Pilots.size())+1);
    if(Local){auto* H=W->SpawnActor<ARelayHUD>();H->PlayerOwner=P;P->MyHUD=H;}
    AActor* S=Mode->ChoosePlayerStart_Implementation(P);auto* R=W->SpawnActor<ARunner>(S?S->GetActorLocation():FVector(0,0,120),S?S->GetActorRotation():FRotator::ZeroRotator);check(R);
    P->Possess(R);Mode->PostLogin(P);Pilots.push_back(P);return P;
}
static void Key(ARelayPilot* P,const FKey& K,bool Down){P->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),K,Down?IE_Pressed:IE_Released,Down?1:0,false,0));}
void Raid::Press(ARelayPilot* P,const FKey& K){Key(P,K,true);}
void Raid::Release(ARelayPilot* P,const FKey& K){Key(P,K,false);}
void Raid::Run(double Seconds,double Step){for(double t=0;t<Seconds;t+=Step)W->Tick_(float(Step));}
}
