// Defects people found in play. Each of these failed before it was fixed.
#include "stage.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "Vault.h"
using namespace Stage;
static ARunner* Deployed(Raid& R,bool Local=false){R.Join(Local);R.Run(.2);auto* M=R.Man(int(R.Pilots.size())-1);M->Enter(0,0,0,0,0,false);R.Run(.5);return M;}
static ABoxCache* Loot(Raid& R,FVector At,int Tier){auto* C=R.W->SpawnActorDeferred<ABoxCache>(ABoxCache::StaticClass(),FTransform(At));C->Tier=Tier;C->FinishSpawning(FTransform(At));return C;}
TEST(loot_in_a_lift_circle_can_be_taken){
    Raid R;auto* M=Deployed(R);const FVector Lift=DW::Exit(1);M->TeleportTo(FVector(Lift.X,Lift.Y,110),FRotator::ZeroRotator);R.Run(.3);EXPECT(M->LiftHere()==1);
    auto* C=Loot(R,FVector(Lift.X+150,Lift.Y,5),2);R.Run(.1);EXPECT(M->Near()==C);
    M->DoInteract();EXPECT(M->Digging==C);R.Run(6);EXPECT(M->Cargo>=1);EXPECT(C->Bare);EXPECT(M->Lift==0);M->DoInteract();EXPECT(M->Lift>0);const int Had=M->Cargo;
    // and also while the lift is on its way
    Loot(R,FVector(Lift.X+150,Lift.Y,5),2);R.Run(.1);M->DoInteract();M->Invulnerable=99;R.Run(6);EXPECT(M->Cargo>Had);EXPECT(M->Lift>0);
}
TEST(a_full_pack_still_calls_the_lift){
    Raid R;auto* M=Deployed(R);const FVector Lift=DW::Exit(1);M->TeleportTo(FVector(Lift.X,Lift.Y,110),FRotator::ZeroRotator);R.Run(.3);Loot(R,FVector(Lift.X+150,Lift.Y,5),2);for(int i=0;i<M->Capacity;i++)M->Things.Add(0);M->Cargo=M->Capacity;M->DoInteract();EXPECT(M->Cargo==M->Capacity);EXPECT(M->Lift>0);
}
TEST(the_crew_and_host_page_opens){
    Raid R(NM_Standalone);auto* P=R.Join(true);R.Run(.5);P->Pick(20);R.Run(.3);EXPECT(P->Screen!=6);EXPECT(P->Screen>1);
    const int Was=P->Crew;P->Pick(4);EXPECT(P->Crew!=Was);R.Run(.3);P->Pick(22);EXPECT(Bench::Set.Travel.find(L"listen")!=std::wstring::npos);
}
static const FString Slot=TEXT("BenchVault");
static FString File(const TCHAR* End){return FPaths::ProjectSavedDir()/TEXT("SaveGames")/(Slot+End);}
static void Sweep(){auto& F=IFileManager::Get();for(const TCHAR* E:{TEXT(".sav"),TEXT("-previous.sav"),TEXT("-unreadable.sav")})F.Delete(*File(E));Bench::Set.DiskFull=false;}
TEST(progress_is_kept_and_read_back){
    Sweep();Vault::EState S;auto* P=Vault::Open(Slot,S);EXPECT(S==Vault::Fresh);P->Scrip=777;P->Exits=3;EXPECT(Vault::Keep(P,Slot));
    auto* Q=Vault::Open(Slot,S);EXPECT(S==Vault::Good);EXPECT(Q->Scrip==777);EXPECT(Q->Exits==3);Sweep();
}
TEST(a_damaged_save_gives_back_the_one_before){
    for(int Kind=0;Kind<3;Kind++){
        Sweep();Vault::EState S;auto* P=Vault::Open(Slot,S);P->Scrip=100;Vault::Keep(P,Slot);P->Scrip=200;Vault::Keep(P,Slot);
        TArray<uint8> B;FFileHelper::LoadFileToArray(B,*File(TEXT(".sav")));
        if(Kind==0)B.SetNum(B.Num()/2);if(Kind==1)B[B.Num()/2]^=0x40;if(Kind==2)B.Reset();
        FFileHelper::SaveArrayToFile(B,*File(TEXT(".sav")));
        auto* Q=Vault::Open(Slot,S);EXPECT(S==Vault::Restored);EXPECT(Q->Scrip==100);
        // the damaged file is put aside before anything is written over it
        EXPECT(Kind==2||FPaths::FileExists(File(TEXT("-unreadable.sav"))));Q->Scrip=150;EXPECT(Vault::Keep(Q,Slot));Q=Vault::Open(Slot,S);EXPECT(S==Vault::Good);EXPECT(Q->Scrip==150);
        TArray<uint8> Aside;FFileHelper::LoadFileToArray(Aside,*File(TEXT("-unreadable.sav")));EXPECT(Aside.Num()==B.Num());}
    Sweep();
}
TEST(a_save_nobody_can_read_is_never_thrown_away){
    Sweep();TArray<uint8> Junk;for(int i=0;i<300;i++)Junk.Add(uint8(i*7));FFileHelper::SaveArrayToFile(Junk,*File(TEXT(".sav")));
    Vault::EState S;auto* P=Vault::Open(Slot,S);EXPECT(S==Vault::Broken);EXPECT(P&&P->Scrip==0);EXPECT(Vault::Keep(P,Slot));TArray<uint8> Aside;EXPECT(FFileHelper::LoadFileToArray(Aside,*File(TEXT("-unreadable.sav"))));EXPECT(Aside==Junk);Sweep();
}
TEST(a_save_from_the_version_before_still_loads){
    Sweep();auto* Old=NewObject<URelayProfile>();Old->Scrip=4321;UGameplayStatics::SaveGameToSlot(Old,Slot,0);Vault::EState S;auto* P=Vault::Open(Slot,S);EXPECT(S==Vault::Good);EXPECT(P->Scrip==4321);
    EXPECT(Vault::Keep(P,Slot));auto* Back=Cast<URelayProfile>(UGameplayStatics::LoadGameFromSlot(Slot,0));EXPECT(Back&&Back->Scrip==4321);Sweep();
}
TEST(a_full_disk_is_reported_and_loses_nothing){
    Sweep();Vault::EState S;auto* P=Vault::Open(Slot,S);P->Scrip=50;EXPECT(Vault::Keep(P,Slot));P->Scrip=60;Bench::Set.DiskFull=true;EXPECT(!Vault::Keep(P,Slot));Bench::Set.DiskFull=false;auto* Q=Vault::Open(Slot,S);EXPECT(Q->Scrip==50);EXPECT(S==Vault::Good);Sweep();
}
TEST(the_paid_tier_survives_a_damaged_studio_file){
    const FString Name=FString::Printf(TEXT("DustwakeV2"));Raid R(NM_Standalone,false,TEXT(""),TEXT("-Courier=BenchTier"));auto* P=R.Join(true);R.Run(.4);P->Profile->Scrip=1000;P->Page(2);R.Run(.3);P->Pick(51);EXPECT(P->Deck.Rank==1);
    TArray<uint8> B;FFileHelper::LoadFileToArray(B,*P->Deck.File);EXPECT(B.Num()==125);B[40]^=1;FFileHelper::SaveArrayToFile(B,*P->Deck.File);
    auto* Q=R.Join(true);R.Run(.2);EXPECT(Q->Deck.Rank==1);
}
TEST(the_hook_does_not_climb_the_outer_wall){
    Raid R;auto* M=Deployed(R);auto* P=R.Pilots[0];int Held=0,Tried=0;FVector Out;
    for(int side=0;side<4;side++)for(int k=-3;k<=3;k++){const double a=side*90,x=11500-700;const FVector Along=FRotator(0,a+90,0).Vector()*k*2600.,At=FRotator(0,a,0).Vector()*x+Along;if(!M->TeleportTo(FVector(At.X,At.Y,120),FRotator(0,a,0)))continue;
        for(int pitch=0;pitch<=60;pitch+=6){P->SetControlRotation(FRotator(pitch,a,0));Tried++;if(M->PickPoint(true,Out)&&(FMath::Abs(Out.X)>11400||FMath::Abs(Out.Y)>11400))Held++;}}
    EXPECT(Tried>100);EXPECT(Held==0);Note=Text("%d aims, %d reached the wall",Tried,Held);
}
