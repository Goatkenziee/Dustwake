#include "Mind.h"
#include "Parley.h"
#include "Chain.h"
#include "Vielle.h"
#include "Diapason.h"
#include "Haul.h"
#include "Relay.h"
#include "Raid.h"
#include "Lineup.h"
#include "Palette.h"
#include "Arsenal.h"
#include "Site.h"
#include "EngineUtils.h"
#include "CollisionQueryParams.h"

static const TCHAR* Names[]={TEXT("MARLOW"),TEXT("QUILL"),TEXT("SABLE"),TEXT("TAMSIN"),TEXT("ORIEL"),TEXT("BRANDT"),TEXT("IVES"),TEXT("CORDA"),TEXT("PETRA"),TEXT("HOLLIS"),TEXT("WICK"),TEXT("MAREN"),
    TEXT("DOV"),TEXT("LARK"),TEXT("OSRIC"),TEXT("FENN"),TEXT("GREER"),TEXT("JUNO"),TEXT("ANSELM"),TEXT("VESNA"),TEXT("ROOK"),TEXT("HALE"),TEXT("ISOLDE"),TEXT("CRANE")};
const TCHAR* ACourierMind::Name(int32 Alias){return Alias==ARunner::Lineless?TEXT("NO LINE"):Alias>0?Names[(Alias-1)%UE_ARRAY_COUNT(Names)]:TEXT("COURIER");}
static double Half(const ARunner* R){return R->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();}
static FVector Feet(const ARunner* R){return R->GetActorLocation()-FVector(0,0,Half(R)-2);}

// Does somebody else stand there? With a way still to go it only counts if the step would bring the two closer together.
static bool Occupied(const UWorld* World,const ARunner* R,const FVector& Spot,double Room,double Left=0){
    for(TActorIterator<ARunner> I(World);I;++I)if(*I!=R&&I->Active&&FMath::Abs(I->GetActorLocation().Z-R->GetActorLocation().Z)<170){
        const double Then=FVector::Dist2D(I->GetActorLocation(),Spot);if(Then<Room&&(Left<=0||Then<FVector::Dist2D(I->GetActorLocation(),R->GetActorLocation())))return true;
    }
    return false;
}
// The way off a place the map does not know: to a floor it does know, if the arms reach it, else to the next thing that lies lower.
static FVector WayOff(const ARunner* R,const UWalkMap& Map,const FVector& Here,bool& Up){
    FVector Way=FVector::ZeroVector;double Best=-1e9;Up=false;const FCollisionQueryParams Q(NAME_None,false,R);const FCollisionObjectQueryParams Fixed(ECC_WorldStatic);const FVector Chest(0,0,160);
    for(int32 i=0;i<16;i++)for(double L:{70.,120.}){
        const FVector Dir=FRotator(0,i*22.5f,0).Vector(),P=Here+Dir*L;FHitResult H;
        if(R->GetWorld()->SweepTestByObjectType(Here+Chest,P+Chest,FQuat::Identity,Fixed,FCollisionShape::MakeSphere(22),Q))break;
        if(!R->GetWorld()->LineTraceSingleByObjectType(H,P+Chest,P-FVector(0,0,400),Fixed,Q))continue;
        const double Gain=H.ImpactPoint.Z-Here.Z;const int32 n=Map.At(H.ImpactPoint,34);
        const bool Known=n>=0&&FMath::Abs(Map.Spot(n).Z-H.ImpactPoint.Z)<30&&FVector::Dist2D(Map.Spot(n),H.ImpactPoint)<70;if(!Known&&Gain>-30)continue;
        const double Good=(Known?300.:0.)-L-FMath::Abs(Gain)*.4;if(Good>Best){Best=Good;Way=Dir;Up=Gain>45;}
    }
    return Way;
}
ACourierMind::ACourierMind(){PrimaryActorTick.bCanEverTick=true;bReplicates=false;}
// What it carries: mostly what everybody has, now and then something good, and on a good gun whatever its bench could screw onto it.
void ACourierMind::Pack(ARunner* R){
    static constexpr int32 First[]={3,0,7,4,8,11,5,13,9,12,1,6,10,2},Second[]={4,1,3,9,7};
    auto Build=[&](int32 Gun){
        Smith::FBuild B;B.Gun=Gun;B.Level=FMath::Clamp(int32(Dice.FRand()*(1.f+3.2f*Skill)),0,3);
        for(int32 p=0;p<Smith::Places;p++)if(Smith::Open(B.Level,p)&&Dice.FRand()<.22f+.3f*Skill)for(int32 Try=0;Try<4&&!B.Part[p];Try++){const int32 k=Dice.RandRange(0,Smith::Pieces-1);if(Smith::Piece(k).Place==p&&Smith::Takes(Gun,k))B.Part[p]=uint8(1+k);}
        return B.Code();
    };
    const int32 A=First[FMath::Min(Arsenal::Count-1,int32(FMath::Pow(Dice.FRand(),1.25f)*Arsenal::Count))];int32 Z=Second[Dice.RandRange(0,4)];if(Z==A)Z=A==3?4:3;
    R->Sling(Build(A),Build(Z));
}
int32 ACourierMind::Called(const FString& Name){for(int32 i=0;i<int32(UE_ARRAY_COUNT(Names));i++)if(Name==Names[i])return i+1;return 0;}
ACourierMind* ACourierMind::Send(UWorld* World,int32 Crew,int32 Place,const FString& Crest,int32 Raids){
    static int32 Serial=0;
    FActorSpawnParameters Free;Free.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    // It waits under the floor until the gate has a place for it.
    auto* R=World->SpawnActor<ARunner>(FVector(180.*(Serial%24),0,-420),FRotator::ZeroRotator,Free);
    auto* M=World->SpawnActor<ACourierMind>(FVector::ZeroVector,FRotator::ZeroRotator,Free);
    if(!R||!M){if(R)R->Destroy();if(M)M->Destroy();return nullptr;}
    M->Dice.Initialize(FMath::Rand()*31+Serial);M->Place=Place;
    M->Skill=M->Dice.FRandRange(.2f,.85f);M->Nerve=M->Dice.FRandRange(.1f,.95f);M->Phase=M->Dice.FRandRange(0.f,90.f);M->Next=M->Dice.FRandRange(0.f,.2f);
    M->Wavers=M->Dice.FRandRange(.35f,1.05f);M->Possess(R);R->ThirdPerson=false;
    // Nobody is in there twice, and nobody has the name of somebody who belongs to a Post.
    const auto Own=Badge::FBadge::Of(Crest);const int32 Many=UE_ARRAY_COUNT(Names);int32 Sign=Own.Real()?Called(Own.Owner):0;
    if(!Sign){
        uint32 Known=0;for(TActorIterator<ARunner> I(World);I;++I)if(I->Active&&I->Alias&&I->Alias<=Many)Known|=1u<<(I->Alias-1);
        if(const auto* Mode=World->GetAuthGameMode<ARelayMode>())for(const auto& X:Mode->Regulars)if(const int32 k=Called(Badge::FBadge::Of(X.Crest).Owner))Known|=1u<<(k-1);
        for(int32 i=0;i<Many&&!Sign;i++){const int32 k=Serial++%Many;if(!(Known>>k&1))Sign=k+1;}
        if(!Sign)Sign=1+Serial++%Many;
    }
    R->Alias=uint8(Sign);
    if(Own.Real()){R->PinOn(Own.Text());M->Skill=FMath::Min(.9f,.5f+.06f*Raids);M->Nerve=M->Dice.FRandRange(.35f,.75f);}
    else if(auto B=Badge::OfCrew(Crew);B.Real()){B.Number=2+(Sign*17+Crew*29)%97;B.Owner=Names[Sign-1];R->PinOn(B.Text());}
    const int32 Good=M->Dice.RandRange(0,2);
    M->Pack(R);
    R->Enter(M->Dice.RandRange(0,2),M->Dice.RandRange(0,2),((Crew-1)%3)|(Good<<2)|(M->Dice.RandRange(0,1)<<4)|(Good<<6)|(Good<<8),Crew,0,false);
    if(!R->Active){R->Destroy();M->Destroy();return nullptr;}
    M->LastMag=R->Magazine;
    M->Goal=Feet(R);M->Watch=R->ViewOrigin()+R->GetActorForwardVector()*900;
    return M;
}
ACourierMind* ACourierMind::Lead(ARunner* R){
    // Steady hands, no wish for trouble: it is somebody else's skin.
    FActorSpawnParameters Free;Free.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    auto* M=R?R->GetWorld()->SpawnActor<ACourierMind>(FVector::ZeroVector,FRotator::ZeroRotator,Free):nullptr;if(!M)return nullptr;
    M->Dice.Initialize(FMath::Rand()*31+7);M->Skill=.55f;M->Nerve=.15f;M->Phase=M->Dice.FRandRange(0.f,90.f);M->Next=.2f;M->Wavers=.5f;
    for(TActorIterator<ARunner> I(R->GetWorld());I;++I)M->Place+=I->Active&&*I!=R&&I->CrewId==R->CrewId;
    const FRotator View=R->GetControlRotation();
    if(auto* Before=R->GetController())Before->UnPossess();
    M->Possess(R);M->SetControlRotation(View);R->Alias=ARunner::Lineless;R->FastRun=R->Aiming=false;
    M->LastMag=R->Magazine;M->Goal=Feet(R);M->Watch=R->ViewOrigin()+R->GetActorForwardVector()*900;
    return M;
}
TWeakObjectPtr<ARunner> ACourierMind::Skin;
ACourierMind* ACourierMind::Shadow(ARunner* R){
#if UE_BUILD_SHIPPING
    return nullptr;
#else
    FActorSpawnParameters Free;Free.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    auto* M=R?R->GetWorld()->SpawnActor<ACourierMind>(FVector::ZeroVector,FRotator::ZeroRotator,Free):nullptr;if(!M)return nullptr;
    M->Dice.Initialize(FMath::Rand()*31+7);M->Skill=.6f;M->Nerve=.5f;M->Phase=M->Dice.FRandRange(0.f,90.f);M->Next=.2f;
    M->SetPawn(R);M->SetControlRotation(R->GetControlRotation());M->LastMag=R->Magazine;M->Goal=Feet(R);M->Watch=R->ViewOrigin()+R->GetActorForwardVector()*900;
    Skin=R;return M;
#endif
}
FVector ACourierMind::Heart(const AActor* A){
    if(const auto* S=Cast<ASentry>(A))return S->Heart();
    if(const auto* R=Cast<ARunner>(A))return R->GetActorLocation()+FVector(0,0,R->Fading>0?-20:26);
    return A->GetActorLocation();
}
const ACourierMind::FSight* ACourierMind::Eye(const AActor* Who) const{
    return Who?Seen.FindByPredicate([Who](const FSight& S){return S.Who.Get()==Who;}):nullptr;
}
bool ACourierMind::Blocked(const FVector& A,const FVector& B,const AActor* Self,const AActor* Other) const{
    FCollisionQueryParams Q(NAME_None,false,Self);if(Other)Q.AddIgnoredActor(Other);
    return GetWorld()->LineTraceTestByChannel(A,B,ECC_Visibility,Q);
}
void ACourierMind::Hear(const FVector& At,float Radius,const ARunner* Who){
    const auto* R=Cast<ARunner>(GetPawn());if(!R||!R->Active||Who==R||(Who&&Who->CrewId==R->CrewId))return;
    const auto* Map=UWalkMap::Of(this);const FVector Here=R->GetActorLocation();
    if(FVector::Dist2D(At,Here)>Radius*.9||(Map&&Map->Ready()?Map->Heard(At,Here):FVector::Dist(At,Here))>Radius*.9)return;
    // It turns to the door the sound came through.
    FVector Door=At;if(Map&&Map->Ready())Map->Far(At,Here,&Door);
    Noise=At;Curious=FMath::Max(Curious,Dice.FRandRange(2.5f,5.f));
    if(!Foe.IsValid())Watch=FVector::Dist(Door,Here)>160?Door:At;
    if(Radius>3000)if(auto* Mode=GetWorld()->GetAuthGameMode<ARelayMode>()){auto& Plan=Mode->Plans[FMath::Clamp(R->CrewId-1,0,ARaidState::Crews-1)];Plan.Scent(At,Here);}
}
void ACourierMind::Hurt(const AActor* By){
    if(!By)return;
    Pain=0;
    // Being shot is the fastest way to find out where somebody is.
    FSight* S=Seen.FindByPredicate([By](const FSight& T){return T.Who.Get()==By;});
    if(!S){S=&Seen.Emplace_GetRef();S->Who=const_cast<AActor*>(By);S->Known=.7f;}
    S->Known=FMath::Max(S->Known,.7f);S->Gone=0;S->At=Heart(By);
    if(!Foe.IsValid())Watch=S->At;
    Next=FMath::Min(Next,.05f);
}
// ---------------------------------------------------------------- the eyes
void ACourierMind::Look(ARunner* R,float D){
    const FVector Eyes=R->ViewOrigin(),Ahead=GetControlRotation().Vector();
    auto Notice=[&](AActor* A,const FVector& Speed,double Range,float Plain){
        FSight* S=Seen.FindByPredicate([A](const FSight& T){return T.Who.Get()==A;});
        const FVector At=Heart(A),To=At-Eyes;const double L=FMath::Max(1.,To.Size()),Front=(To/L)|Ahead;
        // Straight ahead it sees far. From the corner of an eye it only sees what is close.
        bool Clear=L<Range&&(L<330||Front>.2||(L<900&&Front>-.25)||(S&&S->Known>=1&&Front>-.35));
        if(Clear)Clear=!Blocked(Eyes,At,R,A);
        if(!Clear){if(S)S->Clear=false;return;}
        if(!S){S=&Seen.Emplace_GetRef();S->Who=A;}
        S->Clear=true;S->Gone=0;S->At=At;S->Speed=Speed;
        // Near, upright and moving is noticed at once. A quiet shape at the far end of a corridor takes a second or two.
        const float Rate=Plain*FMath::Lerp(5.f,.75f,float(FMath::Clamp(L/4200.,0.,1.)))*(Speed.Size2D()>120?1.35f:.85f)*FMath::Lerp(.75f,1.45f,Skill)*(Curious>0||Foe.IsValid()?1.5f:1.f);
        S->Known=FMath::Min(1.6f,S->Known+D*Rate);
        // Something moved over there: a second look.
        if(S->Known>.15f&&S->Known<1&&!Foe.IsValid()){Watch=At;Curious=FMath::Max(Curious,.9f);}
    };
    for(auto& S:Seen){S.Gone+=D;if(!S.Clear)S.Known=FMath::Max(S.Known>=1?1.f:0.f,S.Known-D*.4f);}
    for(TActorIterator<ASentry> I(GetWorld());I;++I)if(I->Hull>0&&I->Stage&&!I->Dormant())Notice(*I,I->Drift,I->Grade==3?6200:4300,I->Chasing?1.6f:1.f);
    for(TActorIterator<ARunner> I(GetWorld());I;++I)if(*I!=R&&I->Active&&(!R->CrewId||I->CrewId!=R->CrewId))Notice(*I,I->GetVelocity(),I->RecentShot>0||I->LampOn?6600:4400,(I->bIsCrouched?.5f:I->RecentShot>0?2.5f:1.f)*(I->LampOn?1.7f:1.f));
    Seen.RemoveAll([](const FSight& S){
        if(!S.Who.IsValid()||S.Gone>9)return true;
        const auto* M=Cast<ASentry>(S.Who.Get());const auto* P=Cast<ARunner>(S.Who.Get());
        return (M&&M->Hull<=0)||(P&&!P->Active);
    });
}
// ---------------------------------------------------------------- what to do
bool ACourierMind::Hide(ARunner* R,const UWalkMap& Map,const AActor* From){
    if(!From)From=Foe.Get();if(!From)return false;
    const FVector Here=Feet(R),Muzzle=Heart(From);double Best=1e9;FVector Spot;
    for(int32 i=0;i<9;i++){
        FVector P;if(!Map.Stroll(Here,i<5?620:1250,34,Dice,P))continue;
        if(!Blocked(Muzzle,P+FVector(0,0,120),R,From))continue;
        // A corner has room for one.
        bool Taken=false;
        for(TActorIterator<ACourierMind> M(GetWorld());M&&!Taken;++M)if(*M!=this)if(const auto* O=Cast<ARunner>(M->GetPawn()))
            Taken=O->Active&&(FVector::Dist(Feet(O),P)<150||(M->Job==Cover&&FVector::Dist(M->Goal,P)<150));
        if(Taken)continue;
        const double Way=Map.Far(Here,P)+(FVector::Dist(P,Muzzle)<500?900:0);
        if(Way<Best){Best=Way;Spot=P;}
    }
    if(Best>=1e9)return false;
    Goal=Spot;return true;
}
// Everybody who works here knows whose room that is. Nobody goes in while she sleeps.
static bool Hers(UWorld* World,const FVector& P){
    if(!Site::Hospital)return false;
    for(TActorIterator<AVielle> I(World);I;++I)if(I->Act==AVielle::Asleep&&I->Hull>0){const auto* Room=Site::RoomAt(I->Feet()+FVector(0,0,60));if(Room&&Room==Site::RoomAt(P+FVector(0,0,60)))return true;}
    return false;
}
// Which of the six gates a thing lies nearest to. In the first minutes every crew keeps to its own corner of the building.
static int32 Corner(const UWalkMap& Map,ABoxCache* I){
    if(I->Zone<0){double Near=1e9;for(const auto& S:Site::Starts)if(S.B==0){const double L=Map.Far(I->Spot(),S.At());if(L<Near){Near=L;I->Zone=S.A;}}}
    return I->Zone;
}
// How full the packs of a crew are together, 0 to 1, what is in them on average, and one of them who still has room.
static float Packed(UWorld* World,int32 Crew,int32& Each,const ARunner*& Empty){
    int32 Has=0,Fit=0,Sum=0,Heads=0;Empty=nullptr;
    for(TActorIterator<ARunner> I(World);I;++I)if(I->Active&&I->CrewId==Crew){Has+=I->Cargo;Fit+=I->Capacity;Sum+=I->Value;Heads++;if(I->Room()&&I->Fading<=0&&(!Empty||I->Cargo<Empty->Cargo))Empty=*I;}
    Each=Heads?Sum/Heads:0;return Fit?float(Has)/Fit:1.f;
}
// One of theirs is not coming back.
static bool Fewer(const ARaidState* State,int32 Crew){const int32 i=Crew-1;return State&&State->Men.IsValidIndex(i)&&State->Inside[i]+State->Home[i]<State->Men[i];}
void ACourierMind::Pick(ARunner* R,ARelayMode* Mode,const UWalkMap& Map){
    if(Loot.IsValid()&&!Barred.Contains(Loot))return;
    Loot.Reset();
    const auto& Plan=Mode->Plans[FMath::Clamp(R->CrewId-1,0,ARaidState::Crews-1)];
    // Whoever leads the crew with a full pack looks for a place for the others. Mates keep to what lies around the one who leads.
    const ARunner* Whom=R;const ARunner* Boss=Plan.Led?nullptr:Plan.Lead.Get();int32 Each=0;bool Trade=false;
    if(!R->Room()){
        Whom=nullptr;if(Boss==R)Packed(GetWorld(),R->CrewId,Each,Whom);
        // Nobody has room any more. From now on only the better places are worth a walk: there the poorest thing in the pack makes room for a better one.
        if(!Whom){if(Plan.Led||!Site::Hospital)return;Whom=R;Trade=true;}
    }
    const bool Mate=Boss&&Boss!=R;const FVector Middle=Mate?Feet(Boss):FVector::ZeroVector;
    const FVector Here=Feet(R);double Best=1e9;
    const auto* Clock=ARaidState::Of(this);const bool Early=Site::Hospital&&Clock&&Clock->Age()<ARaidState::Own;const int32 Ours=Early?(R->CrewId-1+Clock->Shift)%Site::Gates:0;
    // At first only what lies around their own gate, then a little further with every minute.
    const FVector Gate_=Early?Lineup::Gate(this,R->CrewId).Floor:Here;const double Leash=!Early||Mode->Plans[FMath::Clamp(R->CrewId-1,0,ARaidState::Crews-1)].Led?1e9:Clock->Age()<60?1500:Clock->Age()<150?2800:Clock->Age()<240?4200:5600;
    for(TActorIterator<ABoxCache> I(GetWorld());I;++I){
        if(I->Bare||I->Tier>=5||Barred.Contains(*I)||!Whom->Fits(*I))continue;
        if(Mate&&(FVector::DistSquared2D(I->Spot(),Middle)>FMath::Square(1900.)||Map.Far(I->Spot(),Middle)>1900))continue;
        if(Trade){
            if(I->Left?I->Tier<2:!R->Better(*I))continue;
            bool Lifts=false;for(int32 i=1;i<=DW::Exits()&&!Lifts;i++)Lifts=FVector::DistSquared(I->Spot(),DW::Exit(i))<FMath::Square(760.);if(Lifts)continue;     // with a full pack the hand would go to the lift
        }
        const int32 By=Map.At(I->Spot(),38);
        if(By<0||FMath::Abs(Map.Spot(By).Z-I->GetActorLocation().Z)>150){Barred.Add(*I);continue;}
        if(Hers(GetWorld(),I->Spot()))continue;
        bool Taken=false;
        for(TActorIterator<ACourierMind> M(GetWorld());M&&!Taken;++M)if(*M!=this&&M->Loot.Get()==*I)if(const auto* O=Cast<ARunner>(M->GetPawn()))Taken=O->CrewId==R->CrewId&&O->Room();
        if(Taken)continue;
        // The bag of somebody who fell is worth a walk.
        double Way=Map.Far(Here,I->Spot())*Dice.FRandRange(.75f,1.3f)/(1.+(Trade?.9:.3)*(I->Kind>=Haul::Bag?5:I->Tier));
        // Not where they have just seen another crew.
        if(Plan.Told<75&&(Plan.Temper<.7f||Plan.Shaken>0||R->OutOfRounds()))Way+=FMath::Max(0.,4200-FVector::Dist(I->GetActorLocation(),Plan.Contact))*1.6;
        // And not where others are shooting at each other. The bold ones go there because of it.
        if(Plan.Alarm>0&&(Plan.Temper<.7f||Plan.Shaken>0))Way+=FMath::Max(0.,4800-FVector::Dist(I->GetActorLocation(),Plan.Hunt))*1.5;
        // Nor under the eye of the machine with the lamp, once it has aimed at one of them.
        if(Way<Best&&Plan.Shy>0&&Plan.Temper<.75f)if(const auto* Eyes=Cast<ADiapason>(Plan.Pipe.Get());Eyes&&Eyes->Commands(I->Spot()))Way+=6000;
        if(Early&&Way<Best){if(Leash<1e8&&Map.Far(Gate_,I->Spot())>Leash)continue;if(Corner(Map,*I)!=Ours)Way+=9000;}
        if(Way<Best){Best=Way;Loot=*I;ForCrew=Whom!=R;}
    }
}
// What is left of them against what is left of the others, as far as anybody of the crew sees them. A crew that is clearly weaker breaks off and runs to a place
// that it reaches before the others could: its own gate, a way out that runs, or simply far away. Careful crews go early, bold ones when it is nearly too late.
void ACourierMind::Weigh(ARunner* R,FCrewPlan& Plan,const UWalkMap& Map){
    const FVector Here=Feet(R);
    if(Plan.Break>0){if(Plan.Told>5||(Plan.Told>2&&FVector::Dist2D(Here,Plan.Fall)<350))Plan.Break=0;return;}
    if(Plan.Told>2.5f||Plan.Sure>0||!Site::Hospital||R->Lift>0)return;
    float Ours=0,Theirs=0;int32 Count=0;FVector From=FVector::ZeroVector;TArray<const AActor*> Met;
    for(TActorIterator<ACourierMind> M(GetWorld());M;++M){
        const auto* O=Cast<ARunner>(M->GetPawn());if(!O||!O->Active||O->CrewId!=R->CrewId)continue;
        if(O->Fading<=0)Ours+=FMath::Clamp(float(O->Hp+O->Buffer)/FMath::Max(1,O->Maximum+Arsenal::Plate(O->Coat).Charge),.15f,1.f);
        for(const auto& S:M->Seen){
            const AActor* A=S.Who.Get();if(!A||S.Known<1||S.Gone>4||Met.Contains(A))continue;
            float Weight=0;
            if(const auto* P=Cast<ARunner>(A)){if(P->Fading>0||!P->Active||(P->CrewId<8&&Plan.Peace[P->CrewId]>0))continue;Weight=.8f;}
            else if(const auto* G=Cast<ASentry>(A)){if(!G->Chasing||G->Jam>0||G->Hull<=0)continue;Weight=G->Grade==4?1.9f:G->Grade==3?1.5f:G->Grade>=5?.6f:G->Grade==2?.7f:.4f;}
            if(Weight<=0)continue;
            Met.Add(A);Theirs+=Weight;From+=S.At;Count++;
        }
    }
    if(!Count||Ours>=Theirs*FMath::Lerp(1.f,.5f,Plan.Temper))return;
    From/=double(Count);const auto* State=ARaidState::Of(this);double Top=-1e9;int32 Door=0;FVector To=FVector::ZeroVector;
    auto Try=[&](const FVector& P,double Bonus,int32 Way){const double A=Map.Far(Here,P),B=Map.Far(From,P);if(A>9500||A<1400||B<A+250||Hers(GetWorld(),P))return;const double V=FMath::Min(B,9000.)-.55*A+Bonus;if(V>Top){Top=V;To=P;Door=Way;}};
    Try(Lineup::Gate(this,R->CrewId).Floor,0,0);
    for(int32 i=1;i<=DW::Exits();i++)if((!DW::Hatch(i)||R->HasKey())&&(!State||State->Open(i)))Try(DW::Exit(i),2500,i);
    for(int32 i=0;i<14;i++){FVector P;if(Map.Stroll(Here,i<7?3000:6000,40,Dice,P))Try(P,Dice.FRandRange(0.f,900.f),0);}
    if(Top<-1e8)return;                                     // cornered: then they stand
    Plan.Fall=To;Plan.Break=Dice.FRandRange(9.f,14.f);Plan.Shaken=Dice.FRandRange(60.f,120.f);Plan.Sure=Plan.Break+7;Plan.Fight=0;Plan.Trail=0;Plan.Broke++;Plan.Contact=From;
    // Running to a way out is not the same as going home. Careful crews do that with good packs, the others only with a loss or when their time is nearly up.
    int32 Each=0;const ARunner* Empty=nullptr;if(Door&&(Fewer(State,R->CrewId)||(Plan.Temper<.5f&&Packed(GetWorld(),R->CrewId,Each,Empty)>=.6f)||(State&&State->Age()>Plan.Patience*.8f))){Plan.Way=Door;Plan.Why=5;}
    UE_LOG(LogTemp,Display,TEXT("CREW %d breaks off ours=%.1f theirs=%.1f to %.0f %.0f %.0f way=%d"),R->CrewId,Ours,Theirs,To.X,To.Y,To.Z,Door);
}
int32 ACourierMind::Burst(double Range){return Range<700?Dice.RandRange(5,10):Range<1900?Dice.RandRange(3,6):Dice.RandRange(1,4);}
void ACourierMind::Think(ARunner* R,ARelayMode* Mode,const UWalkMap& Map,float D){
    auto& Plan=Mode->Plans[FMath::Clamp(R->CrewId-1,0,ARaidState::Crews-1)];
    const auto* State=ARaidState::Of(this);
    const FVector Here=Feet(R);
    // Who leads: a person if there is one, otherwise the first who still stands.
    ARunner* Lead=nullptr;int32 Mates=0;Friend.Reset();double Closest=4200;
    for(TActorIterator<ARunner> I(GetWorld());I;++I){
        if(!I->Active||I->CrewId!=R->CrewId)continue;
        Mates++;
        if(I->Fading>0&&*I!=R){const double L=Map.Far(Here,Feet(*I));if(L<Closest&&(!I->Helper.IsValid()||I->Helper.Get()==R)){Closest=L;Friend=*I;}}
        if(I->Fading>0&&!I->Person())continue;
        if(!Lead||(I->Person()&&!Lead->Person()))Lead=*I;
    }
    Plan.Lead=Lead;Plan.Led=Lead&&Lead->Person()&&Lead!=Skin.Get();
    // In a crew with a person the person decides when it gets loud.
    const double Time=GetWorld()->GetTimeSeconds();if(Plan.Led&&Lead->RecentShot>0)Plan.Free=Time+14;
    const bool Free=!Plan.Led||Time<Plan.Free;
    if(Place==0||Lead==R)Plan.Told+=D;
    // What is dangerous, and which of it first.
    const AActor* Old=Foe.Get();AActor* Now=nullptr;float Worst=0;
    const float Age=State&&Site::Hospital?State->Age():360-R->TimeLeft;
    const bool Early=Age<(Site::Hospital?ARaidState::Own:40.f);           // the first minutes everybody keeps to themselves
    for(const auto& S:Seen){
        if(S.Known<1||S.Gone>3.5f)continue;
        AActor* A=S.Who.Get();const double L=FVector::Dist(S.At,R->GetActorLocation());
        float W=float(3000/(L+500))*(S.Clear?1.f:.45f)*(A==Old?1.35f:1.f);
        const bool Sore=Pain<4&&R->HurtBy.Get()==A;
        if(const auto* M=Cast<ASentry>(A)){
            if(M->Jam>0)W*=.4f;
            // Mates hold their fire until it is about to shoot at one of them, and in the first minutes nobody goes looking for noise.
            const auto* Whom=M->Chasing?M->Eyed.Get():nullptr;const bool AtUs=Whom&&Whom->CrewId==R->CrewId;
            if(!Sore&&((!Free&&!(AtUs&&(M->Charge>0||L<800)))||(Early&&!Plan.Led&&!AtUs)))continue;
            // A guard that has not noticed anybody is left alone, so is one that is after somebody else, and the big ones are only fought together.
            if(!Sore&&L>(M->Chasing?2700:M->Grade>=2?700:1050))continue;
            if(M->Grade>=2)W*=Mates>1?1.1f:.7f;
        }else if(const auto* P=Cast<ARunner>(A)){
            // Whoever lies on the ground is out of it.
            if(P->Fading>0)continue;
            // With these they keep the peace: hands off, eyes open.
            if(!Sore&&P->CrewId<8&&Plan.Peace[P->CrewId]>0){if(S.Clear&&Curious<=.3f){Watch=S.At;Curious=1.1f;}continue;}
            W*=1.8f;if(P->RecentShot>0)W*=1.3f;
            if(!Sore){
                // A careful one rings before anybody has to be afraid.
                if(const int32 Tie=P->Likes(R->CrewId);!Plan.Led&&Lead==R&&(Tie<=-2?false:Tie>=2||Plan.Temper<.62f)&&Plan.Bell<=0&&Plan.Fight<=0&&S.Clear&&L>500&&L<Parley::Reach*.9f&&P->CrewId<8&&!(Plan.Cross>>P->CrewId&1)&&Plan.Grudge[P->CrewId]<=0){
                    Plan.Bell=Dice.FRandRange(18.f,40.f);if(Dice.FRand()<(Tie>=2?.9f:.78f-.6f*Plan.Temper))R->Ring();
                }
                // They keep an eye on strangers, no more. The first shot is not theirs.
                if(!Free&&L>450){if(S.Clear&&Curious<=.3f){Watch=S.At;Curious=1.1f;}continue;}
                // Careful crews see somebody far off and quietly go another way.
                if(!Plan.Led&&(Plan.Temper<.5f||Plan.Shaken>0||(Early&&Plan.Temper<.7f))&&L>1500&&Plan.Away<=0&&Plan.Fight<=0&&S.Clear){Plan.Away=Dice.FRandRange(16.f,26.f);Plan.Contact=S.At;Plan.Told=0;Loot.Reset();}
                if(Plan.Away>0&&L>1300)continue;
            }
        }
        if(W>Worst){Worst=W;Now=A;}
    }
    if(Now!=Old){
        Foe=Now;Settle=1;Rounds=3;
        if(Now){React=FMath::Lerp(.52f,.2f,Skill)+float(FVector::Dist(Heart(Now),R->GetActorLocation()))*.00004f;}
    }
    // Never more than two of them really aim at the same person. The others keep their heads down.
    int32 Others=0;
    if(Now)for(TActorIterator<ACourierMind> M(GetWorld());M;++M)if(*M!=this&&M->Foe.Get()==Now&&M->GetUniqueID()<GetUniqueID()){const auto* T=M->Eye(Now);Others+=T&&T->Clear;}
    Crowd=Others>=2;
    const FSight* S=Eye(Foe.Get());
    if(S&&S->Clear){Plan.Contact=S->At;Plan.Told=0;Quiet=0;}else Quiet+=D;
    // Two crews that cannot get the better of each other let go after a while. Hunters take longer.
    if(S&&S->Clear&&Cast<ARunner>(Foe.Get())&&!Plan.Led){
        Plan.Fight+=D*1.25f/FMath::Max(1,Mates);
        if(Plan.Fight>FMath::Lerp(4.f,15.f,Plan.Temper)){Plan.Fight=0;Plan.Away=Dice.FRandRange(12.f,22.f);Loot.Reset();}
    }
    // Somebody of the crew sees one: the others turn there.
    if(!S&&Plan.Told<2&&Curious<=0){Watch=Plan.Contact;Curious=1.2f;}
    const bool Danger=S&&S->Gone<1.7f;
    const double Range=S?FVector::Dist(S->At,R->GetActorLocation()):1e9;
    const float Health=float(R->Hp+R->HpDue)/FMath::Max(1,R->Maximum),Shield=float(R->Buffer+R->PlateDue)/FMath::Max(1,Arsenal::Plate(R->Coat).Charge);
    if(R->Fading>0){
        Job=Down;
        if(R->CanRise()&&!R->Helper.IsValid()&&(!S||S->Gone>1.5f||Range>2600)&&R->FadeSpan-R->Fading>3)R->Assist(true);
        return;
    }
    // Losing? Then away, all of them, and whoever lies on the floor has to hold on until it is quiet.
    if(!Plan.Led&&Lead==R)Weigh(R,Plan,Map);
    // Where they ran to they turn round: whoever still comes after them is met with fire.
    if(Plan.Break>0&&!Plan.Led&&R->Lift<=0&&!(S&&S->Clear&&S->Gone<.6f&&FVector::Dist2D(Here,Plan.Fall)<420)){if(R->Heal>0)R->Act(69);Loot.Reset();Hiding=0;Job=Flee;return;}
    // When this crew wants to be out, and which way.
    if(!Plan.Led&&Lead==R&&Plan.Way==0){
        // Enough is a full pack that was worth the walk. Careful people are content with less.
        int32 Each=0;const ARunner* Empty=nullptr;const float Packs=Packed(GetWorld(),R->CrewId,Each,Empty);const float Enough=FMath::Lerp(700.f,1500.f,Plan.Temper);const bool Full=Packs>=.8f&&Each>=Enough;
        const float Late=Site::Hospital?Plan.Patience:Plan.Patience*.22f;     // the street gives six minutes, not twenty-six
        // Every crew came with a plan for how long. The two careful ones go as soon as their packs are worth it, the next one a little before its time, and the bold ones stay while there is some left: others may bring them something.
        // Alone nobody stays. Two of three go home as soon as it was half worth it, the careful ones at once, the bold ones not at all: they came for exactly that.
        const bool Beaten=Fewer(State,R->CrewId)&&(Mates<2||Plan.Temper<.3f||(Plan.Temper<.7f&&Each>=Enough*.5f));
        const bool Stays=Site::Hospital&&Plan.Temper>=.5f&&Age<Late,Empties=R->OutOfRounds();     // whoever has no round left has no business here any more
        if(Age>Late||Beaten||Empties||(!Stays&&(Plan.Temper<.3f||Age>Late*.8f)&&(Full||(!Loot.IsValid()&&Roam>40)))){
            double Best=1e9;for(int32 i=1;i<=DW::Exits();i++)if((!DW::Hatch(i)||R->HasKey())&&(!State||State->Open(i))){const double L=Map.Far(Here,DW::Exit(i))*(DW::Hatch(i)?.6:Dice.FRandRange(.8f,1.25f));if(L<Best){Best=L;Plan.Way=i;}}       // a key is worth a detour
            if(Plan.Way){Plan.Why=Age>Late?1:Beaten||Empties?2:Full?3:4;UE_LOG(LogTemp,Display,TEXT("CREW %d leaves by %d at %.0f why=%d"),R->CrewId,Plan.Way,Age,int32(Plan.Why));}
        }
    }
    const ARunner* Boss=Plan.Lead.Get();
    const int32 Way=Plan.Led?(Boss->Lift>0||(DW::Hatch(Boss->LiftHere())&&Boss->HasKey())?Boss->LiftHere():0):Plan.Way;
    Hiding=FMath::Max(0.f,Hiding-D);
    // The machine with the lamp has taken its breath for one of them: out of its sight, as soon as they have understood whose light that is. When it has played its note they go on, because then it needs another breath.
    Shun=FMath::Max(0.f,Shun-D);
    if(Site::Hospital){
        ADiapason* By=nullptr;for(TActorIterator<ADiapason> I(GetWorld());I&&!By;++I)if(I->Stage&&I->Lights(R))By=*I;
        const float Had=Dazzled,Slow=FMath::Lerp(1.f,.35f,Skill);Dazzled=By?Dazzled+D:FMath::Max(0.f,Dazzled-D*.7f);
        if(By){
            Plan.Pipe=By;if(Plan.Shy<=0&&Loot.IsValid()&&By->Commands(Loot->Spot())&&!R->Digging)Loot.Reset();Plan.Shy=80;
            if(Had<Slow&&Dazzled>=Slow&&By->Act==ADiapason::Draws&&Dice.FRand()<.5f+.5f*Skill&&Hide(R,Map,By)){Job=Cover;Hiding=Shun=Dice.FRandRange(2.4f,4.2f);return;}
        }else if(const auto* Was=Cast<ADiapason>(Plan.Pipe.Get());Shun>0&&Was&&Was->Act==ADiapason::Spent)Shun=Hiding=0;
    }
    const bool Toothless=Danger&&R->OutOfRounds();                          // nothing to answer with: behind something, and stay there while they look
    if(Job==Cover&&Hiding>0&&(Shun>0||Toothless||Health<.8f||Shield<.4f||R->Reload>0||R->Heal>0)){
        // Behind something it reloads and patches itself up.
        if(!S||!S->Clear||S->Gone>.4f){if((Health<.75f||Shield<.4f)&&R->Heal<=0&&R->Remedy()>=0)R->Act(3);else if(R->Magazine<R->MagSize()/2&&!R->Reload)R->Act(4);}
        return;
    }
    if(Friend.IsValid()&&(Plan.Shaken<=0||Plan.Told>7)&&(!Danger||Range>1700||FVector::Dist(Here,Feet(Friend.Get()))<260)){Job=Rescue;return;}
    if(Toothless&&Hide(R,Map)){Job=Cover;Hiding=Dice.FRandRange(4.f,7.f);Loot.Reset();return;}
    if(Danger&&Hiding<=0&&(Health<.36f||(R->Reload>0&&Range<2600))&&Dice.FRand()<.75f&&Hide(R,Map)){Job=Cover;Hiding=Dice.FRandRange(2.6f,4.8f);return;}
    if(Danger){if(R->Heal>.5f&&S->Clear&&Range<2300)R->Act(69);Job=Fight;return;}
    if(R->Heal>0&&Quiet>.6f){Job=Mend;return;}                    // what is begun is finished
    if((Health<.66f||(Shield<.45f&&Quiet>3))&&Quiet>1.3f&&R->Remedy()>=0){Job=Mend;R->Act(3);if(R->Heal>0)return;}
    if(Way){Job=Leave;return;}
    if(Boss&&Boss!=R){
        // In a crew without a person everybody looks for something, but not far from the others.
        if(!Plan.Led){
            if(Loot.IsValid()&&!R->Digging&&Map.Far(Loot->Spot(),Feet(Boss))>2300)Loot.Reset();
            Pick(R,Mode,Map);
            if(Loot.IsValid()){Job=Search;return;}
        }
        Job=Follow;return;
    }
    // Hunters go where the shooting is.
    if(Plan.Temper>.7f&&Plan.Trail>0&&Plan.Shaken<=0&&!Early&&Health>.7f&&R->Magazine>R->MagSize()/2){Job=Idle;Goal=Plan.Hunt;if(FVector::Dist2D(Here,Goal)<700)Plan.Trail=0;return;}
    Pick(R,Mode,Map);Job=!Loot.IsValid()?Idle:ForCrew&&!R->Digging?Guide:Search;
}
// Could a person see it at this moment?
bool ACourierMind::Watched(const ARunner* R)const{
    for(TActorIterator<ARunner> I(GetWorld());I;++I){
        if(!I->Active||!I->Person())continue;
        const FVector Eyes=I->ViewOrigin(),To=R->GetActorLocation()-Eyes;const double L=To.Size();if(L>9000)continue;
        if(L<350||((To/L)|I->GetBaseAimRotation().Vector())>.45)if(!Blocked(Eyes,R->GetActorLocation()+FVector(0,0,50),*I,R)||!Blocked(Eyes,R->GetActorLocation(),*I,R))return true;
    }
    return false;
}
// ---------------------------------------------------------------- the legs
void ACourierMind::Move(ARunner* R,ARelayMode* Mode,const UWalkMap& Map,float D){
    const FVector Here=Feet(R);
    auto& Plan=Mode->Plans[FMath::Clamp(R->CrewId-1,0,ARaidState::Crews-1)];
    const auto* Boss=Plan.Lead.Get();const auto* S=Eye(Foe.Get());
    FVector Walk=FVector::ZeroVector;Pace=0;bool Focus=false,Low=false;
    const auto* Clock=ARaidState::Of(this);const bool Slow=Site::Hospital&&Clock&&Clock->Age()<170;
    auto Go=[&](const FVector& To,float How){
        // Whoever just squeezed out of a gap keeps to the wide ways for a while, or it would walk straight back in.
        const FVector Way=Trail.Steer(Map,Here,To,Wary>0?41:34,D);if(Trail.Lost)Wary=0;if(!Way.IsNearlyZero()){Walk=Way;Pace=How;}
        return Way.IsNearlyZero();
    };
    if(Holding&&Job!=Rescue){R->Assist(false);Holding=false;}
    Casting=false;
    switch(Job){
    case Down:break;
    case Follow:if(Boss){
        const double Off=Map.Far(Here,Feet(Boss));
        Roam-=D;
        // A place near the leader, a little apart, never in the doorway they are about to use.
        const FVector Run=Boss->GetVelocity();const bool Going=Run.Size2D()>90;
        if(Going)Goal=Feet(Boss)-Run.GetSafeNormal2D()*(230+70*Place)+FVector(-Run.Y,Run.X,0).GetSafeNormal2D()*(Place%2?150:-150);
        else if(Roam<=0||FVector::Dist2D(Goal,Feet(Boss))>620||FMath::Abs(Goal.Z-Boss->GetActorLocation().Z)>330){Roam=Dice.FRandRange(5.f,11.f);FVector P;Goal=Map.Stroll(Feet(Boss),430,40,Dice,P)?P:Feet(Boss);}
        Go(Goal,Off>1500?2:Off>600||Going?1:.6f);
        if(!Going&&FVector::Dist2D(Here,Goal)<90)Pace=0;
        if(Off<130&&Pace==0){const FVector Away=(Here-Feet(Boss)).GetSafeNormal2D();if(Map.Straight(Here,Here+Away*120,34)){Walk=Away;Pace=.6f;}}
        Low=Boss->bIsCrouched&&Off<900;
        break;}
    case Search:if(auto* C=Loot.Get()){
        // Another one may lie closer: that is just as good.
        auto* At=R->Near();const FVector Spot=C->Spot();const double L=FVector::Dist(Here,Spot);
        if(R->Digging){Trail.Slow=0;Opening=0;Watch=R->Digging->Hand();break;}
        if(!R->Fits(C)||(!R->Room()&&!R->Better(C)&&!(C->Left&&C->Tier>=2))){Loot.Reset();Roam=0;break;}
        if(At!=C&&!(At&&!At->Person()&&At->Tier<5&&R->Room()&&R->Fits(At)&&L<420)){
            Opening=0;Go(Spot-FVector(0,0,Spot.Z-Here.Z>150?90:0),L>3000&&Quiet>25&&!Slow?2:L<1200||Slow?.62f:1);
            if(L<150)Watch=C->Hand();
        }else{
            Trail.Slow=0;Watch=At->Hand();
            // It has its hands on it and nothing happens: after a few tries that one is not worth it.
            if((Opening+=D)>.3f){Opening=0;R->Act(1);if(R->Digging)Tries=0;else if(!R->Better(At)||++Tries>4){Tries=0;Barred.Add(At);Loot.Reset();Roam=0;}}
        }
        if(Trail.Lost||Stuck>5){Barred.Add(Loot);Loot.Reset();Trail.Forget();Stuck=0;}
        break;}
    case Guide:if(auto* C=Loot.Get()){
        // The own pack is full: this one takes the others to the next place and keeps watch there until they have looked through everything around.
        const FVector Spot=C->Spot();const double L=Map.Far(Here,Spot);
        if(L>320){Rested=3;Go(Spot-FVector(0,0,Spot.Z-Here.Z>150?90:0),L>3000&&Quiet>25&&!Slow?2:L<1200||Slow?.62f:1);}
        else{
            bool Digs=false;for(TActorIterator<ACourierMind> M(GetWorld());M&&!Digs;++M)if(const auto* O=Cast<ARunner>(M->GetPawn()))Digs=O!=R&&O->CrewId==R->CrewId&&M->Job==Search;
            Low=true;Rested=Digs?3:Rested-D;if(Rested<=0){Barred.Add(C);Loot.Reset();}
        }
        if(Trail.Lost||Stuck>5){Barred.Add(C);Loot.Reset();Trail.Forget();Stuck=0;}
        break;}
    case Idle:{
        Roam+=D;
        // Nothing left to take and no way out yet: they wait within reach of a lift that wakes first, away from its door. There are two of those, and everybody takes the nearer one.
        int32 Wait=0;if(Clock&&!Clock->Open(Clock->First)){double Near_=1e9;for(int32 i=1;i<=DW::Louds();i++)if(Clock->Soon(i)){const double L=Map.Far(Here,DW::Exit(i));if(L<Near_){Near_=L;Wait=i;}}}
        const bool Hunting=Plan.Temper>.7f&&Plan.Trail>0&&Plan.Shaken<=0;
        // The bold ones go from place to place after that, and sit down for a while near a lift or among the furniture.
        const bool Prowl=!Wait&&!Hunting&&Site::Hospital&&Clock&&Plan.Temper>=.5f;
        const double Off=Wait?Map.Far(Here,DW::Exit(Wait)):0;
        // The place it has chosen counts, not the one where it stands. Or it would choose again with every step until it is there.
        if(!Hunting&&(Trail.Lost||Stuck>3||(Wait?Rested<=0||(!Slow&&Off>3400&&Map.Far(Goal,DW::Exit(Wait))>3400):Prowl?Rested<=0:FVector::Dist2D(Here,Goal)<120))){
            const int32 Any=Dice.RandRange(0,UE_ARRAY_COUNT(Site::Caches)-1);
            const FVector Home=Slow&&!Plan.Led?Lineup::Gate(this,R->CrewId).Floor:Wait?DW::Exit(Wait):!Prowl?Here:Dice.FRand()<.4f?DW::Exit(Dice.RandRange(1,DW::Louds())):Site::Caches[Any].At();
            FVector P;if(Map.Stroll(Home,Slow?Clock->Age()<55?500:1300:Wait?3000:Prowl?1400:2400,40,Dice,P)&&(!Wait||Slow||Map.Far(P,DW::Exit(Wait))>1100)&&!Hers(GetWorld(),P)){Goal=P;Rested=Prowl?Dice.FRandRange(6.f,28.f):Dice.FRandRange(25.f,60.f);}
            Trail.Forget();Stuck=0;
        }
        if(FVector::Dist2D(Here,Goal)>110)Go(Goal,Off>5000||Hunting?1:.6f);else{Rested-=D;Low=true;}
        break;}
    case Leave:{
        const int32 N=Plan.Led&&Boss?FMath::Max(1,Boss->LiftHere()):FMath::Max(1,Plan.Way);
        const float A=2.f*PI*(Place/3.f)+N;const FVector Spot=DW::Exit(N)+FVector(FMath::Cos(A),FMath::Sin(A),0)*(DW::Hatch(N)?110:230);
        if(!Go(Spot,R->LiftHere()==N&&FVector::Dist2D(Here,Spot)<250?.6f:2)&&R->LiftHere()!=N)break;
        if(R->LiftHere()==N&&R->Lift<=0&&!Plan.Led)R->Act(1);
        if(Curious<=0&&!S)Watch=R->ViewOrigin()+(Spot-DW::Exit(N)).GetSafeNormal2D()*900+FVector(0,0,-40);
        break;}
    case Rescue:if(auto* F=Friend.Get()){
        if(R->CanReach()==F){if(R->GetVelocity().Size2D()<30&&!Holding){R->Assist(true);Holding=true;}Watch=S?S->At:F->GetActorLocation();}
        else if(R->ChainKind==Claw::Friend||F->Towed)Watch=F->GetActorLocation();       // they are on their way
        else{
            if(Holding){R->Assist(false);Holding=false;}Go(Feet(F),2);
            // Nobody walks out into the open for somebody the chain can reach.
            const double L=FVector::Dist(R->GetActorLocation(),F->GetActorLocation());
            Casting=L>520&&L<1900&&R->ReelCooldown<=0&&R->Stamina>=18&&!R->Roped()&&!Blocked(R->ViewOrigin(),F->GetActorLocation(),R,F);
            if(Casting)Pace=FMath::Min(Pace,.6f);
        }
        if(Holding&&!R->Helping.IsValid())Holding=false;
        break;}
    case Mend:break;
    case Flee:{
        const float A=2.f*PI*(Place/3.f);const FVector Spot=Plan.Fall+FVector(FMath::Cos(A),FMath::Sin(A),0)*130;
        if(Go(Spot,2)&&FVector::Dist2D(Here,Spot)>300)Go(Plan.Fall,2);
        break;}
    case Cover:
        // Close enough, and somebody else stands on the very spot: then this is the spot.
        if(Stuck>.6f&&FVector::Dist2D(Here,Goal)<230)Goal=Here;
        if(FVector::Dist2D(Here,Goal)<20||Go(Goal,2))Low=Hiding>.8f;
        break;
    case Fight:if(S){
        const FVector To=(S->At-R->GetActorLocation()).GetSafeNormal2D(),Across(-To.Y,To.X,0);
        const double L=FVector::Dist2D(S->At,R->GetActorLocation());
        const auto* M=Cast<ASentry>(Foe.Get());
        static constexpr double Likes[]={1500,520,3000,1150,1150,900,1700,700,2000,480,1300,2200,1500,1000};
        double Want=Likes[FMath::Clamp(R->GunId(),0,Arsenal::Count-1)];if(M)Want=FMath::Max(Want,M->Grade==1?1650.:M->Grade>=2?1500.:750.);
        if(R->OutOfRounds())Want=9000;                                  // no cover far and wide: then at least away from them
        if((SideClock-=D)<=0){SideClock=Dice.FRandRange(.7f,2.1f);Side=Dice.FRand()<.5f?-1:1;if(Dice.FRand()<.22f)Side=0;}
        // It lost sight of them: go and look, but not when it is hurt.
        if(!S->Clear&&S->Gone>.9f&&L>300){if(R->Hp>R->Maximum*.5f&&Nerve>.35f)Go(S->At-FVector(0,0,110),1);Focus=true;break;}
        FVector Step=Across*Side*.8+To*FMath::Clamp((L-Want)/600.,-1.,1.);
        if(R->LiftHere()&&Plan.Way==R->LiftHere()){const FVector Back=DW::Exit(Plan.Way)-Here;if(Back.Size2D()>330)Step=Back.GetSafeNormal2D();}
        if(Step.Size2D()>.15){
            const FVector N=Step.GetSafeNormal2D();
            if(Map.Straight(Here,Here+N*130,34)){Walk=N;Pace=FMath::Min(1.,Step.Size2D());}
            else{Side=-Side;SideClock=.8f;if(L>Want+500)Go(S->At-FVector(0,0,110),1);}
        }
        Focus=L>650&&S->Clear;
        break;}
    }
    if(Curious>0){Curious-=D;if(Job==Search||Job==Idle||Job==Follow)Pace=FMath::Min(Pace,1.f);}
    // A step, a sill or the top of a shelf is no part of the map. No route begins there, or it begins three metres below their feet, and the clock for being stuck never ran out: one stood in the operating theatre for nineteen minutes.
    // So they use their own eyes: up to a floor the arms reach, else over the edge and down, one step at a time.
    if((Sounding-=D)<=0){
        Sounding=.35f;const bool Off=!Holding&&!R->LiftHere()&&R->Lift<=0&&R->ReelTime<=0&&R->GetCharacterMovement()->IsMovingOnGround();const int32 n=Off?Map.At(Here,34):0;
        Adrift=Off&&(n<0||Here.Z-Map.Spot(n).Z>105)?Adrift+.35f:0;if(Adrift>.6f)Ledge=WayOff(R,Map,Here,Climbs);
    }
    if(Adrift>.6f&&!Ledge.IsNearlyZero()){
        Walk=Ledge;Pace=.6f;if(!S)Watch=R->ViewOrigin()+Ledge*300;
        if(Climbs&&(R->GetControlRotation().Vector().GetSafeNormal2D()|Ledge)>.85)R->ClimbOver();
    }
    // Stuck behind somebody or something: a step to the side and, over something low, a hop. A railing is not low: there is no ground behind it.
    // What counts is the way it really made: wedged in a gap as wide as itself it can have all the speed in the world and go nowhere.
    if(Wary>0)Wary-=D;
    Made=FMath::Lerp(Made,float(FVector::Dist2D(Here,Stood)/FMath::Max(D,.004f)),FMath::Min(1.f,D*9));Stood=Here;
    Stuck=Pace>0&&(R->GetVelocity().Size2D()<45||Made<32)?Stuck+D:FMath::Max(0.f,Stuck-D*2);
    if(Stuck>1.1f&&Stuck-D<=1.1f){
        const FVector Over=Here+Walk*115;const int32 n=Map.At(Over);
        if(n>=0&&FMath::Abs(Map.Spot(n).Z-Here.Z)<60&&FVector::Dist2D(Map.Spot(n),Over)<60)R->Jump();
        Trail.Forget();
    }else if(Stuck<.6f)R->StopJumping();
    if(Stuck>.7f)Walk=(Walk+FVector(-Walk.Y,Walk.X,0)*(int32(Phase*1.3f)%2?.9:-.9)).GetSafeNormal2D();
    // That did not help either: out of there in any direction that is open, and then think again.
    if(Stuck>2.4f){
        // Looked at first with everything from the ankles up, because the seat of a chair is lower than a hip, and only then from the knees up.
        double Best=0;
        for(int32 Foot=1;Foot>=0&&Best<30;Foot--)for(int32 i=0;i<16;i++){
            const FVector Mid=Here+FVector(0,0,Foot?99:112),Dir=FRotator(0,i*22.5f+float(FMath::Sin(Phase*7.)*11),0).Vector();FHitResult H;
            const bool Hit=GetWorld()->SweepSingleByChannel(H,Mid,Mid+Dir*170,FQuat::Identity,ECC_Pawn,Foot?FCollisionShape::MakeCapsule(37.4,90):FCollisionShape::MakeCapsule(33,68),FCollisionQueryParams(NAME_None,false,R));
            const double Good=(Hit?H.bStartPenetrating?0.:H.Distance:170.)*(1+.35*(Dir|Walk))*Dice.FRandRange(.8f,1.f);if(Good>Best){Best=Good;Out=Dir;}
        }
        Loose=.9f;Stuck=.4f;Wary=9;Trail.Forget();
    }
    if(Loose>0){Loose-=D;Walk=Out;Pace=1;}
    // Pinned between two things for good. When nobody can see it, it simply stands beside them.
    if(FVector::Dist2D(Here,Anchor)>60||FMath::Abs(Here.Z-Anchor.Z)>90){Anchor=Here;Pinned=0;}
    // First it squeezes through sideways to the nearest spot with room for the shoulders. That takes a second and looks like what it is.
    // Never into somebody: two bodies in one place, and the engine puts one of them on the head of the other.
    else if(Pace>0&&Pinned>2.8f&&Thin<=0&&!Holding&&R->GetCharacterMovement()->IsMovingOnGround()&&Pinned-FMath::FloorToFloat(Pinned/1.4f)*1.4f<D){
        // The side it wants to go to counts as much as the way there, or it would come out behind itself and walk straight in again.
        const FVector Then=Trail.Next<Trail.Way.Num()?Trail.Way[FMath::Min(Trail.Next+1,Trail.Way.Num()-1)]:Here+Walk*200;double Best=1e9;
        for(int32 i=0;i<17;i++){
            const FVector Ask=i?Here+FRotator(0,i*45.f,0).Vector()*(i>8?130.:70.):Here;const int32 n=Map.At(Ask,41);if(n<0)continue;
            const FVector To=Map.Spot(n);const double L=FVector::Dist2D(To,Here),Cost=L+FVector::Dist2D(To,Then);if(Cost>=Best||L<4||L>190||FMath::Abs(To.Z-Here.Z)>60)continue;
            if(GetWorld()->SweepTestByObjectType(Here+FVector(0,0,125),To+FVector(0,0,125),FQuat::Identity,FCollisionObjectQueryParams(ECC_WorldStatic),FCollisionShape::MakeSphere(24),FCollisionQueryParams(NAME_None,false,R)))continue;
            if(Occupied(GetWorld(),R,To,84))continue;
            Best=Cost;Gap=To;
        }
        if(Best<1e8){Thin=2.2f;R->GetCharacterMovement()->SetMovementMode(MOVE_None);}
    }
    if(Thin>0){
        // Without the engine's own legs for that moment: they would push it straight back between the two.
        Thin-=D;FVector To=Gap-Here;To.Z=0;const double L=To.Size(),Step=FMath::Min(L,125.*D);
        // Somebody is in the way: no waiting without legs. They walk on, and the clock that frees them in the end keeps running.
        const bool Taken=L>.1&&Occupied(GetWorld(),R,Here+To/L*Step,81,FVector::Dist2D(Here,Gap));if(Taken)Pinned+=D;
        else if(L>.1)R->SetActorLocation(R->GetActorLocation()+To/L*Step,false,nullptr,ETeleportType::TeleportPhysics);
        if(L<2||Thin<=0||Taken){Thin=0;Trail.Forget();Stuck=0;Wary=9;R->GetCharacterMovement()->SetMovementMode(MOVE_Walking);}
        return;
    }
    // Behind the leaf of a door there is no floor to stand on and no way out. Better a small jump in somebody's sight than a statue.
    // The same for whoever stands high up on something with no way down: to the floor below it.
    if(Pace>0)Pinned+=D;
    if(const float Late=FMath::Max(Pinned,Adrift);Late>7&&!Holding&&(Late>11||!Watched(R))){
        FVector Level=Here;if(Adrift>0)for(int32 k=0;k<12;k++){const int32 n=Map.At(Level,40);if(n>=0&&Level.Z-Map.Spot(n).Z<150)break;Level.Z-=120;}
        for(int32 i=0;i<16;i++){
            FVector P;if(!Map.Stroll(Level,i<10?260:700,40,Dice,P)||FVector::Dist2D(P,Here)<(i<10?45:70))continue;
            if(R->TeleportTo(P+FVector(0,0,R->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+3),R->GetActorRotation())){UE_LOG(LogTemp,Display,TEXT("CREW %d freed at %.0f %.0f %.0f"),R->CrewId,Here.X,Here.Y,Here.Z);break;}
        }
        Pinned=0;Stuck=0;Adrift=0;Trail.Forget();
    }
    // Mates do not stand inside each other.
    for(TActorIterator<ARunner> I(GetWorld());I;++I)if(*I!=R&&I->Active&&I->CrewId==R->CrewId&&!Holding){
        const FVector Off=R->GetActorLocation()-I->GetActorLocation();
        if(FMath::Abs(Off.Z)<150&&Off.Size2D()<96&&Job!=Rescue){if(Pace<=0)Roam=FMath::Min(Roam,.4f);Walk+=Off.GetSafeNormal2D()*.8;Pace=FMath::Max(Pace,.5f);}
    }
    if(R->Skid>0){R->AddMovementInput(R->SkidDir);return;}
    if(R->IsRolling()){R->AddMovementInput(R->DodgeAxis);return;}        // legs that push nowhere stop after a hand's width
    if(R->ReelTime>0)return;
    // A bolt or a jet is coming: out of the line.
    DodgeClock-=D;
    const auto* Her=Cast<AVielle>(Foe.Get());const bool Rears=Her&&Her->Act==AVielle::Shred&&Her->Clock<.34f&&FVector::Dist2D(Her->GetActorLocation(),R->GetActorLocation())<430;
    if(const auto* M=Cast<ASentry>(Foe.Get());M&&DodgeClock<=0&&(Rears||(M->Charge>0&&M->Charge<.38f&&!Her&&FVector::Dist2D(M->TargetPoint,R->GetActorLocation())<190))){
        DodgeClock=Dice.FRandRange(1.2f,2.4f);
        if(Dice.FRand()<.25f+.6f*Skill&&R->Reload<=0&&R->Heal<=0){
            FVector Aside(-(M->TargetPoint-M->GetActorLocation()).Y,(M->TargetPoint-M->GetActorLocation()).X,0);Aside=Aside.GetSafeNormal2D()*(Dice.FRand()<.5f?-1:1);
            if(!Map.Straight(Here,Here+Aside*260,34))Aside=-Aside;
            if(Map.Straight(Here,Here+Aside*260,34)){R->Dodge(Aside);return;}
        }
    }
    // Something rolls at them, or is about to strike the floor. Aside, or up.
    if(DodgeClock<=0)for(TActorIterator<ASentry> I(GetWorld());I;++I){
        FVector Aside;if(I->Grade<5||I->Hull<=0||!I->Menaces(R,Aside))continue;
        // Everybody looks once, and some of them too late.
        DodgeClock=.55f;if(Dice.FRand()>.42f+.5f*Skill)break;
        if(Aside.IsNearlyZero()){if(R->CanJump())R->Jump();break;}
        // To the side where the way is shorter, if there is room to stand; else over to the other one.
        const double Need=Aside.Size();Aside/=Need;if(!Map.Straight(Here,Here+Aside*Need,34)){Aside=-Aside;if(!Map.Straight(Here,Here+Aside*(Need+60),34))break;}
        R->Dodge(Aside);return;
    }
    Halt=FMath::Max(0.f,Halt-D);
    const bool Running=Pace>1.5f&&Halt<=0&&!R->Winded&&R->Stamina>(Fast?6:34)&&!Focus&&R->Reload<=0&&R->Heal<=0;
    if(Running!=Fast||Focus!=Sights){Fast=Running;Sights=Focus;R->MovementFlags(Fast,Sights);R->Zoom=Sights;}
    // Under fire, and free floor ahead: down, and on. It is harder to hit, and it looks like somebody who wants to live.
    if(Running&&Pain<1.6f&&R->SlideReady<=0&&R->Stamina>44&&R->GetVelocity().Size2D()>570&&Dice.FRand()<D*(.5f+1.6f*Skill)&&Map.Straight(Here,Here+R->GetVelocity().GetSafeNormal2D()*470,34))R->Act(5);
    if(Low)R->Crouch();else R->UnCrouch();
    if(Pace>0&&!Walk.IsNearlyZero())R->AddMovementInput(Walk.GetSafeNormal2D(),FMath::Min(1.f,Pace));
}
// ---------------------------------------------------------------- the hands
void ACourierMind::Aim(ARunner* R,float D){
    const auto* S=Eye(Foe.Get());const FVector Eyes=R->ViewOrigin();
    FVector Point=Watch;float Rate=3.6f;
    if(S&&S->Gone<2.5f&&Job!=Flee){
        Point=S->Clear&&Foe.IsValid()?Heart(Foe.Get()):S->At+S->Speed*FMath::Min(S->Gone,.5f);
        // A round takes its time. Whoever has learned that aims at where the other one is going to be.
        if(S->Clear)Point+=S->Speed*(FVector::Dist(Point,Eyes)/(R->Gear().Hand.Speed*100.)*FMath::Lerp(.35f,1.05f,Skill));
        Rate=React>0?2.f:FMath::Lerp(6.f,11.f,Skill);
    }else if(Curious<=0&&(Pace>0&&Job!=Leave)&&!(Job==Search&&Opening>0)){
        // On the way it looks where it is going and lets its eyes wander off to the sides.
        const FVector V=R->GetVelocity();
        if(V.Size2D()>60)Point=Eyes+FRotator(-2,V.Rotation().Yaw+float(FMath::Sin(Phase*.7)*24+FMath::Sin(Phase*1.9)*9),0).Vector()*900;
    }else if(Curious<=0&&Pace<=0&&Job!=Search&&Job!=Leave)Point=Eyes+FRotator(-1,GetControlRotation().Yaw+float(FMath::Sin(Phase*.43)*38),0).Vector()*900;
    if(Casting&&Friend.IsValid()){Point=Friend->GetActorLocation()-FVector(0,0,24);Rate=9;}
    const double L=FVector::Dist(Point,Eyes);if(L<20)return;
    FRotator Want=(Point-Eyes).Rotation();
    Settle=FMath::Max(0.f,Settle-D*FMath::Lerp(.38f,.8f,Skill)*(S&&S->Clear?1.f:-.5f));Settle=FMath::Min(Settle,1.f);
    const float Moving=float(FMath::Min(1.,R->GetVelocity().Size2D()/420.)),Theirs=S?float(FMath::Min(1.5,S->Speed.Size2D()/400.)):0;
    const float Shake=(Casting?.3f:1.f)*FMath::Lerp(4.0f,1.65f,Skill)*(1+2.f*Settle)*(OnStage?1.f:1.6f)*(Crowd?1.7f:1.f)*(1+.5f*Moving+.9f*Theirs)*(R->Aiming?.72f:1.f)*(S?1.f:.4f);
    Want.Yaw+=Shake*float(.75*FMath::Sin(Phase*2.1)+.45*FMath::Sin(Phase*5.3+1));Want.Pitch+=Shake*.6f*float(.7*FMath::Sin(Phase*1.7+2)+.5*FMath::Sin(Phase*4.6));
    // It pulls against the climb of its gun, a moment late like everybody.
    const float Knows=FMath::Lerp(.78f,.94f,Skill);Want.Pitch-=(R->Rise+R->Feel.Climb)*Knows;Want.Yaw-=(R->SidePull+R->Feel.Swerve)*Knows;
    const FRotator Now=GetControlRotation(),Turn=(Want-Now).GetNormalized();
    const float K=1.f-FMath::Exp(-Rate*D),Most=460.f*D;
    FRotator New=Now;New.Yaw+=FMath::Clamp(float(Turn.Yaw)*K,-Most,Most);New.Pitch=FMath::Clamp(FRotator::NormalizeAxis(Now.Pitch)+FMath::Clamp(float(Turn.Pitch)*K,-Most,Most),-80.,80.);New.Roll=0;New.Normalize();
    SetControlRotation(New);R->FaceRotation(New,D);
    if(Casting&&(New.Vector()|(Point-Eyes)/L)>FMath::Cos(FMath::Atan(48./L)))R->Reel(true);
}
void ACourierMind::Shoot(ARunner* R,float D){
    React=FMath::Max(0.f,React-D);Rest=FMath::Max(0.f,Rest-D);
    if(R->Magazine<LastMag)Rounds-=LastMag-R->Magazine;LastMag=R->Magazine;
    const auto* S=Eye(Foe.Get());
    const bool Free=R->Reload<=0&&R->Heal<=0&&R->Fading<=0&&!Holding&&!R->IsRolling()&&!R->Roped()&&!Casting;
    if(Free&&R->Magazine<=0){
        if(R->Reserve>0)R->Act(4);
        else if(!R->OutOfRounds())R->Act(R->Slung.Num()==2?32:R->GunId()==3?15:13);      // dry: on to the other gun, if there is anything in it
        return;
    }
    if(Free&&R->Magazine<R->MagSize()*.4f&&Quiet>1.4f&&R->Reserve>0){R->Act(4);return;}
    if(!Free||!S||!S->Clear||S->Known<1||React>0||Rest>0||(Job!=Fight&&Job!=Leave&&Job!=Cover&&Job!=Rescue)){if(R->Squeezed&&(!S||!Free))R->Press(false);return;}
    const FVector Eyes=R->ViewOrigin(),To=S->At-Eyes,Dir=GetControlRotation().Vector();const double L=FMath::Max(1.,To.Size());
    if(((To/L)|Dir)<FMath::Cos(FMath::Clamp(62./L,.02,.28)))return;
    // Not through a friend's back.
    for(TActorIterator<ARunner> I(GetWorld());I;++I)if(*I!=R&&I->Active&&I->CrewId==R->CrewId){
        const FVector Off=I->GetActorLocation()-Eyes;const double Along=Off|Dir;
        if(Along>0&&Along<L&&(Off-Dir*Along).Size()<70)return;
    }
    // The chain first, now and then, if the other one is close enough: whoever has the current in their legs does not get away.
    if((Swing-=D)<=0&&Cast<ARunner>(Foe.Get())&&L>420&&L<1700){
        Swing=Dice.FRandRange(9.f,26.f)*FMath::Lerp(1.6f,.8f,Skill);
        if(Nerve>.45f&&R->ReelCooldown<=0&&R->Stamina>=40){R->Reel(true);return;}
    }
    if(Fast||R->RunBlend>.3f){Halt=.7f;if(R->RunBlend>.3f)return;}               // the gun has to come up first, like everybody's
    if(R->Prism()){
        // Near: a word for the whole room, at once. Far: the finger stays where it is until the shutter has closed.
        if(R->WeaponReady>0)return;R->Press(true);if(R->Focus<(L<750?0.f:L<1500?.6f:1.f))return;
    }
    R->StartFire();
    if(Rounds<=0){Rounds=Burst(L);Rest=Dice.FRandRange(.35f,.95f)*FMath::Lerp(1.5f,.8f,Skill)*(OnStage?1.f:1.5f)*(R->GunId()==2?2.f:1.f);}
}
// Before the run. It comes in, takes its place beside the others, looks where they look, shifts its weight and says that it is ready.
void ACourierMind::Gather(ARunner* R,const UWalkMap& Map,float D){
    const auto* S=ARaidState::Of(this);const int32 i=R->CrewId-1;
    if(!S||!S->People.IsValidIndex(i)||!S->People[i]){R->SaidReady=true;return;}       // nobody is there to see it
    const FVector Here=Feet(R),To=Lineup::Mark(this,R->CrewId,R->LinePlace);const double Off=FVector::Dist2D(To,Here);Waited+=D;
    FVector Walk=FVector::ZeroVector;
    if(!There){
        if(Off<9||Waited>6)There=true;
        else if(Off>70)Walk=Trail.Steer(Map,Here,To,34,D);
        else Walk=(To-Here).GetSafeNormal2D()*FMath::Clamp(Off/46,.34,1.);
        if(Off>70&&Walk.IsNearlyZero())Walk=(To-Here).GetSafeNormal2D();
        // Around the others, not through them. Where it is really walking counts: behind a door the straight line to its place says nothing.
        double Much=Walk.Size2D();const FVector Ahead_=Walk.GetSafeNormal2D();FVector Back=FVector::ZeroVector;bool After=false;
        for(TActorIterator<ARunner> I(GetWorld());I;++I)if(*I!=R&&I->Active&&I->CrewId==R->CrewId){
            // Only whoever really stands between it and its place, not whoever it is going to stand beside.
            const FVector Way=Off>70?Ahead_*FMath::Min(Off,190.):(To-Here)*FVector(1,1,0),Off_=(Feet(*I)-Here)*FVector(1,1,0);const double Ahead=FMath::Clamp((Off_|Way)/FMath::Max(1.,Way.SizeSquared()),0.,1.);
            // Two want through one door: whoever stands nearer the middle later goes first, the other makes room. Without this they stand chest to chest for ever.
            const auto* Mate=Cast<ACourierMind>(I->GetController());
            if(Mate&&!Mate->There&&I->LinePlace<R->LinePlace&&Off_.Size()<165&&(Off_|Ahead_)>0){After=true;if(Off_.Size()<125)Back-=Off_.GetSafeNormal2D();continue;}
            const FVector Past=Off_-Way*Ahead;if(Ahead<=0||Off_.Size()>190||Past.Size()>82)continue;
            const FVector Along=FVector(-Way.Y,Way.X,0).GetSafeNormal();Walk+=Along*((Along|Off_)>0?-1.5:1.5);
        }
        if(After){Walk=Back.GetSafeNormal2D();Much=Map.Straight(Here,Here+Walk*70,34)?.8:0;}
        if(!There&&Much>0)R->AddMovementInput(Walk.GetSafeNormal2D(),float(.5*FMath::Min(1.,Much)));
    }else if((InLine+=D)>Wavers)R->SaidReady=true;
    // On the way it looks ahead. In the line it looks into the picture, and now and then at whoever stands beside it.
    const float Straight=Lineup::Gate(this,R->CrewId).Look,Inner=R->LinePlace==2?1.f:-1.f;
    const float Glance=FMath::SmoothStep(.55f,.9f,FMath::Sin(Phase*.9f+R->LinePlace*2.1f));
    const FVector V=R->GetVelocity();const bool Going=!There&&V.Size2D()>45&&Off>55;
    const FRotator Now=GetControlRotation();FRotator Want(Going?-3.f:-1.f,Going?float(V.Rotation().Yaw):Straight+Inner*(5+34*Glance),0);
    const FRotator Turn=(Want-Now).GetNormalized();const float K=1-FMath::Exp(-D*(Going?7.f:3.4f));
    FRotator New(FRotator::NormalizeAxis(Now.Pitch)+Turn.Pitch*K,Now.Yaw+FMath::Clamp(float(Turn.Yaw)*K,-260.f*D,260.f*D),0);New.Normalize();
    SetControlRotation(New);R->FaceRotation(New,D);
}
void ACourierMind::Tick(float D){
    Super::Tick(D);
    auto* R=Cast<ARunner>(GetPawn());auto* Mode=GetWorld()->GetAuthGameMode<ARelayMode>();const auto* Map=UWalkMap::Of(this);
    if(!R||!Mode||!R->Active||R->Rides||!Map||!Map->Ready())return;
    Phase+=D;if(R->Waits()){Gather(R,*Map,D);return;}
    Since+=D;Pain+=D;OnStage=Mode->Plans[FMath::Clamp(R->CrewId-1,0,ARaidState::Crews-1)].Stage;
    if((Next-=D)<=0){Look(R,Since);Think(R,Mode,*Map,Since);Since=0;Next=Dice.FRandRange(.11f,.17f);}
    // They need a lamp where everybody needs one. The hunters among them turn it off before they come close.
    if((LampWait-=D)<=0&&Site::Hospital){
        LampWait=Dice.FRandRange(.5f,1.1f);const auto* In=Site::RoomAt(R->GetActorLocation());const float Bold=Mode->Plans[FMath::Clamp(R->CrewId-1,0,ARaidState::Crews-1)].Temper;
        const bool Need=In&&In->Dark&&R->Fading<=0&&!(Foe.IsValid()&&Bold>.5f&&FVector::Dist(Foe->GetActorLocation(),R->GetActorLocation())<2600);
        if(Need!=R->LampOn)R->Act(6);
    }
    if(!R->Active)return;
    Move(R,Mode,*Map,D);Aim(R,D);Shoot(R,D);
}
