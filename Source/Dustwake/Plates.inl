// Fixed cameras for matched before and after frames, with frame cost per view.
// Dustwake.exe -DustwakeTest -DustwakePlates [-PlateOnly=Lane+Yard] [-PlateProfile] [-Look=file]
// -PlateFile=FILE brings other cameras, for the hospital for instance. One per line: name x y z yaw pitch field-of-view
// Never compiled into Shipping. Nothing here runs without both switches.
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "RenderTimer.h"
#include "DynamicRHI.h"
#include "RHIStats.h"
static void ShootPlates(ARelayPilot* P,ARunner* R,float D){
    struct FPlate {const TCHAR* Name;FVector Eye,Look;float Fov;int Kind;};
    // Kind 0 is a world view, 1 follows a host, 2 follows the courier, 3 is the player's own camera, 4 and 5 follow the two machines,
    // 6 and 7 hold each gun in first person (name ends in its number), 8 aims it over the shoulder.
    static const FPlate Views[]={
        {TEXT("Approach"),{-10560,-70,205},{-8000,60,330},82,0},
        {TEXT("Lane"),{-9040,-330,172},{-6900,210,360},76,0},
        {TEXT("Yard"),{-8450,1250,240},{-6600,-900,430},76,0},
        {TEXT("Ground"),{-9600,-40,128},{-9240,70,0},62,0},
        {TEXT("Perimeter"),{-9500,4250,205},{-11500,6100,390},78,0},
        {TEXT("Horizon"),{-10350,-2950,560},{-16500,-9000,1750},74,0},
        {TEXT("Skyline"),{-4300,-300,1720},{9000,-1390,3300},72,0},
        {TEXT("Interior"),{-7980,-2440,186},{-5650,-2620,250},84,0},
        {TEXT("Choir"),{6080,-520,215},{8960,-150,760},78,0},
        {TEXT("Lift"),{-3330,9790,215},{-1560,9240,440},78,0},
        {TEXT("Host"),{215,120,52},{0,0,18},58,1},
        {TEXT("CourierBack"),{-205,-92,46},{0,0,26},56,2},
        {TEXT("CourierFront"),{208,98,44},{0,0,24},56,2},
        {TEXT("CourierWhole"),{330,150,20},{0,0,-4},44,2},
        {TEXT("CourierLegs"),{170,95,-30},{0,0,-56},50,2},
        {TEXT("CourierBoots"),{-120,120,-50},{0,0,-72},48,2},
        {TEXT("Shoulder"),{},{},0,3},
        {TEXT("First"),{},{},0,3},
        {TEXT("Stoker"),{235,120,48},{0,0,10},58,9},
        {TEXT("Carillon"),{560,330,-30},{0,0,70},62,4},
        {TEXT("CarillonSide"),{-120,640,10},{0,0,60},62,4},
        {TEXT("Mother"),{860,470,-70},{0,0,130},62,5},
        {TEXT("MotherFace"),{430,150,-110},{0,0,70},66,5},
        {TEXT("Gun0"),{},{},0,6},{TEXT("Gun1"),{},{},0,6},{TEXT("Gun2"),{},{},0,6},{TEXT("Gun3"),{},{},0,6},{TEXT("Gun4"),{},{},0,6},{TEXT("Gun5"),{},{},0,6},{TEXT("Gun6"),{},{},0,6},
        {TEXT("Aim0"),{},{},0,7},{TEXT("Aim1"),{},{},0,7},{TEXT("Aim2"),{},{},0,7},{TEXT("Aim3"),{},{},0,7},{TEXT("Aim4"),{},{},0,7},{TEXT("Aim5"),{},{},0,7},{TEXT("Aim6"),{},{},0,7},
        {TEXT("Over0"),{},{},0,8},{TEXT("Over2"),{},{},0,8},{TEXT("Over3"),{},{},0,8},
    };
    static TArray<FString> Titles;
    static TArray<FPlate> Listed;
    static bool Asked=false;
    if(!Asked){
        Asked=true;FString File;TArray<FString> Lines;
        if(FParse::Value(FCommandLine::Get(),TEXT("PlateFile="),File)&&FFileHelper::LoadFileToStringArray(Lines,*File)){
            TArray<TArray<FString>> Rows;
            for(const FString& Line:Lines){TArray<FString> W;if(Line.ParseIntoArrayWS(W)==7)Rows.Add(MoveTemp(W));}
            for(const TArray<FString>& W:Rows)Titles.Add(W[0]);
            for(int32 I=0;I<Rows.Num();++I){
                const TArray<FString>& W=Rows[I];const FVector Eye(FCString::Atof(*W[1]),FCString::Atof(*W[2]),FCString::Atof(*W[3]));
                Listed.Add({*Titles[I],Eye,Eye+FRotator(FCString::Atof(*W[5]),FCString::Atof(*W[4]),0).Vector()*500.,float(FCString::Atof(*W[6])),0});
            }
            UE_LOG(LogTemp,Display,TEXT("PLATE list %d cameras"),Listed.Num());
        }
    }
    const TConstArrayView<FPlate> All=Listed.Num()?TConstArrayView<FPlate>(Listed):TConstArrayView<FPlate>(Views,UE_ARRAY_COUNT(Views));
    auto Press=[P](FKey K,bool On){P->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),K,On?IE_Pressed:IE_Released,On?1.f:0.f,false,FPlatformTime::Cycles64()));};
    static bool Aimed=false;
    static ACameraActor* Cam=nullptr;
    static int Index=-1,Samples=0;
    static float Age=0;
    static bool Shot=false,Entered=false;
    static double Game=0,Draw=0,Rhi=0,Gpu=0,Whole=0;
    static FVector Spot;
    static FRotator Facing;
    constexpr float Settle=2.1f,Hold=.75f;
    if(!Cam){
        if(P->DemoElapsed<9.f)return;                // let the street stream in
        P->Profile->Music=0;P->Profile->First=false;
        if(P->MyHUD)P->MyHUD->bShowHUD=false;
        Cam=P->GetWorld()->SpawnActor<ACameraActor>();
        Cam->GetCameraComponent()->SetConstraintAspectRatio(false);
        Index=0;Age=-1.f;
    }
    if(Index>=All.Num()){
        UE_LOG(LogTemp,Display,TEXT("PLATE finished"));
        FPlatformMisc::RequestExit(false);return;
    }
    FString Only;
    if(FParse::Value(FCommandLine::Get(),TEXT("PlateOnly="),Only)){
        TArray<FString> Keep;Only.ParseIntoArray(Keep,TEXT("+"));
        if(!Keep.ContainsByPredicate([&](const FString& K){return FString(All[Index].Name)==K;})){++Index;return;}
    }
    const auto& V=All[Index];
    const bool Own=V.Kind==3||(V.Kind>=6&&V.Kind<=8);
    if(V.Kind>=2&&V.Kind!=4&&V.Kind!=5&&V.Kind!=9&&!Entered){Entered=true;P->Pick(0);Age=-2.2f;}
    if(R->Active){R->Invulnerable=5.f;R->Hp=R->Maximum;}
    Age+=D;
    const bool Sights=V.Kind==7||V.Kind==8;
    if(Sights!=Aimed){Aimed=Sights;Press(EKeys::RightMouseButton,Sights);}
    if(Own){
        if(P->GetViewTarget()!=R)P->SetViewTarget(R);
        R->ThirdPerson=V.Name[0]=='S'||V.Kind==8;
        P->SetControlRotation(FRotator(-4,6,0));
        if(V.Kind>=6&&R->Active){
            static constexpr int Slots[]={10,11,12,13,15,17,18};
            const int Want=V.Name[FCString::Strlen(V.Name)-1]-'0';
            if(R->GunId()!=Want){R->Act(Slots[Want]);R->Inspect=0;R->Checking=false;}
        }
        if(P->MyHUD)P->MyHUD->bShowHUD=V.Kind==7;
    }else{
        if(V.Kind==0){Spot=FVector::ZeroVector;Facing=FRotator::ZeroRotator;}
        if(P->MyHUD)P->MyHUD->bShowHUD=false;
        if(V.Kind==1||V.Kind==4||V.Kind==5||V.Kind==9){
            const int Grade=V.Kind==1?0:V.Kind==9?1:V.Kind-2;
            const ASentry* Best=nullptr;float Range=1e9f;
            for(TActorIterator<ASentry> It(P->GetWorld());It;++It){
                const float Far=FVector::Dist(It->GetActorLocation(),FVector(-8750,-76,98));
                if(It->Hull>0&&It->Grade==Grade&&Far<Range){Best=*It;Range=Far;}
            }
            if(Best){Spot=Best->GetActorLocation();Facing=FRotator(0,Best->GetActorRotation().Yaw,0);}
        }
        if(V.Kind==2){Spot=R->GetActorLocation();Facing=FRotator(0,R->GetActorRotation().Yaw,0);}
        const FVector Eye=Spot+Facing.RotateVector(V.Eye),Look=Spot+Facing.RotateVector(V.Look);
        Cam->SetActorLocationAndRotation(Eye,(Look-Eye).Rotation());
        Cam->GetCameraComponent()->SetFieldOfView(V.Fov);
        if(P->GetViewTarget()!=Cam)P->SetViewTarget(Cam);
        if(V.Kind==2){
            R->Feel.BodyShown=true;
            R->Reveal(true);
            if(R->Held)R->Held->SetVisibility(true,true);
            if(R->ViewGear)R->ViewGear->SetVisibility(false,true);
            if(R->Arms)R->Arms->SetVisibility(false);
        }
    }
    if(Age>Settle-Hold&&Age<=Settle){
        auto Ms=[](uint32 Cycles){return double(FPlatformTime::ToMilliseconds(Cycles));};
        Game+=Ms(GGameThreadTime);Draw+=Ms(GRenderThreadTime);Rhi+=Ms(GRHIThreadTime);
        Gpu+=Ms(RHIGetGPUFrameCycles());Whole+=1000.*D;++Samples;
    }
    if(Age>Settle&&!Shot){
        Shot=true;
        const double N=FMath::Max(1,Samples);
        UE_LOG(LogTemp,Display,TEXT("PLATE %s frame=%.2f game=%.2f draw=%.2f rhi=%.2f gpu=%.2f calls=%d tris=%d samples=%d"),
            V.Name,Whole/N,Game/N,Draw/N,Rhi/N,Gpu/N,GNumDrawCallsRHI[0],GNumPrimitivesDrawnRHI[0],Samples);
        if(FParse::Param(FCommandLine::Get(),TEXT("PlateProfile")))P->ConsoleCommand(TEXT("ProfileGPU"));
        FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Plate_%02d_%s"),Index,V.Name),false,false);
    }
    if(Age>Settle+.35f){
        ++Index;Age=0;Shot=false;Samples=0;Game=Draw=Rhi=Gpu=Whole=0;
    }
}
