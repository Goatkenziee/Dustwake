// The lamp on the shoulder: it lights the way, and it gives its owner away.
#include "stage.h"
#include "Raid.h"
#include "Mind.h"
#include "Walk.h"
#include "Components/SpotLightComponent.h"
using namespace Stage;
static USpotLightComponent* Beam(ARunner* R){TArray<USpotLightComponent*> L;R->GetComponents(L);for(auto* B:L)if(B->IsVisible()&&B->Intensity>1)return B;return nullptr;}
TEST(lamp_knows_the_dark_rooms){
    Site::Hospital=true;int Dark=0;
    for(const auto& Q:Site::Rooms){Dark+=Q.Dark;const FString N=Q.Name;
        if(N==TEXT("Dispensary")||N==TEXT("Linen")||N==TEXT("Records"))EXPECT(Q.Dark);
        if(N==TEXT("Ward1")||N==TEXT("Court")||N==TEXT("Admissions")||N==TEXT("Stacks"))EXPECT(!Q.Dark);}
    EXPECT(Dark>=10&&Dark<=26);
}
TEST(lamp_is_a_switch){
    Raid R(NM_ListenServer,true);auto* P=R.Join(true);R.Run(.6);P->Pick(0);R.Run(.8);auto* M=R.Man(0);
    EXPECT(!M->LampOn);EXPECT(!Beam(M));
    M->Act(6);R.Run(.6);EXPECT(M->LampOn);auto* B=Beam(M);EXPECT(B!=nullptr);if(!B)return;
    // It points where the eyes point, and follows them with a little weight.
    P->SetControlRotation(FRotator(-5,120,0));R.Run(.6);EXPECT((B->GetForwardVector()|FRotator(-5,120,0).Vector())>.99);
    M->Act(6);R.Run(.6);EXPECT(!M->LampOn);EXPECT(!Beam(M));
}
TEST(lamp_gives_you_away){
    // The same guard, the same distance, the same corridor. Only the lamp is different.
    for(bool On:{false,true}){
        Raid R(NM_ListenServer,true);auto* P=R.Join(true);R.Run(.6);P->Pick(0);R.Run(.8);auto* M=R.Man(0);
        for(TActorIterator<ASentry> I(R.W);I;++I)I->Hull=0;R.W->Time_+=200;                       // the building is awake
        M->SetActorLocation(FVector(-6300,0,96));P->SetControlRotation(FRotator(0,0,0));
        auto* G=R.Mode->Post(FVector(-6300+2480,0,0),180,0,0,false);EXPECT(G!=nullptr);
        if(On)M->Act(6);for(int k=0;k<30&&!G->Chasing;k++){G->Pause=9;G->HasMark=false;R.Run(.1);}
        Note=On?"lit":"unlit";EXPECT(G->Chasing==On);
    }
}
TEST(lamp_computer_couriers_light_the_dark){
    Raid R(NM_ListenServer,true);auto* P=R.Join(true);R.Run(.6);P->Pick(0);R.Run(.6);
    for(TActorIterator<ASentry> I(R.W);I;++I)I->Hull=0;
    UWalkMap::Of(R.Mode)->Finish();
    auto* C=ACourierMind::Send(R.W,3,1);EXPECT(C!=nullptr);auto* M=Cast<ARunner>(C->GetPawn());
    M->SetActorLocation(FVector(-1350,1300,96));R.Run(1.6);Note=std::string(Bench::Narrow(*FString(Site::RoomAt(M->GetActorLocation())?Site::RoomAt(M->GetActorLocation())->Name:TEXT("nowhere"))));EXPECT(M->LampOn);
    M->SetActorLocation(FVector(-8000,-3300,96));R.Run(1.6);EXPECT(!M->LampOn);
}

// A flare that is let off indoors stays under the ceiling.
TEST(flares_stay_in_the_room){
    Raid R(NM_ListenServer,true);R.Join(true);R.Run(.6);
    const FVector Ward(-1410,940,96),Yard(-10150,-65,96);
    const float Low=DW::Headroom(R.Man(0),Ward,1550),High=DW::Headroom(R.Man(0),Yard,1550);
    Note=Text("%.0f in the dispensary, %.0f in the bay",Low,High);
    EXPECT(Low>60&&Low<420);EXPECT(High>Low);
}
