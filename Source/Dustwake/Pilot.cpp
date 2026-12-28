#include "Vault.h"
#include "ChoirMix.h"
#include "Loose.h"
#include "Chain.h"
#include "Earshot.h"
#include "Flow.h"
#include "Strain.h"
#include "WrenTrack.h"
#include "Airwave.h"
#include "Front.h"
#include "Haul.h"
#include "Counter.h"
#include "Story.h"
#include "Physic.h"
#include "Showcase.h"
#include "VoiceModule.h"
#include "GameFramework/PlayerInput.h"
#include "UnrealClient.h"
#include "InputKeyEventArgs.h"
#include "AudioMixerBlueprintLibrary.h"
#include "Sound/SoundWaveProcedural.h"
#include "Kismet/KismetSystemLibrary.h"
#if !UE_BUILD_SHIPPING
#include "Components/PoseableMeshComponent.h"
#include "Mind.h"
#include "Autoplay.inl"
#include "Plates.inl"
#endif

static FString ProfileName(){
    FString Tag;
    FParse::Value(FCommandLine::Get(),TEXT("Courier="),Tag);
    return FString(TEXT("DustwakeV2"))+FPaths::MakeValidFileName(Tag.Left(20));
}
void ARelayPilot::BeginPlay(){
    Super::BeginPlay();
    if(FParse::Param(FCommandLine::Get(),TEXT("DustwakeTest"))&&FParse::Param(FCommandLine::Get(),TEXT("DustwakeReel"))){
        FApp::SetFixedDeltaTime(1./30.);FApp::SetUseFixedTimeStep(true);
    }
    if(!IsLocalController())return;
    // Unreal binds F5 to a debug render pass in Development builds.
    if(PlayerInput)PlayerInput->DebugExecBindings.RemoveAll([](const FKeyBind& B){
        return B.Key==EKeys::F5||B.Key==EKeys::F6||B.Key==EKeys::F7||B.Key==EKeys::F8;
    });
    const bool Testing=FParse::Param(FCommandLine::Get(),TEXT("DustwakeTest"));
    Vault::EState Kept=Vault::Fresh;
    Profile=Testing?NewObject<URelayProfile>(this):Vault::Open(ProfileName(),Kept);
    SaveNote=Kept==Vault::Restored?TEXT("Your last save was damaged. The one before it is loaded."):Kept==Vault::Broken?TEXT("Your save cannot be read. It is kept in Saved/SaveGames."):TEXT("");
    Deck.Load(ProfileName(),Testing);
    // The starting tier was paid for, so it belongs to the progress as well.
    Profile->TimmyRank=FMath::Clamp(FMath::Max<int32>(Profile->TimmyRank,Deck.Rank),0,3);Deck.Rank=uint8(Profile->TimmyRank);Profile->Unpack();
    // A run on somebody else's computer goes on without us. Knock there first; at home the first page asks.
    const bool Away=Profile->MayGoBack(),Asks=Away&&GetNetMode()==NM_Client;
    // It ended while they still stood at the gate. Nobody has been anywhere: guns, key and medicine lie where they were.
    if(!Away&&Profile->Raid&&!Profile->Underway){Profile->TurnsBack(Profile->Raid);Commit();}
    const bool Broke=!Away&&Profile->Vanished();if(Broke)Commit();
    if(GetWorld()->GetAudioDevice().IsValid()){
        CloseTrack=NewObject<UWrenTrack>(this);
        if(CloseTrack->OpenBank()){
            CloseTrack->RegisterComponent();
            CloseTrack->Start();
        }else UE_LOG(LogTemp,Warning,TEXT("WREN bank unavailable. Using legacy voices."));
        Hearing=NewObject<UHearing>(this);
        if(Hearing->OpenBank()){Hearing->RegisterComponent();Hearing->Start();}else{Hearing=nullptr;UE_LOG(LogTemp,Display,TEXT("EAR no bank of our own. The old recordings play."));}
    }
    Profile->GunTone=FMath::Clamp(Profile->GunTone,0,2);
    Profile->SignalTone=FMath::Clamp(Profile->SignalTone,0,2);
    Profile->BootTone=FMath::Clamp(Profile->BootTone,0,2);
    Page(1);LoadTheme(0);if(Broke){Notice=TEXT("Your last raid broke off. What you had with you was found on the tracks: LOCKER, LOST PROPERTY.");NoticeTime=14;}
    if(Asks){WentAt=GetWorld()->GetRealTimeSeconds();Knocks(Profile->Raid,Profile->Pass);Notice=TEXT("Looking for your courier.");NoticeTime=6;}
    UE_LOG(LogTemp,Display,TEXT("DUSTWAKE pilot ready. NetMode %d"),(int)GetNetMode());
}
void ARelayPilot::Picture(){Pictures=GetWorld()->GetTimeSeconds();}
void ARelayPilot::Commit(){
    PendingViewSave=0;
    if(!Profile||FParse::Param(FCommandLine::Get(),TEXT("DustwakeTest")))return;
    Profile->TimmyRank=Deck.Rank;SaveTrouble=!Vault::Keep(Profile,ProfileName());
}
void ARelayPilot::EndPlay(const EEndPlayReason::Type Reason){
    if(PendingViewSave>0)Commit();
    if(CloseTrack)CloseTrack->Stop();
    if(Hearing)Hearing->Stop();
    PushToTalk(false);Super::EndPlay(Reason);
}
void ARelayPilot::LoadTheme(int32 Index){
    if(LastTheme==Index)return;
    LastTheme=Index;
    if(Music)Music->FadeOut(1.65f,0);
    auto* Wave=DW::Audio(Index?TEXT("Surge"):TEXT("Drift"));
    if(Wave){
        Music=UGameplayStatics::SpawnSound2D(this,Wave,.01f,1,0,nullptr,false,false);
        if(Music)Music->FadeIn(1.7f,Profile->Music?.32f:0.f);
    }
}
void ARelayPilot::PlayLocal(const FString& Key,float Volume,float Pitch){
    if(auto* Sound=DW::Audio(Key))UGameplayStatics::PlaySound2D(this,Sound,Volume,Pitch);
}
void ARelayPilot::MixMusic(float D){
    if(!Profile)return;
    auto* R=Cast<ARunner>(GetPawn());
    if(R&&R->Active&&Screen==0&&GetNetMode()!=NM_DedicatedServer){
        if(Ear::Of(this)){if(Rhythm){Rhythm->FadeOut(.42f,0.f);Rhythm=nullptr;}}
        else if(CloseTrack&&CloseTrack->HasStudio()){
            R->Feel.AirClock-=D;
            if(R->Feel.AirClock<=0){
                const FVector Feet=R->GetActorLocation();
                const bool Covered=GetWorld()->LineTraceTestByChannel(Feet,Feet+FVector(0,0,2600),ECC_Visibility,FCollisionQueryParams(NAME_None,false,R));
                const int Serial=R->Feel.Gust++%4;
                const float Direction=GetControlRotation().RotateVector(FVector::RightVector).Y;
                CloseTrack->Clip(436+Serial,Covered?.078f:.147f,-.23f*Direction,0,Covered);
                R->Feel.AirClock=8.39f;
            }
            Deck.RoomClock-=D;
            if(Deck.RoomClock<=0){CloseTrack->Clip(248+Deck.Track[7],R->Fading>0?.037f:R->Aiming?.042f:.067f);Deck.RoomClock=6.71f;}
        }else if(!Rhythm){
            if(auto* Air=DW::Audio(TEXT("FoundryAir"))){
                Rhythm=UGameplayStatics::SpawnSound2D(this,Air,.0001f,1.f,0,nullptr,false,false);
                if(Rhythm)Rhythm->FadeIn(.81f,.123f);
            }
        }else Rhythm->SetVolumeMultiplier(R->Fading>0?.064f:R->Aiming?.085f:.123f);
    }else if(Rhythm){Rhythm->FadeOut(.42f,0.f);Rhythm=nullptr;}
    Intensity=FMath::Max(0.f,Intensity-D);
    if(R&&R->Active&&(R->DamageGlow>.2||R->Lift>0||R->TimeLeft<60))Intensity=24.f;
    if(Screen!=3&&Screen!=6)LoadTheme(R&&R->Active&&Intensity>0?1:0);
    MixDip=FMath::Max(0.f,MixDip-D);DemoVoice=FMath::Max(0.f,DemoVoice-D);
    if(Music)Music->SetVolumeMultiplier((Profile->Music==0||Screen==6?0.f:Screen==3?.125f:Screen==9?.05f:Screen==0?.135f:.28f)*(1.f-.52f*FMath::Min(1.f,MixDip/.18f))*FMath::Clamp(Profile->Score,0.f,1.f)*FMath::Clamp(Profile->Loud,0.f,1.f));
    if(Hearing)Hearing->Volume(Profile->Loud,Muted?0.f:Profile->Voices);
    if(CloseTrack)CloseTrack->Volume(Profile->Loud);
}
void ARelayPilot::Audition(int32 Id){
    const int Serial=++ListenSerial, Room=FMath::Clamp(Profile->Mix,0,4);
    if(CloseTrack)CloseTrack->ResetTrack();
    SelectedVoice=Id;FieldGroup=0;
    if(Id==3){
        const bool Hot=Bench==2&&!OldTake;
        const int Count=Room==4?1:Hot?11:8;
        PreviewLength=DemoVoice=Count==1?1.43f:3.4f;
        for(int j=0;j<=Count;++j){
            FTimerHandle Handle;
            GetWorldTimerManager().SetTimer(Handle,FTimerDelegate::CreateWeakLambda(this,[this,Serial,Room,j,Count](){
                if(Screen!=3||ListenSerial!=Serial)return;
                if(j<Count)ChoirMix::Play(this,nullptr,3,j,Room==1,Room==4?0:Room,Serial);
                else if(Room<2&&(OldTake||!CloseTrack||!CloseTrack->ReloadSound()))PlayLocal(TEXT("Seat3"),.48f,1.f);
            }),j==0?.014f:j==Count?1.43f:.658f+(Hot?.04472f:DW::Period(3))*(j-1),false);
        }
        return;
    }
    const float First=Id==0?.81f:Id==1?.92f:.86f;
    const float Last=First+(Id==0?.147f:DW::Period(Id)+.036f);
    PreviewLength=DemoVoice=Last+2.14f;
    for(int j=0;j<4;++j){
        FTimerHandle Handle;
        GetWorldTimerManager().SetTimer(Handle,FTimerDelegate::CreateWeakLambda(this,[this,Serial,Room,Id,j](){
            if(Screen!=3||ListenSerial!=Serial)return;
            if(j<3)ChoirMix::Play(this,nullptr,Id,j,Room==1,Room,Serial);
            else if(Room<2||Room==4)PlayLocal(FString(Room==4?TEXT("Latch"):TEXT("Seat"))+FString::FromInt(Id),.44f,1.f);
        }),j==0?.014f:j==1?First:j==2?Last:Last+.46f,false);
    }
}
void ARelayPilot::Page(int32 Next){
    if(HoldingAid){if(auto* C=Cast<ARunner>(GetPawn()))C->Assist(false);HoldingAid=false;}
    if(CloseTrack)CloseTrack->ResetTrack();
    WasFiring=false;
    Deck.RoomClock=0;
    if(Next==3){FieldGroup=0;SelectedVoice=3;}
    if(Next==1||Next==4)PingTime=0;
    if(Screen==9&&Next!=9){Ear::Stand(this,-1);if(Hearing)Hearing->Clear(.2f);}
    if(Next==9){Playing=-1;Ear::Stand(this,Booth);}
    Typing=0;Writing.Reset();DemoVoice=0;ListenSerial++;Screen=Next;ItemFocus=NavIndex=0;RollBuffer=SlideBuffer=0;WaitInput=.18f;FocusMenu=-1;ShowBag=ShowMap=false;PushToTalk(false);
    bShowMouseCursor=Next!=0;
    if(Next){
        FInputModeGameAndUI Mode;Mode.SetHideCursorDuringCapture(false);Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);SetInputMode(Mode);
    }else{FInputModeGameOnly Mode;SetInputMode(Mode);}
    if(auto* R=Cast<ARunner>(GetPawn())){if(WasFast||WasZoom)R->MovementFlags(false,false);WasFast=WasZoom=false;R->Zoom=false;R->StopJumping();R->UnCrouch();}
}
// The two copper guns grow with coils out of dead radios.
void ARelayPilot::Upgrade(int32 Which){
    int32& Level=Which==1?Profile->RushLevel:Profile->OxideLevel;
    if(Level<0||Level>=3||Profile->Coils<=Level)return;
    Profile->Coils-=Level+1;++Level;Commit();if(!Ear::Ui(this,Ear::Stamp))PlayLocal(TEXT("Seat0"),.44f);
    UE_LOG(LogTemp,Display,TEXT("WIRE bench=%d tier=%d bank=%d"),Which,Level,Profile->Coils);
}
// The bench: 200 to 210 a gun, 215 a lesson, 216 one more, 217 one less, 218 and 219 which two go in, 220 the page itself, 221 the range, 230 to 241 the twelve pieces.
void ARelayPilot::Smithy(int32 Item){
    WaitInput=.07f;auto* P=Profile.Get();const int32 G=FMath::Clamp(Looked,0,Arsenal::Count-1);
    auto Say=[&](bool Done,Ear::EUi Sound){Ear::Ui(this,Done?Sound:Ear::Deny);if(Done)Commit();};
    if(Item<200+Arsenal::Count){Ear::Ui(this,Ear::Press);Looked=Item-200;if(Screen!=11)Page(11);}
    else if(Item==215){const bool Done=P->Raise(G);if(Done&&G==3)Deck.Rank=uint8(P->TimmyRank);Say(Done,Ear::Stamp);}
    else if(Item==216)Say(P->Make(G),Ear::Money);
    else if(Item==217)Say(P->Trade(G),Ear::Money);
    else if(Item==218||Item==219){const bool Can=P->Has(G);if(Can)P->Carry(G,Item-218);Say(Can,Ear::Stamp);}
    else if(Item==220){Ear::Ui(this,Ear::Press);Page(11);}
    else if(Item==221){
        auto* R=Cast<ARunner>(GetPawn());if(!R||R->Active||GetNetMode()!=NM_Standalone){Ear::Ui(this,Ear::Deny);return;}
        Ear::Ui(this,Ear::Stamp);R->Practise(*P,G,(P->Dye&3)|(Deck.Rank<<2)|(Deck.Pack<<4)|((P->RushLevel&3)<<6)|((P->OxideLevel&3)<<8));
        if(R->Active){R->ThirdPerson=!P->First;Page(0);}
    }else if(Item>=230&&Item<230+Smith::Pieces)Say(P->Fit(G,Item-230),Ear::Stamp);
}
// The counter: 140 the page, 141 to 146 what lies behind the window, 150 to 152 one's own guns, 160 to 162 the slips.
void ARelayPilot::Errand(int32 Item){
    WaitInput=.10f;auto* P=Profile.Get();
    if(Item==140){Ear::Ui(this,Ear::Press);Page(13);return;}
    const Counter::EAnswer A=Item<150?P->Buys(Item-141):Item<160?P->Fetches(Item-150):P->Hands(Item-160);
    Ear::Ui(this,A!=Counter::Done?Ear::Deny:Item>=160?Ear::Stamp:Ear::Money);
    if(A==Counter::Done)Commit();else{Notice=Counter::Why(A);NoticeTime=2.6f;}
}
// The letters: 300 the page, 301 to 313 one of them, 320 the answer to the last question, 330 in at once, but a new letter comes first.
void ARelayPilot::Mail(int32 Item){
    WaitInput=.10f;auto* P=Profile.Get();const bool All=P->Chapter>=Tale::Count;
    if(Item==300||Item==330){Ear::Ui(this,Ear::Press);Letter=-1;Page(12);}
    else if(Item==320){
        const bool Can=All&&P->Freed==511;Ear::Ui(this,Can?Ear::Good:Ear::Deny);if(!Can)return;
        P->Freed=0;P->Nines++;P->Scrip+=1500;P->Coils+=3;Letter=-1;Commit();Page(12);
        UE_LOG(LogTemp,Display,TEXT("TALE opened=%d"),P->Nines);
    }else if(Item>300&&Item<=300+Tale::Count+1){Ear::Ui(this,Ear::Press);Letter=Item-301;}
}
// What a choice sounds like: money that changes hands, a stamp, or nothing at all, because the pocket is empty.
static Ear::EUi Answer(int32 Item,const URelayProfile& P,int32 Tier){
    auto Buys=[&](bool Can){return Can?Ear::Money:Ear::Deny;};
    switch(Item){
        case 0:case 36:return Ear::Stamp;
        case 1:return Ear::Back;
        case 9:return Buys(P.Bank>0);
        case 10:return Buys(P.Armor<3&&P.Scrip>=155);
        case 11:return Buys(P.Pockets<3&&P.Scrip>=100);
        case 51:return Buys(Tier<3&&P.Scrip>=75*(Tier+1));
        case 110:case 111:{const int32 L=Item==110?P.RushLevel:P.OxideLevel;return L<3&&P.Coils>L?Ear::Press:Ear::Deny;}
        default:return Ear::Press;
    }
}
void ARelayPilot::Pick(int32 Item){
    const bool LiveSound=Item>=40&&Item<=48&&(Screen==0||Screen==3);
    if(!Profile||(WaitInput>0&&!LiveSound))return;
    if(Screen&&Item<130)Ear::Ui(this,Answer(Item,*Profile,Deck.Rank));
    if(Item>=Ear::Stands){Playing=Item-Ear::Stands;PlayedTo=GetWorld()->GetRealTimeSeconds()+Ear::Show(this,Playing);WaitInput=.05f;return;}
    if(Item>=400){Posts(Item);return;}
    if(Item>=300){Mail(Item);return;}
    if(Item>=200){Smithy(Item);return;}
    if(Item>=170)return;                                    // a slider: the page itself moves it
    if(Item>=140&&Item<170){Errand(Item);return;}
    if(Item>=120){
        WaitInput=.12f;
        if(Item<=121)Page(Item==120?9:10);
        else if(Item==122){Profile->OldSound=!Profile->OldSound;if(Hearing&&Profile->OldSound)Hearing->Clear(.1f);Playing=-1;Commit();}
        else if(Item==123)Page(6);
        else if(Item==124){Profile->Flip=!Profile->Flip;Commit();}
        else if(Item<130){Booth=Item-125;Ear::Stand(this,Booth);if(Playing>=0)PlayedTo=GetWorld()->GetRealTimeSeconds()+Ear::Show(this,Playing);}
        return;
    }
    if(Item>=100){
        WaitInput=.12f;
        if(Item<=106)Crew=Item-100;
        else if(Item==113){Profile->TakesKey=!Profile->TakesKey;Commit();}
        else if(Item==110||Item==111)Upgrade(Item-109);
        else if(Item==115&&GetNetMode()==NM_Standalone&&Profile->MayGoBack()){UE_LOG(LogTemp,Display,TEXT("LINE again raid=%d"),Profile->Raid);Notice=TEXT("Calling them.");NoticeTime=9;ClientTravel(Profile->House,TRAVEL_Absolute);}
        else if(Item==116&&Profile->House.Len()&&!(Cast<ARunner>(GetPawn())&&Cast<ARunner>(GetPawn())->Active)){if(Profile->Vanished())Commit();Page(1);Notice=TEXT("Given up. What is found on the tracks lies at the counter.");NoticeTime=6;}
        else if(Item==112&&GetNetMode()==NM_Standalone){const FString There=Front::Elsewhere();if(!There.IsEmpty())UGameplayStatics::OpenLevel(this,FName(*There));}
        return;
    }
    if(Item>=50){Deck.Click(this,Item);return;}
    if(!LiveSound)WaitInput=.16f;
    auto* R=Cast<ARunner>(GetPawn());
    if((Item==0||Item==36)&&R){
        if(R->Active){Page(0);return;}
        Hunt=Item==36&&GetNetMode()==NM_Standalone;
        if(!R->Active){
            // The book is open already: the server has been asked and has not answered yet. A second click on a slow line must not give the first pair of guns up for lost.
            // Whoever never got an answer has not been anywhere, and everything is back where it was.
            const double Now=GetWorld()->GetRealTimeSeconds();
            // Whoever has been in there and goes in somewhere else gives that courier up, and what they had with them.
            // Whoever never got an answer asks once more for the same raid. The first request may have got through after all.
            FString Same;if(Profile->Raid){if(Now-WentAt<8){Page(0);return;}if(Profile->House.Len())Profile->Vanished();else{Same=Profile->Pass;Profile->TurnsBack(Profile->Raid);}}
            WentAt=Now;
            // What goes in with them leaves the locker now, and that is on the disk before the door falls shut. Whoever pulls the plug in there has not saved anything.
            const bool Key=Site::Hospital&&!Hunt&&Profile->TakesKey&&Profile->Store.IsValidIndex(Haul::Key)&&Profile->Store[Haul::Key]>0;Profile->TimmyRank=Deck.Rank;
            const int32 One=Profile->Build(Profile->GunOne),Two=Profile->Build(Profile->GunTwo);int32 Packed=0;if(!Hunt){Profile->Leaves(Key,Same);Packed=Profile->AlongToo>>1&63;Commit();}
            // Who they are, who comes along with them, and what of theirs is still in there.
            {TArray<FString> Come,Lost;TArray<uint8> Times;if(!Hunt)Profile->Follow(Come,Times,Lost);Trove.Reset();Mates.Reset();Told.Reset();Awarded.Reset();R->Introduce(Profile->Own().Text(),Profile->TakenBy>0,Come,Times,Lost,Profile->Repute());}
            R->Sling(One,Two);R->Books(Profile->Raid,Profile->Pass);R->Enter(Profile->Armor,Profile->Pockets,(Profile->Dye&3)|(Deck.Rank<<2)|(Deck.Pack<<4)|((Profile->RushLevel&3)<<6)|((Profile->OxideLevel&3)<<8)|(Key?1024:0)|(Packed<<11),Crew,Site::Hospital?Tale::Next(Profile->Chapter,Profile->Runs):Profile->Story,Hunt);
            if(R->HasAuthority()&&!R->Active)return;}          // the doors were shut, and the page says so
        R->ThirdPerson=Hunt||!Profile->First;Page(0);return;
    }
    switch(Item){
        case 1: Page((Screen==9||Screen==10)&&R&&R->Active?5:1);return;
        case 2: Page(2);return;
        case 3: Page(3);return;
        case 40:case 41:case 42:case 43:case 44:case 45:case 46:case 47:case 48:{
            const int Row=(Item-40)/3,Column=(Item-40)%3;
            if(!Row){
                OldTake=false;Profile->GunTone=Column;
                if(Profile->Mix>1)Profile->Mix=0;
            }else if(Row==1)Profile->BootTone=Column;
            else Profile->SignalTone=Column;
            if(Screen==3)PreviewField(Row);
            else {
                const TCHAR* Names[]={TEXT("Snap"),TEXT("Anvil"),TEXT("Veil"),TEXT("Scout"),TEXT("Ranger"),TEXT("Hauler"),TEXT("Signal"),TEXT("Thunder"),TEXT("Twins")};
                Notice=FString(Row==0?TEXT("Gunfire: "):Row==1?TEXT("Boots: "):TEXT("Flare: "))+Names[Item-40];NoticeTime=1.52f;
            }
            break;
        }
        case 49:PreviewField(FieldGroup);return;
        case 4: Crew=(Crew+1)%(ARaidState::Crews+1);return;
        case 5: UKismetSystemLibrary::QuitGame(this,this,EQuitPreference::Quit,false);return;
        case 6: if(R){const bool Practice=R->Practises();R->Act(99);if(Practice)Page(11);}return;
        case 7: Profile->Dye=(Profile->Dye+1)%3;break;
        case 8: Profile->Optic=(Profile->Optic+1)%3;break;
        case 9:{
            // Everything but the pieces for the bench, the porters' keys, and what the counter has asked for.
            int32 Kept=0;for(int32 i=0;i<Profile->Store.Num();i++){if(!((i>=Smith::First&&i<Smith::First+Smith::Pieces)||i==Haul::Key))Profile->Store[i]=FMath::Min(Profile->Store[i],Profile->Wanted(i));Kept+=Haul::Worth(i)*Profile->Store[i];}
            Kept=FMath::Min(Kept,Profile->Bank);Profile->Scrip+=Profile->Bank-Kept;Profile->Bank=Kept;break;}
        case 10: if(Profile->Armor<3&&Profile->Scrip>=155){Profile->Scrip-=155;Profile->Armor++;}break;
        case 11: if(Profile->Pockets<3&&Profile->Scrip>=100){Profile->Scrip-=100;Profile->Pockets++;}break;
        case 12: Profile->First=!Profile->First;break;
        case 13: Profile->Mix=(FMath::Clamp(Profile->Mix,0,4)+1)%5;Audition(SelectedVoice);break;
        case 30: case 31: case 32: case 33: case 34: Profile->Mix=Item-30;Audition(SelectedVoice);break;
        case 35: Bench=1;OldTake=false;Audition(3);return;
        case 14: case 15: case 16: Audition(Item-14);return;
        case 17: case 18: Profile->Music=1;LoadTheme(Item-17);break;
        case 19: Profile->Music=!Profile->Music;break;
        case 20: Page(8);return;
        case 21: Muted=!Muted;return;
        case 22: if(GetNetMode()==NM_Standalone)UGameplayStatics::OpenLevel(this,Site::Hospital?TEXT("/Game/Cecilia/Cecilia"):TEXT("/Game/Choir"),true,TEXT("listen"));return;
    }
    Commit();
}
void ARelayPilot::PostProcessInput(float D,bool Paused){
    Super::PostProcessInput(D,Paused);
    auto* R=Cast<ARunner>(GetPawn());
    if(!IsLocalController()||!Profile||!R)return;
    auto Tap=[&](FKey K){return WasInputKeyJustPressed(K);};
    auto Down=[&](FKey K){return IsInputKeyDown(K);};
    const bool South=Tap(EKeys::Gamepad_FaceButton_Bottom),East=Tap(EKeys::Gamepad_FaceButton_Right);
    const bool West=Tap(EKeys::Gamepad_FaceButton_Left),North=Tap(EKeys::Gamepad_FaceButton_Top);
    const bool Start=Tap(EKeys::Gamepad_Special_Right);
    const bool Prev=Tap(EKeys::Gamepad_DPad_Up)||Tap(EKeys::Gamepad_DPad_Left);
    const bool Next=Tap(EKeys::Gamepad_DPad_Down)||Tap(EKeys::Gamepad_DPad_Right);
    if(South||East||West||North||Start||Prev||Next)Pad=true;
    if(Tap(EKeys::LeftMouseButton)||Tap(EKeys::W)||Tap(EKeys::Enter)||Tap(EKeys::P))Pad=false;
    if(Screen==0||Screen==3){
        if(Tap(EKeys::F5))Pick(40+(Profile->GunTone+1)%3);
        if(Tap(EKeys::F6))Pick(43+(Profile->BootTone+1)%3);
        if(Tap(EKeys::F7))Pick(46+(Profile->SignalTone+1)%3);
    }
    if(Tap(EKeys::F8)&&(Screen==0||Screen==3)){
        OldTake=!OldTake;
        if(Screen==3)Audition(3);
        else{Notice=OldTake?TEXT("WREN: 0.5 layered sound"):TEXT("WREN: field recordings");NoticeTime=1.55f;}
    }
    if(Screen==6||Screen==7){
        if(WaitInput>0)return;
        TArray<int32,TInlineAllocator<32>> Items;
        if(Screen==7)Items={90,91,92,93,94,95};
        else{
            for(int k=60;k<69;k++)Items.Add(k);
            for(int k=70;k<=85;k++)Items.Add(k);
            if(Deck.Row<2)Items.Add(86);
            Items.Add(87);Items.Add(88);Items.Add(1);
        }
        NavIndex=(NavIndex+Items.Num()+int(Next)-int(Prev))%Items.Num();ItemFocus=Items[NavIndex];
        if(East||Tap(EKeys::Escape)){Page(Screen==7?2:1);return;}
        if(Tap(EKeys::LeftMouseButton)&&FocusMenu>=0){Pick(FocusMenu);return;}
        if(South){Pick(ItemFocus);return;}
        if(Screen==7){if(Tap(EKeys::Enter))Pick(94);if(Tap(EKeys::R))Pick(92);return;}
        if(Tap(EKeys::Enter))Pick(79);
        if(Tap(EKeys::SpaceBar))Pick(88);
        if(Tap(EKeys::A))Pick(77);
        if(Tap(EKeys::B))Pick(78);
        if(Tap(EKeys::F))Pick(80);
        if(Tap(EKeys::Left))Pick(70+(Deck.Index+5)%6);
        if(Tap(EKeys::Right))Pick(70+(Deck.Index+1)%6);
        return;
    }
    if(Screen){
        TArray<int,TInlineAllocator<26>> List;
        switch(Screen){
            case 1:List={0,36,2,50,20,5};break;
            case 2:List={9,7,10,11,8,12,51,52,1};break;
            case 3:List={40,41,42,43,44,45,46,47,48,49,35,15,16,14,13,19,17,18,1};break;
            case 4:List={0,2,1};break;
            case 5:List={0,19,21,6};break;
            default:List={4,22,1};break;
        }
        if(GetNetMode()!=NM_Standalone){List.Remove(36);List.Remove(22);}
        if(Shown.Num()&&Screen!=3){List.Reset();for(int k:Shown)List.Add(k);}
        // Left and right belong to the slider under the hand.
        const bool Slides=ItemFocus>=170;Nudge=Slides?int(Tap(EKeys::Gamepad_DPad_Right))-int(Tap(EKeys::Gamepad_DPad_Left)):0;
        NavIndex=(NavIndex+List.Num()+(Nudge?0:int(Next)-int(Prev)))%List.Num();
        ItemFocus=List[NavIndex];
        if(South){Pick(ItemFocus);return;}
        if(East||Start){Pick(Screen==5?0:1);return;}
        if(Screen==1){
            if(Tap(EKeys::Six))BenchGun=1;
            if(Tap(EKeys::Seven))BenchGun=2;
            if(Tap(EKeys::U))Upgrade(BenchGun);
        }
        if(Screen==1&&Tap(EKeys::L)){Pick(50);return;}
        if(Screen==3&&(Tap(EKeys::Enter)||North)){Pick(49);return;}
        if(Screen==1&&!Site::Hospital&&GetNetMode()==NM_Standalone&&(Tap(EKeys::H)||North)){Pick(36);return;}
        if(Screen==3&&(Tap(EKeys::J)||Tap(EKeys::Five)||Tap(EKeys::Gamepad_RightShoulder))){
            Bench=Tap(EKeys::Five)?0:Bench==2?1:2;
            OldTake=false;Audition(3);return;
        }
        if(Screen==3&&(Tap(EKeys::One)||Tap(EKeys::Two)||Tap(EKeys::Three)||Tap(EKeys::Four)))Pick(Tap(EKeys::One)?35:Tap(EKeys::Two)?15:Tap(EKeys::Three)?16:14);
        else if(Screen==3&&Tap(EKeys::SpaceBar))Pick(13);
        else if(Tap(EKeys::LeftMouseButton)&&FocusMenu>=0)Pick(FocusMenu);
        else if(Tap(EKeys::Enter))Pick(Screen==1||Screen==5?0:1);
        else if(Tap(EKeys::Escape)||Tap(EKeys::P))Pick(Screen==5?0:1);
        return;
    }
    if(!R->Active)return;
#if !UE_BUILD_SHIPPING
    if(R==ACourierMind::Skin.Get())return;                       // a test has the hands
#endif
    bool Other=North;                                           // the top button: the other gun. Held, it puts this one onto the back
    auto Rack=[&]{
        const bool Rolled=Other||Tap(EKeys::MouseScrollUp)||Tap(EKeys::MouseScrollDown);
        if(R->Slung.Num()&&R->Slung.Num()<=2){
            // One over the shoulder, one on the back.
            if(Tap(EKeys::One))R->Act(30);
            if(Tap(EKeys::Two))R->Act(31);
            if(Rolled)R->Act(32);
            return;
        }
        // The whole rack is open.
        static constexpr int32 Order[]={3,1,2,0,4,5,6,7,8,9,10,11,12,13};const FKey Keys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine,EKeys::Zero,EKeys::Hyphen,EKeys::Equals,EKeys::BackSpace,EKeys::Backslash};
        for(int32 k=0;k<Arsenal::Count;k++)if(Tap(Keys[k]))R->Act(40+Order[k]);
        if(Rolled){int32 i=0;while(i<Arsenal::Count-1&&Order[i]!=R->GunId())++i;R->Act(40+Order[(i+(Other||Tap(EKeys::MouseScrollDown)?1:Arsenal::Count-1))%Arsenal::Count]);}
    };
    if(R->Waits()){
        // The crew gathers. One can take another gun, say that one is ready, or go home again.
        if(Tap(EKeys::Escape)||Tap(EKeys::P)||Start||East){R->Act(99);Page(1);return;}
        if(South||Tap(EKeys::E)||Tap(EKeys::Enter)||Tap(EKeys::SpaceBar)||(WaitInput<=0&&Tap(EKeys::LeftMouseButton))){if(!R->SaidReady)Ear::Ui(this,Ear::Press);R->Act(20);}
        if(Tap(EKeys::N)||Tap(EKeys::Gamepad_DPad_Right))R->Act(25);
        Rack();return;
    }
    if(Tap(EKeys::Escape)||Tap(EKeys::P)||Start){Page(5);return;}
    float DX=0,DY=0;GetInputMouseDelta(DX,DY);
    auto Stick=[this](FKey H,FKey V,float Dead){
        FVector2D Raw(GetInputAnalogKeyState(H),GetInputAnalogKeyState(V));
        const float Size=Raw.Size();
        if(Size<=Dead)return FVector2D::ZeroVector;
        return Raw.GetSafeNormal()*FMath::Clamp((Size-Dead)/(1.f-Dead),0.f,1.f);
    };
    auto Walk=Stick(EKeys::Gamepad_LeftX,EKeys::Gamepad_LeftY,.13f);
    auto Look=Stick(EKeys::Gamepad_RightX,EKeys::Gamepad_RightY,.12f);
    const bool AimPad=Down(EKeys::Gamepad_LeftTrigger)||GetInputAnalogKeyState(EKeys::Gamepad_LeftTriggerAxis)>.22f;
    const bool FirePad=Down(EKeys::Gamepad_RightTrigger)||GetInputAnalogKeyState(EKeys::Gamepad_RightTriggerAxis)>.18f;
    if(!Walk.IsNearlyZero()||!Look.IsNearlyZero()||FirePad||AimPad)Pad=true;
    if(FMath::Abs(DX)+FMath::Abs(DY)>.2f)Pad=false;
    const bool Fallen=R->Fading>0;
    const bool NearAlly=!Fallen&&R->CanReach();
    const bool Aid=Fallen?(Down(EKeys::F)||Down(EKeys::Gamepad_DPad_Up)):((Down(EKeys::E)||Down(EKeys::Gamepad_FaceButton_Left))&&NearAlly);
    if(Aid!=HoldingAid){R->Assist(Aid);HoldingAid=Aid;}
    FVector Move((Down(EKeys::W)?1:0)-(Down(EKeys::S)?1:0)+Walk.Y,(Down(EKeys::D)?1:0)-(Down(EKeys::A)?1:0)+Walk.X,0);
    Move=Move.GetClampedToMaxSize(1);
    if(Hurled&&!Down(EKeys::LeftMouseButton)&&!FirePad)Hurled=false;
    const bool PressFire=!Wheel&&!Hurled&&(Tap(EKeys::LeftMouseButton)||Down(EKeys::LeftMouseButton)||FirePad);
    const bool Crouching=Down(EKeys::C)||Down(EKeys::LeftControl)||Down(EKeys::Gamepad_RightThumbstick);
    const bool WantsSprint=Down(EKeys::LeftShift)||Down(EKeys::Gamepad_LeftThumbstick);
    bool Focus=!Fallen&&!Aid&&!Wheel&&!R->Tending&&!R->IsRolling()&&R->Reload<=0&&(Down(EKeys::RightMouseButton)||AimPad);
    const float Hand=FMath::Clamp(Profile->Hand,.1f,5.f),Steady=FMath::Clamp(Profile->Steady,.1f,5.f),Up=Profile->Flip?-1.f:1.f;
    const float Factor=FMath::Lerp(.135f*Hand,.077f*Hand*Steady,R->AimEase);
    const float PadRate=FMath::Lerp(227.f*Hand,103.f*Hand*Steady,R->AimEase)*FMath::Min(D,.046f)*(.34f+.66f*Look.Size());
    float Across=DX*Factor+Look.X*PadRate,Over=(DY*Factor+Look.Y*PadRate*.78f)*Up;
    // While the satchel is open the hand moves over the six pockets and the eyes stay where they are.
    if(Wheel){WheelAt+=FVector2D(Across,Over*Up)/7;if(WheelAt.Size()>1)WheelAt=WheelAt.GetSafeNormal();WheelPick=WheelAt.Size()>.42f?(FMath::RoundToInt32(FMath::RadiansToDegrees(FMath::Atan2(WheelAt.X,WheelAt.Y))/60)+6)%6:-1;Across=Over=0;}
    R->Counter(Across,Over);
    FRotator Face=GetControlRotation();Face.Yaw+=Across;Face.Pitch=FMath::Clamp(FRotator::NormalizeAxis(Face.Pitch)+Over,-81.,81.);
    SetControlRotation(Face);
    if((Tap(EKeys::X)||Tap(EKeys::Gamepad_DPad_Left))&&!Fallen&&!Aid)R->Reel(true);
    // Whoever keeps it down hangs where it has pulled them.
    {const bool Clutch=!Fallen&&!Aid&&(Down(EKeys::X)||Down(EKeys::Gamepad_DPad_Left));if(Clutch!=R->Grips&&(!Clutch||R->ChainKind==Claw::Wall)){R->Grips=Clutch;R->Act(Clutch?28:26);}}
    if(R->ReelTime>0){
        R->Zoom=R->Checking=WasFast=WasZoom=WasFiring=false;
        RollBuffer=SlideBuffer=R->JumpQueue=0;R->StopJumping();return;
    }
    // On the floor one can let go of it.
    LetGo=Fallen&&(Down(EKeys::G)||Down(EKeys::Gamepad_DPad_Down))?LetGo+D:0;if(LetGo>1.2f){LetGo=0;R->Act(98);return;}
    // F: at once what is missing most, or stop. Held: the satchel opens. Whatever wants the hands more urgently takes them.
    if(Fallen||Aid||R->Roped()||ShowMap){HoldF=0;Wheel=false;}
    else{
        const bool Hold=Down(EKeys::F)||Down(EKeys::Gamepad_DPad_Up);
        if(Hold){HoldF+=D;if(HoldF>.24f&&!Wheel&&!R->Tending){Wheel=true;WheelAt=FVector2D::ZeroVector;WheelPick=-1;}}
        else if(HoldF>0){if(!Wheel)R->Act(3);else if(WheelPick>=0)R->Act(60+Physic::Wheel[WheelPick]);HoldF=0;Wheel=false;}
        if(R->Tending&&WaitInput<=0&&(Tap(EKeys::LeftMouseButton)||Tap(EKeys::RightMouseButton)||Tap(EKeys::LeftShift)||Tap(EKeys::Gamepad_LeftThumbstick)||(FirePad&&!WasPull)||(AimPad&&!WasZoom)))R->Act(69);
    }
    UseBuffer=FMath::Max(0.f,UseBuffer-D);
    // What the finger on the trigger does. The same on the ground and on the chain.
    auto Shoots=[&]{
        if(R->Prism()){
            // This one speaks when the finger lets go. Until then the shutter closes, and whatever takes the gun away takes the word back.
            const bool May=WaitInput<=0&&!ShowMap&&!Wheel&&R->MayFocus()&&R->StowBlend<.3f&&R->Feel.Tend<.35f&&R->RunBlend<.16f;
            if(R->Magazine<=0&&R->Reload<=0&&!R->Tending&&FireTimer<=0&&PressFire&&!WasFiring){Ear::Dry(R);R->StartFire();FireTimer=.3f;PullBuffer=0;}
            else if(!May){if(R->Squeezed)R->Press(false);}
            else if(FireTimer<=0){
                if(PressFire)R->Press(true);
                else if(R->Squeezed||PullBuffer>0){R->StartFire();PullBuffer=0;FireTimer=R->FireGap();Intensity=14;}
            }
            WasFiring=PressFire;return;
        }
        const bool Firing=WaitInput<=0&&!ShowMap&&(PressFire||PullBuffer>0)&&!R->Stowed&&R->StowBlend<.3f&&R->Feel.Tend<.35f;
        if(Firing&&!WasFiring&&R->Magazine<=0&&R->Reload<=0&&R->Heal<=0&&(Tap(EKeys::LeftMouseButton)||FirePad))Ear::Dry(R);
        if(Firing&&FireTimer<=0&&R->Reload<=0&&R->Heal<=0&&R->RunBlend<.16f){
            // Preserve fractional-frame timing while held. A fresh press never borrows time from idle.
            const float Carry=R->Tool==3&&WasFiring?FMath::Max(FireTimer,-.038f):0.f;
            R->StartFire();PullBuffer=0;
            FireTimer=R->FireGap()+Carry;Intensity=14;
        }
        WasFiring=Firing&&R->Reload<=0&&R->Heal<=0;
    };
    if(R->Clings()){
        // Hanging: one hand on the chain, the other one shoots. No step, no roll, no new magazine. Space leaps off.
        R->Checking=WasFast=false;RollBuffer=SlideBuffer=R->JumpQueue=0;R->StopJumping();
        if(Tap(EKeys::SpaceBar)||South){R->Act(29);return;}
        Focus=Focus&&R->Reload<=0;R->Zoom=Focus;if(Focus!=WasZoom){WasZoom=Focus;R->MovementFlags(false,Focus);}
        if(Tap(EKeys::LeftMouseButton)||(FirePad&&!WasPull))PullBuffer=.32f;else PullBuffer=FMath::Max(0.f,PullBuffer-D);WasPull=FirePad;
        if(Tap(EKeys::L)||Tap(EKeys::Gamepad_DPad_Right))R->Act(6);
        Shoots();return;
    }
    if(R->ChainKind){
        // One arm is on the chain. The legs go on, everything else waits. Whoever presses the button already gets it when the hand is free.
        R->Zoom=R->Checking=WasFast=WasZoom=WasFiring=false;RollBuffer=SlideBuffer=R->JumpQueue=0;R->StopJumping();
        if(Tap(EKeys::E)||West)UseBuffer=.45f;
        // Something hangs on it: the trigger hurls it. One can crouch behind it, and it stops bullets.
        if(R->Carries()){if(WaitInput<=0&&(Tap(EKeys::LeftMouseButton)||(FirePad&&!WasPull))){Hurled=true;R->Act(27);}if(Crouching)R->Crouch();else R->UnCrouch();}WasPull=FirePad;
        const FVector Way=FRotator(0,Face.Yaw,0).RotateVector(Move);R->AddMovementInput(Way.GetSafeNormal(),Way.Size());return;
    }
    const FVector Desired=FRotator(0,Face.Yaw,0).RotateVector(Move);
    RollBuffer=FMath::Max(0.f,RollBuffer-D);SlideBuffer=FMath::Max(0.f,SlideBuffer-D);
    if(!Fallen&&!Aid){
        if(East||Tap(EKeys::LeftAlt))RollBuffer=.21f;
        const bool Ground=R->GetCharacterMovement()->IsMovingOnGround();const double Going=R->GetVelocity().Size2D();
        if((Tap(EKeys::C)||Tap(EKeys::LeftControl)||Tap(EKeys::Gamepad_RightThumbstick))&&(WasFast||WantsSprint||Going>480)&&R->Skid<=0)SlideBuffer=.29f;
        // Held in the air: the slide begins with the landing.
        if(Crouching&&!Ground&&Going>430&&R->Skid<=0)SlideBuffer=.16f;
        if(RollBuffer>0&&R->RollCooldown<=0&&R->Skid<.8f&&Ground){
            R->Dodge(Desired.IsNearlyZero()?FRotator(0,Face.Yaw,0).Vector():Desired.GetSafeNormal());
            RollBuffer=SlideBuffer=0;
        }else if(SlideBuffer>0&&!R->IsRolling()&&R->Skid<=0&&Going>450&&Ground){
            R->Act(5);SlideBuffer=0;
        }
        // Whoever still wants to run is back on the feet before the speed is gone.
        else if(R->Skid>0&&!Crouching&&WantsSprint&&Move.X>.15&&R->Glide<445)R->Act(21);
    }
    const bool Roll=R->IsRolling(),Slide=R->Skid>0;
    const bool QueuedSlide=SlideBuffer>0&&!Roll&&!Slide&&WantsSprint&&Move.X>.15&&R->Spry(Strain::Slide)&&!Focus&&!PressFire;
    if(!Aid){
        FVector Input=Desired;
        if(Roll&&!Fallen){
            // Commit through impact and turn out under the player's stick during recovery.
            const double Steer=FMath::SmoothStep(.64f,1.f,R->RollPhase());
            Input=Desired.IsNearlyZero()?R->DodgeAxis:(R->DodgeAxis+Desired*(.82*Steer)).GetSafeNormal2D();
        }
        else if(Slide&&!Fallen)Input=(R->SkidDir+Desired*.5).GetSafeNormal();
        R->AddMovementInput(Input.GetSafeNormal(),Input.Size());
    }
    Focus=Focus&&!Roll;R->Zoom=Focus&&R->StowBlend<.5f;
    // The gun on the back and down again: H, or Y held for a moment. Whoever wants to shoot has it in the hands without asking.
    if(!Fallen&&!Aid&&!Roll){
        const bool Top=Down(EKeys::Gamepad_FaceButton_Top);Other=!Top&&HoldY>0&&HoldY<=.42f;HoldY=Top?HoldY+D:0;
        if(Tap(EKeys::H)||(HoldY>.42f&&HoldY-D<=.42f))R->Act(23);
        else if(R->Stowed&&(PressFire||Focus)&&StowAsk<=0){R->Act(24);StowAsk=.4f;}
        StowAsk=FMath::Max(0.f,StowAsk-D);
    }
    // A press of the trigger is remembered for a moment: whoever runs brings the gun up first, and then the round goes where one looks.
    if(!Hurled&&(Tap(EKeys::LeftMouseButton)||(FirePad&&!WasPull)))PullBuffer=.32f;else PullBuffer=FMath::Max(0.f,PullBuffer-D);WasPull=FirePad;
    const bool Fast=!Fallen&&!Aid&&!Roll&&!Slide&&Move.X>.15&&WantsSprint&&(!Crouching||QueuedSlide)&&!Focus&&!PressFire&&PullBuffer<=0&&R->RecentShot<=0&&!R->Tending&&!R->Winded&&R->Stamina>(WasFast?0:8);
    if(WasFast!=Fast||Focus!=WasZoom){WasFast=Fast;WasZoom=Focus;R->MovementFlags(Fast,Focus);}
    // A dodge owns the movement and firing inputs, but do not discard
    // look controls during it. Coalesce view saves outside the push-in.
    if(!Fallen&&!Aid){
        if(Tap(EKeys::V)||Tap(EKeys::Gamepad_DPad_Down)){
            R->ThirdPerson=!R->ThirdPerson;Profile->First=!R->ThirdPerson;
            PendingViewSave=.92f;
        }
        if(Tap(EKeys::B)||Tap(EKeys::Gamepad_RightShoulder))R->Left=!R->Left;
    }
    if(Fallen||Aid||Roll){
        R->StopJumping();R->Crouch();R->Zoom=false;ShowMap=ShowBag=WasFiring=false;R->Checking=false;
        if(Talk)PushToTalk(false);
        return;
    }
    R->JumpQueue=FMath::Max(0.f,R->JumpQueue-D);
    // One key for all of it: over the thing in front, up onto it, out of a slide, or simply into the air. Held in the air it takes the next edge.
    const bool Hop=Down(EKeys::SpaceBar)||Down(EKeys::Gamepad_FaceButton_Bottom);
    if(Tap(EKeys::SpaceBar)||South)R->JumpQueue=.145f;
    if(R->JumpQueue>0||(Hop&&R->GetCharacterMovement()->IsFalling())){
        Flow::FEdge Edge;
        if(Move.X>.17&&R->FindEdge(Edge)){R->JumpQueue=0;R->Reel(false);return;}
        if(R->JumpQueue>0&&R->GetCharacterMovement()->IsMovingOnGround()){R->JumpQueue=0;if(Slide)R->Act(22);else R->Jump();}
    }else if(!Hop)R->StopJumping();
    // Down on a knee beside whoever lies there.
    if((Crouching&&!QueuedSlide)||Slide||(Aid&&R->Recovery>0))R->Crouch();else R->UnCrouch();
    if(Tap(EKeys::G))Pick(8);
    if((Tap(EKeys::Z)||Tap(EKeys::MiddleMouseButton))&&PlayerCameraManager){
        FHitResult Aim;
        const FVector From=PlayerCameraManager->GetCameraLocation();
        const FVector To=From+PlayerCameraManager->GetCameraRotation().Vector()*18000.;
        if(GetWorld()->LineTraceSingleByChannel(Aim,From,To,ECC_Visibility,FCollisionQueryParams(NAME_None,false,R))){
            PingPoint=Aim.ImpactPoint;PingTime=7.f;
            if(!Ear::Note(R,3)&&CloseTrack)CloseTrack->Clip(193,.38f);
        }
    }
    const bool Use=West&&(R->Near()||R->LiftHere()||R->PostHere()>=0||R->Disconnectable());
    if((Tap(EKeys::E)||Use||(UseBuffer>0&&R->Disconnectable()))&&!NearAlly){UseBuffer=0;R->Act(1);}
    if(Tap(EKeys::L))R->Act(6);
    if(Tap(EKeys::N))R->Act(25);
    // On the stick one button does both: a tap is the lamp, held it is the bell.
    if(Down(EKeys::Gamepad_DPad_Right)){if((HoldBell+=D)>.35f&&!Belled){Belled=true;R->Act(25);}}
    else{if(HoldBell>0&&!Belled)R->Act(6);HoldBell=0;Belled=false;}
    if(Tap(EKeys::Q)||Tap(EKeys::Gamepad_LeftShoulder))R->Act(2);
    if(Tap(EKeys::R)||(West&&!Use&&!NearAlly))R->Act(4);
    R->Checking=Down(EKeys::I);
    Rack();
    if(Tap(EKeys::J)||(Tap(EKeys::Gamepad_Special_Left)&&Down(EKeys::Gamepad_RightShoulder)))R->Act(16);
    ShowMap=Down(EKeys::M)||Down(EKeys::Gamepad_Special_Left);ShowBag=Down(EKeys::Tab);
    if(Tap(EKeys::T)&&GetNetMode()!=NM_Standalone)PushToTalk(true);
    if(Talk&&!Down(EKeys::T))PushToTalk(false);
    if(Tap(EKeys::Y))Muted=!Muted;
    Shoots();
}
// Every twenty seconds one line in the log: how fast this computer draws the game, and where. The build script copies these lines into its report.
void ARelayPilot::Pace(float D,const ARunner* R){
    if(D<=0||D>2)return;
    Frames.Add(D*1000);Paced+=D;if(Paced<20||Frames.Num()<20)return;
    Frames.Sort();const int32 N=Frames.Num();const FVector P=R?R->GetActorLocation():FVector::ZeroVector;
    UE_LOG(LogTemp,Display,TEXT("PACE fps=%.0f middle=%.1fms slow=%.1fms worst=%.1fms screen=%d map=%s at=%.0f,%.0f,%.0f"),N/Paced,Frames[N/2],Frames[N*95/100],Frames.Last(),Screen,*GetWorld()->GetMapName(),P.X,P.Y,P.Z);
    Frames.Reset();Paced=0;
}

void ARelayPilot::PlayerTick(float D){
    Super::PlayerTick(D);
    if(!IsLocalController()||!Profile)return;
    if(PendingViewSave>0&&(PendingViewSave-=D)<=0)Commit();
    for(auto& N:Feed)N.Age+=D;
    if(!Case)Case=MakeShared<FShowcase>();Case->Tick(*this,D);
    PingTime=FMath::Max(0.f,PingTime-D);BellShow=FMath::Max(0.f,BellShow-D);MedalTime=FMath::Max(0.f,MedalTime-D);NoticeTime-=D;WaitInput-=D;FireTimer-=D;RadioLamp-=D;MixMusic(D);Ear::Tick(this,D);
    auto* R=Cast<ARunner>(GetPawn());Pace(D,R);Inside(R);
    if(CloseTrack&&CloseTrack->InReload&&Screen!=3&&R&&(!R->Active||R->Tool!=3||R->Reload<=0||R->Fading>0))CloseTrack->CancelReload();
#if !UE_BUILD_SHIPPING
    if(R)PlayRaid(this,R,D);
    // Isolated test playback using the ordinary controller input path. Run with -DustwakeTest.
    if(FParse::Param(FCommandLine::Get(),TEXT("DustwakeTest"))&&R){
        DemoElapsed+=D;
        if(FParse::Param(FCommandLine::Get(),TEXT("WireProof"))){
            if(DemoElapsed*10.f>=float(DemoStep+1)){
                const int T=++DemoStep;
                auto TestKey=[this,T](FKey K,int At,int HeldFor=1){
                    if(T==At||T==At+HeldFor)InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),K,T==At?IE_Pressed:IE_Released,T==At?1.f:0.f,false,FPlatformTime::Cycles64()));
                };
                if(T==2){Profile->Coils=12;Profile->Music=0;}
                TestKey(EKeys::Six,5);TestKey(EKeys::U,7);TestKey(EKeys::U,9);TestKey(EKeys::U,11);
                TestKey(EKeys::Seven,13);TestKey(EKeys::U,15);TestKey(EKeys::U,17);TestKey(EKeys::U,19);TestKey(EKeys::U,21);
                if(T==24)Pick(0);
                TestKey(EKeys::Six,29);
                if(T>=32&&T<122){
                    const int Id=T<56?0:T<88?1:2;
                    SetControlRotation((Airwave::Tower(Id)+FVector(0,0,148)-R->ViewOrigin()).Rotation());
                }
                for(int Start:{35,67,99}){
                    TestKey(EKeys::X,Start);TestKey(EKeys::E,Start+16);TestKey(EKeys::E,Start+20);
                }
                TestKey(EKeys::LeftMouseButton,122,10);TestKey(EKeys::Seven,135);
                TestKey(EKeys::LeftMouseButton,141,10);TestKey(EKeys::Six,154);
                if(T==31||T==121||T==133||T==152||T==158)UE_LOG(LogTemp,Display,TEXT("PROOF t=%d kit=%d rank=%d gap=%.5f mag=%d stations=%d worth=%d"),T,R->Kit,R->Tune(),R->FireGap(),R->Magazine,R->Stations,R->Value);
                if(T==159){
                    R->Finish(true);
                    TArray<uint8> Save;
                    UGameplayStatics::SaveGameToMemory(Profile,Save);
                    auto* Loaded=Cast<URelayProfile>(UGameplayStatics::LoadGameFromMemory(Save));
                    if(Loaded)UE_LOG(LogTemp,Display,TEXT("PROOF bank=%d rush=%d oxide=%d worth=%d"),Loaded->Coils,Loaded->RushLevel,Loaded->OxideLevel,Loaded->Bank);
                }
                if(T==164)Pick(0);
                if(T>=167&&T<=184)SetControlRotation(FRotator(0,-18,0));
                TestKey(EKeys::X,170);TestKey(EKeys::X,174);
                if(T==179)UE_LOG(LogTemp,Display,TEXT("PROOF cancel=%d cooldown=%.2f"),int(!R->CableOut&&R->ReelTime==0),R->ReelCooldown);
                if(T==186){R->Stations=3;R->Finish(false);}
                if(T==191){
                    UE_LOG(LogTemp,Display,TEXT("PROOF lost bank=%d"),Profile->Coils);
                    FPlatformMisc::RequestExit(false);
                }
            }
            return;
        }
        if(FParse::Param(FCommandLine::Get(),TEXT("GunPass"))){
            if(DemoElapsed*10.f>=float(DemoStep+1)){
                int N=++DemoStep;
                if(N==2){Profile->First=false;Profile->Music=0;}
                if(N==5)Pick(0);
                int k=(N-12)/33,t=(N-12)%33;
                if(N>=12&&k<4){
                    if(t==0){R->Act(k==3?13:10+k);SetControlRotation(FRotator(-9,0,0));}
                    if(t==7)R->StartFire();
                    if(t==13)R->Act(4);
                    if(t==32)UE_LOG(LogTemp,Display,TEXT("GUNPASS tool=%d ammo=%d reserve=%d reload=%.2f"),R->Tool,R->Magazine,R->Reserve,R->Reload);
                }
                if(N>=147)FPlatformMisc::RequestExit(false);
            }
            return;
        }
        if(FParse::Param(FCommandLine::Get(),TEXT("LabLink"))){
            if(!IsLocalController())return;
            const bool Host=HasAuthority();
            if(DemoElapsed>.75f&&DemoStep==0){
                Profile->RushLevel=2;Profile->OxideLevel=3;Deck.Rank=Host?3:2;Deck.Pack=Host?1:0;Pick(0);DemoStep=1;
            }
            if(DemoElapsed>2&&DemoStep==1&&R->Active){R->Act(16);DemoStep=2;}
            if(DemoElapsed>3&&DemoStep==2&&R->Active){R->Dodge(FVector(1,0,0));DemoStep=3;}
            if(DemoElapsed>4&&DemoStep>=3){
                int Rep=0;int Mask=0;
                for(TActorIterator<ARunner> I(GetWorld());I;++I)if(I->Active&&I->RelayDrive){
                    ++Rep;Mask|=1<<I->AnimalStage();
                }
                if((Mask==12&&Rep==2)||DemoElapsed>16){
                    if(DemoStep==3)UE_LOG(LogTemp,Display,TEXT("LABLINK host=%d localTier=%d peers=%d tierMask=%d rate=%.5f"),int(Host),R->AnimalStage(),Rep,Mask,R->FireGap());
                    DemoStep=4;
                }
            }
            if(DemoElapsed>4.5f&&R->Kit==0&&R->Active)R->Act(Host?17:18);
            if(!Host&&DemoElapsed>5&&DemoElapsed<7){
                SetControlRotation((Airwave::Tower(0)+FVector(0,0,148)-R->ViewOrigin()).Rotation());
                static bool Launch=false;
                if(!Launch&&DemoElapsed>5.4f){R->Reel(true);Launch=true;}
            }
            if(!Host&&DemoElapsed>7.3&&DemoElapsed<7.55&&!R->Stations)R->Act(1);
            if(DemoElapsed>(Host?12.:9.)){
                static bool Seen=false;
                if(!Seen)for(TActorIterator<ARunner> I(GetWorld());I;++I)if(I->Active)
                    UE_LOG(LogTemp,Display,TEXT("WIRENET host=%d kit=%d rank=%d medal=%d pos=%s"),int(Host),I->Kit,I->Tune(),I->Stations,*I->GetActorLocation().ToCompactString());
                Seen=true;
            }
            if(DemoElapsed>(Host?18:11))FPlatformMisc::RequestExit(false);
            return;
        }
        if(FParse::Param(FCommandLine::Get(),TEXT("DustwakePlates"))){ShootPlates(this,R,D);return;}
        if(FParse::Param(FCommandLine::Get(),TEXT("StudioReview"))){Deck.Test(this);return;}
        if(FParse::Param(FCommandLine::Get(),TEXT("FieldQA"))){AudioCheck(R);return;}
        if(FParse::Param(FCommandLine::Get(),TEXT("CrownTest"))){CrownTest(R,D);return;}
        if(FParse::Param(FCommandLine::Get(),TEXT("DustwakeShoulder"))){
            if(DemoElapsed*10.f>=float(DemoStep+1)){
                ++DemoStep;
                auto Key=[this](FKey K,bool On){InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),K,On?IE_Pressed:IE_Released,On?1.f:0.f,false,FPlatformTime::Cycles64()));};
                auto View=[this,R](const TCHAR* Name){
                    UE_LOG(LogTemp,Display,TEXT("SHOULDER %s fov=%.1f body=%d mag=%d old=%d"),Name,PlayerCameraManager->GetFOVAngle(),R->GetMesh()->IsVisible(),R->Magazine,OldTake);
                    FScreenshotRequest::RequestScreenshot(FString(Name),false,false);
                };
                if(DemoStep==1){Profile->Music=0;Profile->First=true;}
                if(DemoStep==5)Pick(0);
                if(DemoStep==11)Key(EKeys::V,true);
                if(DemoStep==12)Key(EKeys::V,false);
                if(DemoStep==18){View(TEXT("Wide"));Key(EKeys::RightMouseButton,true);}
                if(DemoStep==24){View(TEXT("Close"));Key(EKeys::LeftMouseButton,true);}
                if(DemoStep==28){View(TEXT("ShoulderBurst"));Key(EKeys::LeftMouseButton,false);}
                if(DemoStep==31)Key(EKeys::B,true);
                if(DemoStep==32)Key(EKeys::B,false);
                if(DemoStep==37){View(TEXT("Reverse"));Key(EKeys::F8,true);}
                if(DemoStep==38)Key(EKeys::F8,false);
                if(DemoStep==41){View(TEXT("Older"));Key(EKeys::F8,true);}
                if(DemoStep==42)Key(EKeys::F8,false);
                if(DemoStep==44){View(TEXT("Newer"));Key(EKeys::RightMouseButton,false);Key(EKeys::R,true);}
                if(DemoStep==45)Key(EKeys::R,false);
                if(DemoStep==48){UE_LOG(LogTemp,Display,TEXT("SHOULDER reload=%d"),CloseTrack&&CloseTrack->InReload);Key(EKeys::Four,true);}
                if(DemoStep==49)Key(EKeys::Four,false);
                if(DemoStep==52){
                    UE_LOG(LogTemp,Display,TEXT("SHOULDER cancelled=%d equip=%d"),CloseTrack&&!CloseTrack->InReload,R->Tool);
                    FPlatformMisc::RequestExit(false);
                }
            }
            return;
        }
        if(FParse::Param(FCommandLine::Get(),TEXT("DustwakeCadence"))){
            if(DemoElapsed*10.f>=float(DemoStep+1)){
                ++DemoStep;
                auto Key=[this](FKey K,bool On){InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),K,On?IE_Pressed:IE_Released,On?1.f:0.f,false,FPlatformTime::Cycles64()));};
                if(DemoStep==1){Profile->Music=0;Profile->First=true;if(FParse::Param(FCommandLine::Get(),TEXT("PeakTest")))Deck.Rank=3;}
                if(DemoStep==4)Pick(0);
                if(DemoStep==7&&Deck.Rank==3)R->Act(16);
                if(DemoStep==10){SetControlRotation(FRotator(32,0,0));Key(EKeys::RightMouseButton,true);}
                if(DemoStep==15)Key(EKeys::LeftMouseButton,true);
                if(DemoStep==35)Key(EKeys::LeftMouseButton,false);
                if(DemoStep==43){
                    UE_LOG(LogTemp,Display,TEXT("CADENCE mag=%d queued=%d played=%d rise=%.3f side=%.3f"),R->Magazine,CloseTrack?CloseTrack->QueuedCount():-1,CloseTrack?CloseTrack->PlayedCount():-1,R->Rise,R->SidePull);
                    FPlatformMisc::RequestExit(false);
                }
            }
            return;
        }
        if(FParse::Param(FCommandLine::Get(),TEXT("DustwakePair"))&&GetNetMode()==NM_Standalone){
            if(DemoElapsed*10.f>=float(DemoStep+1)){
                ++DemoStep;
                if(DemoStep==2){Profile->Music=0;Page(3);}
                if(DemoStep==9)UAudioMixerBlueprintLibrary::StartRecordingOutput(this,18.f);
                if(DemoStep==15||DemoStep==55||DemoStep==95||DemoStep==135){
                    OldTake=DemoStep==15||DemoStep==95;
                    Profile->Mix=DemoStep>=95?1:0;
                    Audition(3);
                }
                if(DemoStep==170){
                    UAudioMixerBlueprintLibrary::StopRecordingOutput(this,EAudioRecordingExportType::WavFile,TEXT("WrenPair"),TEXT(""));
                    UE_LOG(LogTemp,Display,TEXT("WREN PAIR queued=%d played=%d"),CloseTrack?CloseTrack->QueuedCount():-1,CloseTrack?CloseTrack->PlayedCount():-1);
                }
                if(DemoStep==181)FPlatformMisc::RequestExit(false);
            }
            return;
        }
        if(FParse::Param(FCommandLine::Get(),TEXT("DustwakeStudio"))&&GetNetMode()==NM_Standalone){
            const int N=int(DemoElapsed*2);
            if(N>DemoStep){
                ++DemoStep;
                if(DemoStep==1){Profile->Music=0;Page(3);}
                if(DemoStep==2)UAudioMixerBlueprintLibrary::StartRecordingOutput(this,23.f);
                if(DemoStep>=3&&DemoStep<=35&&(DemoStep-3)%8==0){
                    Profile->Mix=(DemoStep-3)/8;
                    Audition(3);
                    UE_LOG(LogTemp,Display,TEXT("NIGHT studio perspective=%d"),Profile->Mix);
                }
                if(DemoStep==6)FScreenshotRequest::RequestScreenshot(TEXT("StudioWren"),false,false);
                if(DemoStep==40)UAudioMixerBlueprintLibrary::StopRecordingOutput(this,EAudioRecordingExportType::WavFile,TEXT("WrenStudio"),TEXT(""));
                if(DemoStep==43)FPlatformMisc::RequestExit(false);
            }
            return;
        }
        if(FParse::Param(FCommandLine::Get(),TEXT("DustwakeMixTest"))&&GetNetMode()==NM_Standalone){
            const int Step=int(DemoElapsed*2);
            if(Step>DemoStep){
                ++DemoStep;
                if(DemoStep==1){
                    Profile->Music=0;Page(3);
                    // Maintain a continuous submix clock in the offline recording during silent gaps.
                    if(auto* Floor=DW::Audio(TEXT("Drift")))UGameplayStatics::PlaySound2D(this,Floor,.00018f);
                }
                if(DemoStep==3)UAudioMixerBlueprintLibrary::StartRecordingOutput(this,44.f);
                const int Cues[]={4,0,1,2,3,0,1,0,1};
                if(DemoStep>=4&&(DemoStep-4)%9==0){
                    int n=(DemoStep-4)/9;
                    if(n<9){Profile->Mix=Cues[n];Audition(n<5?0:n<7?1:2);}
                }
                if(DemoStep==15)FScreenshotRequest::RequestScreenshot(TEXT("Studio"),false,false);
                if(DemoStep==85)UAudioMixerBlueprintLibrary::StopRecordingOutput(this,EAudioRecordingExportType::WavFile,TEXT("Room04"),TEXT(""));
                if(DemoStep==89)FPlatformMisc::RequestExit(false);
            }
            return;
        }
        if(FParse::Param(FCommandLine::Get(),TEXT("DustwakeBeaconTest"))&&GetNetMode()==NM_Standalone){
            if(int(DemoElapsed*2)>DemoStep){
                ++DemoStep;
                if(DemoStep==3){Crew=1;Pick(0);}
                if(DemoStep==6){
                    auto* Courier=GetWorld()->SpawnActor<ARunner>(FVector(-7000,-400,122),FRotator::ZeroRotator);
                    if(Courier){
                        Courier->Enter(0,0,1,1,0,false);Courier->TeleportTo(FVector(-7100,177,105),FRotator::ZeroRotator);
                        Courier->TakeHit(155,nullptr);
                    }
                }
                if(DemoStep==8)SetControlRotation(FRotator(29,2,0));
                if(DemoStep==10)FScreenshotRequest::RequestScreenshot(TEXT("Redline"),false,false);
                if(DemoStep==13)SetControlRotation(FRotator(0,0,0));
                if(DemoStep==14)FScreenshotRequest::RequestScreenshot(TEXT("Crew"),false,false);
                if(DemoStep==72){
                    for(TActorIterator<ARunner> It(GetWorld());It;++It)if(*It!=R)UE_LOG(LogTemp,Display,TEXT("CHOIR timeout active=%d down=%.1f"),int(It->Active),It->Fading);
                    FPlatformMisc::RequestExit(false);
                }
            }
            return;
        }
        if(FParse::Param(FCommandLine::Get(),TEXT("DustwakeSpaces"))&&GetNetMode()==NM_Standalone){
            if(int(DemoElapsed*2)>DemoStep){
                ++DemoStep;
                if(DemoStep==3)Pick(0);
                if(DemoStep==6||DemoStep==14)R->StartFire();
                if(DemoStep==10)R->TeleportTo(FVector(-6920,2730,119),FRotator::ZeroRotator);
                if(DemoStep==17)FScreenshotRequest::RequestScreenshot(TEXT("Factory"),false,false);
                if(DemoStep==18)R->TeleportTo(FVector(-10400,0,119),FRotator::ZeroRotator);
                if(DemoStep==20||DemoStep==24){
                    FVector P=DemoStep==20?FVector(-5530,0,116):FVector(-8200,-754,116);
                    auto* Actor=GetWorld()->SpawnActor<ARunner>(P,FRotator::ZeroRotator);
                    if(Actor){Actor->Shot(P+FVector(720,0,0),0,1,0,false,0);Actor->SetLifeSpan(1.8f);}
                }
                if(DemoStep==29)FPlatformMisc::RequestExit(false);
            }
            return;
        }
        if(FParse::Param(FCommandLine::Get(),TEXT("DustwakeRescue"))){
            const bool Party=GetNetMode()!=NM_Standalone;
            int N=int(DemoElapsed*2);
            if(N>DemoStep){
                ++DemoStep;
                if(DemoStep==3){Crew=1;Pick(0);}
                if(!Party&&DemoStep==7)R->TakeHit(23,nullptr);
                if(!Party&&DemoStep==8)FScreenshotRequest::RequestScreenshot(TEXT("Broken"),false,false);
                if(!Party&&DemoStep==10)R->TakeHit(120,nullptr);
                if(!Party&&DemoStep==13)FScreenshotRequest::RequestScreenshot(TEXT("Downed"),false,false);
                if(!Party&&(DemoStep==14||DemoStep==25)){
                    bool Press=DemoStep==14;
                    InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),EKeys::F,Press?IE_Pressed:IE_Released,Press?1.f:0.f,false,FPlatformTime::Cycles64()));
                }
                if(Party&&GetNetMode()==NM_ListenServer&&DemoStep==23){
                    for(TActorIterator<ARunner> It(GetWorld());It;++It)if(It->Active&&*It!=R){
                        R->TeleportTo(It->GetActorLocation()+FVector(148,20,68),FRotator::ZeroRotator);
                        R->TakeHit(180,nullptr);break;
                    }
                }
                if(Party&&GetNetMode()==NM_Client&&DemoStep>9&&DemoStep<27&&R->CanReach()&&!R->Recovery)R->Assist(true);
                if(DemoStep==(Party?38:26))UE_LOG(LogTemp,Display,TEXT("CHOIR rescue test down=%.1f spent=%d active=%d hp=%d"),R->Fading,int(R->Spent),int(R->Active),R->Hp);
                if(DemoStep==(Party?(GetNetMode()==NM_Client?40:56):28))FPlatformMisc::RequestExit(false);
            }
            return;
        }
        const bool MixTest=GetNetMode()==NM_Standalone&&FParse::Param(FCommandLine::Get(),TEXT("DustwakeBounce"));
        if(DemoStep>=14&&GetNetMode()==NM_Standalone&&FParse::Param(FCommandLine::Get(),TEXT("DustwakeRoute"))){
            // Walk the perimeter and call a lift through regular movement and interact actions.
            const FVector Position=R->GetActorLocation();
            if(DemoElapsed>95||Screen==4){
                UE_LOG(LogTemp,Display,TEXT("DUSTWAKE route completed success=%d items=%d contract=%d elapsed=%.2f"),Success,Recovered,Completed,DemoElapsed);
                FPlatformMisc::RequestExit(false);
                return;
            }
            FVector Dest=Position.Y<9220?FVector(-9670,9330,96):FVector(-1900,9330,96);
            SetControlRotation((Dest-Position).Rotation());
            if(!R->LiftHere()){
                // Stands still while the hands are busy.
                auto* C=R->Near();const bool Take=R->Digging||(C&&R->Room()&&R->Fits(C));
                if(!Take)R->AddMovementInput((Dest-Position).GetSafeNormal2D());
                else if(!R->Digging)R->Act(1);
            }else if(!R->Lift)R->Act(1);
            if(R->Hp+R->HpDue<=60&&R->Remedy()>=0&&R->Heal<=0)R->Act(3);
            // This check is about the way, the box, the lift and the way home. Whoever never fires a shot would not live that long, so nobody dies of it here.
            if(R->Active&&R->Hp<50)R->Hp=50;
            if(!R->Pulse&&DemoElapsed>13)R->Act(2);
            if(FMath::FloorToInt(DemoElapsed)>DemoStep-7){
                DemoStep++;
                UE_LOG(LogTemp,Display,TEXT("DUSTWAKE walking %s HP=%d cargo=%d lift=%.1f"),*Position.ToString(),R->Hp,R->Cargo,R->Lift);
            }
            return;
        }
        const bool Reel=FParse::Param(FCommandLine::Get(),TEXT("DustwakeReel"));
        const bool Showcase=Reel||FParse::Param(FCommandLine::Get(),TEXT("DustwakeTour"));
        if(Showcase&&R->Active&&DemoElapsed>10.35f){
            const float T=DemoElapsed-10.35f;
            const float Pan=FMath::SmoothStep(0.f,1.25f,T)-FMath::SmoothStep(1.48f,3.8f,T);
            SetControlRotation(FRotator(-4.8*Pan+2.1*FMath::SmoothStep(2.f,3.65f,T),37*Pan,0));
        }
        const bool Night=FParse::Param(FCommandLine::Get(),TEXT("DustwakeWren"));
        if(Reel&&!Night&&DemoElapsed>4.55f&&DemoElapsed<14.48f){
            FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Reel_%06llu"),(uint64)GFrameCounter),false,false);
        }
        if(Night){
            if(Reel&&DemoElapsed>.85f&&DemoElapsed<9.89f)FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Night_%06llu"),(uint64)GFrameCounter),false,false);
            if(DemoElapsed>2.55f){
                const float T=DemoElapsed;
                const float Pan=FMath::SmoothStep(2.55f,3.67f,T)-FMath::SmoothStep(3.74f,4.47f,T);
                const float End=FMath::SmoothStep(8.08f,9.83f,T);
                SetControlRotation(FRotator(-1.-2.6f*Pan+End*4.,-13*Pan+End*20,0));
            }
            if(DemoElapsed>2.f&&DemoElapsed<2.52f)SetControlRotation(FRotator(-1,0,0));
            const int Cue=FMath::FloorToInt(DemoElapsed*4);
            if(Cue>DemoStep){
                ++DemoStep;
                auto Hit=[this](FKey K,bool On){InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),K,On?IE_Pressed:IE_Released,On?1.f:0.f,false,FPlatformTime::Cycles64()));};
                auto View=[this,R,Reel](const TCHAR* Name){
                    const FVector Palm=R->Feel.Left.GetLocation();
                    UE_LOG(LogTemp,Display,TEXT("NIGHT %s tool=%d mag=%d load=%.3f fov=%.1f hand=%s"),Name,R->Tool,R->Magazine,R->Reload,PlayerCameraManager->GetFOVAngle(),*Palm.ToString());
                    if(!Reel)FScreenshotRequest::RequestScreenshot(FString(Name),false,false);
                };
                switch(DemoStep){
                case 1:if(MixTest){Profile->Music=0;UAudioMixerBlueprintLibrary::StartRecordingOutput(this,12.f);}break;
                case 2:Profile->First=true;Pick(0);break;
                case 7:View(TEXT("Ready"));Hit(EKeys::W,true);Hit(EKeys::LeftShift,true);break;
                case 9:Hit(EKeys::C,true);break;
                case 10:View(TEXT("Slide"));Hit(EKeys::C,false);Hit(EKeys::LeftShift,false);Hit(EKeys::W,false);break;
                case 12:Hit(EKeys::I,true);break;
                case 15:View(TEXT("Inspect"));Hit(EKeys::I,false);break;
                case 17:Hit(EKeys::LeftMouseButton,true);break;
                case 20:View(TEXT("Burst"));Hit(EKeys::LeftMouseButton,false);Hit(EKeys::R,true);break;
                case 21:Hit(EKeys::R,false);View(TEXT("Unlock"));break;
                case 23:View(TEXT("Fetch"));break;
                case 25:View(TEXT("Feed"));break;
                case 26:View(TEXT("Seat"));break;
                case 28:View(TEXT("Restored"));Hit(EKeys::RightMouseButton,true);break;
                case 30:View(TEXT("Lens"));Hit(EKeys::LeftMouseButton,true);break;
                case 32:Hit(EKeys::RightMouseButton,false);Hit(EKeys::LeftMouseButton,false);break;
                case 34:Hit(EKeys::Four,true);break;
                case 35:Hit(EKeys::Four,false);break;
                case 37:View(TEXT("Legacy"));Hit(EKeys::One,true);break;
                case 38:Hit(EKeys::One,false);break;
                case 40:View(TEXT("Switch"));if(MixTest)UAudioMixerBlueprintLibrary::StopRecordingOutput(this,EAudioRecordingExportType::WavFile,TEXT("WrenTake"),TEXT(""));break;
                case 41:FPlatformMisc::RequestExit(false);break;
                }
            }
            return;
        }
        const int Stage=FMath::FloorToInt(DemoElapsed*2);
        if(Stage>DemoStep){
            DemoStep++;
            auto Key=[this](FKey K,bool On){
                InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),K,On?IE_Pressed:IE_Released,On?1.f:0.f,false,FPlatformTime::Cycles64()));
            };
            auto Capture=[this,R,Reel](const TCHAR* Name){
                UE_LOG(LogTemp,Display,TEXT("DUSTWAKE QA %s page=%d active=%d third=%d mag=%d cargo=%d pos=%s"),Name,Screen,R->Active,R->ThirdPerson,R->Magazine,R->Cargo,*R->GetActorLocation().ToString());
                if(R->Active){
                    auto* M=R->GetMesh();
                    UE_LOG(LogTemp,Display,TEXT("QA actor frame %llu head=%s mesh=%s extent=%s visible=%d"),(uint64)GFrameCounter,
                        *R->GetActorTransform().InverseTransformPosition(M->GetSocketLocation(TEXT("head"))).ToString(),
                        *M->GetComponentScale().ToString(),*M->Bounds.BoxExtent.ToString(),int(M->IsVisible()));
                }
                if(!Reel&&!FParse::Param(FCommandLine::Get(),TEXT("nullrhi")))FScreenshotRequest::RequestScreenshot(FString(Name),false,false);
            };
            switch(DemoStep){
            case 1: if(MixTest)UAudioMixerBlueprintLibrary::StartRecordingOutput(this,15.f);break;
            case 3: Capture(TEXT("Home"));break;
            case 4: Pick(3);break;
            case 5: Capture(TEXT("Sound"));Pick(35);break;
            case 7: Pick(1);break;
            case 8: Key(EKeys::Enter,true);break;
            case 9: Key(EKeys::Enter,false);break;
            case 11: Capture(TEXT("Shoulder"));Key(EKeys::W,true);break;
            case 13: Capture(TEXT("Stride"));break;
            case 14: Key(EKeys::W,false);Key(EKeys::E,true);if(FParse::Param(FCommandLine::Get(),TEXT("DustwakeRoute")))Key(EKeys::LeftShift,true);break;
            case 15: Key(EKeys::E,false);
                if(FParse::Param(FCommandLine::Get(),TEXT("DustwakeSurvey")))Key(EKeys::C,true);
                else Key(EKeys::V,true);
                break;
            case 16: if(FParse::Param(FCommandLine::Get(),TEXT("DustwakeSurvey"))){Capture(TEXT("Crouch"));Key(EKeys::C,false);Key(EKeys::V,true);}Key(EKeys::V,false);break;
            case 17: Capture(TEXT("First"));Key(EKeys::LeftMouseButton,true);break;
            case 18: Key(EKeys::LeftMouseButton,false);Key(EKeys::RightMouseButton,true);break;
            case 20: Capture(TEXT("Focus"));Key(EKeys::RightMouseButton,false);Key(EKeys::R,true);break;
            case 21: Capture(TEXT("Drop"));Key(EKeys::R,false);if(Showcase)Key(EKeys::D,true);else Key(EKeys::M,true);break;
            case 22: Capture(TEXT("Map"));break;
            case 23: Capture(TEXT("Lock"));Key(EKeys::M,false);Key(EKeys::D,false);if(Showcase)Key(EKeys::W,true);break;
            case 24: Key(EKeys::Two,true);break;
            case 25: Key(EKeys::Two,false);Key(EKeys::W,false);if(Showcase)Key(EKeys::Q,true);break;
            case 26: Capture(TEXT("Knell"));Key(EKeys::Three,true);break;
            case 27: Key(EKeys::Three,false);if(Showcase){Key(EKeys::Q,false);Key(EKeys::A,true);}break;
            case 28: Capture(TEXT("Vespers"));Key(EKeys::A,false);break;
            case 29: if(MixTest)UAudioMixerBlueprintLibrary::StopRecordingOutput(this,EAudioRecordingExportType::WavFile,TEXT("RaidTest"),TEXT(""));break;
            case 30: if(GetNetMode()!=NM_ListenServer)FPlatformMisc::RequestExit(false);break;
            case 65: FPlatformMisc::RequestExit(false);break;
            }
        }
    }
#endif
    if(!Talk||!Mic||!R)return;
    if(Screen||!R->Active||!IsInputKeyDown(EKeys::T)){PushToTalk(false);return;}
    uint32 Bytes=0;
    if(Mic->GetCaptureState(Bytes)==EVoiceCaptureState::Ok&&Bytes>0&&Bytes<64000){
        TArray<uint8> Data;Data.SetNumUninitialized(Bytes);
        uint32 Read=0;Mic->GetVoiceData(Data.GetData(),Bytes,Read);
        PendingVoice.Append(Data.GetData(),FMath::Min(Bytes,Read));
        while(PendingVoice.Num()>=640){
            TArray<uint8> Frame;Frame.Append(PendingVoice.GetData(),640);R->Radio(Frame);
            PendingVoice.RemoveAt(0,640,EAllowShrinking::No);
        }
    }
}
void ARelayPilot::PushToTalk(bool On){
    if(!On){
        if(Mic){Mic->Stop();Mic.Reset();}Talk=false;PendingVoice.Reset();return;
    }
    if(Talk||GetNetMode()==NM_Standalone)return;
    Mic=FVoiceModule::Get().CreateVoiceCapture(TEXT(""),16000,1);
    Talk=Mic&&Mic->Start();
    if(!Talk){Notice=TEXT("No microphone available");NoticeTime=3;Mic.Reset();}
}
void ARunner::Radio_Implementation(const TArray<uint8>& Data){
    if(Data.Num()!=640||!Active||SignalBudget>6500)return;
    SignalBudget+=640;
    for(TActorIterator<ARunner> I(GetWorld());I;++I){
        if(*I!=this&&I->Active&&DW::Flat(*I,GetActorLocation())<2600)I->Receive(this,Data);
    }
}
void ARunner::Receive_Implementation(ARunner* Sender,const TArray<uint8>& Data){
    auto* PC=Cast<ARelayPilot>(GetController());
    if(!PC||PC->Muted||!IsValid(Sender)||Data.Num()!=640)return;
    PC->RadioLamp=.24;Sender->PlayVoice(Data);
}
void ARunner::PlayVoice(const TArray<uint8>& Samples){
    if(!VoiceWave){
        VoiceWave=NewObject<USoundWaveProcedural>(this);
        VoiceWave->SetSampleRate(16000);VoiceWave->NumChannels=1;
        VoiceWave->Duration=INDEFINITELY_LOOPING_DURATION;VoiceWave->bLooping=false;
        VoiceOut=NewObject<UAudioComponent>(this);VoiceOut->SetupAttachment(RootComponent);
        VoiceOut->bAutoActivate=false;VoiceOut->bOverrideAttenuation=true;
        auto& Att=VoiceOut->AttenuationOverrides;Att.bAttenuate=true;Att.bSpatialize=true;
        Att.AttenuationShapeExtents=FVector(300,0,0);Att.FalloffDistance=2300;
        VoiceOut->SetSound(VoiceWave);VoiceOut->RegisterComponent();
    }
    if(VoiceWave->GetAvailableAudioByteCount()>11000)VoiceWave->ResetAudio();
    VoiceWave->QueueAudio(Samples.GetData(),Samples.Num());
    if(!VoiceOut->IsPlaying())VoiceOut->Play();
}


#include "Studio.inl"
