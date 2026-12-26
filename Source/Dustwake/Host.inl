void ASentry::Ground(){
    auto P=GetActorLocation();
    const double Rise=Stand()+2;
    // The street is flat. Saint Cecilia has floors above each other, and whoever put it here meant the one right below.
    const double Low=Site::Hospital?P.Z-420:-60,High=Site::Hospital?P.Z+20:42;
    if(!Site::Hospital)P.Z=Rise;
    if(Grade>=2){
        // People bump into the middle of it. Bullets and eyes only meet the parts that are really there.
        auto* Core=CastChecked<UCapsuleComponent>(GetRootComponent());
        Core->SetCapsuleSize(Girth(),Stand());Core->SetCollisionResponseToChannel(ECC_Visibility,ECR_Ignore);
    }else SetActorScale3D(FVector(Height()));
    if(HasAuthority()){
        // Project spawn onto actual streets or workshop floors. Never place a host inside a wall.
        FCollisionQueryParams Q(NAME_None,false,this);
        for(int i=0;i<42;i++){
            const double T=i*2.39996;
            FVector Test=P+FVector(FMath::Cos(T),FMath::Sin(T),0.)*(i?118.+i*21.:0.);
            FHitResult Floor;
            if(!GetWorld()->LineTraceSingleByChannel(Floor,FVector(Test.X,Test.Y,Site::Hospital?P.Z+20:Rise+28),FVector(Test.X,Test.Y,Low),ECC_Visibility,Q)||Floor.bStartPenetrating||Floor.ImpactNormal.Z<.68||Floor.ImpactPoint.Z>High)continue;
            Test.Z=Floor.ImpactPoint.Z+Rise;
            if(!GetWorld()->OverlapBlockingTestByChannel(Test,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(Girth()+1,Stand()+1),Q)){P=Test;break;}
        }
        SetActorLocation(P);if(!Site::Hospital)SetActorRotation(FRotator(0,180,0));
    }
    LastFoot=P;Home=Feet();
}
FVector ASentry::Socket() const{
    if(Rig)return Rig->Mouth();
    const FVector P=GetActorLocation();
    return P+(GetActorForwardVector()*78.+GetActorRightVector()*13.+FVector(0,0,53))*Height();
}
void ASentry::BodyTick(float D){
    const FVector P=GetActorLocation();
    const float Speed=FMath::Min(610.f,float(FVector::Dist2D(P,LastFoot))/FMath::Max(.006f,D));
    LastFoot=P;Pace=FMath::Lerp(Pace,Speed,1.f-FMath::Exp(-D*10.f));
    const float Previous=StepPhase;
    StepPhase+=Speed*D/(Height()*(Pace>229?292.f:185.f));
    LimpRead=Lame()?FMath::Min(1.f,1.35f-Hull/(.36f*Whole())):0.f;RecoilTime=FMath::Max(0.f,RecoilTime-D);FootClock-=D;
    if(Hull<=0)DeathAge+=D;
    if(Rig)return; // the bell puts its own feet down
    if(Hull>0&&Pace>20&&FootClock<=0&&int(StepPhase*2)>int(Previous*2)){
        const int Id=(StepCount++)%4;
        Ear::Tread(this,FVector(P.X,P.Y,P.Z-Stand()+4),StepCount,1);
        ChoirMix::FieldCue(this,P,175+Id,1290,.285f);
        ChoirMix::FieldCue(this,P,384+Id,1160,.133f);
        FootClock=.156f;
    }
    if(!HostBody||!Strides.IsValidIndex(4))return;
    if(Hull<=0&&DeathAge>0){
        // It falls the way the last round pushed it. The clip falls backwards, so the body turns a little while it goes down, and slides on.
        if(DeathAge<=D*1.5f){
            const FVector Push=Blown.GetSafeNormal2D();FallYaw=HostBody->GetRelativeRotation().Yaw;
            FallTurn=Push.IsNearlyZero()?0.f:FMath::Clamp(float(FRotator::NormalizeAxis((-Push).Rotation().Yaw-GetActorRotation().Yaw)),-105.f,105.f);
        }
        const double In=FMath::SmoothStep(0.f,.42f,DeathAge),Slid=1-FMath::Exp(-DeathAge*5.);
        HostBody->SetRelativeRotation(FRotator(0,FallYaw+FallTurn*In,0));
        const FVector Way=GetActorRotation().UnrotateVector(FVector(Blown.X,Blown.Y,0)).GetClampedToMaxSize(3.2)*17*Slid;
        HostBody->SetRelativeLocation(FVector(Way.X,Way.Y,HostBody->GetRelativeLocation().Z));
    }
    const int Clip=Hull<=0?4:Jam>0||Pace<(StrideId==0?71:36)?0:
        Drift.Dot(GetActorForwardVector())< -50?3:Pace>(StrideId==2?187:241)?2:1;
    if(Clip!=StrideId&&Strides[Clip]){
        if(StrideId>=0)CastChecked<UTransitMesh>(HostBody)->BeginTransition(Clip==4?.13f:.24f);
        StrideId=Clip;HostBody->PlayAnimation(Strides[Clip],Clip!=4);
        HostBody->SetPlayRate(Clip==0?.69f:Clip==4?1.06f:0.f);
    }
    if(Clip>0&&Clip<4&&Strides[Clip])HostBody->SetPosition(Strides[Clip]->GetPlayLength()*FMath::Frac(StepPhase),false);
    // The fire behind the grille says everything: low while it wanders, white when it is about to shoot, green when it is cut off.
    const bool Hot=Hull>0&&(Charge>0||Plume>0),Cut=Hull>0&&Jam>0;
    const FLinearColor Core=Cut?FLinearColor(.20f,.92f,.78f):Hot?FLinearColor(1,.46f,.13f):FLinearColor(1,.30f,.06f);
    const FLinearColor Rim=Cut?FLinearColor(.010f,.11f,.09f):FLinearColor(.55f,.035f,.008f);
    const float Power=Hull<=0?.8f*FMath::Exp(-3.4f*DeathAge)*(.6f+.4f*FMath::Sin(DeathAge*47.f)):
        Hot?1.05f+.3f*FMath::Sin(Phase*33.f):Cut?.45f+.35f*FMath::Sin(Phase*23.f)*FMath::Sin(Phase*7.f):.17f+.045f*FMath::Sin(Phase*4.f);
    for(auto& Coal:Coals)if(Coal){
        Coal->SetVectorParameterValue(TEXT("Core"),Core);Coal->SetVectorParameterValue(TEXT("Rim"),Rim);Coal->SetScalarParameterValue(TEXT("Power"),Power*(Robed&&Coal==Coals[0]?1.5f:1.f));
    }
    if(Eye){
        Eye->SetWorldLocation(HostBody->GetSocketLocation(TEXT("head"))+(GetActorForwardVector()*17.+FVector(0,0,8))*Height());
        Eye->SetLightColor(Cut?DW::C(0x6BF9D4):DW::C(Hot?0xFF8A3C:0xFF5A28));
        Eye->SetIntensity(FMath::Max(0.f,Power)*1250.f*Site::Glow());
    }
}
void ASentry::Disconnect(ARunner* Courier){
    if(!HasAuthority()||Hull<=0||Grade>=2||Jam<=0)return;
    Hull=Charge=Jam=Plume=0;Chasing=false;Drift=FVector::ZeroVector;
    SetActorEnableCollision(false);ForceNetUpdate();SetLifeSpan(45.f);
    Courier->Kills++; // a quiet rescue disables a host as surely as a bullet does
    Courier->ForceNetUpdate();
    if(Hollow){Courier->Message(TEXT("Nobody was in there. Only the bellows."),0);return;}      // the ones the lifts bring have no jar
    Courier->Carried|=1<<Mind;Courier->Value+=135;
    Courier->Message(FString::Printf(TEXT("%s: %s"),Reclaim::Identity(Mind),Reclaim::Memory(Mind)),0);
    UE_LOG(LogTemp,Display,TEXT("RECLAIM quiet mind=%d"),Mind);
}
