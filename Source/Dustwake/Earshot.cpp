#include "Earshot.h"
#include "Lifts.h"
#include "Lineup.h"
#include "Loose.h"
#include "Chain.h"
#include "Relay.h"
#include "Arsenal.h"
#include "Physic.h"
#include "Haul.h"
#include "Works.h"
#include "Palette.h"
#include "Raid.h"
#include "Walk.h"
#include "Vielle.h"
#include "Diapason.h"
#include "Kettle.h"
#include "Story.h"
#include "VielleRig.h"
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"
#include "Camera/PlayerCameraManager.h"

using namespace Foundry;
// Everything that sounds for as long as it goes on. The pilot keeps it from frame to frame.
struct FSounds
{
    uint32 Wind[2]={},Ward=0,Nave=0,Heart=0,Jar=0;float WindTo[2]={},WardTo=0,NaveTo=0,Level[5]={};
    TMap<TWeakObjectPtr<const AActor>,uint32> Burn,Lift,Glass;TMap<TWeakObjectPtr<const AActor>,FVector> Hatch;TMap<TWeakObjectPtr<const AActor>,int32> Door;TMap<TWeakObjectPtr<const AActor>,float> Since;uint32 Buzz[4]={};int32 Lamp[4]={-1,-1,-1,-1};
    struct FRope{uint32 Run=0,Volt=0,Winch=0;bool Hung=false;};TMap<TWeakObjectPtr<const ARunner>,FRope> Ropes;
    TMap<TWeakObjectPtr<const ASentry>,float> Next;TMap<TWeakObjectPtr<const ASentry>,int32> Health;
    struct FHunter{uint32 Drone=0,Hum=0,Wheel=0,Note=0,String[6]={};double Next=0,Scratch=0;int32 At=0;uint8 Act=255;};TMap<TWeakObjectPtr<const ASentry>,FHunter> Songs;
    struct FEngine{uint32 Roll=0,Rush=0,Talk=0;uint8 Act=255;};TMap<TWeakObjectPtr<const ASentry>,FEngine> Engines;
    struct FHands{const void* Box=nullptr;double Next=0;};TMap<TWeakObjectPtr<const ARunner>,FHands> Hands;
    double Now=0,Slow=0,Life=6,Fear=95,Bell=0,Loud=-99,Puff=0,Cry=0,Alarm=0,Song=0,Ouch=0;float Under=0;bool Eyed=false;
    bool Wheel=false;                                   // the hand wheel of the RIPSAW-9 still turns after a burst
    int32 Set=0,Count=-1;                               // in the line at the gate: how many mates are ready, and the last second that was counted
    struct FRun{uint32 Id=0;FVector A,B;double T=0,Span=1;} Air;
    uint32 Tape=0,Organ=0,Machine=0;double Typed=0;     // the letters: what runs while one listens, and until when the machine types
    bool Reads=false;
    bool Inside=false;
    int32 Went=0;                                       // the way out that was moving last, with oneself on it
};
namespace Ear {
UHearing* Of(const UObject* Any){
    auto* PC=Any?Cast<ARelayPilot>(UGameplayStatics::GetPlayerController(Any,0)):nullptr;
    if(!PC||!PC->Hearing||!PC->Hearing->Works()||(PC->Profile&&PC->Profile->OldSound))return nullptr;
    return PC->Hearing->Shut&&Any!=PC?nullptr:PC->Hearing.Get();
}
static UHearing* Ears(const UObject* Any){return Of(Any);}                  // for whoever has an Of of their own
static float Vary(float Much){return FMath::FRandRange(1-Much,1+Much);}
static bool Mine(const ARunner* R){return R&&R->Mine();}
// Of the listener's own crew?
static bool Kin(const UHearing* H,const ARunner* R){const auto* PC=H?Cast<APlayerController>(H->GetOwner()):nullptr;const auto* Me=PC?Cast<ARunner>(PC->GetPawn()):nullptr;return Me&&R&&Me!=R&&Me->CrewId==R->CrewId;}
static float Far(const UHearing* H,const FVector& P){return float(FVector::Dist(H->Ear(),P));}
// What others do right beside the listener stays behind what they do themselves. From ten metres on nothing is taken away.
static float Beside(const UHearing* H,const ARunner* R,float Friend,float Other){return FMath::Lerp(Kin(H,R)?Friend:Other,1.f,FMath::SmoothStep(250.f,1000.f,Far(H,R->GetActorLocation())));}
// ---------------------------------------------------------------------------------------------- the floor
EFloor Ground(const AActor* Who,const FVector& Feet){
    if(!Site::Hospital){
        if(FVector::Dist2D(DW::Exit(1),Feet)<518||FVector::Dist2D(DW::Exit(2),Feet)<518)return Grate;
        return FMath::Abs(Feet.Y)>615&&FMath::Abs(Feet.X)>1930?Sand:Stone;
    }
    for(const auto& L:Site::Litter)if(FMath::Abs(Feet.Z-L.Z)<70&&FMath::Square(Feet.X-L.X)+FMath::Square(Feet.Y-L.Y)<FMath::Square(double(L.R)))return L.Kind==1?Glass:L.Kind==2?Sand:L.Kind==3?Snow:Boards;
    const auto* Room=Site::RoomAt(Feet+FVector(0,0,60));if(!Room)return Stone;
    switch(Room->Style){
        case 5:case 6:case 7:case 22:case 21:return Tile;
        case 8:return Sand;
        case 9:return Room->Kind==1?Stone:Metal;
        case 16:case 17:return Feet.Z-Room->Z0>200?Grate:Stone;
        case 18:case 20:return Snow;
        case 19:return Feet.Z-Room->Z0>60?Grate:Stone;
        case 13:return Boards;
        default:return Stone;
    }
}
struct FFloor{FSet Set;float Loud,Pitch;};
static const FFloor& Sole(EFloor F){
    static const FFloor All[]={{StepStone,1.f,1},{StepTile,1.f,1},{StepSand,1.25f,1},{StepMetal,.86f,1},{StepGrate,.74f,1},{StepSnow,1.25f,1},{StepWater,.95f,1},{StepGlass,.92f,1},{StepStone,1.05f,.80f}};
    return All[int32(F)];
}
// ---------------------------------------------------------------------------------------------- guns
struct FReport{FSet Shot,Air,Hall,Nave,Far;float Loud,Tail;};
static const FReport& Gun(int32 Id){
    static const FReport All[]={
        {CinderShot,CinderAir,CinderHall,CinderNave,CinderFar,.80f,.74f},{VespersShot,VespersAir,VespersHall,VespersNave,VespersFar,.97f,1.f},{KnellShot,KnellAir,KnellHall,KnellNave,KnellFar,1.f,1.f},
        {TimmyShot,TimmyAir,TimmyHall,TimmyNave,TimmyFar,.76f,.66f},{WrenShot,WrenAir,WrenHall,WrenNave,WrenFar,.76f,.62f},{RushShot,RushAir,RushHall,RushNave,RushFar,.74f,.60f},{OxideShot,OxideAir,OxideHall,OxideNave,OxideFar,.96f,.95f},
        {ShrikeShot,ShrikeAir,ShrikeHall,ShrikeNave,ShrikeFar,.75f,.60f},{TocsinShot,TocsinAir,TocsinHall,TocsinNave,TocsinFar,.92f,.92f},{LitanyShot,LitanyAir,LitanyHall,LitanyNave,LitanyFar,.96f,.95f},{PrismShot,PrismAir,PrismHall,PrismNave,PrismFar,1.05f,1.1f},
        {VigilShot,VigilAir,VigilHall,VigilNave,VigilFar,.96f,1.f},{HarrowShot,HarrowAir,HarrowHall,HarrowNave,HarrowFar,.86f,.82f},{ComplineShot,ComplineAir,ComplineHall,ComplineNave,ComplineFar,.86f,.70f}};
    return All[FMath::Clamp(Id,0,Arsenal::Count-1)];
}
static const FSet& Answer(const FReport& G,const Site::FRoom* Room,bool Roof){return !Roof?G.Air:Room&&(Room->Kind==2||Room->Style==17||Room->Volume()>1.6e9)?G.Nave:G.Hall;}
static void Hit(UHearing* H,const AActor* Who,const FVector& At,const FVector& Way,int32 Surface,bool Green,float Later){
    if(!Surface)return;
    const FVector P=At-Way*14;FTone T(.80f*Vary(.08f),1050,Vary(.05f),Later);T.Who=Who;
    if(Surface==4){H->Any(HitCloth,&P,T);H->Any(HitMachine,&P,FTone(.24f,900,.9f,Later).From(Who));}
    else if(Surface==5){H->Any(HitCloth,&P,FTone(1.15f*Vary(.08f),1300,.86f*Vary(.06f),Later).From(Who));H->Any(HitSand,&P,FTone(.3f,700,.7f,Later+.02f).From(Who));}
    else if(Surface==6){H->Any(HitSheet,&P,FTone(.5f*Vary(.08f),1300,1.15f*Vary(.05f),Later).From(Who));H->Any(HitGlass,&P,FTone(.42f,1300,1.3f*Vary(.06f),Later+.006f).From(Who));}
    else if(Surface==7){H->Any(HitSheet,&P,FTone(.8f,1700,.95f,Later).From(Who));H->Any(HitCloth,&P,FTone(.8f,1300,.8f,Later).From(Who));}
    else if(Surface==3){H->Any(HitMachine,&P,T);if(FMath::FRand()<.3f)H->Any(Ricochet,&P,FTone(.4f,1300,Vary(.1f),Later+.01f).From(Who));}
    else if(Surface==2){H->Any(FMath::FRand()<.4f?HitSheet:HitMetal,&P,T);if(FMath::FRand()<.28f)H->Any(Ricochet,&P,FTone(.5f,1500,Vary(.12f),Later+.012f).From(Who));}
    else{
        const auto* Room=Site::RoomAt(P);
        H->Any(Room&&Room->Style!=17?HitBrick:HitStone,&P,T);H->Any(HitSand,&P,FTone(.34f,700,Vary(.08f),Later+.05f).From(Who));
        if(FMath::FRand()<.16f)H->Any(Ricochet,&P,FTone(.46f,1500,Vary(.12f),Later+.012f).From(Who));
    }
    if(Green)H->Any(GreenHit,&P,FTone(.95f,1500,Vary(.04f),Later).From(Who));
}
bool Shot(ARunner* Who,int32 Index,const FVector& To,int32 Surface,float Closed){
    auto* H=Of(Who);if(!H||!Who)return false;
    const int32 Id=Who->GunId();const auto& G=Gun(Id);const FSet& Report=Id==Arsenal::Lamp&&Closed>=.6f?LanceShot:G.Shot;
    const bool Own=Mine(Who),Fast=Index==3||Index==0,Again=Fast&&Who->RunIndex>0,Copper=Arsenal::Burns(Id)>0&&(Id!=Arsenal::Hammer||Who->RunIndex%3==0);
    // A felt sleeve swallows the blast and lets the works be heard.
    const float Felt=Who->Gear().Noise,Open=.34f+.66f*FMath::Clamp((Felt-.45f)/.55f,0.f,1.f);const bool Hush=Open<.9f||Id==Arsenal::Felt;
    const FVector From=Own?Who->MuzzleAt():Who->ViewOrigin()+(To-Who->ViewOrigin()).GetSafeNormal()*60;const FVector Way=(To-From).GetSafeNormal();
    const uint32 Key=(Who->GetUniqueID()<<1)|1;const float Gap=Fast?Who->FireGap():0;
    const double Fast_=Who->Gear().Hand.Speed*100.;const float Off=Far(H,From),Travel=float(FVector::Dist(From,To)/Fast_);
    if(Own){
        if(auto* PC=Cast<ARelayPilot>(Who->GetController()))PC->MixDip=.28f;          // the music steps back
        // One hard report with all of its own tail, and the place answering underneath it. A burst does not get ten halls on top of each other: every round starts the hall again.
        if(Open<.9f){H->Any(BoltBack,nullptr,FTone(.40f,900,1.12f*Vary(.03f),.012f));H->Any(BoltHome,nullptr,FTone(.38f,900,1.10f*Vary(.03f),.046f));}
        FTone T(G.Loud*Open*Vary(.03f),900,Vary(.012f)*(Id==3&&Who->RelayDrive?1.06f:1.f)*(Open<.9f?.93f:1.f),0,FTone::Guns);T.Key=Key;T.Gap=Gap;T.Wet=.1f;H->Any(Report,nullptr,T);
        FTone Tail(G.Tail*Open*Open*(Again?.40f:.58f),900,Vary(.015f),.006f,FTone::Guns);Tail.Key=Key+1;Tail.Gap=0;Tail.Wet=.1f;H->Any(Answer(G,H->Room(),H->Roofed()),nullptr,Tail);
        const FVector Feet=Who->GetActorLocation()-FVector(0,0,92),Right=Who->GetControlRotation().RotateVector(FVector::RightVector);
        const FVector Drop=Feet+Right*FMath::FRandRange(55.,95.)+Way*FMath::FRandRange(-30.,40.);
        const auto Below=Ground(Who,Feet);const bool Iron=Below==Metal||Below==Grate;
        if(Id==6){
            // The green line hangs in the air for half a second, then six copper vents open.
            const FVector Mid=From+Way*FMath::Min(900.,FVector::Dist(From,To)*.4);
            H->Any(OxideTrail,&Mid,FTone(1.15f,900,1,.03f));H->Any(OxideVent,nullptr,FTone(.72f,900,Vary(.03f),.17f));
        }else if(Id==1){
            H->Any(PumpBack,nullptr,FTone(.42f,900,Vary(.02f),Arsenal::Pump.Backed).Land());H->Any(PumpHome,nullptr,FTone(.45f,900,Vary(.02f),Arsenal::Pump.Homed).Land());H->Any(ShellStone,&Drop,FTone(.62f,500,Vary(.05f),Arsenal::Pump.Backed+.38f));
        }else if(Id==9){
            // Nothing is thrown out: the shells stay in the drum, and the drum moves on by one.
            H->Any(LitanyDrum,nullptr,FTone(.48f,900,Vary(.03f),.075f));
        }else if(Id==Arsenal::Lamp){
            // Nothing falls out of it either. The flaps open, and the glass ticks.
            H->Any(PrismVent,nullptr,FTone(.60f,900,Vary(.03f),.11f));
        }else{
            if(Id==7)if(auto* PC=Cast<ARelayPilot>(Who->GetController());PC&&PC->Sounds.IsValid())PC->Sounds->Wheel=true;
            if(Id==8)H->Any(TocsinTrain,nullptr,FTone(.55f,900,Vary(.03f),.040f).Land());
            if(Id==Arsenal::Box){
                // Lever down, lever home. Then a small bell that has said the same thing for forty years: line clear.
                constexpr auto L=Arsenal::Lever;H->Any(VigilLever,nullptr,FTone(.56f,900,Vary(.02f),L.Down-.004f));if(Who->Magazine>0)H->Any(VigilGreen,nullptr,FTone(.50f,900,Vary(.006f),L.Upped+.02f));
            }
            if(Id==2){
                constexpr auto B=Arsenal::Bolt;
                H->Any(RifleUp,nullptr,FTone(.32f,900,Vary(.02f),B.Up+.02f).Land());H->Any(RifleBack,nullptr,FTone(.40f,900,Vary(.02f),B.Backed).Land());
                H->Any(RifleHome,nullptr,FTone(.43f,900,Vary(.02f),B.Homed).Land());H->Any(RifleDown,nullptr,FTone(.32f,900,Vary(.02f),B.Downed).Land());
            }
            if(!Again||FMath::FRand()<.6f)H->Any(Iron?CaseMetal:CaseStone,&Drop,FTone(.55f*Vary(.2f),480,Id==2||Id==8||Id>=Arsenal::Box?.8f:Id==5||Id==7?1.12f:Vary(.05f),FMath::FRandRange(.36f,.55f)+(Id==2?Arsenal::Bolt.Backed-.05f:Id==Arsenal::Box?Arsenal::Lever.Downed-.06f:0.f)));
        }
        // The last few rounds sound thinner, before a look at the magazine would tell.
        if(Who->Magazine<=4&&Id!=1&&Id!=9&&Id!=Arsenal::Lamp)H->Any(Foundry::Tick,nullptr,FTone(1.5f-.2f*Who->Magazine,900,.86f+.05f*Who->Magazine,.012f));
        if(Who->Magazine<=0&&Id!=9&&Id!=Arsenal::Lamp)H->Any(BoltBack,nullptr,FTone(.7f,900,.94f,.03f));
        Hit(H,Who,To,Way,Surface,Copper,Travel);
        return true;
    }
    // Somebody else. Near: the report itself. Far: only what the walls and the air leave of it.
    const float Near=1-FMath::SmoothStep(1500.f,6200.f,Off);
    FTone T(G.Loud*Open*(.16f+.84f*Near)*Beside(H,Who,.52f,.80f),Id==Arsenal::Felt?1000.f:2500*(.5f+.5f*Open),Vary(.012f),0,FTone::Guns);T.Key=Key;T.Gap=Gap;T.Who=Who;T.Wet=.26f;H->Any(Report,&From,T);
    if(Off>1300){FTone D(1.25f*(Hush?.12f:1.f)*FMath::SmoothStep(1300.f,6200.f,Off)*(Again?.6f:1.f),11000,Vary(.02f),.004f,FTone::Guns);D.Key=Key+1;D.Who=Who;D.Wet=.5f;H->Any(G.Far,&From,D);}
    else{FTone D(G.Tail*Open*Open*(Again?.28f:.48f)*Beside(H,Who,.6f,.9f),2200,Vary(.02f),.006f,FTone::Guns);D.Key=Key+1;D.Who=Who;D.Wet=.2f;H->Any(Answer(G,Site::RoomAt(From),Site::Hospital),&From,D);}
    // It went past an ear.
    const FVector E=H->Ear();const double Along=(E-From)|Way,Long=FVector::Dist(From,To);
    if(Along>350&&Along<Long+60){const FVector Close=From+Way*FMath::Min(Along,Long);if(FVector::DistSquared(Close,E)<FMath::Square(270.)&&FVector::DistSquared(Close,E)>100)H->Any(Whizz,&Close,FTone(1.25f,420,Vary(.08f),float(Along/Fast_)));}
    Hit(H,Who,To,Way,Surface,Copper,Travel);
    return true;
}
void Lands(ARunner* Who,const FVector& At,const FVector& Way,int32 Surface){if(auto* H=Of(Who))Hit(H,Who,At,Way,Surface,Who&&(Who->GunId()==6||Who->GunId()==Arsenal::Box),0);}
bool Load(ARunner* Who,int32 Stage){
    auto* H=Of(Who);if(!H)return false;
    const bool Own=Mine(Who);const int32 Id=Who->GunId();const FVector P=Who->GetActorLocation()+FVector(0,0,34);const FVector* At=Own?nullptr:&P;
    const float Heavy=Id==Arsenal::Hammer?.80f:Id==2||Id==6||Id==8||Id==Arsenal::Box?.88f:Id==5||Id==7?1.10f:Id==1||Id==9?.92f:1.f;auto T=[&](float Gain,float Later=0){FTone N(Own?Gain:Gain*1.6f*Beside(H,Who,.5f,.9f),520,Heavy*Vary(.025f),Later);N.Who=Who;return N;};
    auto When=[&](float Phase){return FMath::Max(0.f,(Phase-Who->LoadPhase())*Who->LoadSpan());};
    switch(Stage){
        case 0:H->Any(MagTap,At,T(.55f));H->Any(Gear,At,T(.5f));H->Any(MagOut,At,T(.95f,When(Arsenal::Reload.Out)).Land());if(Id==9)H->Any(LitanyDrum,At,T(.6f,.05f));break;
        case 1:H->Any(Rattle,At,T(.35f));break;
        case 2:H->Any(Id==Arsenal::Lamp?PrismCell:MagIn,At,T(1.f,When(Arsenal::Reload.Home)).Land());break;
        case 3:H->Any(MagTap,At,T(1.f,When(Arsenal::Reload.Palm)).Land());H->Any(Gear,At,T(.6f));break;
        case 4:if(Id==Arsenal::Box){H->Any(VigilLever,At,T(.9f,When(.678f)));H->Any(VigilGreen,At,T(.6f,When(.832f)));break;}
            H->Any(BoltBack,At,T(.9f,When(Arsenal::Reload.Back)).Land());H->Any(BoltHome,At,T(1.f,When(Arsenal::Reload.Shut)).Land());if(Id==6)H->Any(OxideCharge,At,FTone(.42f,520,1.25f,.10f).From(Who));if(Id==8)H->Any(TocsinTrain,At,T(.5f,When(Arsenal::Reload.Shut)+.05f));if(Id==9)H->Any(LitanyDrum,At,T(.6f,When(Arsenal::Reload.Shut)+.03f));break;
    }
    return true;
}
bool Draw(ARunner* Who){
    auto* H=Of(Who);if(!H)return false;
    const int32 Id=Who->GunId();const float W=1.08f-.14f*(Arsenal::Get(Id).Weight-.8f)/.6f;auto T=[&](float Gain,float Pitch=1,float Later=0){return FTone(Gain,900,Pitch*W*Vary(.02f),Later);};
    H->Any(Raise,nullptr,T(.8f));H->Any(Gear,nullptr,T(.7f,1,.05f));H->Any(Rattle,nullptr,T(.4f,1,.12f));
    if(Id==2)H->Any(RifleDown,nullptr,T(.6f,1,.26f));else if(Id==1)H->Any(PumpHome,nullptr,T(.45f,1,.26f));else if(Id==6)H->Any(OxideCharge,nullptr,T(.5f,1,.18f));else if(Id==9)H->Any(LitanyDrum,nullptr,T(.55f,1,.24f));else if(Id==Arsenal::Box)H->Any(VigilGreen,nullptr,T(.55f,1,.30f));else if(Id==Arsenal::Lamp)H->Any(PrismCell,nullptr,T(.45f,1.05f,.24f));else H->Any(BoltHome,nullptr,T(.5f,1,.26f));
    if(Id==8)H->Any(TocsinTrain,nullptr,T(.45f,1,.34f));
    return true;
}
bool Dry(ARunner* Who){auto* H=Of(Who);if(!H)return false;const FVector P=Who->MuzzleAt();H->Any(DryClick,Mine(Who)?nullptr:&P,FTone(.9f,420,Vary(.03f)).From(Who));return true;}
// ---------------------------------------------------------------------------------------------- bodies
bool Step(ARunner* Who,int32 Beat,bool Quiet){
    auto* H=Of(Who);if(!H)return false;
    const FName Joint=Beat%2?FName(TEXT("foot_r")):FName(TEXT("foot_l"));
    const FVector Feet=Who->GetActorLocation()-FVector(0,0,Who->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
    FVector P=Who->GetMesh()->DoesSocketExist(Joint)?Who->GetMesh()->GetSocketLocation(Joint):Feet;P.Z=Feet.Z+4;
    const bool Own=Mine(Who);const EFloor F=Ground(Who,P);const auto& S=Sole(F);
    const float Speed=float(Who->GetVelocity().Size2D()),Pace=FMath::SmoothStep(120.f,640.f,Speed),Load=FMath::Clamp(float(Who->Cargo)/FMath::Max(Who->Capacity,1),0.f,1.f);
    const float Force=(Quiet?.26f:.58f+.62f*Pace)*(1+.14f*Load)*(Beat%2?1.f:.94f);
    // One's own boots are quieter than those of strangers, because nobody listens to them. The crew is quieter still: a boot one does not know is a warning.
    // Strangers carry far rather than loud. Two metres away they must not sound like a door.
    const float Reach=Own?430.f:Kin(H,Who)?900.f:1500.f,Gain=Own?1.35f:Kin(H,Who)?.72f:1.35f;
    FTone T(S.Loud*Force*Gain*Vary(.08f),Reach,S.Pitch*Vary(.035f)*(1-.05f*Load));T.Who=Who;T.Wet=.8f;H->Any(S.Set,&P,T);
    if(F==Glass||F==Snow||F==Sand)H->Any(StepStone,&P,FTone(.4f*Force*Gain,Reach,Vary(.04f)).From(Who));
    const FVector Chest=Feet+FVector(0,0,110);
    H->Any(Gear,&Chest,FTone((.20f+.55f*Pace+.35f*Load)*Force*Gain,Reach*.8f,Vary(.06f),.035f).From(Who));
    if(!Quiet&&(Load>.45f||Who->Kit==1||Who->Kit==2)&&Beat%2)H->Any(Rattle,&Chest,FTone((.18f+.4f*Load)*Force*Gain,Reach*.8f,Vary(.06f),.06f).From(Who));
    if(Who->Carried&&Beat%2)H->Any(HitGlass,&Chest,FTone(.05f*Gain,Reach*.6f,1.6f*Vary(.05f),.05f).From(Who));     // the jar in the pack
    return true;
}
bool Land(ARunner* Who,float Speed){
    auto* H=Of(Who);if(!H)return false;
    const FVector P=Who->GetActorLocation()-FVector(0,0,88);const bool Own=Mine(Who);const float G=FMath::Clamp(Speed/760.f,.45f,1.25f)*(Own?1.05f:Kin(H,Who)?.8f:1.5f),R=Own?600.f:1100.f;
    const auto& S=Sole(Ground(Who,P));H->Any(Foundry::Land,&P,FTone(G,R,Vary(.04f)).From(Who));H->Any(S.Set,&P,FTone(S.Loud*G,R,.94f*S.Pitch).From(Who));H->Any(S.Set,&P,FTone(S.Loud*G*.7f,R,S.Pitch,.05f).From(Who));
    H->Any(Gear,&P,FTone(G,R,.96f,.03f).From(Who));if(Who->Cargo>0)H->Any(Rattle,&P,FTone(G*.8f,R,.92f,.05f).From(Who));
    return true;
}
bool Move(ARunner* Who,EMove What,float Force){
    auto* H=Of(Who);if(!H)return false;
    const bool Own=Mine(Who);const FVector P=Who->GetActorLocation()-FVector(0,0,What==Breath||What==Lamp?-60:50);const float R=Own?520.f:900.f,G=(Own?1.f:Kin(H,Who)?.75f:1.5f)*Force;
    auto T=[&](float Gain,float Pitch=1,float Later=0){return FTone(Gain*G,R,Pitch*Vary(.04f),Later).From(Who,true);};
    switch(What){
        case Halt:H->Any(Scuff,&P,T(.55f));H->Any(Gear,&P,T(.5f));break;
        case Turn:H->Any(Scuff,&P,T(.6f));break;
        case Stoop:H->Any(Gear,&P,T(.85f));break;
        case Leap:H->Any(Foundry::Jump,&P,T(.9f));H->Any(Gear,&P,T(.7f));break;
        case RollIn:H->Any(Foundry::Roll,&P,T(1.f));H->Any(Gear,&P,T(.8f));break;
        case RollOut:H->Any(Scuff,&P,T(.9f));H->Any(Rattle,&P,T(.7f));break;
        case SlideIn:H->Any(Foundry::Slide,&P,T(1.1f));H->Any(Gear,&P,T(.8f));break;
        case SlideOut:H->Any(Scuff,&P,T(.7f));break;
        case SlideOn:H->Any(Scuff,&P,T(.8f,.80f));break;
        case Grab:
            // Up onto something: both palms on the edge, cloth, one boot against the wall, and the other stands on top when the climb is over. Across something: a hand on it and gone.
            if(Force<1){H->Any(Foundry::Mantle,&P,T(1.1f,FMath::Clamp(.67f/FMath::Max(Who->ReelSpan,.3f),.8f,1.35f)));H->Any(Gear,&P,T(.7f));H->Any(Foundry::Breath,&P,T(.45f,1.05f,.18f));break;}
            H->Any(HitCloth,&P,T(.42f,.86f));H->Any(Scuff,&P,T(.8f,.9f,.05f));H->Any(Gear,&P,T(.9f));H->Any(Foundry::Breath,&P,T(.5f,1.05f,.10f));break;
        case Breath:H->Any(Foundry::Breath,&P,T(.85f));break;
        case Lamp:H->Any(Foundry::Tick,&P,T(2.2f,1.1f));H->Any(MagTap,&P,T(.3f,1.5f));break;
        case Holster:H->Any(Lower,&P,T(.9f));H->Any(Gear,&P,T(.9f,1,.06f));H->Any(Rattle,&P,T(.5f,.92f,.16f));break;
        case Gasp:H->Any(Foundry::Breath,&P,T(1.15f,.90f));H->Any(Foundry::Breath,&P,T(.95f,.95f,.55f));break;
        case Thud:H->Any(HitCloth,&P,T(.9f,.70f));H->Any(Gear,&P,T(1.2f,.85f,.03f));H->Any(Rattle,&P,T(.9f,.85f,.06f));if(Force>.8f)H->Any(Foundry::Breath,&P,T(.8f,.88f,.18f));break;
    }
    return true;
}
bool Relay(ARunner* Who,int32 Event,const FVector& At){
    auto* H=Of(Who);if(!H)return false;
    const bool Own=Mine(Who);const FVector* P=Own?nullptr:&At;const float G=Own?.8f:1.3f;
    if(Event==0){H->Any(HitSheet,P,FTone(.75f*G,1500,.72f).From(Who));H->Any(HitGlass,P,FTone(.8f*G,1500,.8f,.02f).From(Who));H->Any(HitMachine,P,FTone(.7f*G,1500,.7f).From(Who));}
    else if(Event==1){H->Any(Hurt,P,FTone(1.1f*G,1500,.88f).From(Who));H->Any(Foundry::Land,P,FTone(1.1f*G,1200,.8f,.32f).From(Who));H->Any(Rattle,P,FTone(1.2f*G,1000,.8f,.38f).From(Who));}
    else if(Event==3){H->Any(MedPull,P,FTone(1.f*G,900).From(Who));H->Any(Foundry::Breath,P,FTone(1.f*G,900,.86f,.18f).From(Who));}
    else{
        // The spike: the blow, the heart that has to, and a breath like somebody who comes up from under water.
        if(Event==4){H->Any(SpikeHit,P,FTone(1.1f*G,1800).From(Who));H->Any(Hurt,P,FTone(.55f*G,1300,1.12f,.03f).From(Who));H->Any(Foundry::Breath,P,FTone(1.7f*G,1100,1.10f,.34f).From(Who));}
        const float Late=Event==4?.75f:0.f;H->Any(Foundry::Breath,P,FTone(1.2f*G,900,1.04f,Late).From(Who));H->Any(Gear,P,FTone(1.2f*G,900,1,Late).From(Who));H->Any(Scuff,P,FTone(1.f*G,900,1,.2f+Late).From(Who));
    }
    return true;
}
bool Tend(ARunner* Who,int32 Gesture){
    auto* H=Of(Who);if(!H)return false;
    const bool Own=Mine(Who);const FVector At=Who->GetActorLocation()+FVector(0,0,24);const FVector* P=Own?nullptr:&At;const float G=Own?.60f:Kin(H,Who)?1.1f:1.8f;
    auto T=[&](float Gain,float Pitch=1,float Later=0){return FTone(Gain*G,Own?520.f:900.f,Pitch*Vary(.04f),Later).From(Who,true);};
    switch(Gesture){
        case Physic::Open:H->Any(MedOpen,P,T(1.f));break;
        case Physic::Tear:H->Any(MedTear,P,T(1.f));break;
        case Physic::Turn:H->Any(MedWrap,P,T(1.15f));break;
        case Physic::Pull:H->Any(MedPull,P,T(1.05f));H->Any(Foundry::Breath,P,T(.45f,.94f,.12f));break;
        case Physic::Cap:H->Any(StimCap,P,T(.9f));break;
        case Physic::Jab:H->Any(StimJab,P,T(1.1f));H->Any(Foundry::Breath,P,T(1.f,1.16f,.13f));break;
        case Physic::Ball:H->Any(SprayBall,P,T(1.f));break;
        case Physic::Push:H->Any(CellIn,P,T(1.1f));break;
        default:return false;
    }
    return true;
}
void Keep(ARunner* Who,int32 What,uint32& Id,bool On,float Pitch){
    auto* H=On||Id?Of(Who):nullptr;if(!H){Id=0;return;}
    if(!On){if(Id)H->End(Id,What==1?.35f:.07f);Id=0;return;}
    const bool Own=Mine(Who);const FVector At=Who->GetActorLocation()+FVector(0,0,24);const FVector* P=Own?nullptr:&At;static constexpr float Near[]={.62f,.42f,.75f},Yours[]={1.2f,.95f,1.35f},Reach[]={980,560,1500};
    const float G=(Own?Near:Yours)[What];
    // The coil only once. If somebody lets go of it, it dies.
    if(!Id||(What!=2&&!H->Runs(Id))){FTone T(G,Reach[What],Pitch);T.Loop=What!=2;T.In=What==1?.4f:.05f;Id=H->Play((What==0?SprayRun:What==1?CellHum:SpikeWhine).First,P,T.From(Who));return;}
    if(!Own)H->Move(Id,At);
    if(What==1)H->Set(Id,G,Pitch);
}
void Shutter(ARunner* Who,uint32& Id,bool On,float How){
    auto* H=On||Id?Of(Who):nullptr;if(!H){Id=0;return;}
    if(!On){if(Id)H->End(Id,.045f);Id=0;return;}
    // Whoever hears it from round the corner knows what comes, and how soon.
    const bool Own=Mine(Who);const FVector At=Who->MuzzleAt();const float G=(Own?.62f:1.5f)*(.12f+.88f*How*How),Pitch=.52f+.48f*How+(How>=1?.012f*FMath::Sin(31*float(Who->GetWorld()->GetTimeSeconds())):0.f);
    if(!Id||!H->Runs(Id)){FTone T(G,1900,Pitch);T.Loop=true;T.In=.03f;Id=H->Play(PrismHum.First,Own?nullptr:&At,T.From(Who));return;}
    if(!Own)H->Move(Id,At);H->Set(Id,G,Pitch);
}
void Steam(ARunner* Who){
    auto* H=Of(Who);if(!H)return;
    const bool Own=Mine(Who);const FVector At=Who->MuzzleAt();FTone T(Own?.80f:1.5f,3600,Vary(.02f),.004f);T.Who=Who;H->Any(HarrowVent,Own?nullptr:&At,T);
}
void Runs(ARunner* Who,uint32& Id,bool On,float Fast,bool Heavy){
    auto* H=On||Id?Of(Who):nullptr;if(!H){Id=0;return;}
    if(!On){if(Id)H->End(Id,.06f);Id=0;return;}
    const bool Own=Mine(Who);const FVector At=Who->MuzzleAt();const float G=(Own?Heavy?.42f:.34f:1.1f)*(.25f+.75f*Fast)*Who->Gear().Noise,Pitch=Heavy?.62f+.52f*Fast:.78f+.60f*Fast;
    if(!Id||!H->Runs(Id)){FTone T(G,1500,Pitch);T.Loop=true;T.In=.02f;Id=H->Play((Heavy?HarrowRun:RushWhine).First,Own?nullptr:&At,T.From(Who));return;}
    if(!Own)H->Move(Id,At);H->Set(Id,G,Pitch);
}
void Hiss(AActor* Who,const FVector& At,uint32& Id,bool On){
    auto* H=On||Id?Of(Who):nullptr;if(!H){Id=0;return;}
    if(!On){if(Id)H->End(Id,.5f);Id=0;return;}
    if(H->Runs(Id)){H->Move(Id,At);return;}
    if(!Id)H->Any(FlareStrike,&At,FTone(1.1f,3200).From(Who));
    FTone T(1.f,2400);T.Loop=true;T.In=.5f;Id=H->Play(FlareBurn.First,&At,T.From(Who));
}
bool Unfold(const UObject* Any,float Gain){auto* H=Of(Any);if(!H)return false;H->Any(Sheet,nullptr,FTone(.75f*Gain,900,Vary(.04f),0,FTone::Own));return true;}
void Types(const UObject* Any,const FString& Text,int32 Was,int32 Now,float Gain){
    const int32 All=Text.Len();if(Now<=Was||Was>=All||Now<=0)return;
    auto* H=Of(Any);auto* PC=H?Cast<ARelayPilot>(UGameplayStatics::GetPlayerController(Any,0)):nullptr;if(!PC)return;
    if(!PC->Sounds.IsValid())PC->Sounds=MakeShared<FSounds>();auto& S=*PC->Sounds;const double Time=Any->GetWorld()->GetRealTimeSeconds();
    // One run of the machine after the other. With the last letter the hand stops, the bell rings, and the carriage goes home.
    if(Now>=All){if(S.Machine)H->End(S.Machine,.03f);S.Machine=0;S.Typed=0;H->Any(TypeBell,nullptr,FTone(.5f*Gain,900,1,.06f,FTone::Own));return;}
    if(Time<S.Typed&&Time>S.Typed-2)return;
    const int32 Take=TypeRun.First+FMath::RandRange(0,TypeRun.Count-1);const float Pitch=Vary(.02f);S.Machine=H->Play(Take,nullptr,FTone(.62f*Gain,900,Pitch,0,FTone::Own));S.Typed=Time+H->Seconds(Take)/Pitch*.94;
}
bool Rings(ARunner* Who,const FVector& At){
    UHearing* H=Of(Who);if(!H)return false;
    // One hears one's own at the wrist, all others from where they stand, through doors and round corners like everything else.
    const FVector P=At+FVector(0,0,52);
    if(Who->Mine())H->Any(BikeBell,nullptr,FTone(.50f));else H->Any(BikeBell,&P,FTone(1.35f,2600));
    return true;
}
bool Sings(ARunner* Who,bool On,const FVector& At){
    auto* H=Of(Who);if(!H)return false;
    auto* PC=Cast<ARelayPilot>(UGameplayStatics::GetPlayerController(Who,0));if(!PC||!PC->Sounds.IsValid())return false;auto& Id=PC->Sounds->Organ;
    if(Id)H->End(Id,On?.2f:1.4f);Id=0;if(On){FTone T(1.5f,9000);T.Wet=1;Id=H->Play(OrganPlay.First,&At,T);}
    return true;
}
bool Chain(ARunner* Who,EChain What,const FVector& At){
    auto* H=Of(Who);if(!H)return false;
    const bool Own=Mine(Who);const FVector* P=Own?nullptr:&At;const float Whose=Own?1.f:.58f;auto T=[&](float Gain,float Reach,float Pitch=1,float Later=0){return FTone(Gain*Whose,Reach,Pitch*Vary(.02f),Later).From(Who);};
    switch(What){
        case Throw:H->Any(ChainFire,P,T(Own?.85f:1.1f,2400));H->Any(ChainVolt,P,[&]{auto S=T(.5f,1500);S.Loop=true;S.Long=.16f;return S;}());break;
        case Bite:H->Any(ChainBite,&At,T(1.5f,2600));H->Any(HitMetal,&At,T(.8f,1800,.8f,.01f));break;
        // It goes into somebody. The snap comes first, then the current that will not let go.
        case Shock:H->Any(ChainBite,&At,T(1.9f,3000,.94f));H->Any(HitMachine,&At,T(1.1f,2000,.86f,.012f));H->Any(FluoroPop,&At,T(1.7f,1600,.62f,.05f));H->Any(ChainBite,&At,T(.7f,1800,1.4f,.13f));break;
        case Clang:H->Any(HitMetal,&At,T(1.4f,2400,.66f));H->Any(ChainBite,&At,T(.7f,2000,1.3f));H->Any(ChainDrop,&At,T(.8f,1400,.9f,.05f));break;
        case Loose:H->Any(ChainSlack,&At,T(1.1f,1800,1.1f));H->Any(ChainBite,&At,T(.35f,1400,1.6f));break;      // the end of its length, in the empty air
        case Slack:H->Any(ChainSlack,P,T(Own?.7f:1.f,1400));break;
        case Home:H->Any(ChainDrop,P,T(Own?.75f:1.f,1100));H->Any(BoltHome,P,T(Own?.5f:.8f,900,.9f,.02f));break;
        case Charged:H->Any(ChainReady,P,T(.6f,700));break;
        case Skip:H->Any(ChainDrop,&At,T(.42f,1200,1.38f));H->Any(HitMetal,&At,T(.22f,1000,1.5f,.006f));break;    // the claw hops over the floor on its way home
    }
    return true;
}
// Heavy things are low, light ones high, and the harder the blow the brighter.
bool Crash(AActor* Who,int32 Of,const FVector& At,float Hard,float Kilos){
    auto* H=Ears(Who);if(!H)return false;
    const float Force=FMath::Clamp((Hard-90)/1500,.04f,1.f),Size=FMath::Clamp(FMath::Pow(Kilos/18.f,-.13f),.80f,1.42f),Pitch=Size*(.93f+.12f*Force)*Vary(.05f),Loud=FMath::Pow(Force,.62f)*FMath::Clamp(.55f+.13f*FMath::Sqrt(Kilos),.6f,1.5f);
    static const FSet* const Sets[]={&CrashWood,&CrashSteel,&CrashDrum,&CrashSoft,&CrashFrail,&CrashDrum};const bool Drum=Of==Loose::Drum||Of==Loose::Gas;
    FTone T(1.9f*Loud,900+3300*FMath::Sqrt(Force),Pitch*(Of==Loose::Gas?1.45f:1.f));T.Wet=1.2f;H->Any(*Sets[FMath::Clamp(Of,0,5)],&At,T.From(Who));
    if(Hard>620&&!Drum)H->Any(HitStone,&At,FTone(.55f*Force,1500,.62f*Vary(.05f),.004f).From(Who));
    return true;
}
bool Breaks(AActor* Who,int32 Of,const FVector& At){
    auto* H=Ears(Who);if(!H)return false;
    H->Any(Of==Loose::Frail?CrashFrail:Splinter,&At,FTone(2.f,3200,Vary(.05f)).From(Who));if(Of!=Loose::Frail)H->Any(CrashWood,&At,FTone(1.2f,2400,.9f*Vary(.05f)).From(Who));
    return true;
}
bool Blast(AActor* Who,const FVector& At,bool Big){
    auto* H=Ears(Who);if(!H)return false;
    const float Away=Far(H,At),Close=1-FMath::SmoothStep(1500.f,5200.f,Away);FTone T(Big?3.f:1.7f,7800,(Big?1.f:1.28f)*Vary(.03f));T.Wet=1.25f;
    if(Close>.02f){T.Gain*=Close;H->Any(Foundry::Blast,&At,T.From(Who));}
    if(Close<.98f)H->Any(BlastFar,&At,FTone((Big?2.6f:1.4f)*(1-.6f*Close),15000,Vary(.03f)).From(Who));
    return true;
}
bool Torn(AActor* Who,const FVector& At,float Kilos){
    auto* H=Ears(Who);if(!H)return false;
    H->Any(Tear,&At,FTone(1.1f+.018f*Kilos,2200,FMath::Clamp(1.22f-.0085f*Kilos,.84f,1.25f)*Vary(.04f)).From(Who));return true;
}
bool Heaves(ARunner* Who,float Kilos){
    auto* H=Of(Who);if(!H)return false;
    const bool Own=Mine(Who);const FVector P=Who->GetActorLocation()+FVector(0,0,40);H->Any(Heave,Own?nullptr:&P,FTone((Own?.75f:1.1f)*FMath::Clamp(.6f+.016f*Kilos,.6f,1.2f),1700,FMath::Clamp(1.32f-.0105f*Kilos,.82f,1.32f)*Vary(.04f)).From(Who));
    H->Any(ChainSlack,Own?nullptr:&P,FTone(Own?.5f:.7f,1400,1.1f,.03f).From(Who));return true;
}
void Moves(AActor* Who,int32 Of,const FVector& At,uint32& Id,float Fast,bool Gas){
    const bool On=Gas||(Of==Loose::Drum&&Fast>70);auto* H=On||Id?Ears(Who):nullptr;if(!H){Id=0;return;}
    if(!On){if(Id)H->End(Id,.12f);Id=0;return;}
    const float G=Gas?1.7f:1.5f*FMath::Clamp((Fast-60)/420,.05f,1.f),Pitch=Gas?1.f:FMath::Clamp(.72f+Fast*.0009f,.72f,1.5f);
    if(!Id||!H->Runs(Id)){FTone T(G,Gas?2600:2200,Pitch);T.Loop=true;T.In=.03f;Id=H->Play((Gas?GasHiss:RollDrum).First,&At,T.From(Who));return;}
    H->Move(Id,At);H->Set(Id,G,Pitch);
}
bool Flare(AActor* Who,const FVector& At,bool Sky,bool Distress,bool Boss){
    auto* H=Of(Who);if(!H)return false;
    if(!Sky&&Distress)H->Any(Whizz,&At,FTone(2.f,2600,.55f,.05f).From(Who));         // the star brings its own hiss, Ember.h
    else if(!Sky){H->Any(TorchStart,&At,FTone(1.1f,2600,1.5f).From(Who));H->Any(Whizz,&At,FTone(2.f,2600,.55f,.05f).From(Who));}
    else{H->Any(Distress?FarShot:GreenHit,&At,FTone(Distress?1.4f:.6f,7000,Boss?.7f:.86f));H->Any(HitGlass,&At,FTone(.5f,5000,.7f,.04f));}
    return true;
}
bool Note(ARunner* Who,int32 Cue,float Later){
    auto* H=Of(Who);if(!H)return false;
    auto Say=[&](const FSet& Set,FTone T){T.Delay+=Later;H->Any(Set,nullptr,T);};
    switch(Cue){
        case 0:Say(Coin,FTone(.7f));break;
        case 1:Say(FluoroPop,FTone(.42f,900,.8f));break;
        case 2:Say(Foundry::Lower,FTone(1.f,900,.8f));break;
        case 3:Say(UiPick,FTone(.8f,900,1.3f,0,FTone::Own));break;
        case 4:{                                             // a blow is felt every time, but nobody cries out twice in a second
            auto* PC=Cast<ARelayPilot>(Who->GetController());auto* S=PC?PC->Sounds.Get():nullptr;Say(HitCloth,FTone(.7f*Vary(.12f),900,.9f*Vary(.06f)));
            if(!S||S->Now>S->Ouch){Say(Hurt,FTone(.55f,900,Vary(.05f)));if(S)S->Ouch=S->Now+FMath::FRandRange(.9f,1.7f);}
            break;
        }
        case 5:Say(LiftHorn,FTone(.5f));break;
        case 6:Say(HitTick,FTone(.95f,900,Vary(.03f),.01f,FTone::Own));break;
        case 7:break;                                       // the hands make the sound of a reload, stage by stage
        case 8:Say(Gear,FTone(1.1f));Say(Loot,FTone(.9f));break;
        case 10:Say(WeakBell,FTone(.42f,900,1,.01f,FTone::Own));break;
        case 11:Say(KillKnock,FTone(.75f,900,1,.02f,FTone::Own));break;
        // A person: the plate holds (a tick and a splinter of glass), the plate is gone (glass, sheet and a blow in the bass), it went into the body. 17 on top: the head.
        case 12:Say(HitGlass,FTone(.62f,900,.96f,.01f,FTone::Own));Say(HitSheet,FTone(.45f,900,1.1f,.014f,FTone::Own));Say(BellStep,FTone(.72f,900,.80f,.01f,FTone::Own));break;
        case 13:Say(HitTick,FTone(.72f,900,1.24f*Vary(.03f),.01f,FTone::Own));Say(HitGlass,FTone(.20f,900,1.5f*Vary(.07f),.012f,FTone::Own));break;
        case 14:Say(HitTick,FTone(.95f,900,.94f*Vary(.03f),.01f,FTone::Own));Say(HitCloth,FTone(.45f,900,.80f*Vary(.05f),.012f,FTone::Own));break;
        case 18:Say(FluoroPop,FTone(.34f,900,.62f));Say(HitGlass,FTone(.16f,900,.7f,.02f));break;       // the cell in my plate goes out
        case 17:Say(WeakBell,FTone(.34f,900,1.22f,.016f,FTone::Own));break;
        // And on my own chest: the plate takes it, the plate goes.
        case 15:Say(HitSheet,FTone(.42f*Vary(.12f),900,.88f*Vary(.06f)));Say(HitGlass,FTone(.22f,900,.78f*Vary(.05f),.008f));break;
        case 16:Say(HitGlass,FTone(.80f,900,.78f));Say(BellStep,FTone(.85f,900,.76f));Say(FluoroPop,FTone(.35f,900,.7f,.03f));break;
        default:return false;
    }
    return true;
}
bool Found(const UObject* Any,int32 Rank,int32 How){
    auto* H=Of(Any);if(!H)return false;
    if(Rank<0){H->Any(How==1?Loot:ShellIn,nullptr,FTone(1.1f,900,How==1?1.1f:.9f));return true;}
    if(How==1){H->Any(Loot,nullptr,FTone(1.2f,900,Vary(.05f)));H->Any(Gear,nullptr,FTone(.6f,900,1,.06f));}
    else if(How==3)H->Any(Loot,nullptr,FTone(.9f,900,.82f));
    else if(How==2)H->Any(UiDeny,nullptr,FTone(.5f,900,1,0,FTone::Own));
    // The better the thing, the more it rings when the hand touches it. A relic is heard before it is read.
    else{
        H->Any(Loot,nullptr,FTone(.9f,900,Vary(.06f)));
        if(Rank==1)H->Any(Coin,nullptr,FTone(.5f,900,.9f));
        if(Rank==2)H->Any(Coin,nullptr,FTone(.8f,900,1.08f));
        if(Rank==3){H->Any(Coin,nullptr,FTone(.8f,900,1.2f));H->Any(PianoNote,nullptr,FTone(.20f,900,1.5f,.04f));}
        if(Rank>=4){H->Any(WeakBell,nullptr,FTone(.24f,900,.75f,.02f));H->Any(PianoNote,nullptr,FTone(.32f,900,.75f,.05f));H->Any(PianoNote,nullptr,FTone(.24f,900,1.5f,.30f));}
    }
    return true;
}
// ---------------------------------------------------------------------------------------------- what walks in there
static float Voice(const ASentry* S){return .90f+.045f*float(S->GetUniqueID()%5);}       // everyone keeps their own voice
bool Spark(ASentry* Who,int32 Type,const FVector& From,const FVector& To){
    auto* H=Of(Who);if(!H)return false;
    const bool Big=Who->Grade>=2;const float V=Voice(Who);auto T=[&](float Gain,float Reach,float Pitch=1,float Later=0,FTone::EBus Bus=FTone::World){return FTone(Gain,Reach,Pitch,Later,Bus).From(Who);};
    if(Who->Grade==5){                                       // it says what it thinks with two fingers on its own hide. The roll that warns is in Tick
        if(Type==3)for(int32 k=0;k<3;k++)H->Any(KettleTap,&From,T(1.1f+.22f*k,2500,1.14f+.05f*k,.115f*k));else if(Type==6)H->Any(KettleTap,&From,T(.9f,1700,1.08f));
        return true;
    }
    if(Who->Grade==6){                                       // the iris shuts and the pipe tries its voice
        if(Type==3)H->Any(PipeFind,&From,T(1.f,4300));else if(Type==6)H->Any(PipeStep,&From,T(.8f,1300,1.6f));
        return true;
    }
    if(Type==5){H->Any(BellToll,&From,T(Who->Grade==3?.66f:.52f,4200,Who->Grade==3?.80f:.96f));H->Any(BellStep,&From,T(1.f,3000,.8f));return true;}
    if(Type==2){                                             // it is going to shoot. The bolt goes home, then the fire catches: half a second to get out of the way
        if(Big)H->Any(BellServo,&From,T(1.15f,2600,.8f));else H->Any(BoltHome,&From,T(1.05f,1700,.66f));
        H->Any(TorchStart,&From,T(Big?.72f:.42f,1700,Big?1.05f:1.7f,.05f));return true;
    }
    if(Type==3){                                             // it has seen somebody
        // One scream freezes the blood. Six at once are a playground.
        auto* PC=Cast<ARelayPilot>(UGameplayStatics::GetPlayerController(Who,0));auto* S=PC?PC->Sounds.Get():nullptr;const bool First=!S||S->Now>S->Alarm;
        if(Big)H->Any(BellToll,&From,T(.52f,3000,Who->Grade==3?.86f:1.12f));
        else{
            // At full voice only for whoever it looks at. When it has found somebody else, that is news from the next room and not a shock.
            const FVector Off=H->Ear()-From;const float For=(Off.GetSafeNormal2D()|Who->GetActorForwardVector())>.7&&Off.SizeSquared()<FMath::Square(3800.)?1.f:.42f;
            H->Any(HostTurn,&From,T((First?1.7f:1.f)*For,1700,V));if(First){H->Any(HostCall,&From,T(.72f*For,2400,V,.55f));if(S){S->Alarm=S->Now+3.2;S->Cry=S->Now+4.5;}}}
        return true;
    }
    if(Type==4){H->Any(TorchStart,&From,T(1.02f,2300,Who->Grade==3?.76f:.95f));return true;}
    if(Type==6){                                             // it has heard or seen something and stops: cloth, metal, a breath through the mask
        if(Big)H->Any(BellServo,&From,T(.5f,1900,1.15f));else{H->Any(Rattle,&From,T(1.3f,1100,.72f*V));H->Any(HostTurn,&From,T(.42f,1500,V*.86f,.12f));}
        return true;
    }
    H->Any(ReedShot,&From,T(Big?.9f:.72f,2300,Big?.62f:.80f,0,FTone::Guns));H->Any(ReedHall,&From,T(.5f,2200,.8f,.005f,FTone::Guns));
    if(Far(H,From)>2200)H->Any(ReedFar,&From,T(1.15f,10000,.8f,0,FTone::Guns));
    const FVector Way=(To-From).GetSafeNormal(),E=H->Ear();const double Along=(E-From)|Way,Long=FVector::Dist(From,To);
    if(Along>300&&Along<Long+50){const FVector Close=From+Way*FMath::Min(Along,Long);if(FVector::Dist(Close,E)<240&&FVector::Dist(Close,E)>12)H->Any(Whizz,&Close,FTone(1.3f,420,.85f,float(Along/40000)));}
    Hit(H,Who,To,Way,1,false,float(Long/40000));
    return true;
}
bool Tread(ASentry* Who,const FVector& At,int32 Beat,float Size){
    auto* H=Of(Who);if(!H)return false;
    if(Who->Grade>=2){
        H->Any(BellStep,&At,FTone(.62f+.2f*Size,1300+700*Size,(Size>1?.84f:1.f)*Vary(.04f)).From(Who));if(Beat%2)H->Any(BellServo,&At,FTone(.42f,1100,(Size>1?.8f:1.f)*Vary(.06f),.18f).From(Who));return true;
    }
    const auto& S=Sole(Ground(Who,At));const bool Fast=Who->Pace>229;
    // Heavier than a person, and one foot drags a little. After a while people know that it is not one of them.
    H->Any(S.Set,&At,FTone(S.Loud*(Fast?1.7f:1.25f)*(Who->Grade?1.15f:1.f),820,S.Pitch*(Who->Grade?.74f:.82f)*Vary(.04f)).From(Who));
    if(Beat%2)H->Any(Scuff,&At,FTone(Fast?1.1f:1.f,700,.8f*Vary(.05f),.09f).From(Who));
    const FVector Hip=At+FVector(0,0,95);H->Any(Rattle,&Hip,FTone(Fast?1.2f:.8f,640,.8f*Vary(.05f),.03f).From(Who));
    return true;
}
bool Clank(ASentry* Who,const FVector& At,float Force,bool Down){
    auto* H=Of(Who);if(!H)return false;
    if(Down){H->Any(BellFall,&At,FTone(.86f,3800,Who&&Who->Grade==3?.82f:1.f).From(Who));H->Any(BellStep,&At,FTone(1.2f,2800,.7f).From(Who));}
    else H->Any(BellToll,&At,FTone(FMath::Min(.42f,.085f*Force),1300+420*Force,Who&&Who->Grade==3?.86f:1.14f).From(Who));
    return true;
}
bool Struck(ASentry* Who,bool Dead){
    auto* H=Of(Who);if(!H)return false;
    const FVector P=Who->GetActorLocation()+FVector(0,0,50);const float V=Voice(Who);
    if(Who->Grade<2)H->Any(Dead?HostFall:HostHurt,&P,FTone(Dead?1.1f:.92f,1500,V*Vary(.04f),Dead?.02f:.05f).From(Who,true));
    return true;
}
// ---------------------------------------------------------------------------------------------- the menu
bool Ui(const UObject* Any,EUi What){
    auto* H=Of(Any);if(!H)return false;
    auto T=[](float Gain,float Pitch=1,float Later=0){return FTone(Gain,900,Pitch,Later,FTone::Own);};
    switch(What){
        case Over:H->Any(UiMove,nullptr,T(.55f));break;
        case Press:H->Any(UiPick,nullptr,T(.9f));break;
        case Back:H->Any(UiBack,nullptr,T(.9f));break;
        case Deny:H->Any(UiDeny,nullptr,T(.8f));break;
        case Money:H->Any(UiMoney,nullptr,T(.9f));break;
        case Stamp:H->Any(BadgeStamp,nullptr,T(.55f));break;
        case Good:{
            // The last thing one hears of the building is the way one took: a hoist that bumps into its stop, the car on its rope, a wooden cabin, or a hatch that falls shut.
            auto* PC=Cast<ARelayPilot>(UGameplayStatics::GetPlayerController(Any,0));int32 Way=0;if(PC&&PC->Sounds.IsValid()){Way=PC->Sounds->Went;PC->Sounds->Went=0;}
            H->Any(Way==2?RopeStop:Way==3?PaterStop:Way>4?HatchShut:LiftStop,nullptr,T(Way>4?.75f:.55f));H->Any(FarBell,nullptr,T(1.2f,1,.6f));break;}
        case Bad:H->Any(BellToll,nullptr,T(.42f,.6f));H->Any(Wheelchair,nullptr,T(.5f,.7f,1.2f));break;
    }
    return true;
}
// ---------------------------------------------------------------------------------------------- the building, and everything that sounds for as long as it goes on
// Somebody goes through a piece of furniture. That is heard two rooms away, by friends and by everybody else.
static void Rummage(UHearing* H,const ARunner* Who,const ABoxCache* Box,bool Opening){
    const bool Own=Mine(Who);const FVector P=Box->GetActorLocation();const float G=Own?.75f:1.5f,R=Own?500.f:760.f;const int32 K=Box->Kind;
    auto T=[&](float Gain,float Pitch=1,float Later=0){return FTone(Gain*G,R,Pitch*Vary(.05f),Later).From(Who);};
    if(Opening&&!Box->Touched)switch(K){
        case Haul::Case:H->Any(BoltBack,&P,T(.8f,.86f));H->Any(DoorSwing,&P,T(.7f,1.35f,.12f));return;
        case Haul::Files:case Haul::Desk:H->Any(DoorSwing,&P,T(.9f,1.5f));H->Any(HitSheet,&P,T(.10f,.8f,.30f));return;
        case Haul::Medicine:H->Any(DoorSwing,&P,T(.8f,1.15f));H->Any(HitGlass,&P,T(.08f,1.5f,.24f));return;
        case Haul::Wardrobe:H->Any(DoorSwing,&P,T(1.f,.9f));H->Any(Creak,&P,T(.35f,1.5f,.1f));return;
        case Haul::Crate:H->Any(HitWood,&P,T(.35f,.8f));H->Any(Creak,&P,T(.5f,1.7f,.05f));return;
        case Haul::Tote:case Haul::Trolley:H->Any(HitSheet,&P,T(.16f,.9f));H->Any(Rattle,&P,T(.9f,.9f,.06f));return;
        case Haul::Post:H->Any(TubeArrive,&P,T(.9f,1.f));return;
        case Haul::Morgue:H->Any(DoorSwing,&P,T(1.1f,.62f));H->Any(HitSheet,&P,T(.32f,.62f,.55f));return;
        default:H->Any(Gear,&P,T(1.2f,.85f));H->Any(Loot,&P,T(.8f,.8f,.1f));return;
    }
    if(!Who->DigAct){H->Any(K==Haul::Crate||K==Haul::Hoard?HitWood:K==Haul::Carton||K==Haul::Bag?Gear:Rattle,&P,T(K==Haul::Crate||K==Haul::Hoard?.2f:.7f,.95f));return;}
    H->Any(Loot,&P,T(.8f));if(FMath::FRand()<.35f)H->Any(K==Haul::Files||K==Haul::Desk?Scuff:Rattle,&P,T(.5f,1.15f,.12f));
}
// A place somewhere around that has the same air as here: things that creak and whisper do it where one could walk to.
static bool Around(ARelayPilot* Me,double Least,double Most,FVector& Out){
    const auto* Map=UWalkMap::Of(Me);const FVector Eye=Me->PlayerCameraManager->GetCameraLocation();
    for(int i=0;i<10;i++){
        const double A=FMath::FRandRange(0.f,2*PI),R=FMath::FRandRange(float(Least),float(Most));const FVector P=Eye+FVector(FMath::Cos(A)*R,FMath::Sin(A)*R,-60);
        if(!Map||!Map->Ready()){Out=P;return true;}
        const int32 n=Map->At(P,30);if(n>=0&&FMath::Abs(Map->Spot(n).Z-Eye.Z+160)<140){Out=Map->Spot(n);return true;}
    }
    return false;
}
// ---------------------------------------------------------------------------------------------- the hunter
TArrayView<const FNote> Tune(){
    static const FNote Air[]={{0,1},{5,1},{2,1},{3,2},{1,1},{2,1},{3,1},{1,1},{0,3},{0,1},{5,1},{2,1},{6,2},{3,1},{5,1},{6,1},{4,1},{5,3},
        {9,1},{9,1},{7,1},{8,2},{5,1},{7,1},{7,1},{6,1},{5,3},{0,1},{5,1},{2,1},{3,2},{1,1},{4,2},{1,1},{0,3}};
    return TArrayView<const FNote>(Air,UE_ARRAY_COUNT(Air));
}
// The roller. What sounds for as long as it rolls, warns and comes is in Tick. Here is what happens once.
bool Kettle(ASentry* Who,uint8 What,const FVector& At,float Force){
    auto* H=Of(Who);if(!H)return false;if(Far(H,At)>9000)return true;
    auto Out=[&](const FSet& Set,float Gain,float Reach,float Pitch=1,float Wait=0){H->Any(Set,&At,FTone(Gain,Reach,Pitch*Vary(.025f),Wait).From(Who));};
    switch(What){
        case 64:Out(KettleTap,.52f+.012f*Force,1650);break;
        case AKettle::Blow:Out(KettleBlow,1.1f,5600);Out(KettleTip,.62f,1800,1,.52f);break;
        case AKettle::Clonk:Out(KettleClonk,1.2f,2100);Out(KettleTip,.5f,1500,1.06f,.34f);break;
        case AKettle::Ripped:Out(KettleRip,1.05f,2800);break;
        case AKettle::Rammed:Out(KettleRam,1.15f,2600);break;
        case AKettle::Crashed:Out(KettleCrash,.55f+.55f*Force,4200);Out(KettleTip,.6f,1800,.94f,.46f);break;
        case AKettle::Cold:Out(KettleCold,1,3200);break;
        default:break;
    }
    return true;
}
// The pipe with the lamp. One note in the room, one in the house, one at the other end of it, and for whoever stands beside the line the air that goes past.
bool Diapason(ASentry* Who,uint8 What,const FVector& From,const FVector& To){
    auto* H=Of(Who);if(!H)return false;const double Off=Far(H,From);if(Off>14000)return true;
    auto Out=[&](const FSet& Set,const FVector& At,float Gain,float Reach,float Pitch=1,float Wait=0,FTone::EBus Bus=FTone::World){H->Any(Set,&At,FTone(Gain,Reach,Pitch,Wait,Bus).From(Who));};
    switch(What){
        case ADiapason::Note:{
            Out(PipeNote,From,1.1f,3000,Vary(.012f),0,FTone::Guns);Out(PipeNoteHall,From,.85f,8000,1,.006f,FTone::Guns);if(Off>2200)Out(PipeNoteFar,From,1.3f,14000,1,.02f,FTone::Guns);
            const FVector Way=(To-From).GetSafeNormal(),E=H->Ear();const double Along=(E-From)|Way,Long=FVector::Dist(From,To);
            if(Along>300&&Along<Long+80){const FVector Close=From+Way*FMath::Min(Along,Long);const double Gap=FVector::Dist(Close,E);if(Gap<480&&Gap>12)H->Any(Whizz,&Close,FTone(2.4f,900,.40f,float(Along/40000)).From(Who));}
            if(Long<ADiapason::Far-10){Hit(H,Who,To,Way,1,false,float(Long/40000));Out(HitWood,To,.62f,2000,.55f,float(Long/40000));}
            break;}
        case ADiapason::Ripped:Out(PipeTorn,From,1,2800);break;
        case ADiapason::Blinded:Out(PipeBlind,From,1.05f,3200);break;
        case ADiapason::Cold:Out(PipeFall,From,1,3400);break;
        case ADiapason::Planted:Out(PipeStep,From,Who->Drift.Size2D()>60?1.05f:.7f,1500,Vary(.05f));break;
        default:break;
    }
    return true;
}
bool Hunter(AVielle* Who,EHunter What,const FVector& At,float Force){
    auto* H=Of(Who);if(!H)return false;
    const float Off=Far(H,At);if(Off>9000)return true;
    auto Out=[&](const FSet& Set,float Gain,float Reach,float Pitch=1,float Wait=0){H->Any(Set,&At,FTone(Gain,Reach,Pitch*Vary(.03f),Wait).From(Who));};
    switch(What){
        case HStep:Out(VielleStep,.5f+.45f*Force,1300,1.f);break;
        case HGallop:Out(VielleGallop,.8f+.3f*Force,2400);break;
        case HCreak:Out(VielleCreak,.9f*Force,1700);break;
        case HSnap:Out(VielleSnap,.86f,2600);Out(VielleSnap,.6f,2600,.88f,.03f);break;
        case HJam:Out(VielleJam,.72f,2600);Out(HitMetal,.9f,2200,.7f);break;
        case HSpit:Out(VielleSpit,.9f,2600);break;
        case HBite:Out(HitCloth,1.1f,1500,.9f);Out(HitMetal,.4f,1400,1.4f);break;
        case HScrape:Out(HitMachine,.8f,2200,1.2f);break;
        case HDeath:Out(VielleDeath,1.f,4200);Out(VielleStop,.7f,3000,.8f);break;
    }
    return true;
}
void Tick(ARelayPilot* Me,float D){
    auto* H=Of(Me);if(!Me||!Me->Hearing||!Me->Hearing->Works())return;
    if(!Me->Sounds.IsValid())Me->Sounds=MakeShared<FSounds>();
    auto& S=*Me->Sounds;S.Now+=D;Me->Hearing->Listen(Me,D);
    auto* R=Cast<ARunner>(Me->GetPawn());const bool In=H&&R&&R->Active&&(Me->Screen==0||Me->Screen==5||Me->Screen==10);
    Me->Hearing->Shut=!In;
    if(In!=S.Inside){S.Inside=In;S.Life=S.Now+5;S.Fear=S.Now+45;S.Bell=S.Now+30;if(!In){Me->Hearing->Clear(.7f);const double Now=S.Now;const int32 Went=S.Went;S=FSounds();S.Now=Now;S.Went=Went;Me->Hearing->Dull=0;return;}}
    if(!In)return;
    S.Went=Site::Hospital&&R->Lift>0?R->LiftHere():0;
    const FVector Eye=H->Ear(),Feet=R->GetActorLocation();const auto* Room=H->Room();const bool Roof=H->Roofed();
    const auto* World=Me->GetWorld();const auto* Clock=ARaidState::Of(World);
    // ---- the air of the place, four tones that slide into each other
    const bool Great=Room&&(Room->Kind==2||Room->Style==17);
    S.WindTo[0]=!Roof?.62f:Great?.16f:Room&&Room->Style==4?.13f:.07f;S.WindTo[1]=!Roof?.34f:Room&&Room->Kind==4?.11f:.03f;
    S.WardTo=!Roof?.05f:Great?.18f:Site::Hospital?.42f:.15f;S.NaveTo=Great?.52f:Room&&Room->Style==8?.38f:Roof&&!Site::Hospital?.36f:.0f;
    auto Drift=[&](int32 i,uint32& Id,const FSet& Set,int32 n,float To){
        float& L=S.Level[i];L=FMath::FInterpTo(L,To,D,.9f);
        if(!Id&&L>.01f){FTone T(L,900,1,0,FTone::Air);T.Loop=true;T.In=1.5f;T.Wet=0;Id=H->Play(Set.First+n,nullptr,T);}
        else if(Id&&int(S.Now*10)!=int((S.Now-D)*10))H->Set(Id,FMath::Max(.0001f,L),1);
    };
    Drift(0,S.Wind[0],Wind,0,S.WindTo[0]);Drift(1,S.Wind[1],Wind,1,S.WindTo[1]);Drift(2,S.Ward,WardTone,0,S.WardTo);Drift(3,S.Nave,NaveTone,0,S.NaveTo);
    // ---- one's own body
    const float Life=float(R->Hp)/FMath::Max(1,R->Maximum),Weak=R->Fading>0?1.f:FMath::Clamp((.38f-Life)/.33f,0.f,1.f);
    S.Under=FMath::Max(0.f,S.Under-D*.45f);if(R->DamageGlow>.36f)S.Under=FMath::Max(S.Under,.16f);if(R->Feel.Quake>.9f)S.Under=FMath::Max(S.Under,.5f);
    Me->Hearing->Dull=FMath::Clamp((R->Fading>0?.72f:Weak*.34f)+S.Under,0.f,.85f);
    if(Weak>.02f&&!S.Heart){FTone T(.0001f,900,1,0,FTone::Own);T.Loop=true;S.Heart=H->Play(Heart.First,nullptr,T);}
    if(S.Heart){H->Set(S.Heart,FMath::Max(.0001f,Weak*.9f),.92f+.30f*Weak);if(Weak<=.02f){H->End(S.Heart,1.2f);S.Heart=0;}}
    if(R->Carried&&!S.Jar){FTone T(.34f,260);T.Loop=true;T.In=.8f;T.Wet=.2f;S.Jar=H->Play(JarHum.First,nullptr,T);}
    if(!R->Carried&&S.Jar){H->End(S.Jar,.4f);S.Jar=0;}
    // What one does with a letter's place: paper, a switch, a tape that runs for as long as one listens.
    if((R->Reading>0)!=S.Reads){
        S.Reads=R->Reading>0;const int32 Where=Tale::Is(R->ContractId)?int32(Tale::Of(R->ContractId).At):-1;FVector At=Feet;R->TaleSpot(At);
        if(S.Reads){
            if(Where==Tale::Tape){S.Tape=H->Play(TapePlay.First,&At,FTone(1.5f,700));}
            else if(Where==Tale::Projector){H->Any(Loot,nullptr,FTone(.9f,900,.8f));H->Any(CaseMetal,nullptr,FTone(.5f,900,.7f,.9f));H->Any(Loot,nullptr,FTone(.8f,900,.9f,1.9f));}
            else if(Where==Tale::Plates){H->Any(HitTick,nullptr,FTone(.3f,900,.8f));H->Any(FluoroPop,&At,FTone(.6f,500,1.2f,.25f));}
            else if(Where!=Tale::Organ)H->Any(Sheet,nullptr,FTone(.8f,900,Vary(.04f)));
        }else if(S.Tape){H->End(S.Tape,R->Learned?.5f:.12f);S.Tape=0;}
    }
    // In the line at the gate a radio clicks for every mate who is ready, and the last three seconds are counted.
    if(const float Left=Lineup::Left(R);Left>0){
        int32 Set=0;for(TActorIterator<ARunner> I(World);I;++I)Set+=*I!=R&&I->Active&&I->CrewId==R->CrewId&&I->SaidReady;
        if(Set>S.Set)H->Any(RadioOpen,nullptr,FTone(.30f,900,Vary(.06f),0,FTone::Own));
        const int32 Count=FMath::CeilToInt32(Left);if(Count!=S.Count&&Count<=3)H->Any(UiMove,nullptr,FTone(.8f,900,1,0,FTone::Own));
        S.Set=Set;S.Count=Count;
    }else if(S.Count>0){S.Count=-1;S.Set=0;H->Any(RadioClose,nullptr,FTone(.34f,900,1,0,FTone::Own));}
    // The gun comes up to the eye and goes down again: straps and sleeves.
    if(R->Aiming!=S.Eyed){S.Eyed=R->Aiming;H->Any(S.Eyed?Raise:Lower,nullptr,FTone(S.Eyed?.55f:.42f,900,Vary(.04f)));}
    if(S.Wheel&&(!R->Works||R->GunId()!=7))S.Wheel=false;
    if(S.Wheel&&R->Works->Since>FMath::Max(.11f,R->FireGap()*1.6f)){S.Wheel=false;H->Any(ShrikeRun,nullptr,FTone(.55f*FMath::Clamp(R->Works->SpinRate/900.f,.25f,1.f),900,Vary(.03f)));}
    // The shoulder lamp loses its current when a machine of the Choir is near. That is heard, too.
    if(R->LampOn&&R->Dread>.45f&&S.Now>S.Puff){H->Any(FluoroPop,nullptr,FTone(.16f+.2f*R->Dread,900,1.5f*Vary(.12f)));S.Puff=S.Now+FMath::FRandRange(.5f,2.4f)*(1.4f-R->Dread);}
    // ---- the chains that are out: links that scream out of the winch, the current on them, and the winch that takes it all back
    for(TActorIterator<ARunner> I(World);I;++I){
        const auto* C=I->Chain.Get();const bool Out=C&&I->Active&&C->Act!=FChainRig::Rest;if(!Out&&!S.Ropes.Contains(*I))continue;
        auto& Rope=S.Ropes.FindOrAdd(*I);const bool Own=I->Mine();
        auto Hold=[&](uint32& Id,const FSet& Set,bool On,const FVector& At,float Gain,float Reach,float Pitch,float Fade){
            if(On&&!H->Runs(Id)){FTone T(FMath::Max(.0001f,Gain),Reach,Pitch);T.Loop=true;T.In=.012f;Id=H->Play(Set.First,&At,T.From(*I));}
            else if(On){H->Move(Id,At);H->Set(Id,FMath::Max(.0001f,Gain),Pitch);}
            else if(Id){H->End(Id,Fade);Id=0;}
        };
        const FVector Nose=Out?C->Mouth:Feet,Mid=Out?FMath::Lerp(C->Mouth,C->Tip,FMath::Clamp(C->Age*5.,.15,.7)):Feet;
        Hold(Rope.Run,ChainRun,Out&&(C->Act==FChainRig::Fly||C->Act==FChainRig::Back),Nose,(Own?.66f:.52f)*(C&&C->Act==FChainRig::Back?.72f:1.f),1800,C&&C->Act==FChainRig::Back?.86f+C->Age*.5f:1.06f,.05f);
        Hold(Rope.Volt,ChainVolt,Out&&C->Live>.03f,Own?Mid:Out?C->Tip:Feet,(Own?.62f:.6f)*(C?C->Live:0),1500,1+(C?.08f*(C->Live-1):0),.09f);
        // The ratchet climbs while it has something to pull.
        const bool Pulls=Out&&C->Act==FChainRig::Grip&&(I->ReelTime>0||C->Kind==Claw::Friend||(C->Kind==Claw::Machine&&C->Age<.45f)||(I->Carries()&&I->Carries()->State==ALoose::Pulled));
        Hold(Rope.Winch,ChainWinch,Pulls,Nose,Own?.76f:.6f,1700,.92f+(C?.55f*FMath::Min(1.f,C->Age/1.1f):0),.06f);
        if(Out&&I->CableOut&&I->ReelTime>0)Rope.Hung=true;
        else if(Rope.Hung){Rope.Hung=false;const FVector P=I->GetActorLocation()-FVector(0,0,80);H->Any(ChainLand,Own?nullptr:&P,FTone(Own?.8f:1.1f,1500,Vary(.02f)).From(*I));}
        if(!Out)S.Ropes.Remove(*I);
    }
    // ---- the hunter. As long as she plays she is only looking. When the music stops she has heard something.
    for(TActorIterator<AVielle> I(World);I;++I){
        AVielle* V=*I;auto& Q=S.Songs.FindOrAdd(V);const bool Lives=V->Hull>0&&V->Body;
        const FVector At=V->Body?V->Body->Chest():V->GetActorLocation(),Face=V->Body?V->Body->Eyes():At;
        const uint8 Act=Lives?V->Act:uint8(AVielle::Broken);
        auto Hold=[&](uint32& Id,int32 Take,bool On,const FVector& P,float Gain,float Reach,float Pitch,float Swell,float Fade){
            if(On&&!H->Runs(Id)){FTone T(FMath::Max(.0001f,Gain),Reach,Pitch);T.Loop=true;T.In=Swell;Id=H->Play(Take,&P,T.From(V));}
            else if(On){H->Move(Id,P);H->Set(Id,FMath::Max(.0001f,Gain),Pitch);}
            else if(Id){H->End(Id,Fade);Id=0;}
        };
        if(Q.Act!=Act){
            if(Q.Act==AVielle::Prowl){                                       // in the middle of a bar
                if(Q.Drone){H->End(Q.Drone,.035f);Q.Drone=0;}if(Q.Note){H->End(Q.Note,.03f);Q.Note=0;}
                H->Any(VielleStop,&At,FTone(.66f,2600).From(V));Q.Scratch=S.Now+1.7;
            }
            if(Act==AVielle::Prowl){Q.Next=S.Now+1.1;Q.At=0;}
            if(Act==AVielle::Wind)H->Any(VielleRise,&At,FTone(.84f,3200,1-.03f*V->Torn_()).From(V,true));
            Q.Act=Act;
        }
        const bool Plays=Act==AVielle::Prowl&&V->Jam<=0;
        Hold(Q.Drone,VielleDrone.First,Plays,At,.8f,2600,1-.012f*V->Torn_(),.8f,.05f);
        if(Q.Note&&H->Runs(Q.Note))H->Move(Q.Note,At);
        if(Plays&&S.Now>=Q.Next){
            const auto Air=Tune();const FNote& N=Air[Q.At%Air.Num()];
            // A string that is gone leaves a hole in the tune, and the bare key is heard falling into it.
            const bool There=V->Holding>>(N.Key%6)&1;
            if(There)Q.Note=H->Play(VielleNote.First+N.Key%VielleNote.Count,&At,FTone(.58f,2600,1-.012f*V->Torn_()).From(V));
            else H->Any(VielleCreak,&At,FTone(.34f,1300,1.5f*Vary(.05f)).From(V));
            Q.Next=FMath::Max(Q.Next,S.Now-.2)+N.Beats*.40;Q.At++;
            if(Q.At%Air.Num()==0)Q.Next+=1.2;
        }
        // She holds her breath and hums on one tone. Then wood creaks, much closer than before.
        const bool Hush=Act==AVielle::Listening||Act==AVielle::Creep;
        Hold(Q.Hum,VielleHum.First,Hush&&S.Now>Q.Scratch,Face,Act==AVielle::Creep?.26f:.42f,1500,Act==AVielle::Creep?.94f:1.f,1.4f,.12f);
        const bool Fast=Act==AVielle::Hunt||Act==AVielle::Shred||Act==AVielle::Spit;
        for(int32 k=0;k<6;k++)Hold(Q.String[k],VielleString.First+k,Fast&&V->Holding>>k&1,At,.33f,3200,(Act==AVielle::Shred?2.18f:2.02f)*(1+.006f*(k-2.5f)),.05f,.09f);
        Hold(Q.Wheel,VielleShred.First,Act==AVielle::Shred,V->Body?V->Body->Teeth():At,.92f,2600,1,.05f,.16f);
    }
    for(auto It=S.Songs.CreateIterator();It;++It)if(!It.Key().IsValid()){auto& Q=It.Value();for(uint32 Id:{Q.Drone,Q.Hum,Q.Wheel,Q.Note,Q.String[0],Q.String[1],Q.String[2],Q.String[3],Q.String[4],Q.String[5]})if(Id)H->End(Id,.2f);It.RemoveCurrent();}
    // ---- the drum on wheels, and the pipe with the lamp
    for(TActorIterator<ASentry> I(World);I;++I){
        ASentry* M=*I;if(M->Grade<5)continue;auto& Q=S.Engines.FindOrAdd(M);
        auto Hold=[&](uint32& Id,int32 Take,bool On,const FVector& P,float Gain,float Reach,float Pitch,float Swell,float Fade){
            if(On&&!H->Runs(Id)){FTone T(FMath::Max(.0001f,Gain),Reach,Pitch);T.Loop=true;T.In=Swell;Id=H->Play(Take,&P,T.From(M));}
            else if(On){H->Move(Id,P);H->Set(Id,FMath::Max(.0001f,Gain),Pitch);}
            else if(Id){H->End(Id,Fade);Id=0;}
        };
        if(auto* K=Cast<AKettle>(M);K&&K->Body){
            const bool Lives=K->Hull>0;const uint8 Act=Lives?K->Act:uint8(AKettle::Swung);const FVector At=K->GetActorLocation();const float Fast=float(FMath::Abs(K->Body->Speed));
            if(Q.Act!=Act){
                if(Q.Talk&&Act!=AKettle::Comes){H->End(Q.Talk,.06f);Q.Talk=0;}
                if(Act==AKettle::Warns){if(K->Torn)H->Any(KettleClonk,&At,FTone(1.f,2400,1.25f).From(K));else Q.Talk=H->Any(KettleWind,&At,FTone(1.05f,4600).From(K));}
                if(Act==AKettle::Rights)H->Any(KettleTip,&At,FTone(.5f,1700,1.12f).From(K));
                Q.Act=Act;
            }
            if(Q.Talk&&H->Runs(Q.Talk))H->Move(Q.Talk,At);
            Hold(Q.Roll,KettleRoll.First,Lives&&Fast>14,At,.30f+.75f*FMath::Min(1.f,Fast/420),Fast>300?3400:1900,FMath::Clamp(FMath::Pow(FMath::Max(Fast,1.f)/128,.42f),.55f,2.1f),.12f,.16f);
            Hold(Q.Rush,KettleRush.First,Act==AKettle::Comes&&!K->Torn,At,1,4600,1,.02f,.06f);
        }else if(auto* N=Cast<ADiapason>(M);N&&N->Body){
            const bool Lives=N->Hull>0;const uint8 Act=Lives?N->Act:uint8(9);const FVector Bag=N->Body->Bellows(),Lens=N->Body->Eye();
            if(Q.Act!=Act){
                if(Q.Talk&&Act!=ADiapason::Holds){H->End(Q.Talk,.05f);Q.Talk=0;}
                if(Act==ADiapason::Draws)Q.Talk=H->Any(PipeBreath,&Bag,FTone(1.05f,4200,N->Torn?.62f:1.f).From(N));
                if(Act==ADiapason::Spent)H->Any(PipeSag,&Bag,FTone(.9f,1800,N->Torn?.8f:1.f,.12f).From(N));
                Q.Act=Act;
            }
            if(Q.Talk&&H->Runs(Q.Talk))H->Move(Q.Talk,Bag);
            const bool Tight=Act==ADiapason::Draws||Act==ADiapason::Holds;
            Hold(Q.Roll,PipeHum.First,Lives&&N->Jam<=0,Lens,Tight?1.35f:.85f,Tight?2300:1350,N->Dark?.82f:Act==ADiapason::Holds?1.16f:1.f,.5f,.2f);
        }
    }
    for(auto It=S.Engines.CreateIterator();It;++It)if(!It.Key().IsValid()){auto& Q=It.Value();for(uint32 Id:{Q.Roll,Q.Rush,Q.Talk})if(Id)H->End(Id,.2f);It.RemoveCurrent();}
    if(S.Now<S.Slow)return;
    S.Slow=S.Now+.1;
    // ---- the machines: a song when nobody is about, breath and fire, a cry when they are hit
    for(TActorIterator<ASentry> I(World);I;++I){
        ASentry* M=*I;if(M->Grade>3)continue;const double L=FVector::Dist(M->GetActorLocation(),Eye);
        int32& Was=S.Health.FindOrAdd(M,int32(M->Hull));if(M->Hull<Was&&L<6000){const float Rest=S.Next.FindRef(M);if(M->Hull<=0)Struck(M,true);else if(float(S.Now)>Rest-2.2f){Struck(M,false);S.Next.FindOrAdd(M)=float(S.Now)+3.f;}}Was=int32(M->Hull);
        const bool Flame=M->Plume>0&&!M->Jam&&M->Hull>0&&L<7000;uint32& Fire=S.Burn.FindOrAdd(M);
        if(Flame&&!H->Runs(Fire)){const FVector P=M->GetActorLocation()+FVector(0,0,40);FTone T(.74f,2200,M->Grade==3?.8f:1.f);T.Loop=true;T.In=.12f;Fire=H->Play(TorchRun.First,&P,T.From(M,true));}
        else if(!Flame&&Fire){H->End(Fire,.28f);Fire=0;}
        if(M->Hull<=0||L>4200)continue;
        float& When=S.Next.FindOrAdd(M,float(S.Now)+FMath::FRandRange(1.f,9.f));
        if(float(S.Now)<When)continue;
        const FVector Mouth=M->GetActorLocation()+FVector(0,0,62);const float V=Voice(M);
        if(M->Jam>0){When=float(S.Now)+2;continue;}
        if(M->Grade>=2){H->Any(BellServo,&Mouth,FTone(.5f,1300,M->Grade==3?.8f:1.f).From(M,true));When=float(S.Now)+FMath::FRandRange(3.f,7.f);continue;}
        if(M->Chasing){if(S.Now<S.Cry){When=float(S.Cry)+FMath::FRandRange(0.f,1.5f);continue;}S.Cry=S.Now+FMath::FRandRange(3.2f,6.5f);H->Any(HostCall,&Mouth,FTone(.70f,2100,V*Vary(.03f)).From(M,true));When=float(S.Now)+FMath::FRandRange(8.f,16.f);}
        else if(M->Grade==1){H->Any(BellowsIn,&Mouth,FTone(1.15f,900,.9f).From(M,true));H->Any(BellowsOut,&Mouth,FTone(.9f,1000,.9f,1.25f).From(M,true));When=float(S.Now)+FMath::FRandRange(2.9f,3.6f);}
        // It hums to itself. Whoever hears two of them humming the same thing should turn round.
        else{if(S.Now<S.Song){When=float(S.Song)+FMath::FRandRange(.5f,4.f);continue;}S.Song=S.Now+2.4;H->Any(HostSing,&Mouth,FTone(.66f,1050,V).From(M,true));When=float(S.Now)+FMath::FRandRange(7.f,19.f);}
    }
    for(auto It=S.Next.CreateIterator();It;++It)if(!It.Key().IsValid())It.RemoveCurrent();
    for(auto It=S.Health.CreateIterator();It;++It)if(!It.Key().IsValid())It.RemoveCurrent();
    // ---- the lift that is on its way, hands in a drawer, and the jars somebody could free
    for(TActorIterator<ARunner> I(World);I;++I){
        const auto* Box=I->Digging.Get();auto& Hand=S.Hands.FindOrAdd(*I);
        if(!Box||!I->Active)Hand.Box=nullptr;
        else if(FVector::DistSquared(I->GetActorLocation(),Eye)<FMath::Square(3200.)){
            if(Hand.Box!=Box){Hand.Box=Box;Hand.Next=S.Now+.2;Rummage(H,*I,Box,true);}
            else if(S.Now>Hand.Next){Hand.Next=S.Now+(I->DigAct?FMath::FRandRange(.36f,.68f):FMath::FRandRange(.5f,.9f));Rummage(H,*I,Box,false);}
        }
        uint32& Run=S.Lift.FindOrAdd(*I);int32& Door=S.Door.FindOrAdd(*I);const int32 N=I->Active&&(I->Lift>0||I->Rides)?I->LiftHere():0;
        if(DW::Hatch(N)){
            // The hatch: one key, two turns, one hinge. Whoever stands in the next room hears nothing.
            const FVector P=DW::Exit(N)+FVector(0,0,20);bool Turned=false;for(const auto& K:S.Hatch)Turned|=K.Value.Equals(P,1);
            if(!Turned&&I->Lift>3&&!I->Rides){Run=H->Any(HatchOpen,&P,FTone(.62f,1100));S.Hatch.Add(*I,P);}
        }
        else if(const FVector* Shut=S.Hatch.Find(*I)){
            const FVector P=*Shut;S.Hatch.Remove(*I);
            if(I->Active)H->End(Run,.12f);else H->Any(HatchShut,&P,FTone(I->Mine()?.7f:.95f,1900));
            Run=0;
        }
        else if(N&&!H->Runs(Run)){
            // Each of the four has a voice of its own, so that whoever hears it knows which way out is moving.
            Door=Site::Hospital?N:1;const FVector P=DW::Exit(N)+FVector(0,0,260);FTone T(.85f,2400);T.Loop=true;T.In=Door==2||Door==3?1.8f:.9f;
            Run=H->Play((Door==2?RopeRun:Door==3?PaterRun:LiftRun).First,&P,T);H->Any(Door==2?RopeCall:Door==3?PaterCall:LiftHorn,&P,FTone(Door==2||Door==3?.66f:.52f,5200));
        }
        else if(!N&&Run){
            const FVector P=I->Mine()||!Site::Hospital?Feet:DW::Exit(Door)+FVector(0,0,120);H->End(Run,.35f);
            H->Any(Door==2?RopeStop:Door==3?PaterStop:LiftStop,&P,FTone(I->Mine()?.8f:Site::Hospital?.6f:.0f,2600));Run=0;
        }
        float& Told=S.Since.FindOrAdd(*I);const float Since=N?I->Rides?10+I->RideAge:10-I->Lift:0;
        if(Site::Hospital&&N&&!DW::Hatch(N)&&H->Runs(Run)){
            // The cage and the car of the ropeway have landed: the brake bites, and the engine only hums until they are all in.
            const FVector P=DW::Exit(N)+FVector(0,0,200);if(N<3&&Told<Ferry::Lands&&Since>=Ferry::Lands){H->Any(N==2?RopeStop:LiftStop,&P,FTone(.6f,2600));H->Set(Run,.36f,1);}
            if(Told<10.9f&&Since>=10.9f)H->Set(Run,.85f,N==4?1.06f:1);
        }
        Told=Since;
    }
    for(TActorIterator<ABoxCache> I(World);I;++I){
        const bool Mind=I->Tier>=6&&I->Tier<=14&&!I->Bare&&FVector::DistSquared(I->GetActorLocation(),Eye)<FMath::Square(900.);uint32& Hum=S.Glass.FindOrAdd(*I);
        if(Mind&&!H->Runs(Hum)){const FVector P=I->GetActorLocation()+FVector(0,0,20);FTone T(1.5f,230);T.Loop=true;T.In=.6f;Hum=H->Play(JarHum.First,&P,T.From(*I));}
        else if(!Mind&&Hum){H->End(Hum,.5f);Hum=0;}
    }
    // ---- the four nearest lamps that are about to die
    if(Site::Hospital){
        int32 Best[4]={-1,-1,-1,-1};double Off[4]={1e18,1e18,1e18,1e18};
        for(int32 k=0;k<int32(UE_ARRAY_COUNT(Site::Hums));k++)if(Site::Hums[k].Kind==0){double L=FVector::DistSquared(Site::Hums[k].At(),Eye);int32 n=k;if(L>FMath::Square(1500.))continue;for(int j=0;j<4;j++)if(L<Off[j]){Swap(L,Off[j]);Swap(n,Best[j]);}}
        for(int j=0;j<4;j++){
            bool Kept=false;for(int32 b:Best)Kept|=b>=0&&b==S.Lamp[j];
            if(!Kept&&S.Buzz[j]){H->End(S.Buzz[j],.4f);S.Buzz[j]=0;S.Lamp[j]=-1;}
        }
        for(int32 b:Best)if(b>=0){
            bool Have=false;for(int j=0;j<4;j++)Have|=S.Lamp[j]==b;if(Have)continue;
            for(int j=0;j<4;j++)if(S.Lamp[j]<0){const FVector P=Site::Hums[b].At();FTone T(1.7f,280,1+.02f*(b%5));T.Loop=true;T.In=.5f;S.Buzz[j]=H->Play(Fluoro.First,&P,T);S.Lamp[j]=b;break;}
        }
        for(int j=0;j<4;j++)if(S.Lamp[j]>=0&&FMath::FRand()<.016f){const FVector P=Site::Hums[S.Lamp[j]].At();H->Any(FluoroPop,&P,FTone(.6f,420,Vary(.08f)));}
    }
    // ---- a carrier shoots through the tubes under the ceiling, past whoever stands there
    if(S.Air.Id){S.Air.T+=.1;if(S.Air.T<S.Air.Span)H->Move(S.Air.Id,FMath::Lerp(S.Air.A,S.Air.B,S.Air.T/S.Air.Span));else{H->Any(TubeArrive,&S.Air.B,FTone(.5f,900));S.Air.Id=0;}}
    // ---- the building by itself: seldom, and never louder than a step. A bang without a cause is not dread, it is a fault
    if(R->RecentShot>0||Me->Intensity>10)S.Loud=S.Now;
    const bool Calm=S.Now-S.Loud>9&&!R->Fading;
    if(S.Now>S.Life&&Calm){
        S.Life=S.Now+FMath::FRandRange(9.f,26.f);FVector P;const float Lot=FMath::FRand();const int32 Style=Room?Room->Style:-1;
        const bool Wet=Style==5||Style==6||Style==7||Style==8||Style==11;
        if(!Roof){if(Lot<.55f&&Around(Me,1800,3600,P)){P.Z+=900;H->Any(Crow,&P,FTone(.55f,2600,Vary(.05f)));}else if(Around(Me,900,2200,P)){P.Z+=300;H->Any(Creak,&P,FTone(.30f,1500,Vary(.12f)));}}
        else if(Wet&&Lot<.62f){if(Around(Me,250,1100,P)){H->Any(Drip,&P,FTone(1.f,560,Vary(.08f)));if(Lot<.3f)H->Any(Drip,&P,FTone(.8f,560,Vary(.08f),FMath::FRandRange(.7f,1.6f)));}}
        else if(Room&&Room->Kind==4&&Site::Hospital&&Lot<.30f&&!S.Air.Id){
            const bool Along=Room->X1-Room->X0>Room->Y1-Room->Y0;const double Z=Room->Z1-45,Way=FMath::FRand()<.5f?-1:1;
            const FVector Mid=Along?FVector(Eye.X,(Room->Y0+Room->Y1)/2,Z):FVector((Room->X0+Room->X1)/2,Eye.Y,Z),Dir=Along?FVector(Way,0,0):FVector(0,Way,0);
            S.Air.A=Mid-Dir*1700;S.Air.B=Mid+Dir*1700;S.Air.T=0;S.Air.Span=2.3;FTone T(.8f,620,Vary(.04f));S.Air.Id=H->Any(TubePass,&S.Air.A,T);
        }else if(Lot<.93f){if(Around(Me,700,2400,P)){P.Z+=FMath::FRandRange(20.f,330.f);H->Any(Creak,&P,FTone(.40f,1150,Vary(.14f)));}}
        else if(Around(Me,900,2600,P))H->Any(HitWood,&P,FTone(.24f,1100,.7f*Vary(.1f)));
    }
    // ---- and now and then something that has no business being there
    if(S.Now>S.Fear&&Calm){
        FVector P;const bool Black=Room&&Room->Dark;S.Fear=S.Now+FMath::FRandRange(38.f,105.f)*(Black?.55f:1.f);
        const float Lot=FMath::FRand();
        if(Black&&Lot<.6f){                                 // close behind the ear
            const FVector Back=Me->PlayerCameraManager->GetCameraRotation().RotateVector(FVector(-120,FMath::FRand()<.5f?-90:90,-8));P=Eye+Back;H->Any(Whisper,&P,FTone(.8f,190,Vary(.06f)));
        }else if(Site::Hospital){
            int32 Kind=Lot<.45f?5:Lot<.75f?2:3;double Near=1e18;for(const auto& Q:Site::Hums)if(Q.Kind==Kind){const double L=FVector::DistSquared(Q.At(),Eye);if(L>FMath::Square(500.)&&L<Near){Near=L;P=Q.At();}}
            if(Near<FMath::Square(4200.)){
                if(Kind==5)H->Any(Wheelchair,&P,FTone(.8f,950,Vary(.04f)));
                else if(Kind==2){H->Any(PianoNote,&P,FTone(.75f,1700,.75f));H->Any(PianoNote,&P,FTone(.6f,1700,.75f,FMath::FRandRange(1.4f,2.6f)));}
                else H->Any(Whisper,&P,FTone(.9f,520,.9f));
            }else if(Around(Me,800,1800,P))H->Any(Whisper,&P,FTone(.9f,520,Vary(.06f)));
        }
    }
    // ---- the bells: far away and seldom at first, over the whole building once the second lift is awake
    if(S.Now>S.Bell){
        const bool Toll=Clock&&Clock->Tolling();S.Bell=S.Now+(Toll?FMath::FRandRange(4.4f,4.9f):FMath::FRandRange(80.f,170.f));
        const FVector Tower=Site::Hospital?FVector(-4200,4900,2100):FVector(0,16000,3000);
        if(Toll)H->Any(BellToll,&Tower,FTone(.42f,9000,.72f));else if(Calm||!Roof)H->Any(FarBell,&Tower,FTone(.8f,14000));
    }
}
}
