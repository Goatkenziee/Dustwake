// A whole run with nobody at the keyboard: the mind of a computer courier presses the buttons in the player's own body. Camera, hands, screen, sound and book stay the player's,
// and the other crews come in as they always do.
// Dustwake.exe -DustwakeRaid [-RaidFor=1500] [-RaidShot=20] [-RaidLeave=430]       without -DustwakeTest, which sends nobody else in
// RaidFor: seconds until the test gives up. RaidShot: seconds between two pictures. RaidLeave: from this second of the run on the crew wants to be out.
// Writes a line AUTO every ten seconds. Never compiled into Shipping. Nothing here runs without the switch.
static void PlayRaid(ARelayPilot* P,ARunner* R,float D){
    static const bool On=FParse::Param(FCommandLine::Get(),TEXT("DustwakeRaid"));if(!On)return;
    static float Age=0,Long=1500,Every=20,Leave=0,Step=0,Line=0,Picture=0,Worst=0,Sum=0;static int32 Stage=-1,Shots=0,Frames_=0,Was=0;static TWeakObjectPtr<ACourierMind> Mind;
    if(Stage<0){Stage=0;FParse::Value(FCommandLine::Get(),TEXT("RaidFor="),Long);FParse::Value(FCommandLine::Get(),TEXT("RaidShot="),Every);FParse::Value(FCommandLine::Get(),TEXT("RaidLeave="),Leave);}
    Age+=D;Step+=D;Line+=D;Picture+=D;Sum+=D;Frames_++;Worst=FMath::Max(Worst,D);
    const auto* Room=Site::Hospital?Site::RoomAt(R->GetActorLocation()):nullptr;const FString Where=Room?FString(Room->Name):TEXT("none");
    auto Shoot=[&](const TCHAR* What){FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Raid_%03d_%s"),Shots++,What),false,false);Picture=0;};
    auto Next=[&](int32 To){Stage=To;Step=0;};
    if(Age>Long&&Stage<9){UE_LOG(LogTemp,Warning,TEXT("AUTO gives up after %.0f in stage %d"),Age,Stage);Shoot(TEXT("late"));Next(9);}
    switch(Stage){
    case 0:                                                      // the book: GO IN
        if(R->Active){UE_LOG(LogTemp,Display,TEXT("AUTO asked, crew=%d"),R->CrewId);Next(1);}
        else if(Step>7){Step=5;P->Pick(0);}
        break;
    case 1:                                                      // the line in front of the gate
        if(!R->Active)Next(0);
        else if(!R->Waits()){
            Mind=ACourierMind::Shadow(R);Was=R->Hp+R->Buffer;
            UE_LOG(LogTemp,Display,TEXT("AUTO in after %.0f room=%s mind=%d"),Age,*Where,int32(Mind.IsValid()));Next(2);
        }else if(Step>3&&!R->SaidReady){Shoot(TEXT("line"));R->Act(20);}
        break;
    case 2:{                                                     // the run
        if(!R->Active){
            UE_LOG(LogTemp,Display,TEXT("AUTO out rode=%d hp=%d worth=%d things=%d kills=%d screen=%d"),int32(R->Rode),R->Hp,R->Value,R->Cargo,R->Kills,P->Screen);
            if(Mind.IsValid())Mind->Destroy();Next(3);break;
        }
        auto* M=Mind.Get();if(!M)break;
        if(!R->Rides)P->SetControlRotation(M->GetControlRotation());
        if(const int32 Now=R->Hp+R->Buffer;Now!=Was){if(Now<Was&&R->HurtBy.IsValid())M->Hurt(R->HurtBy.Get());Was=Now;}
        if(auto* Mode=P->GetWorld()->GetAuthGameMode<ARelayMode>();Mode&&Leave>0&&R->CrewId>0&&R->CrewId<=ARaidState::Crews)Mode->Plans[R->CrewId-1].Patience=Leave;
        if(Every>0&&Picture>Every)Shoot(*Where);
        break;}
    case 3:if(Step>5){Shoot(TEXT("home"));Next(9);}break;
    default:if(Step>3){UE_LOG(LogTemp,Display,TEXT("AUTO finished"));FPlatformMisc::RequestExit(false);Next(9);}return;
    }
    if(Line<10)return;
    const auto* S=ARaidState::Of(P);FString In;if(S)for(const uint8 N:S->Inside)In.AppendInt(N);
    int32 Machines=0,Awake=0;for(TActorIterator<ASentry> I(P->GetWorld());I;++I)if(I->Hull>0){Machines++;Awake+=I->Chasing;}
    UE_LOG(LogTemp,Display,TEXT("AUTO %.0f stage=%d run=%.0f room=%s at=%.0f,%.0f,%.0f job=%d hp=%d plate=%d down=%.0f gun=%d rounds=%d+%d pack=%d/%d worth=%d kills=%d inside=%s machines=%d awake=%d fps=%.0f worst=%.0fms"),
        Age,Stage,S?S->Age():0.f,*Where,R->GetActorLocation().X,R->GetActorLocation().Y,R->GetActorLocation().Z,Mind.IsValid()?int32(Mind->Job):-1,R->Hp,R->Buffer,R->Fading,R->GunId(),R->Magazine,R->Reserve,
        R->Cargo,R->Capacity,R->Value,R->Kills,*In,Machines,Awake,Frames_/FMath::Max(.01f,Sum),Worst*1000);
    Line=0;Sum=Worst=0;Frames_=0;
}
