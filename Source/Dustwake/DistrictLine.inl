// Same player-controller input sequence for both captures. No pawn teleport or changes to game time.
if(FParse::Param(FCommandLine::Get(),TEXT("DistrictLine"))){
    const bool MindRun=FParse::Param(FCommandLine::Get(),TEXT("MindReview"));
    const bool QuietRun=FParse::Param(FCommandLine::Get(),TEXT("RescueTest"));
    static bool Approach=false;
    const bool WireRun=FParse::Param(FCommandLine::Get(),TEXT("WireReview"));
    const bool Detail=FParse::Param(FCommandLine::Get(),TEXT("CheckHands"));
    const bool ViewStudy=FParse::Param(FCommandLine::Get(),TEXT("ViewStudy"));
    const bool ArmorCheck=FParse::Param(FCommandLine::Get(),TEXT("ArmorCheck"));
    const bool Before=FParse::Param(FCommandLine::Get(),TEXT("PriorLine"));
    static int N=0;
    const bool ToolsRun=FParse::Param(FCommandLine::Get(),TEXT("WorksReview"));
    const bool Original=FParse::Param(FCommandLine::Get(),TEXT("WorksPrior"));
    const int StopAt=ToolsRun?182:154;
    const float Now=DemoElapsed;
    while(N<StopAt&&Now+.0001f>=(N+1)*.1f){
        ++N;
        if(N==1){Profile->Music=0;if(Music)Music->Stop();Profile->First=ToolsRun;Deck.Rank=0;}
        if(N==4)if(auto* Map=UWalkMap::Of(this))Map->Finish();      // guards that know their way: the same run on a slow computer and on a fast one
        if(N==5)Pick(0);
        if(MindRun){
            auto PulseKey=[&](FKey K,int T,int Length=1){if(N==T||N==T+Length)Key(K,N==T);};
            PulseKey(EKeys::Six,9);
            if(N==11){Key(EKeys::W,true);Approach=true;}
            PulseKey(EKeys::Q,29);
            PulseKey(EKeys::RightMouseButton,36,16);
            if(QuietRun){
                PulseKey(EKeys::E,49);
                if(N==63&&!Film){
                    const int Bits=R->Carried;
                    R->Finish(true);
                    TArray<uint8> Bytes;
                    UGameplayStatics::SaveGameToMemory(Profile,Bytes);
                    auto* Check=Cast<URelayProfile>(UGameplayStatics::LoadGameFromMemory(Bytes));
                    UE_LOG(LogTemp,Display,TEXT("RECLAIM test carry=%d roundtrip=%d coils=%d"),Bits,Check?Check->Freed:-1,Check?Check->Coils:-1);
                    FPlatformMisc::RequestExit(false);
                }
            }else{
                PulseKey(EKeys::LeftMouseButton,46,6);
                PulseKey(EKeys::E,76);PulseKey(EKeys::R,79);
                PulseKey(EKeys::W,87,16);PulseKey(EKeys::LeftShift,87,14);
                PulseKey(EKeys::V,105);PulseKey(EKeys::RightMouseButton,111,15);
                PulseKey(EKeys::LeftMouseButton,113,10);PulseKey(EKeys::R,128);
            }
            if(N%5==0)UE_LOG(LogTemp,Display,TEXT("RECLAIM t=%d ammo=%d carried=%d loc=%s"),N,R->Magazine,R->Carried,*R->GetActorLocation().ToCompactString());
            continue;
        }
        if(WireRun){
            auto PulseKey=[&](FKey K,int T,int Length=1){if(N==T||N==T+Length)Key(K,N==T);};
            PulseKey(EKeys::Six,9);PulseKey(EKeys::W,10,9);PulseKey(EKeys::SpaceBar,17);
            PulseKey(EKeys::X,33);PulseKey(EKeys::E,49);
            PulseKey(EKeys::X,66);PulseKey(EKeys::E,84);
            PulseKey(EKeys::RightMouseButton,87,12);PulseKey(EKeys::LeftMouseButton,91,7);
            PulseKey(EKeys::V,100);PulseKey(EKeys::I,105,6);PulseKey(EKeys::LeftMouseButton,113,5);
            PulseKey(EKeys::Seven,119);PulseKey(EKeys::LeftMouseButton,127,7);PulseKey(EKeys::R,135);
            if(N%3==0)UE_LOG(LogTemp,Display,TEXT("WIRE t=%d kit=%d tier=%d ammo=%d reload=%.2f loc=%s ready=%d post=%d"),N,R->Kit,R->Tune(),R->Magazine,R->Reload,*R->GetActorLocation().ToCompactString(),int(R->HookReady),R->PostHere());
            continue;
        }
        if(ToolsRun){
            const int Slot=(N-9)/43,S=(N-9)%43;
            const FKey Tools[]={EKeys::Four,EKeys::Two,EKeys::Three,EKeys::One};
            if(N>=9&&Slot<4){
                if(S<2)Key(Tools[Slot],S==0);
                if(S==4||S==10)Key(EKeys::I,S==4);
                if(S==14||S==20)Key(EKeys::RightMouseButton,S==14);
                if(S==17||S==19||S==23||S==24)Key(EKeys::LeftMouseButton,S==17||S==23);
                if(S==25||S==26)Key(EKeys::R,S==25);
                if(S==24||S==42)UE_LOG(LogTemp,Display,TEXT("WORKS t=%.2f tool=%d ammo=%d reload=%.3f"),Now,R->Tool,R->Magazine,R->Reload);
            }
            continue;
        }
        if(!Film&&FParse::Param(FCommandLine::Get(),TEXT("SwitchStress"))){
            if(N==16||N==24||N==41||N==53||N==87||N==96)Key(EKeys::V,true);
            if(N==17||N==25||N==42||N==54||N==88||N==97)Key(EKeys::V,false);
        }
        // Separate stress case, excluded from the matched film and timing route.
        if(!Film&&(N==105||N==121||N==130)&&FParse::Param(FCommandLine::Get(),TEXT("ShieldStress"))){
            UE_LOG(LogTemp,Display,TEXT("STRESS shield t=%.1f"),N*.1f);
            R->RelayCue(0,R->GetActorLocation());
        }
        if(ViewStudy){
            // Real controller input, including left-shoulder ADS and an interrupted pull.
            if(N==16||N==27||N==59||N==61||N==84||N==94||N==137)Key(EKeys::V,true);
            if(N==17||N==28||N==60||N==62||N==85||N==95||N==138)Key(EKeys::V,false);
            if(N==33||N==48||N==79||N==102)Key(EKeys::B,true);
            if(N==34||N==49||N==80||N==103)Key(EKeys::B,false);
        }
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
            case 116:if(!Detail)Key(EKeys::V,true);break;
            case 117:if(!Detail)Key(EKeys::V,false);break;
            case 128:Key(EKeys::R,true);break;
            case 129:Key(EKeys::R,false);break;
        }
        if(N%2==0||N==127)UE_LOG(LogTemp,Display,TEXT("LINE t=%.1f v=%.0f z=%.1f skid=%.2f roll=%.2f air=%d crouch=%d clip=%d ammo=%d flux=%d reload=%.2f p=%s"),N*.1f,R->GetVelocity().Size2D(),R->GetVelocity().Z,R->Skid,R->Tumble,R->GetCharacterMovement()->IsFalling(),int(R->bIsCrouched),R->Playing,R->Magazine,int(R->RelayDrive),R->Reload,*R->GetActorLocation().ToCompactString());
    }
    if(MindRun&&N>=6){
        const FVector CourierSpot=R->GetActorLocation();
        FVector Spot=CourierSpot+FVector(3000.,0.,0.);
        float Range=8500.f;
        for(TActorIterator<ASentry> It(GetWorld());It;++It){
            float Dist=FVector::Dist(CourierSpot,It->GetActorLocation());
            if(It->Hull<=0||Dist>=Range||It->GetActorLocation().X<CourierSpot.X)continue;
            Range=Dist;Spot=It->GetActorLocation();
        }
        if(Approach&&(Range<222||N>=39)){Key(EKeys::W,false);Approach=false;
            UE_LOG(LogTemp,Display,TEXT("RECLAIM approach range=%.1f t=%d"),Range,N);}
        FRotator Target=FRotator(-6,-2.3,0);
        if(N>=32&&N<=50&&Range<500){
            Target=(Spot+FVector(0.,0.,N<45?66.:45.)-R->Feel.ShotEye).Rotation();
        }else if(N>=53&&N<69)Target=FRotator(74,-3,0);
        else if(N>=69&&N<84)Target=FRotator(-18,-3,0);
        else if(N>103&&N<128&&Range<7900)Target=(Spot+FVector(0,0,32)-R->Feel.ShotEye).Rotation();
        if(N<128)SetControlRotation(FMath::RInterpTo(GetControlRotation(),Target,D,N>=53&&N<=83?6.f:10.f));
    }
    if(ToolsRun&&N>=6)SetControlRotation(FRotator(-5.,5.,0));
    if(WireRun&&N>=6){
        const FRotator Target=N<21?FRotator(-12,31,0):N<78?
            (Airwave::Tower(N<51?0:1)+FVector(0,0,148)-R->ViewOrigin()).Rotation():FRotator(-9,-8,0);
        if(N<82)SetControlRotation(FMath::RInterpTo(GetControlRotation(),Target,D,6.f));
    }
    if(!MindRun&&!WireRun&&!ToolsRun&&N>=6&&N<100){
        const float Pivot=FMath::SmoothStep(2.94f,3.59f,Now),Turn=FMath::SmoothStep(8.75f,9.58f,Now);
        SetControlRotation(FRotator(-13.f+Turn*5.f,-11.f+Pivot*17.f+Turn*14.f,0));
    }
    // Optional non-shipping inspection run. Only the scripted camera input
    // changes. Use unmodified live enemy AI, shot traces and damage events.
    if((ArmorCheck&&Now>=9.39f&&Now<=12.57f)||(WireRun&&Now>=8.16f&&Now<=13.46f)){
        const FVector Origin=R->Feel.ShotEye;
        FVector Delta=FVector::ZeroVector;
        float Distance=WireRun?7100.f:2600.f;
        for(TActorIterator<ASentry> It(GetWorld());It;++It){
            const auto V=It->Heart()-Origin;
            if(It->Hull<=0||V.X<100||V.Size()>Distance)continue;
            if(WireRun){
                FHitResult Barrier;
                if(GetWorld()->LineTraceSingleByChannel(Barrier,Origin,It->Heart(),ECC_Visibility,FCollisionQueryParams(NAME_None,false,R))&&Barrier.GetActor()!=*It)continue;
            }
            Delta=V;Distance=V.Size();
        }
        if(WireRun&&Delta.IsNearlyZero())SetControlRotation(FMath::RInterpTo(GetControlRotation(),FRotator(-6.,-13.,0.),D,4.1f));
        if(!Delta.IsNearlyZero())SetControlRotation(FMath::RInterpTo(GetControlRotation(),Delta.Rotation(),D,13.f));
    }
    if(Record&&Now>=.85f&&!Frame)UAudioMixerBlueprintLibrary::StartRecordingOutput(this,19.f);
    if(Film&&Now>=.85f)FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("%s_%06d"),MindRun?TEXT("Reclaim"):WireRun?TEXT("Splice"):ToolsRun?(Original?TEXT("OldRack"):TEXT("NewRack")):ViewStudy?TEXT("View"):ArmorCheck?TEXT("Armor"):Detail?TEXT("Tracking"):Before?TEXT("Prior"):TEXT("Field"),++Frame),false,false);
    if(N>=StopAt){
        if(Times.Num()){
            Times.Sort();double Total=0;for(double X:Times)Total+=X;
            UE_LOG(LogTemp,Display,TEXT("LINE samples=%d fps=%.2f p95ms=%.2f worst=%.2f"),Times.Num(),1000.*Times.Num()/Total,Times[Times.Num()*95/100],Times.Last());
        }
        UE_LOG(LogTemp,Display,TEXT("LINE end shots=%d sounds=%d mag=%d frames=%d"),CloseTrack?CloseTrack->QueuedCount():0,CloseTrack?CloseTrack->PlayedCount():0,R->Magazine,Frame);
        if(Record){
            EndCapture=Now;
            UAudioMixerBlueprintLibrary::StopRecordingOutput(this,EAudioRecordingExportType::WavFile,MindRun?TEXT("Reclaim"):WireRun?TEXT("Splice"):ToolsRun?(Original?TEXT("OldRack"):TEXT("NewRack")):ViewStudy?TEXT("View"):ArmorCheck?TEXT("Armor"):Detail?TEXT("Tracking"):Before?TEXT("Prior"):TEXT("Field"),TEXT(""));
        }else FPlatformMisc::RequestExit(false);
    }
    return;
}
