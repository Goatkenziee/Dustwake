#include "Foundry.h"
#include "Crew.h"
#include "Carry.h"
#include "Earshot.h"
#include "WrenTrack.h"
#include "Works.h"
#include "Components/PoseableMeshComponent.h"

// What a courier wears and carries, for the body everyone sees and for the hands only its owner sees.

// Six uniforms. The far three are the night shift's: darker cloth, same harness.
void ARunner::OutfitColors(){
    struct FDye {FLinearColor Coat,Cap,Web,Leg;};
    static const FDye Dyes[]={
        // Things that have been worn outside for years: waxed olive, field grey, rust brown, faded black, sand, dark navy.
        {{.058f,.058f,.036f},{.036f,.038f,.026f},{.150f,.074f,.028f},{.062f,.052f,.040f}},
        {{.088f,.090f,.080f},{.046f,.047f,.043f},{.120f,.088f,.050f},{.050f,.048f,.045f}},
        {{.105f,.056f,.034f},{.052f,.030f,.022f},{.150f,.118f,.070f},{.058f,.054f,.048f}},
        {{.026f,.027f,.030f},{.018f,.019f,.021f},{.190f,.078f,.026f},{.034f,.032f,.030f}},
        {{.190f,.158f,.108f},{.098f,.084f,.060f},{.078f,.066f,.044f},{.074f,.062f,.048f}},
        {{.026f,.034f,.050f},{.018f,.023f,.034f},{.150f,.074f,.028f},{.052f,.046f,.038f}}};
    const FDye& D=Dyes[FMath::Clamp(SuitColor,0,5)];
    for(UMeshComponent* Skin:{static_cast<UMeshComponent*>(GetMesh()),static_cast<UMeshComponent*>(Arms.Get())}){
        Crew::Tint(Skin,TEXT("Canvas"),D.Coat);Crew::Tint(Skin,TEXT("Paint"),D.Cap);
        Crew::Tint(Skin,TEXT("Web"),D.Web);Crew::Tint(Skin,TEXT("Trouser"),D.Leg);
    }
    // The forged sleeves are painted as waxed olive canvas. The other coats are dyes on it.
    static const FLinearColor Cloth[]={{1,1,1},{1.15f,1.22f,1.52f},{1.36f,.84f,.76f},{.44f,.48f,.66f},{2.15f,1.95f,1.90f},{.42f,.54f,.98f}};
    if(Arms&&Arms->GetSkinnedAsset()&&Arms->GetSkinnedAsset()->GetName()==TEXT("SK_Arms_Skin"))if(auto* M=Forged::Skin(Arms))M->SetVectorParameterValue(TEXT("Dye"),Cloth[FMath::Clamp(SuitColor,0,5)]);
}
// The pack says how the courier is doing: the jars fill with every mind carried, the tail lamps redden with wounds.
void ARunner::SuitLights(){
    const int State=FMath::Min(3,FMath::CountBits(uint32(Carried)))*8+(Fading>0?0:FMath::Clamp(Hp*4/FMath::Max(1,Maximum),0,4));
    if(State==OldLights)return;
    OldLights=State;
    const float Life=(State&7)/4.f;
    if(auto* Jar=Crew::Skin(GetMesh(),TEXT("Jar")))Jar->SetScalarParameterValue(TEXT("Power"),.14f+.46f*(State/8));
    if(auto* Lamp=Crew::Skin(GetMesh(),TEXT("Lamp"))){
        Lamp->SetVectorParameterValue(TEXT("Core"),FMath::Lerp(FLinearColor(1,.05f,.02f),FLinearColor(1,.52f,.16f),Life));
        Lamp->SetVectorParameterValue(TEXT("Rim"),FMath::Lerp(FLinearColor(.5f,.01f,.005f),FLinearColor(.9f,.24f,.04f),Life));
    }
}

// Everything is made once, while loading. Drawing another gun only swaps which mesh a part shows.
void ARunner::BuildGuns(){
    // Guns from the new workshop where they have been brought in, the older ones everywhere else.
    Works=MakeShared<FGunWorks>();
    for(int k=0;k<Arsenal::Count;k++){
        UStaticMesh* Body=Forged::Of(Arsenal::Set(k))?Forged::Piece(Arsenal::Set(k),TEXT("Body")):nullptr;
        if(Body)Works->Fine|=1<<k;
        Racks.Add(Body?Body:Crew::Piece(Arsenal::Get(k).Body));
    }
    for(int k=0;k<Arsenal::Count;k++)Racks.Add(Works->Has(k)?Forged::Piece(Arsenal::Set(k),TEXT("Mag")):Crew::Piece(Arsenal::Get(k).Mag));
    auto* Handle=Crew::Piece(TEXT("GunBolt"));auto* Bank=Crew::Piece(TEXT("GunRelay"));auto* Gem=Crew::Piece(TEXT("GunJewel"));
    Glass=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/World/M_Lens.M_Lens"));
    for(int v=0;v<2;v++){
        USceneComponent* Base=v?ViewGear:Held;
        Shell[v]=Crew::Hang(Base,Racks[Arsenal::Animal]);
        MagPart[v]=Crew::Hang(Base,Racks[Arsenal::Count+Arsenal::Animal],FTransform(Arsenal::Well));
        KnobPart[v]=Crew::Hang(Base,Handle,FTransform(FRotator(0,180,0),Arsenal::Knob));
        CoilPart[v]=Crew::Hang(Base,Bank,FTransform(Arsenal::Coil));
        Crew::Glow(CoilPart[v],TEXT("Ember"),FLinearColor(.20f,.92f,.78f),FLinearColor(.02f,.11f,.10f),.1f);
        for(int i=0;i<4;i++){
            auto* Lamp=Crew::Hang(Base,Gem,FTransform(FVector(-4.6+1.5*i,0,10)));
            Crew::Glow(Lamp,TEXT("Lamp"),FLinearColor(1,.07f,.03f),FLinearColor(.5f,.012f,.006f),.03f);
            Gems[v*4+i]=Lamp;
        }
        if(v)for(UStaticMeshComponent* Part:{Shell[1].Get(),MagPart[1].Get(),KnobPart[1].Get(),CoilPart[1].Get(),Gems[4].Get(),Gems[5].Get(),Gems[6].Get(),Gems[7].Get()}){
            Part->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
            Part->SetCastShadow(false);Part->SetForcedLodModel(1);
        }
    }
    Arms=NewObject<UPoseableMeshComponent>(this);
    Arms->SetupAttachment(RootComponent);
    USkeletalMesh* Own=Forged::Body(TEXT("Arms"),TEXT("Skin"));
    Arms->SetSkinnedAssetAndUpdate(Own?Own:Crew::Body(TEXT("Sleeves")));
    Arms->SetCollisionEnabled(ECollisionEnabled::NoCollision);Arms->SetGenerateOverlapEvents(false);
    Arms->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
    Arms->SetCastShadow(false);Arms->SetForcedLOD(1);Arms->SetBoundsScale(3.f);
    Arms->RegisterComponent();Arms->SetVisibility(false);
    UE_LOG(LogTemp,Display,TEXT("WORKS guns=%d parts=%d arms=%d glass=%d"),Racks.FilterByPredicate([](UStaticMesh* M){return M!=nullptr;}).Num(),
        int(Handle!=nullptr)+int(Bank!=nullptr)+int(Gem!=nullptr),Arms->BoneSpaceTransforms.Num(),int(Glass!=nullptr));
}
void ARunner::Appearance(){
    if(!Held)return;
    if(OldLook!=SuitColor){OldLook=SuitColor;OutfitColors();}
    SuitLights();
    const int Now=GunId();
    if(OldGun==Now)return;
    OldGun=Now;
    Recess=WrenHeat=Inspect=Kick=KickSpeed=Rise=SidePull=Brace=0;
    Feel.Impulse=Feel.ImpulseRate=Feel.YawJolt=Feel.YawRate=Feel.Blowback=0;
    DrawPulse=Active?.34f:0;
    for(int v=0;v<2;v++){
        Shell[v]->EmptyOverrideMaterials();
        MagPart[v]->EmptyOverrideMaterials();KnobPart[v]->EmptyOverrideMaterials();
        Shell[v]->SetStaticMesh(Racks[Now]);MagPart[v]->SetStaticMesh(Racks[Arsenal::Count+Now]);
        const bool Fine=Works->Has(Now);
        KnobPart[v]->SetStaticMesh(Fine?Forged::Piece(Arsenal::Set(Now),TEXT("Bolt")):Crew::Piece(TEXT("GunBolt")));
        if(!Fine)KnobPart[v]->SetRelativeRotation(FRotator(0,180,0));
        for(int i=0;i<4;i++)Gems[v*4+i]->SetHiddenInGame(Now!=Arsenal::Animal||Fine);
        Works->Dress(*this,v,Now);
    }
    // From behind, the sight glass has to be glass. Everyone else only sees it from the outside.
    if(const int Pane=Crew::Slot(Shell[1],TEXT("Visor"));Pane!=INDEX_NONE&&Glass)Shell[1]->SetMaterial(Pane,Glass);
    SignalDrive();
    if(FParse::Param(FCommandLine::Get(),TEXT("DistrictLine")))UE_LOG(LogTemp,Display,TEXT("WORKS draw=%d"),Now);
    if(Active&&Mine())if(auto* PC=Cast<ARelayPilot>(Controller))if(!Ear::Draw(this))PC->PlayLocal(TEXT("DrawWren"),.24f,1.02f-.12f*(Arsenal::Get(Now).Weight-.8f)/.6f);
}
float ARunner::LoadSpan() const{return Arsenal::Get(GunId()).Load;}
float ARunner::LoadPhase() const{return Reload>0?FMath::Clamp(1.f-Reload/LoadSpan(),0.f,1.f):0.f;}
float ARunner::Barrel() const{return Arsenal::Get(GunId()).Muzzle;}
float ARunner::CoilSeat() const{
    const float T=1.f-Feel.ClipTime/.59f;
    return RelayDrive?FMath::SmoothStep(.095f,.734f,T):1.f-FMath::SmoothStep(.188f,.88f,T);
}
// Timmy's four lamps count the hits. Off the lead, the coils under the barrel wake up.
void ARunner::SignalDrive(){
    if(!CoilPart[0]||!CoilPart[1])return;
    if(Works->Has(GunId())){for(auto& Part:CoilPart)Part->SetHiddenInGame(true);return;}      // the new gun shows it in its glass
    const int Stage=AnimalStage();
    const float T=1.f-Feel.ClipTime/.59f,Seat=CoilSeat(),Away=1.f-Seat;
    const float Snap=FMath::Exp(-FMath::Square((T-.72f)*20.f)),Beat=FMath::Sin(9.f*GetWorld()->GetTimeSeconds());
    for(int v=0;v<2;v++){
        CoilPart[v]->SetHiddenInGame(!Timmy()||Seat<.003f);
        if(!Timmy())continue;
        CoilPart[v]->SetRelativeLocationAndRotation(Arsenal::Coil+FVector(-9*Away,-11*Away+.29*Snap,-21*Away),FRotator(-16*Away,-12*Away,21*Away));
        if(auto* Coils=Crew::Skin(CoilPart[v],TEXT("Ember")))Coils->SetScalarParameterValue(TEXT("Power"),RelayDrive?.85f+.12f*Beat+.35f*Kick:.08f);
        for(int i=0;i<4;i++)if(auto* Lamp=Crew::Skin(Gems[v*4+i],TEXT("Lamp")))
            Lamp->SetScalarParameterValue(TEXT("Power"),i==Stage?(Stage==3?1.5f+.4f*Beat:.9f):i<Stage?.3f:.03f);
    }
}
// Magazine and charging knob, in gun space. Both views borrow the same left hand, so they share these numbers.
void ARunner::PlaceParts(bool Near){
    const int v=Near?1:0;
    if(!MagPart[v]||!KnobPart[v])return;
    if(Works&&Works->Has(GunId())){Works->Place(*this,v);return;}
    const double T=LoadPhase(),Age=.087-Feel.Blowback;
    FTransform Mag(Arsenal::Well);
    const double Out=Reload>0?Carry::Ease(.150,.185,T)*(1-Carry::Ease(.455,.480,T)):0.;
    if(Out>0)Mag.BlendWith(Carry::OnMagazine(GunId()).Wrist().Inverse()*Feel.Left,Out);
    MagPart[v]->SetRelativeTransform(Mag);
    const double Back=3.7*Carry::Ease(0,.019,Age)*(1-Carry::Ease(.024,.087,Age))+(Reload>0?5.2*Carry::Ease(.655,.705,T)*(1-Carry::Ease(.710,.745,T)):0.);
    KnobPart[v]->SetRelativeLocation(Arsenal::Knob-FVector(Back,0,0));
}
// The courier's own sleeves and gloves, hung from the eye. The wrists take the same grip the body does.
void ARunner::PoseArms(const FVector& Eye,const FQuat& View){
    const auto* Skin=Arms?Arms->GetSkinnedAsset():nullptr;
    if(!Skin)return;
    const FReferenceSkeleton& Sk=Skin->GetRefSkeleton();
    TArray<FTransform> P(GetMesh()->GetComponentSpaceTransforms());
    if(P.Num()!=Sk.GetNum()||Arms->BoneSpaceTransforms.Num()!=P.Num())return;
    const FQuat Turn=View*FQuat(FVector::UpVector,-HALF_PI);
    const FTransform Space(Turn,Eye-Turn.RotateVector(FVector(0,8,163)));
    const FTransform Gun=ViewGear->GetComponentTransform().GetRelativeTransform(Space);
    for(int k=0;k<2;k++){
        const Carry::FArm A{Sk.FindBoneIndex(k?TEXT("upperarm_l"):TEXT("upperarm_r")),Sk.FindBoneIndex(k?TEXT("lowerarm_l"):TEXT("lowerarm_r")),Sk.FindBoneIndex(k?TEXT("hand_l"):TEXT("hand_r"))};
        if(!A.Good())return;
        const FTransform Goal=(k?Feel.Left:Works?Works->Palm(*this):Carry::OnGrip().Wrist())*Gun;
        // The shoulder rides behind the lens and leans in when the hand is far out. Nobody sees it.
        FVector Seat(k?19.:-19.,-2.6,143.6);
        const FVector Span=Goal.GetLocation()-Seat;
        Seat+=Span.GetSafeNormal()*FMath::Max(0.,Span.Length()-Carry::Reach(P,A)+1.6);
        const int Root=Sk.GetParentIndex(A.Top);
        const FVector Shift=Seat-P[A.Top].GetLocation();
        for(int i=Root;i<P.Num();i++)if(Carry::Under(Sk,i,Root))P[i].AddToTranslation(Shift);
        const FVector Pole=k?FVector(.6,-.1,-1):FVector(-.55,-.15,-1);
        Carry::Limb(P,Sk,A,Goal,&Pole);
    }
    if(const int Fore=Sk.FindBoneIndex(TEXT("lowerarm_l"));Fore>=0)Feel.Forearm=P[Fore]*Space;
    for(int i=0;i<P.Num();i++){const int Up=Sk.GetParentIndex(i);Arms->BoneSpaceTransforms[i]=Up<0?P[i]:P[i].GetRelativeTransform(P[Up]);}
    Arms->SetWorldTransform(Space);Arms->RefreshBoneTransforms(nullptr);
}
// The hands and gun are drawn with a longer lens than the street. This is where a point on them seems to be in the world.
FVector ARunner::Seen(FVector P) const{
    FVector V=Feel.LensTurn.UnrotateVector(P-Feel.ShotEye);
    V.Y*=Feel.LensGain;V.Z*=Feel.LensGain;
    return Feel.ShotEye+Feel.LensTurn.RotateVector(V);
}
FVector ARunner::MuzzleAt() const{
    const FVector Tip(Barrel(),0,Arsenal::Bore);
    if(Held&&Held->IsVisible())return Held->GetComponentTransform().TransformPosition(Tip);
    if(Mine()&&ViewGear&&ViewGear->IsVisible())return Seen(ViewGear->GetComponentTransform().TransformPosition(Tip));
    return GetActorLocation()+GetActorRotation().RotateVector({88,17,43});
}
