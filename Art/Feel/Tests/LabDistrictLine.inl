// Same player-controller input sequence for both captures. No pawn teleport or changes to game time.
if(FParse::Param(FCommandLine::Get(),TEXT("DistrictLine"))){
    const bool Before=FParse::Param(FCommandLine::Get(),TEXT("PriorLine"));
    static int N=0;
    const int StopAt=154;
    const float Now=DemoElapsed;
    while(N<StopAt&&Now+.0001f>=(N+1)*.1f){
        ++N;
        if(N==1){Profile->Music=0;if(Music)Music->Stop();Profile->First=false;Deck.Rank=0;}
        if(N==5)Pick(0);
        switch(N){
            case 12:Key(EKeys::W,true);Key(EKeys::LeftShift,true);break;
            case 26:Key(EKeys::W,false);Key(EKeys::LeftShift,false);break;
            case 37:Key(EKeys::W,true);Key(EKeys::LeftShift,true);break;
            case 45:Key(EKeys::C,true);break;
            case 50:Key(EKeys::C,false);break;
            case 52:Key(EKeys::LeftShift,false);break;
            case 54:Key(EKeys::LeftAlt,true);break;
            case 55:Key(EKeys::LeftAlt,false);break;
            case 67:Key(EKeys::SpaceBar,true);break;
            case 70:Key(EKeys::SpaceBar,false);break;
            case 77:Key(EKeys::W,false);break;
            case 81:Key(EKeys::LeftControl,true);Key(EKeys::D,true);break;
            case 90:Key(EKeys::D,false);break;
            case 91:Key(EKeys::LeftControl,false);break;
            case 96:Key(EKeys::RightMouseButton,true);break;
            case 100:case 104:case 120:Key(EKeys::LeftMouseButton,true);break;
            case 101:case 109:case 126:Key(EKeys::LeftMouseButton,false);break;
            case 110:Key(EKeys::RightMouseButton,false);break;
            case 112:Key(EKeys::J,true);break;
            case 113:Key(EKeys::J,false);break;
            case 116:Key(EKeys::V,true);break;
            case 117:Key(EKeys::V,false);break;
            case 128:Key(EKeys::R,true);break;
            case 129:Key(EKeys::R,false);break;
        }
        if(N%2==0||N==127)UE_LOG(LogTemp,Display,TEXT("LINE t=%.1f v=%.0f z=%.1f skid=%.2f roll=%.2f air=%d crouch=%d clip=%d ammo=%d flux=%d reload=%.2f p=%s"),N*.1f,R->GetVelocity().Size2D(),R->GetVelocity().Z,R->Skid,R->Tumble,R->GetCharacterMovement()->IsFalling(),int(R->bIsCrouched),R->Playing,R->Magazine,int(R->RelayDrive),R->Reload,*R->GetActorLocation().ToCompactString());
    }
    if(N>=6&&N<100){
        const float Pivot=FMath::SmoothStep(2.94f,3.59f,Now),Turn=FMath::SmoothStep(8.75f,9.58f,Now);
        SetControlRotation(FRotator(-13.f+Turn*5.f,-11.f+Pivot*17.f+Turn*14.f,0));
    }
    if(Record&&Now>=.85f&&!Frame)UAudioMixerBlueprintLibrary::StartRecordingOutput(this,19.f);
    if(Film&&Now>=.85f)FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("%s_%06d"),Before?TEXT("Prior"):TEXT("Field"),++Frame),false,false);
    if(N>=StopAt){
        if(Times.Num()){
            Times.Sort();double Total=0;for(double X:Times)Total+=X;
            UE_LOG(LogTemp,Display,TEXT("LINE samples=%d fps=%.2f p95ms=%.2f worst=%.2f"),Times.Num(),1000.*Times.Num()/Total,Times[Times.Num()*95/100],Times.Last());
        }
        UE_LOG(LogTemp,Display,TEXT("LINE end shots=%d sounds=%d mag=%d frames=%d"),CloseTrack?CloseTrack->QueuedCount():0,CloseTrack?CloseTrack->PlayedCount():0,R->Magazine,Frame);
        if(Record){
            EndCapture=Now;
            UAudioMixerBlueprintLibrary::StopRecordingOutput(this,EAudioRecordingExportType::WavFile,Before?TEXT("Prior"):TEXT("Field"),TEXT(""));
        }else FPlatformMisc::RequestExit(false);
    }
    return;
}
