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
        // where nothing stands between the two
        double Y=1e9;for(double y:{0.,40.,-40.,80.,-80.,120.,-120.}){bool Free=Y>1e8;for(double z:{100.,160.})Free&=!R.W->LineTraceTestByChannel(FVector(-6300,y,z),FVector(-6300+2480,y,z),ECC_Visibility,FCollisionQueryParams(NAME_None,false,M));if(Free)Y=y;}
        EXPECT(Y<1e8);if(Y>1e8)return;
        M->SetActorLocation(FVector(-6300,Y,96));P->SetControlRotation(FRotator(0,0,0));
        auto* G=R.Mode->Post(FVector(-6300+2480,Y,0),180,0,0,false);EXPECT(G!=nullptr);
        if(On)M->Act(6);for(int k=0;k<30&&!G->Chasing;k++){G->Pause=9;G->HasMark=false;R.Run(.1);}
        Note=On?"lit":"unlit";EXPECT(G->Chasing==On);
    }
}
TEST(lamp_computer_couriers_light_the_dark){
    Raid R(NM_ListenServer,true);auto* P=R.Join(true);R.Run(.6);P->Pick(0);R.Run(.6);
    for(TActorIterator<ASentry> I(R.W);I;++I)I->Hull=0;
    Stage::Paths(UWalkMap::Of(R.Mode));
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

// A torch in a room: the bright spot sits where one looks, and the wall it finds lights the rest of the room.
TEST(lamp_lights_the_room){
    Raid R(NM_ListenServer,true);auto* P=R.Join(true);R.Run(.6);Stage::Paths(UWalkMap::Of(R.Mode));P->Pick(0);R.Run(.8);auto* M=R.Man(0);
    for(TActorIterator<ASentry> I(R.W);I;++I)I->Hull=0;
    struct FSpot{FVector At;FRotator Look;const char* Name;};
    const FSpot Spots[]={{FVector(-1100,1900,96),FRotator(-4,200,0),"dispensary"},{FVector(-8650,1700,96),FRotator(0,150,0),"matron"},{FVector(-3700,1300,96),FRotator(-2,100,0),"records"},{FVector(-9200,1500,96),FRotator(0,180,0),"nose to the wall"}};
    M->Act(6);
    for(const auto& S:Spots){
        // The lamp sits a hand's breadth beside the eye: past the edge of a shelf the two see different things. So it is measured where the wall is one piece.
        FRotator Look=S.Look;for(int k=0;k<36;k++,Look.Yaw+=10){double Lo=1e9,Hi=0;for(double a:{-9.,0.,9.})for(double b:{-6.,0.,6.}){FHitResult H;const FVector E=S.At+FVector(0,0,65),W=(Look+FRotator(b,a,0)).Vector();const double L=R.W->LineTraceSingleByChannel(H,E,E+W*4000,ECC_Visibility,FCollisionQueryParams(NAME_None,false,M))?H.Distance:4000;Lo=std::min(Lo,L);Hi=std::max(Hi,L);}if(Hi<Lo*1.5)break;}
        M->SetActorLocation(S.At);P->SetControlRotation(Look);R.Run(1.2);Note=S.Name;
        auto* B=M->Beam.Get();auto* W=M->Bounce.Get();EXPECT(B&&W&&B->IsVisible());if(!B||!W)return;
        // The middle of the beam and the middle of the picture meet.
        const FVector Eye=M->ViewOrigin(),Dir=P->GetControlRotation().Vector();FHitResult H,G;FCollisionQueryParams Q(NAME_None,false,M);
        const bool Seen=R.W->LineTraceSingleByChannel(H,Eye,Eye+Dir*3000,ECC_Visibility,Q),Lit=R.W->LineTraceSingleByChannel(G,B->GetComponentLocation(),B->GetComponentLocation()+B->GetForwardVector()*3000,ECC_Visibility,Q);
        EXPECT(Seen&&Lit);const double Off=FVector::Dist(H.ImpactPoint,G.ImpactPoint),Gap=FVector::Dist(Eye,H.ImpactPoint);
        Note+=Text(": %.0f cm away, beam %.0f cm beside it, bounce %.2f cd",Gap,Off,W->Intensity);printf("  %s\n",Note.c_str());
        EXPECT(Gap<120||Off<Gap*.09+6);
        // The lamp is on this side of whatever it lights, and so is the light that comes back.
        EXPECT(!R.W->LineTraceSingleByChannel(G,Eye,B->GetComponentLocation(),ECC_Visibility,Q));
        EXPECT(W->IsVisible()&&W->Intensity>.05f&&W->Intensity<6);EXPECT(!W->CastShadows);
        EXPECT((W->GetForwardVector()|Dir)<.35);
    }
    M->Act(6);R.Run(.7);EXPECT(!M->Beam->IsVisible()&&!M->Bounce->IsVisible());
}
