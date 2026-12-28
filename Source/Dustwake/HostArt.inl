// The borrowed: somebody's walk inside a choir robe, and a small fire where the face was.
// Bodies come from the Forge (Art/Milestone1/Atelier/crew_host.cpp), guns from the older workshop (guns.cpp). Where the new body is missing, the older one (host.cpp, stoker.cpp) walks.
void ASentry::Dress(){
    if(!FApp::CanEverRender()||GetNetMode()==NM_DedicatedServer)return;
    const bool Fire=Grade>=1;
    const TCHAR* Who=Fire?TEXT("Stoker"):TEXT("Host");auto* Skin=Forged::Body(Who,TEXT("Body"));Robed=Skin!=nullptr;if(!Skin)Skin=Crew::Body(Who);
    if(!Skin)return;
    HostBody=NewObject<UTransitMesh>(this);
    HostBody->SetupAttachment(RootComponent);
    HostBody->SetRelativeLocationAndRotation({0.,0.,-92.},FRotator(0,-90,0));
    HostBody->SetSkeletalMeshAsset(Skin);
    HostBody->SetAnimationMode(EAnimationMode::AnimationSingleNode);
    HostBody->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    HostBody->SetGenerateOverlapEvents(false);
    HostBody->SetCanEverAffectNavigation(false);
    HostBody->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
    HostBody->RegisterComponent();
    for(const TCHAR* Clip:{TEXT("Rifle/MF_Rifle_Idle_ADS"),TEXT("Rifle/Walk/MF_Rifle_Walk_Fwd"),TEXT("Rifle/Jog/MF_Rifle_Jog_Fwd"),TEXT("Rifle/Jog/MF_Rifle_Jog_Bwd"),TEXT("Death/MM_Death_Front_01")}){
        const FString File=FString(TEXT("/Game/Characters/Mannequins/Anims/"))+Clip+TEXT(".")+FPaths::GetCleanFilename(FString(Clip));
        Strides.Add(LoadObject<UAnimSequence>(nullptr,*File));
    }
    if(Strides[0])HostBody->PlayAnimation(Strides[0],true);
    Cannon=Crew::Hang(HostBody,Crew::Piece(Fire?TEXT("GunTorch"):TEXT("GunReed")),Carry::InHand(),TEXT("hand_r"));
    Coals[0]=Robed?Forged::Skin(HostBody):Crew::Skin(HostBody,TEXT("Ember"));Coals[1]=Crew::Skin(Cannon,TEXT("Ember"));
    Eye=NewObject<UPointLightComponent>(this);Eye->SetupAttachment(RootComponent);
    Eye->SetCastShadows(false);Eye->SetAttenuationRadius(150);Eye->SetIntensity(240*Site::Glow());Eye->SetLightColor(DW::C(0xFF5A28));Eye->RegisterComponent();
    if(FParse::Param(FCommandLine::Get(),TEXT("DustwakeTest")))
        UE_LOG(LogTemp,Display,TEXT("BORROWED body=%d gun=%d coals=%d clips=%d"),Grade,int(Cannon->GetStaticMesh()!=nullptr),int(Coals[0]!=nullptr)+int(Coals[1]!=nullptr),Strides.FilterByPredicate([](UAnimSequence* Clip){return Clip!=nullptr;}).Num());
}
