#include "Palette.h"
#include "Press.h"
#include "Front.h"
#include "Raid.h"
#include "Vielle.h"
#include "Haul.h"
#include "Story.h"
#include "Mind.h"
#include "Lineup.h"
#include "Strain.h"
#include "Earshot.h"
#include "Walk.h"
#include "Airwave.h"
#include "Loose.h"
#include "Chain.h"
#include "Reclaim.h"
#include "Lifts.h"
#include "Parley.h"
#include "Badge.h"
#include "Physic.h"
#include "Engine/Canvas.h"
#include "GameFramework/PlayerState.h"
#include "CollisionQueryParams.h"
#include "Engine/Font.h"
#include "Camera/PlayerCameraManager.h"
// What a courier sees while in there. The building is the picture, so this stays thin: signs at the edges, one line under the crosshair,
// and everything that has nothing to say goes away. Amber is friendly, verdigris is health and copper, red is danger, bone is everything else.
using namespace Press;
// What the screen remembers from one picture to the next.
struct FFieldFace
{
    double Last=-1;
    TWeakObjectPtr<ARunner> Who;
    float Since=-1;                                         // how long this courier had been in there at the last picture. Goes back = a new raid
    float Job=14,Life=1,Gun=5,Tools=6,Hints=50,Dug=99,Place=9,Stay=0,Banner=99,Full=0,Claws=0,Over=0;
    uint8 Prey=0;
    float Loud=0,SoleAge=0;uint8 Sole=0;
    float Sheet=99,Shy=0,Word=0,Hush=12;int32 Says=-1;bool Knew=false;      // the paper one has just read, and what C. says about a room
    float Wheel=0,Beat=0,Pulse=1;
    struct FMate{TWeakObjectPtr<ARunner> Who;FString Name;Badge::FLook Look;bool Pinned=false,Down=false,Gone=false,Home=false;};TArray<FMate> Mates;     // the crew as it was, so that nobody simply vanishes from the list
    int32 JobWas=-1,Tool=-1,Patches=-1,Stage=-1,Awake=0;
    bool Met=false;
    const Site::FRoom* Room=nullptr;const Site::FRoom* Next=nullptr;
    FString Head,Line;
};
namespace {
FLinearColor Tone(int32 Hex,float Alpha=1){return DW::C(uint32(Hex),FMath::Clamp(Alpha,0.f,1.f));}
FString Clock(float Seconds){const int32 T=FMath::Max(0,FMath::CeilToInt32(Seconds));return FString::Printf(TEXT("%d:%02d"),T/60,T%60);}
// What is painted over each way out, what one does there, and what happens then. In the order of DW::Exit.
struct FWayOut{const TCHAR *Name,*Call,*Runs;};
const FWayOut& Out(int32 i){
    static const FWayOut House[]={{TEXT("COAL HOIST"),TEXT("CALL THE HOIST"),TEXT("THE HOIST IS COMING UP")},{TEXT("ROPEWAY"),TEXT("CALL THE CAR"),TEXT("THE CAR IS COMING DOWN")},{TEXT("PATERNOSTER"),TEXT("START THE CHAIN"),TEXT("THE CABINS ARE TURNING")},
        {TEXT("GOODS LIFT"),TEXT("START THE ENGINE"),TEXT("THE ENGINE IS WARMING UP")},{TEXT("LODGE HATCH"),TEXT("OPEN THE HATCH"),TEXT("TURNING THE LOCK")},{TEXT("STACKS HATCH"),TEXT("OPEN THE HATCH"),TEXT("TURNING THE LOCK")}};
    static_assert(UE_ARRAY_COUNT(House)==UE_ARRAY_COUNT(Site::Ways)+UE_ARRAY_COUNT(Site::Hatches),"every way out has a name");
    static const FWayOut Quay[]={{TEXT("EAST LIFT"),TEXT("CALL THE LIFT"),TEXT("THE LIFT IS COMING")},{TEXT("WEST LIFT"),TEXT("CALL THE LIFT"),TEXT("THE LIFT IS COMING")}};
    return Site::Hospital?House[FMath::Clamp(i,1,DW::Exits())-1]:Quay[i==1?0:1];
}
FString Way(int32 i){return Out(i).Name;}
// What somebody is called: a courier of the computer by call sign, a person by the name on their badge.
FString Named(const ARunner* I,const FString& Else){return I->Alias?FString(ACourierMind::Name(I->Alias)):I->Emblem.Number>0&&!I->Emblem.Owner.IsEmpty()&&I->Emblem.Owner!=TEXT("THE FOUNDER")?I->Emblem.Owner:Else;}
float Ease(float X){X=FMath::Clamp(X,0.f,1.f);return 1-(1-X)*(1-X)*(1-X);}
struct FSheet
{
    ARelayPilot* Me;ARunner* R;FFieldFace& Face;const ARaidState* State;
    FPen Pen;
    float W,H,D,Lx,Rx,By;                                   // the width, the height, the time that passed, and the lines things hang on
    bool Thumbs;                                            // round buttons lie in both lower corners
    FVector Cam=FVector::ZeroVector,At=FVector::ZeroVector;FRotator Eye=FRotator::ZeroRotator;float Lens=1;
    TArray<FVector2D,TInlineAllocator<16>> Taken;

    FString Key(const TCHAR* Board,const TCHAR* Stick)const{return Me->Pad?Stick:Board;}
    // A key as it lies on the desk. The answer is how wide it was.
    float Cap(const FString& Name,float X,float Y,float Alpha=1,float Size=16){
        const float Long=FMath::Max(Size*1.5f,Wide(Name,Size,Strong)+Size*.75f),Tall=Size*1.5f;
        Pen.Bar(X,Y-Tall*.5f,Long,Tall,Tone(Dark,.62f*Alpha));Pen.Frame(X,Y-Tall*.5f,Long,Tall,1.2f,Tone(Bone,.55f*Alpha));
        Pen.Say(Name,X+Long*.5f,Y,Size,Tone(Bone,Alpha),Strong,0);return Long;
    }
    // Where a place lies on the glass. False: outside of it, and then U and V are where an arrow would sit.
    bool Spot(const FVector& Where,float& U,float& V)const{
        const FVector To=Eye.UnrotateVector(Where-Cam);const float Unit=W*.5f/Lens;
        if(To.X>20){U=W*.5f+float(To.Y/To.X)*Unit;V=H*.5f-float(To.Z/To.X)*Unit;if(U>64&&U<W-64&&V>84&&V<H-120)return true;}
        FVector2D Out=FVector2D(To.Y,To.X>0?-To.Z:FMath::Max(-To.Z,FMath::Abs(To.Y)*.12)).GetSafeNormal();if(Out.IsNearlyZero())Out=FVector2D(0,1);
        U=W*.5f+float(Out.X)*W*.36f;V=H*.5f+float(Out.Y)*H*.30f;return false;
    }

    void Draw();
    void Line();
    void Start();
    void Edges();
    void Compass(float Alpha);
    void Times();
    void Contract();
    void World();
    void Mark(const FVector& Where,int32 Sign,const FString& Name,const FString& Small,const FLinearColor& C,bool Edge=false,const Badge::FLook* Coin=nullptr);
    void Aim();
    void Blows();
    void Watched();
    void Vital(float Alpha);
    void Crew();
    void Gun();
    void Drill();
    void Found();
    void Prompt();
    void Search();
    void Fallen();
    void Sign(float U,float V,float Size,const FLinearColor& C,bool Ring,float Beat);
    void Broken(float U,float V,float Size,const FLinearColor& C);
    void Cure(int32 Kind,float U,float V,float Size,float Alpha,bool Have);
    void Wheel();
    void Busy();
    void Satchel(float X,float Y,float Long);
    void Telegram();
    void Medal();
    void Paper();
    void Whisper();
    void Boss();
    void Plan();
    void Bag();
    void Hints();
    void Lift(int32 i,float U,float V,float Size,float Alpha);
    void Bell(float U,float V,float Size,const FLinearColor& C);
};
void FSheet::Start(){
    if(Face.Who!=R||R->Landed<Face.Since){Face=FFieldFace();Face.Who=R;}
    Face.Since=R->Landed;
    // The first words, and later one line whenever something in the building changes for everybody.
    if(!State||!Site::Hospital||!State->Running())return;
    const int32 Now=State->Phase();int32 Lifts=0,Run=0;for(int32 i=1;i<=DW::Louds();i++)if(State->Open(i)){Lifts|=1<<i;Run++;}
    auto Say=[&](const TCHAR* Head,const FString& Line){Face.Head=Head;Face.Line=Line;Face.Banner=0;};
    if(Face.Stage<0){
        const auto* In=Site::RoomAt(At);const float T=State->OpensIn(State->First);
        Face.Head=In?Nice(In->Name).ToUpper():FString(TEXT("SAINT CECILIA"));Face.Banner=0;
        Face.Line=T>0?FString::Printf(TEXT("The ways out sleep for another %s. Fill your pack."),*Clock(T)):FString(TEXT("The ways out are awake, and so is everybody else."));
    }else if(Lifts!=Face.Awake){
        FString New;for(int32 i=1;i<=DW::Louds();i++)if((Lifts&~Face.Awake)>>i&1)New+=(New.IsEmpty()?FString():FString(TEXT(" and ")))+Way(i);
        Say(Run>=DW::Louds()?TEXT("ALL FOUR WAYS OUT HAVE POWER"):TEXT("TWO WAYS OUT HAVE POWER"),New+TEXT(". Whoever calls one is heard far away."));
    }
    else if(Now>Face.Stage&&Now==2)Say(TEXT("THE BELLS ARE RINGING"),State->Woken>0&&State->Age()>State->Woken+9?TEXT("Eight minutes are left. She has been up for a while."):TEXT("Something in the nursery has opened its eyes."));
    else if(Now>Face.Stage&&Now==3)Say(TEXT("LAST CALL"),TEXT("Three minutes. After that the building keeps you."));
    else{Face.Stage=Now;return;}
    Face.Stage=Now;Face.Awake=Lifts;
}
void FSheet::Edges(){
    // Blood at the rim: a short breath with every hit, a slow one while there is little left.
    const float Low=R->Fading>0?1:1-FMath::SmoothStep(.18f,.42f,float(R->Hp)/FMath::Max(1,R->Maximum));
    const float A=FMath::Max(R->DamageGlow*1.25f,Low*(.30f+.07f*FMath::Sin(float(Face.Last)*(R->Fading>0?2.2f:3.7f))));
    const FLinearColor C=Tone(0xA8180A,A),Half=Tone(0xA8180A,A*.36f),None=Tone(0xA8180A,0);
    const float X=W*.085f,Y=H*.12f;
    if(A>.004f){
        Pen.Fade(0,0,X*.4f,H,C,Half);Pen.Fade(X*.4f,0,X,H,Half,None);Pen.Fade(W-X*.4f,0,X*.4f,H,Half,C);Pen.Fade(W-X*1.4f,0,X,H,None,Half);
        Pen.Fade(0,0,W,Y*.4f,C,Half,true);Pen.Fade(0,Y*.4f,W,Y,Half,None,true);Pen.Fade(0,H-Y*.4f,W,Y*.4f,Half,C,true);Pen.Fade(0,H-Y*1.4f,W,Y,None,Half,true);
    }
    // Snow and white tiles are bright. A little shade above and below keeps the letters readable without a box around them.
    Pen.Fade(0,0,W,96,Tone(Dark,.44f),Tone(Dark,0),true);Pen.Fade(0,H-150,W,150,Tone(Dark,0),Tone(Dark,.46f),true);
}
void FSheet::Lift(int32 i,float U,float V,float Size,float Alpha){
    if(DW::Hatch(i)){
        // A hatch: two leaves that open downwards. Bright for whoever has the key.
        const bool Mine_=R->HasKey();const FLinearColor K=Tone(Mine_?Amber:Muted,Alpha*(Mine_?1.f:.8f));const float T=FMath::Max(1.2f,Size*.1f);
        Pen.Frame(U-Size*.62f,V-Size*.5f,Size*1.24f,Size,T,K);Pen.Bar(U-T*.5f,V-Size*.5f,T,Size,K);for(float s:{-1.f,1.f})Pen.Disc(U+s*Size*.2f,V,FMath::Max(1.f,Size*.09f),K);
        return;
    }
    const bool Up=!State||State->Open(i);const FLinearColor C=Tone(Up?Amber:Muted,Alpha);
    Pen.Frame(U-Size*.5f,V-Size*.62f,Size,Size*1.24f,FMath::Max(1.2f,Size*.1f),C);
    if(Up){const FVector2D P[3]={{U,V-Size*.30},{U+Size*.24,V+Size*.10},{U-Size*.24,V+Size*.10}};Pen.Shape(P,3,C);}
    else Pen.Bar(U-Size*.22f,V-1,Size*.44f,2,C);
}
// A bell, as small as it may be: the cup, its rim, the clapper.
void FSheet::Bell(float U,float V,float Size,const FLinearColor& C){
    Pen.Ring(U,V,0,Size*.42f,-HALF_PI,HALF_PI,C);Pen.Bar(U-Size*.42f,V-.4f,Size*.84f,Size*.16f,C);Pen.Bar(U-Size*.54f,V+Size*.20f,Size*1.08f,FMath::Max(1.2f,Size*.12f),C);Pen.Disc(U,V+Size*.46f,FMath::Max(1.f,Size*.12f),C);
}
void FSheet::Compass(float Alpha){
    if(Alpha<=.02f)return;
    const float X=W*.5f,Y=34,Per=4.7f,Turn=float(Eye.Yaw)+(Site::Hospital?90.f:0.f);      // in the hospital's plan north is where the wards are
    Pen.Smudge(X-170,Y-12,340,22,54,Tone(Dark,.24f*Alpha));
    auto Fade=[](float Rel){return 1-FMath::SmoothStep(30.f,48.f,FMath::Abs(Rel));};
    static const TCHAR* Names[]={TEXT("N"),TEXT("NE"),TEXT("E"),TEXT("SE"),TEXT("S"),TEXT("SW"),TEXT("W"),TEXT("NW")};
    for(int32 i=0;i<24;i++){
        const float Rel=float(FRotator::NormalizeAxis(i*15-Turn)),A=Fade(Rel)*Alpha;if(A<=.02f)continue;
        const float U=X+Rel*Per;
        if(i%3)Pen.Bar(U-.6f,Y-4,1.2f,8,Tone(Bone,.5f*A));else Pen.Say(Names[i/3],U,Y,i%6?16:22,Tone(i%6?Muted:Bone,A),i%6?Plain:Strong,0);
    }
    const FVector2D P[3]={{X-4.5,Y+15.},{X,Y+20.},{X+4.5,Y+15.}};Pen.Shape(P,3,Tone(Amber,Alpha));
    auto Pin=[&](const FVector& Where,auto Sign){
        const float Rel=float(FRotator::NormalizeAxis((Where-At).Rotation().Yaw-Eye.Yaw)),A=FMath::Max(.0f,Fade(Rel))*Alpha;if(A>.02f&&FVector::Dist2D(Where,At)>300)Sign(X+Rel*Per,Y+25,A);
    };
    for(int32 i=1;i<=DW::Exits();i++)if(!DW::Hatch(i)||R->HasKey())Pin(DW::Exit(i),[&](float U,float V,float A){Lift(i,U,V,12,A);});
    if(FVector Told;!R->Learned&&R->TaleSpot(Told))Pin(Told,[&](float U,float V,float A){Pen.Diamond(U,V,5.5f,0,Tone(Amber,A));});
    for(TActorIterator<ARunner> I(R->GetWorld());I;++I)if(*I!=R&&I->Active&&R->CrewId&&I->CrewId==R->CrewId)
        Pin(I->GetActorLocation(),[&](float U,float V,float A){if(I->Fading>0)Pen.Diamond(U,V,6,0,Tone(Red,A));else Pen.Disc(U,V,3.6f,Tone(Amber,A));});
    if(Me->BellShow>0)Pin(Me->BellPoint,[&](float U,float V,float A){Bell(U,V,15,Tone(Verdigris,A*FMath::Min(1.f,Me->BellShow)));});
    if(Me->PingTime>0)Pin(Me->PingPoint,[&](float U,float V,float A){Pen.Diamond(U,V,6,1.8f,Tone(Verdigris,A));});
    for(int32 i=0;i<3;i++)if(!(R->Stations&(1<<i))&&FVector::Dist(Airwave::Tower(i),At)<4200)Pin(Airwave::Tower(i),[&](float U,float V,float A){for(float r:{3.f,6.f})Pen.Ring(U,V,r-.9f,r+.9f,-.9f,.9f,Tone(Bone,A));Pen.Disc(U,V,1.6f,Tone(Bone,A));});
    // The name of a room when somebody walks into it, and then it is gone.
    if(Site::Hospital){
        const auto* Now=Site::RoomAt(At);
        if(Now!=Face.Next){Face.Next=Now;Face.Stay=0;}
        else if(Now&&Now!=Face.Room&&(Face.Stay+=D)>.5f){if(Face.Room||Face.Banner>5)Face.Place=0;Face.Room=Now;}
        Face.Place+=D;
        if(Face.Room&&Face.Place<3.2f&&Face.Banner>4.5f)Pen.Say(Nice(Face.Room->Name),X,Y+48,19,Tone(Bone,.9f*Alpha*FMath::Min(Ease(Face.Place*3),1-FMath::SmoothStep(2.3f,3.2f,Face.Place))),Typed,0);
    }
}
void FSheet::Times(){
    const bool Raid=Site::Hospital&&State&&State->Running();const float Left=Raid?State->Left():R->TimeLeft;
    const bool Late=Raid?State->Phase()==3:Left<60;
    Pen.Count(Clock(Left),Rx,34,32,Tone(Late?Red:Bone),Strong,1);
    if(!Raid)return;
    float Y=61;
    // Once a way out has power it runs until the end. The first pair by name, the other one as a number, and when all of them run one line is enough.
    auto Row=[&](const FString& Name,float Wait){
        const bool Up=Wait<=0;const FLinearColor C=Up?Tone(Amber):Tone(Muted,.9f);
        const float Long=Pen.Say(Up?FString(TEXT("OPEN")):Clock(Wait),Rx,Y,17,C,Up?Strong:Plain,1);Pen.Say(Name,Rx-FMath::Max(Long,34.f)-10,Y,17,Tone(Bone,Up?.95f:.62f),Plain,1);Y+=21;
    };
    const float One=State->OpensIn(State->First),Two=State->OpensIn(3-State->First);
    if(One<=0&&Two<=0)Row(TEXT("FOUR WAYS OUT"),0);
    else{for(int32 i=1;i<=DW::Louds();i++)if(State->Soon(i))Row(Way(i),One);if(One<=0)Row(TEXT("TWO MORE"),Two);}
    if(State->Tolling()){const float A=.55f+.45f*FMath::Sin(float(Face.Last)*3.1f);Pen.Say(Late?TEXT("LAST CALL"):TEXT("THE BELLS"),Rx,Y+1,17,Tone(Red,A),Strong,1,.04f);Y+=21;}
    Pen.Smudge(Rx-132,24,132,Y-32,32,Tone(Dark,.36f));
}
void FSheet::Contract(){
    const bool Met=R->MetGoal();
    if(Met!=Face.Met||R->ContractId!=Face.JobWas){if(Face.JobWas>=0)Face.Job=7;Face.Met=Met;Face.JobWas=R->ContractId;}
    if(Me->ShowBag)Face.Job=FMath::Max(Face.Job,.6f);
    Face.Job-=D;if(Face.Job<=0)return;
    // Never under the compass, and on glass never under the buttons of the page.
    const float A=FMath::Min(1.f,Face.Job/.6f),X=44,Y=Thumbs?92:24,Room=Thumbs?380:W*.5f-250-X;
    int32 n=Pen.Wrap(Front::Task(R->ContractId),X+14,Y+30,18,23,Room,Tone(Bone,A));
    if(R->Carried)n+=Pen.Wrap(FString::Printf(TEXT("With you: %s"),*Reclaim::Names(R->Carried)),X+14,Y+30+23*n,17,22,Room,Tone(Verdigris,A));
    Pen.Say(Met?TEXT("DONE. GET OUT."):Tale::Is(R->ContractId)?TEXT("A LETTER FROM C."):TEXT("CONTRACT"),X+14,Y+7,15,Tone(Met?Verdigris:Amber,A),Strong,-1,.06f);
    Pen.Smudge(X,Y-2,FMath::Min(Room,Press::Wide(Front::Task(R->ContractId),18,Plain)+20),20+23*n,30,Tone(Dark,.44f*A));Pen.Bar(X,Y,3,18+23*n,Tone(Met?Verdigris:Amber,A));
}
// Sign: 0 diamond, 20 and the number of a way out, 3 a mate, 4 a mate on the ground, 5 the hook, 6 danger, 10 nothing but the badge
void FSheet::Mark(const FVector& Where,int32 Sign,const FString& Name,const FString& Small,const FLinearColor& C,bool Edge,const Badge::FLook* Coin){
    float U,V;const bool In=Spot(Where,U,V);if(!In&&!Edge)return;
    const float Off=FVector2D(U-W*.5f,V-H*.5f).Size();FLinearColor K=C;
    if(In){
        if(Name.IsEmpty()){if(Off<40)return;for(const auto& T:Taken)if(FMath::Abs(T.X-U)<30&&FMath::Abs(T.Y-V)<24)return;}
        else for(int32 k=0;k<3;k++)for(const auto& T:Taken)if(FMath::Abs(T.X-U)<120&&FMath::Abs(T.Y-V)<34)V=float(T.Y)-35;
        if(R->Zoom)K.A*=.45f;K.A*=FMath::Lerp(.35f,1.f,FMath::SmoothStep(26.f,90.f,Off));        // never in the way of the shot
        Taken.Emplace(U,V);
    }
    if(Sign>20)Lift(Sign-20,U,V,DW::Hatch(Sign-20)?13:16,K.A);
    else if(Sign==9){Bell(U,V,15,K);if(Coin)Badge::Draw(Pen,*Coin,U+20,V,8.5f,K.A);}
    else if(Sign==10){if(Coin)Badge::Draw(Pen,*Coin,U,V,10,K.A);}
    else if(Sign==3)Pen.Disc(U,V,3.4f,K);
    else if(Sign==7){                                       // the sign that beats, and a ring that runs out
        const float P=FMath::Fmod(float(Face.Last)*1.25f,1.f),Beat=1+.18f*FMath::Exp(-18*P)+(P>.24f?.12f*FMath::Exp(-16*(P-.24f)):0.f);
        FSheet::Sign(U,V,11,K,true,Beat);Pen.Ring(U,V,14,17.4f,0,2*PI,Tone(Dark,.5f*K.A));Pen.Ring(U,V,14.6f,16.8f,0,2*PI*FMath::Clamp(Face.Pulse,0.f,1.f),K);
    }
    else if(Sign==4){Pen.Diamond(U,V,9,0,FLinearColor(0,0,0,.5f*K.A));Pen.Diamond(U,V,7.5f,0,K);}
    else if(Sign==5){for(int32 s:{-1,1})Pen.Ring(U+s*4.2f,V,3.2f,5.2f,0,2*PI,K);}
    else if(Sign==6){const FVector2D P[3]={{U-6.,V-5.},{U+6.,V-5.},{U,V+6.}};Pen.Shape(P,3,K);}
    else{Pen.Diamond(U,V,7,3.6f,FLinearColor(0,0,0,.45f*K.A));Pen.Diamond(U,V,7,1.7f,K);}
    // The name in the colour of the thing, and how far it is next to it. One line, so that two marks need little room.
    const float A=Name.IsEmpty()?0:Wide(Name,16,Strong),B=Small.IsEmpty()?0:Wide(Small,15,Plain)+(A>0?7:0),G=Coin&&A>0&&Sign<9?20.f:0.f,X=U-(A+B-G)*.5f,Y=V-(Sign==7?28:Sign>20?21:Sign==10?20:17);
    if(G>0)Badge::Draw(Pen,*Coin,X-11,Y,8.5f,K.A);
    if(A>0)Pen.Say(Name,X,Y,16,K,Strong);
    if(B>0)Pen.Say(Small,X+(A>0?A+7:0),Y,15,Tone(Bone,.85f*K.A),Plain);
    if(!In){const FVector2D Way2=FVector2D(U-W*.5f,V-H*.5f).GetSafeNormal(),N(-Way2.Y,Way2.X),T(U+Way2.X*26,V+Way2.Y*26);const FVector2D P[3]={T+Way2*7,T-N*6,T+N*6};Pen.Shape(P,3,K);}
}
void FSheet::World(){
    auto Far=[&](const FVector& P){return FString::Printf(TEXT("%d m"),FMath::RoundToInt32(float(FVector::Dist(P,At))/100));};
    // The crew first, their names must not lose the fight for the room on the glass.
    for(TActorIterator<ARunner> I(R->GetWorld());I;++I){
        if(*I==R||!I->Active||!R->CrewId||I->CrewId!=R->CrewId)continue;
        const FString Name=Named(*I,TEXT("Mate"));const FVector P=I->GetActorLocation()+FVector(0,0,I->Fading>0?40:128);const Badge::FLook* Coin=I->Emblem.Real()?&I->Emblem.Look:nullptr;
        if(I->Fading>0){Face.Pulse=I->Fading/FMath::Max(1.f,float(I->FadeSpan));Mark(P,7,Name,FString::Printf(TEXT("%s   %d s"),*Far(P),FMath::CeilToInt32(I->Fading)),Tone(I->Recovery>0?Verdigris:I->Steady?Amber:Red),true);}
        else{const float L=float(FVector::Dist(P,At));Mark(P,3,L>700?Name:FString(),L>1500?Far(P):FString(),Tone(Amber,.9f),false,Coin);}
    }
    // Something in there wears a badge it has no right to. One's own people one knows by name, also from afar.
    for(TActorIterator<ASentry> I(R->GetWorld());I;++I)if(I->Hull>0&&I->Emblem.Real()&&FVector::Dist(I->GetActorLocation(),At)<4500){
        FCollisionQueryParams Q(NAME_None,false,R);Q.AddIgnoredActor(*I);const FVector Top=I->Heart()+FVector(0,0,74);
        if(!R->GetWorld()->LineTraceTestByChannel(R->ViewOrigin(),I->Heart(),ECC_Visibility,Q)){const bool Ours=Me->Profile&&I->Emblem.Kin(Me->Profile->Own());Mark(Top,10,Ours?I->Emblem.Owner:FString(),FString(),Tone(Ours?Amber:Bone,.95f),false,&I->Emblem.Look);}
    }
    // Strangers with whom one keeps the peace carry its sign, as long as one can see them.
    if(R->Truce)for(TActorIterator<ARunner> I(R->GetWorld());I;++I)if(*I!=R&&I->Active&&I->CrewId<8&&(R->Truce>>I->CrewId&1)&&FVector::Dist(I->GetActorLocation(),At)<4200){
        FCollisionQueryParams Q(NAME_None,false,R);Q.AddIgnoredActor(*I);
        if(!R->GetWorld()->LineTraceTestByChannel(R->ViewOrigin(),I->GetActorLocation()+FVector(0,0,46),ECC_Visibility,Q))Mark(I->GetActorLocation()+FVector(0,0,124),9,FString(),FString(),Tone(Verdigris),false,I->Emblem.Real()?&I->Emblem.Look:nullptr);
    }
    // What the letter asks for: once one stands in the same room, or close to it.
    if(FVector Told;!R->Learned&&R->Reading<=0&&R->TaleSpot(Told)){const double L=FVector::Dist(Told,At);if(L>190&&(L<700||R->Scan>0||(Face.Room&&Site::RoomAt(Told)==Face.Room)))Mark(Told+FVector(0,0,34),0,FString(Tale::Of(R->ContractId).Thing).ToUpper(),Far(Told),Tone(Amber));}
    if(Me->PingTime>0)Mark(Me->PingPoint+FVector(0,0,30),0,FString(),Far(Me->PingPoint),Tone(Verdigris,FMath::Min(1.f,Me->PingTime)),true);
    const bool Leaving=R->MetGoal()||R->Cargo>=R->Capacity-1||(State&&State->Phase()>=2);
    // Going home one sees the two nearest that run, not all of them.
    double Next[2]={1e9,1e9};for(int32 i=1;i<=DW::Louds();i++)if(!State||State->Open(i)){const double L=DW::Flat(R,DW::Exit(i));if(L<Next[0]){Next[1]=Next[0];Next[0]=L;}else Next[1]=FMath::Min(Next[1],L);}
    for(int32 i=1;i<=DW::Louds();i++){
        const FVector P=DW::Exit(i)+FVector(0,0,Site::Hospital?230:700);const double L=DW::Flat(R,DW::Exit(i));if(L<700||R->Lift>0)continue;
        const bool Up=!State||State->Open(i);
        if(R->Scan>0||L<4200||(Leaving&&Up&&L<=Next[1]))Mark(P,20+i,Way(i),Up?Far(P):Clock(State->OpensIn(i)),Tone(Up?Amber:Muted,.95f));
    }
    if(R->Lift<=0)for(int32 i=DW::Louds()+1;i<=DW::Exits();i++){
        const FVector P=DW::Exit(i)+FVector(0,0,120);const double L=DW::Flat(R,DW::Exit(i));if(L<240)continue;
        if(R->HasKey()?R->Scan>0||L<4200||Leaving:R->Scan>0&&L<3000)Mark(P,20+i,Way(i),R->HasKey()?Far(P):FString(TEXT("key only")),Tone(R->HasKey()?Amber:Muted,.95f));
    }
    for(TActorIterator<ABoxCache> I(R->GetWorld());I;++I){
        if(I->Bare)continue;
        const double L=FVector::Dist(I->GetActorLocation(),At);
        if(I->Person()){if(L<4500&&L>230)Mark(I->GetActorLocation()+FVector(0,0,90),0,Reclaim::Identity(I->Tier-6),Far(I->GetActorLocation()),Tone(Verdigris));}
        else if(I->Tier==5&&(R->ContractId==4||R->Scan>0))Mark(I->GetActorLocation()+FVector(0,0,60),0,TEXT("ARCHIVE"),Far(I->GetActorLocation()),Tone(Amber));
        else if(R->Scan>0&&L<3900)Mark(I->GetActorLocation()+FVector(0,0,I->Own()?70:0),0,FString(),FString(),Tone(I->Kind>=Haul::Bag?Amber:Bone,FMath::Min(1.f,R->Scan)*.9f));
        else if(!Site::Hospital&&L<1850&&L>280)Mark(I->GetActorLocation()+FVector(0,0,139),0,FString(),FString(),Tone(Amber,.8f));
    }
    for(TActorIterator<ASentry> I(R->GetWorld());I;++I){
        if(I->Hull<=0)continue;
        const double L=FVector::Dist(I->GetActorLocation(),At);const FVector P=I->GetActorLocation()+FVector(0,0,I->Grade==6?210:I->Grade==5?130:I->Grade==4?205:I->Grade==3?420:I->Grade==2?270:128);
        const TCHAR* Whom=I->Grade==6?TEXT("DIAPASON"):I->Grade==5?TEXT("KETTLE"):I->Grade==4?TEXT("THE VIELLE"):I->Grade==3?TEXT("BELLMOTHER"):I->Grade==2?TEXT("CARILLON"):TEXT("");
        if(I->Jam>0&&L<2600){Mark(P,0,I->Grade<2&&L<1050?Reclaim::Identity(I->Mind):FString(),FString::Printf(TEXT("%.1f"),I->Jam),Tone(Verdigris));continue;}
        if(L>5200)continue;
        if(I->Charge>0&&L<4200)Mark(P,6,I->Mode?TEXT("JUMP"):FString(),FString(),Tone(Red));
        else if(R->Scan>0&&L<4400)Mark(P,6,Whom,I->Dormant()?FString(TEXT("asleep")):FString(),Tone(I->Dormant()?Bone:Red,FMath::Min(1.f,R->Scan)));
        else if((R->ContractId==3&&(I->Grade==2||I->Grade==3))||(R->ContractId==6&&I->Grade==3))Mark(P,6,Whom,Far(P),Tone(Red,.8f));
    }
    for(int32 i=0;i<3;i++){const FVector P=Airwave::Tower(i)+FVector(0,0,Site::Hospital?80:184);const double L=FVector::Dist(P,At);if(!(R->Stations&(1<<i))&&L>245&&L<(R->Scan>0?6000:Site::Hospital?1600:3600))Mark(P,0,TEXT("DEAD AIR"),Far(P),Tone(Bone,.85f));}
    if(R->HookReady&&R->HookKind==Claw::Ledge&&!R->Roped()&&R->ReelCooldown<=0&&!R->Digging)Mark(R->HookSpot+FVector(0,0,Site::Hospital?0:60),5,FString(),FString(),Tone(Red,.95f));
}
void FSheet::Aim(){
    const float X=W*.5f,Y=H*.5f;const int32 Sight=Me->Profile->Optic;
    static constexpr int32 Marks[]={0xFFFFFF,Amber,Red,Shatter,Plated,Red};
    const FLinearColor Struck=Tone(Marks[FMath::Clamp(R->HitKind,0,5)]),Ink=R->FlashHit>0?Struck:Tone(0xF6F1E6);
    const bool Scoped=R->GunId()==2&&!R->ThirdPerson&&R->Feel.ViewAim>.86f;
    // Light lines with a dark breath around them, so they can be seen on snow and in a coal cellar.
    auto Hair=[&](float A,float B,float P,float Q,float T,FLinearColor C){Pen.Line(A,B,P,Q,T+2.2f,FLinearColor(0,0,0,.42f*C.A));Pen.Line(A,B,P,Q,T,C);};
    auto Dot=[&](float Size,FLinearColor C){Pen.Disc(X,Y,Size+1.2f,FLinearColor(0,0,0,.5f*C.A));Pen.Disc(X,Y,Size,C);};
    // The gap is the real cone, seen through the lens the player has at this moment.
    // It never lies: every round lands inside these lines, standing, on the run or in the air.
    const float Gap=2.5f+R->Spread()*W*.5f/Lens;
    const float Busy=R->Digging||R->Fading>0||R->Recovery>0||R->IsRolling()||R->Tending||Face.Wheel>.1f?0.f:1.f-.45f*R->RunBlend*float(R->FlashHit<=0);
    if(!Scoped&&Busy>0){
        FLinearColor C=Ink;C.A=Busy;
        if(!R->ThirdPerson&&R->AimEase>.72f&&Sight==0){
            // The irons do the work. Only a fine dot follows the actual ray.
            const float A=FMath::SmoothStep(.72f,.96f,R->AimEase);
            if(R->Tool==3&&!R->Kit)Dot(2.1f,Tone(0xFF6036,A));else Dot(1.6f,Tone(R->Tool==2?0x98FFF2:0xFFD484,A));
            const float Open=FMath::Max(Gap,6.f),Clear=A*FMath::Clamp(.35f+(Gap-6)*.06f,.35f,.95f);
            for(int32 s:{-1,1})Hair(X+s*Open,Y,X+s*(Open+7),Y,1.3f,Tone(Amber,Clear));Hair(X,Y+Open,X,Y+Open+5,1.3f,Tone(Amber,Clear));
        }else{
            Dot(1.5f,C);
            // The shutter of the PRISM is closed: a small diamond says that one line leaves the glass now.
            if(R->Prism()&&R->Focus>0){const float F=R->Focus;FLinearColor K=Tone(Amber,Busy*F);Pen.Diamond(X,Y,FMath::Lerp(26.f,9.f,F),F>=Arsenal::Shut?2.6f:1.5f,K);}
            if(Sight==0||Sight==2)for(int32 i=0;i<4;i++){
                const float U=i%2?0:1-i,V=i%2?i-2:0,Long=Sight==2?19:8;
                Hair(X+U*Gap,Y+V*Gap,X+U*(Gap+Long),Y+V*(Gap+Long),1.7f,C);
            }
            if(Sight==0&&R->Zoom){Pen.Ring(X,Y,16.6f,19.4f,0,2*PI,FLinearColor(0,0,0,.35f*C.A));Pen.Ring(X,Y,17.4f,18.6f,0,2*PI,C);}
            if(Sight==1)for(int32 s:{-1,1})for(int32 k:{-1,1})Hair(X+s*Gap,Y,X+s*(Gap+9),Y+12*k,1.9f,C);
        }
    }
    // Something the chain could take hold of: the three talons of the claw close around the middle.
    const bool Reachable=R->HookReady&&Claw::Catches(R->HookKind)&&!R->Roped()&&R->ReelCooldown<=0&&!R->Digging&&!R->Zoom&&R->Fading<=0;
    Face.Claws=FMath::Clamp(Face.Claws+(Reachable?D*7:-D*9),0.f,1.f);if(Reachable)Face.Prey=R->HookKind;
    if(Face.Claws>.02f&&!Scoped){
        const FLinearColor K=Tone(Face.Prey==Claw::Friend?Amber:Red,Face.Claws*.95f);const float In=30+16*(1-Face.Claws)+R->Spread()*W*.2f/Lens;
        for(int32 i=0;i<3;i++){
            const float A=PI*(-.5f+i*2/3.f),U=FMath::Cos(A),V=FMath::Sin(A);auto At2=[&](float Out,float Aside){return FVector2D(X+U*Out-V*Aside,Y+V*Out+U*Aside);};
            const FVector2D Bow[4]={At2(In+15,-5),At2(In+17,2),At2(In+9,6.5f),At2(In,0)};
            for(int32 j=0;j<3;j++)Pen.Line(Bow[j].X,Bow[j].Y,Bow[j+1].X,Bow[j+1].Y,4.6f,FLinearColor(0,0,0,.4f*K.A));for(int32 j=0;j<3;j++)Pen.Line(Bow[j].X,Bow[j].Y,Bow[j+1].X,Bow[j+1].Y,2.6f-.4f*j,K);
        }
    }
    if(R->FlashHit>0){
        // A guard: white, its weak spot amber. A person: cold blue while the plate holds, orange splinters when it breaks, red when it goes into the body. A diamond that closes: down.
        static constexpr float Whole[]={.16f,.21f,.52f,.42f,.18f,.20f};const int32 Kind=FMath::Clamp(R->HitKind,0,5);const float Age=1-R->FlashHit/Whole[Kind],Left=FMath::Clamp(R->FlashHit/.16f,0.f,1.f);
        const bool Down=Kind==2,Broke=Kind==3;const float Out=(Down?9.f:Broke?8.f:Kind==1?6.f:Kind==5?5.f:3.5f)*Left,In=7+Out,Long=(Down||Broke?12.f:Kind==0||Kind==4?8.f:10.f)+(R->HitSkull?5.f:0.f);
        FLinearColor C=Struck;C.A*=Down||Broke?FMath::Clamp(R->FlashHit/.12f,0.f,1.f):1.f;
        for(int32 s:{-1,1})for(int32 k:{-1,1})Hair(X+s*In,Y+k*In,X+s*(In+Long),Y+k*(In+Long),Kind?3.f:2.2f,C);
        // The head: a second, shorter line outside of each of the four.
        if(R->HitSkull)for(int32 s:{-1,1})for(int32 k:{-1,1})Hair(X+s*(In+Long+4),Y+k*(In+Long+4),X+s*(In+Long+8),Y+k*(In+Long+8),3.f,C);
        if(Broke||Kind==4)for(int32 i=0;i<(Broke?9:5);i++){
            // Splinters that fly off across the glass, each on its own way.
            const float A=i*2*PI/(Broke?9:5)+.5f*FMath::Sin(i*7.3f+R->Buffer),Go=(Broke?26.f:20.f)+(Broke?64.f:26.f)*(1-FMath::Square(1-Age))*(.72f+.28f*FMath::Sin(i*5.1f)),Big=(Broke?8.5f:4.6f)*(1-.55f*Age),Spin=A+Age*(i%2?4.f:-3.f);
            const FVector2D O(X+FMath::Cos(A)*Go,Y+FMath::Sin(A)*Go),U(FMath::Cos(Spin),FMath::Sin(Spin)),V(-U.Y,U.X);const FVector2D P[3]={O+U*Big,O-U*Big*.55f+V*Big*.42f,O-U*Big*.4f-V*Big*.5f};
            FLinearColor K=C;K.A=1-FMath::Square(Age);Pen.Shape(P,3,K);
        }
        if(Down){const float Shut=1-FMath::Square(1-FMath::Clamp(Age*5,0.f,1.f)),Size=46-18*Shut;FLinearColor K=C;K.A*=Shut;FLinearColor Dim(0,0,0,.45f*K.A);Pen.Diamond(X,Y,Size+1.5f,5.2f,Dim);Pen.Diamond(X,Y,Size,2.8f,K);}
    }
    // What the hands are doing, as a ring that closes.
    const float Load=R->Reload>0?R->LoadPhase():-1;
    if(Load>=0&&R->Fading<=0){Pen.Ring(X,Y,24.5f,29.5f,0,2*PI,FLinearColor(0,0,0,.38f));Pen.Ring(X,Y,25.6f,28.4f,0,2*PI*FMath::Clamp(Load,0.f,1.f),Tone(Bone,.95f));}
    // My own plate is gone: its pieces fly past the eyes.
    if(R->PlateBroke>.01f&&R->Fading<=0){
        const float Age=1-R->PlateBroke;
        for(int32 i=0;i<14;i++){
            const float A=i*2*PI/14+.4f*FMath::Sin(i*3.7f),Go=(120+430*FMath::Pow(Age,.6f))*(.8f+.35f*FMath::Sin(i*9.1f)),Big=(9+7*FMath::Abs(FMath::Sin(i*2.3f)))*(1+Age),Spin=A+Age*(i%2?5.f:-4.f);
            const FVector2D O(X+FMath::Cos(A)*Go*1.35f,Y+FMath::Sin(A)*Go),U(FMath::Cos(Spin),FMath::Sin(Spin)),V(-U.Y,U.X);const FVector2D P[3]={O+U*Big,O-U*Big*.6f+V*Big*.4f,O-U*Big*.35f-V*Big*.55f};
            Pen.Shape(P,3,Tone(i%4?Shatter:Plated,.85f*FMath::Square(1-Age)));
        }
    }
}
void FSheet::Blows(){
    // Where it came from: a red arc of single teeth far out on that side, as wide and as thick as the blow was heavy. It jumps in and burns out.
    const float Rim=FMath::Min(H*.385f,W*.31f);
    for(int32 i=R->Blows.Num()-1;i>=0;i--){
        auto& B=R->Blows[i];B.Age+=D;if(B.Age>1.6f){R->Blows.RemoveAt(i);continue;}
        const float Turn=FMath::DegreesToRadians(float(FRotator::NormalizeAxis((B.From-At).Rotation().Yaw-Eye.Yaw))),Heavy=FMath::Clamp((B.Weight-6)/44.f,0.f,1.f),A=1-FMath::SmoothStep(.6f,1.6f,B.Age),Hot=1-FMath::Clamp(B.Age/.12f,0.f,1.f);
        const int32 Side=1+FMath::RoundToInt(3.6f*Heavy);const float Far=Rim+34*FMath::Square(1-FMath::Clamp(B.Age/.09f,0.f,1.f)),Tooth=.088f,Step=.112f;
        for(int32 k=-Side;k<=Side;k++){
            const float Mid=Turn+k*Step,Off=FMath::Abs(float(k))/(Side+1),Thick=(7+15*Heavy)*(1-.62f*Off),Alpha=A*(1-.5f*Off);
            Pen.Ring(W*.5f,H*.5f,Far-2.4f,Far+Thick+2.4f,Mid-Tooth*.5f-.009f,Mid+Tooth*.5f+.009f,FLinearColor(0,0,0,.42f*Alpha));
            Pen.Ring(W*.5f,H*.5f,Far,Far+Thick,Mid-Tooth*.5f,Mid+Tooth*.5f,FMath::Lerp(Tone(Red,.96f*Alpha),Tone(0xFFE9DC,Alpha),Hot));
        }
    }
}
// Somebody is looking this way and is not sure yet. An arc on that side fills while it makes up its mind, and turns red when it has.
void FSheet::Watched(){
    struct FLook{float Sure,Turn;bool Seen;};FLook Most[3]={};int32 N=0;
    for(TActorIterator<ASentry> I(R->GetWorld());I;++I){
        if(I->Hull<=0||I->Sure<20||I->Jam>0||I->Grade==4)continue;
        const FVector P=I->GetActorLocation();if(FVector::Dist(P,At)>4600)continue;
        if(R->HasAuthority()?I->Eyed.Get()!=R:R->GetWorld()->LineTraceTestByObjectType(P+FVector(0,0,60),Cam,FCollisionObjectQueryParams(ECC_WorldStatic),FCollisionQueryParams(NAME_None,false)))continue;
        FLook L{I->Sure/200.f,float(FRotator::NormalizeAxis((P-At).Rotation().Yaw-Eye.Yaw)),I->Chasing};
        for(int32 k=0;k<3;k++)if(k>=N||L.Sure>Most[k].Sure){Swap(L,Most[k]);if(k>=N){N=k+1;break;}}
        // Over its head the same thing small, where one looks anyway.
        if(!I->Chasing){float U,V;if(Spot(P+FVector(0,0,I->Grade==6?150:I->Grade==5?92:I->Grade==3?400:I->Grade==2?255:118),U,V)){Pen.Ring(U,V,5.5f,10.5f,0,2*PI,Tone(Dark,.55f));Pen.Ring(U,V,7,9.5f,0,2*PI*I->Sure/200.f,Tone(Amber,.95f));}}
    }
    for(int32 k=0;k<N;k++){
        const auto& L=Most[k];if(L.Seen)continue;
        const float Turn=FMath::DegreesToRadians(L.Turn),Half=.30f,A=FMath::Clamp(L.Sure*2.4f,0.f,1.f),In=104,Out=112;
        Pen.Ring(W*.5f,H*.5f,In-1.5f,Out+1.5f,Turn-Half-.012f,Turn+Half+.012f,Tone(Dark,.42f*A));
        Pen.Ring(W*.5f,H*.5f,In,Out,Turn-Half*L.Sure,Turn+Half*L.Sure,Tone(L.Sure>.75f?Red:Amber,.95f*A));
    }
}
void FSheet::Vital(float Alpha){
    const float Full=FMath::Max(1,R->Maximum),Life=R->Hp/Full,X=Lx,Y=By,Long=232;
    Face.Life=Life>Face.Life?Life:FMath::Max(Life,Face.Life-D*.45f);
    const bool Low=Life<.36f;const FLinearColor C=Tone(Low?Red:Bone,Alpha);
    Pen.Bar(X,Y-3,Long,7,Tone(Dark,.62f*Alpha));
    Pen.Bar(X,Y-3,Long*Face.Life,7,Tone(Red,.75f*Alpha));Pen.Bar(X,Y-3,Long*Life,7,C);
    // What a dressing still gives lies ahead of it, a little lighter and moving.
    if(R->HpDue){const float From=Long*Life,Far=Long*FMath::Min(1.f,(R->Hp+R->HpDue)/Full),Go=FMath::Fmod(float(Face.Last)*26,9.f);Pen.Bar(X+From,Y-3,Far-From,7,Tone(Verdigris,.42f*Alpha));for(float U=From+Go-9;U<Far;U+=9){const float P=FMath::Max(U,From),Q=FMath::Min(U+3.2f,Far);if(Q>P)Pen.Bar(X+P,Y-3,Q-P,7,Tone(Verdigris,.85f*Alpha));}}
    for(int32 i=1;i<4;i++)Pen.Bar(X+Long*i/4-.75f,Y-3,1.5f,7,Tone(Dark,.8f*Alpha));
    const float Wide1=Pen.Count(FString::FromInt(R->Hp),X,Y-24,32,C,Strong,-1);
    // The plate under the coat: a tooth for every ten points. White when it is hit, orange when it is gone.
    const int32 Most=Arsenal::Plate(R->Coat).Charge,Teeth=Most/10;
    for(int32 i=0;i<Teeth;i++){
        const float U=X+Wide1+14+i*15.5f,Part=FMath::Clamp((R->Buffer-10*i)/10.f,0.f,1.f);
        Pen.Bar(U,Y-22,12.5f,8,Tone(Dark,.6f*Alpha));
        if(Part>0)Pen.Bar(U,Y-22,12.5f*Part,8,FMath::Lerp(Tone(Plated,Alpha),Tone(0xFFFFFF,Alpha),FMath::Clamp(R->PlateBlink/.3f,0.f,1.f)));
        const float Next=FMath::Clamp((R->Buffer+R->PlateDue-10*i)/10.f,0.f,1.f);if(Next>Part)Pen.Bar(U+12.5f*Part,Y-22,12.5f*(Next-Part),8,Tone(Plated,Alpha*(.34f+.24f*FMath::Sin(float(Face.Last)*9-i*.8f))));
        if(Part<=0&&Next<=0&&!R->Buffer)Pen.Frame(U,Y-22,12.5f,8,1.2f,Tone(Shatter,Alpha*(.38f+.5f*R->PlateBroke)));
    }
    // Breath. The mark is where running begins again for somebody who has used up all of it.
    if(R->Stamina<99){
        const float Part=FMath::Clamp(R->Stamina/100.f,0.f,1.f),Beat=R->Winded?.62f+.38f*FMath::Sin(float(R->GetWorld()->GetTimeSeconds())*9):1.f;
        Pen.Bar(X,Y+8,Long,3,Tone(Dark,.5f*Alpha));Pen.Bar(X,Y+8,Long*Part,3,Tone(R->Winded||Part<.2f?Red:Amber,.95f*Alpha*Beat));
        if(R->Winded)Pen.Bar(X+Long*Strain::Back*.01f-.8f,Y+6,1.6f,7,Tone(Bone,.8f*Alpha));
    }
    // How far one is heard just now: up to three waves. They swell at once and die away slowly.
    {
        const uint8 Now=R->Doing();const float Far=Strain::Of(Now).Heard*(Now==Strain::Creep||Now==Strain::Walk||Now==Strain::Sight||Now==Strain::Run?Strain::Floor(uint8(Face.Sole)):1.f);
        if((Face.SoleAge-=D)<=0){Face.SoleAge=.25f;Face.Sole=uint8(Ear::Ground(R,At-FVector(0,0,R->bIsCrouched?58.:92.)));}
        const float Goal=R->RecentShot>0?3.6f:FMath::Min(3.6f,Far<=0?0.f:Far<260?.7f:Far<700?1.5f:Far<1500?2.4f:3.2f);Face.Loud=Goal>Face.Loud?Goal:FMath::Max(Goal,Face.Loud-D*2.2f);
        const float U=X+Long+9,V=Y+.5f;Pen.Disc(U,V,1.8f,Tone(Muted,(.35f+.5f*FMath::Min(1.f,Face.Loud))*Alpha));
        for(int32 i=0;i<3;i++){const float On=FMath::Clamp(Face.Loud-i,0.f,1.f);Pen.Ring(U,V,3.6f+i*3.5f,5.2f+i*3.5f,PI*.5f-.75f,PI*.5f+.75f,FMath::Lerp(Tone(Bone,.13f*Alpha),Tone(i==2?Red:i==1?Amber:Bone,.95f*Alpha),On));}
    }
    // What the pockets hold: patches, the jammer, the chain. A dark ring that closes says how long.
    if(const int32 N=R->Medicine();N!=Face.Patches){Face.Patches=N;Face.Tools=6;}
    const int32 Best=R->Remedy();
    const auto* In=Site::Hospital?Site::RoomAt(At):nullptr;const bool Blind=In&&In->Dark&&!R->LampOn;
    if(R->Pulse>0||R->ReelCooldown>0||R->Heal>0||Blind)Face.Tools=FMath::Max(Face.Tools,2.f);
    Face.Tools-=D;const float A=Alpha*FMath::Lerp(.55f,1.f,FMath::Clamp(Face.Tools,0.f,1.f));
    auto Tool=[&](int32 i,const FString& Name,float Rest,bool Have,auto Sign){
        const float U=X+Long+42+i*58,V=Y-16;const FLinearColor K=Tone(!Have?Muted:Rest>0?Muted:Bone,A*(Have?1.f:.45f));
        Pen.Ring(U,V,17.2f,19.2f,0,2*PI,Tone(Dark,.5f*A));
        if(Rest>0)Pen.Ring(U,V,17.2f,19.2f,0,2*PI*(1-FMath::Clamp(Rest,0.f,1.f)),Tone(Amber,A));else if(Have)Pen.Ring(U,V,17.4f,18.8f,0,2*PI,Tone(Bone,.42f*A));
        Sign(U,V,K);if(!Thumbs)Pen.Say(Name,U,V+31,14,Tone(Muted,A),Strong,0);
    };
    // What F would take now, and how many of those there are. With nothing to mend it only says how much is in the satchel.
    Tool(0,Key(TEXT("F"),TEXT("UP")),0,Face.Patches>0,[&](float U,float V,FLinearColor K){
        const int32 Show=Best>=0?Best:R->Has(Physic::Dressing)?int32(Physic::Dressing):R->Has(Physic::Field)?int32(Physic::Field):R->Has(Physic::Strip)?int32(Physic::Strip):int32(Physic::Dressing),N=Best>=0?R->Has(Best):Face.Patches;
        Cure(Show,U,V,9.5f,A*(Best>=0?1.f:.7f),Face.Patches>0);if(Best>=0)Pen.Ring(U,V,17.2f,19.2f,0,2*PI,Tone(Best==Physic::Cell?Plated:Red,A*(.62f+.38f*FMath::Sin(float(Face.Last)*4.5f))));
        Pen.Count(FString::FromInt(N),U+25,V-13,17,Tone(N?Bone:Red,A),Strong,0);});
    Tool(1,Key(TEXT("Q"),TEXT("L1")),R->Pulse/16.f,true,[&](float U,float V,FLinearColor K){Pen.Disc(U,V+5,2.2f,K);for(int32 k=0;k<2;k++)Pen.Ring(U,V+5,5.6f+k*5,7.4f+k*5,-.85f,.85f,K);});
    Tool(2,Key(TEXT("X"),TEXT("LEFT")),FMath::Min(1.f,R->ReelCooldown/3.f),true,[&](float U,float V,FLinearColor K){if(R->HookReady&&R->ReelCooldown<=0)K=Tone(Red,A);for(int32 s:{-1,1})Pen.Ring(U+s*4.4f,V,4.2f,6.4f,0,2*PI,K);});
    // The lamp asks for itself where it is needed.
    Tool(3,Key(TEXT("L"),TEXT("RIGHT")),0,true,[&](float U,float V,FLinearColor K){
        if(R->LampOn)K=Tone(Amber,A);else if(Blind)K=Tone(Amber,A*(.55f+.45f*FMath::Sin(float(Face.Last)*5)));else K.A*=.6f;
        const FVector2D Body[4]={{U-8.,V-2.6},{U-1.,V-2.6},{U-1.,V+2.6},{U-8.,V+2.6}},Head[4]={{U-1.,V-2.6},{U+3.,V-5.6},{U+3.,V+5.6},{U-1.,V+2.6}};Pen.Shape(Body,4,K);Pen.Shape(Head,4,K);
        if(R->LampOn||Blind)for(int32 s:{-1,0,1})Pen.Line(U+5.4f,V+s*4.f,U+9.6f,V+s*6.6f,1.5f,K);});
    // The bell: green while somebody keeps the peace, and it asks when somebody has rung.
    Tool(4,Key(TEXT("N"),TEXT("RIGHT")),R->BellRest/Parley::Rest,true,[&](float U,float V,FLinearColor K){if(R->Truce)K=Tone(Verdigris,A);else if(R->Calls)K=Tone(Verdigris,A*(.55f+.45f*FMath::Sin(float(Face.Last)*7)));else K.A*=.6f;Bell(U,V+1,17,K);});
}
void FSheet::Crew(){
    if(!R->CrewId)return;
    // Whoever was here once stays in the list: on the floor, gone, or at home.
    for(TActorIterator<ARunner> I(R->GetWorld());I;++I)if(*I!=R&&I->Active&&I->CrewId==R->CrewId){
        auto* M=Face.Mates.FindByPredicate([&](const FFieldFace::FMate& Q){return Q.Who.Get()==*I;});
        if(!M){if(Face.Mates.Num()>=3)Face.Mates.RemoveAll([](const FFieldFace::FMate& Q){return Q.Gone||Q.Home;});if(Face.Mates.Num()>=3)continue;Face.Mates.AddDefaulted();M=&Face.Mates.Last();M->Who=*I;}
        M->Name=Named(*I,TEXT("Mate"));if(I->Emblem.Real()){M->Look=I->Emblem.Look;M->Pinned=true;}M->Down=I->Fading>0||I->Hp<=0;M->Gone=M->Home=false;
    }
    float Y=By-64;
    for(auto& M:Face.Mates){
        const auto* I=M.Who.Get();
        if(!I||!I->Active||I->CrewId!=R->CrewId){
            if(!M.Gone&&!M.Home)(M.Down||(I&&I->Hp<=0)?M.Gone:M.Home)=true;
            const FLinearColor C=Tone(M.Gone?Red:Muted,M.Gone?.62f:.6f);if(M.Gone)Broken(Lx+5,Y,7,C);else Pen.Diamond(Lx+5,Y,5,1.4f,C);
            Pen.Say(M.Name,Lx+18,Y,18,Tone(Muted,.62f),Plain);Pen.Say(M.Gone?TEXT("LOST"):TEXT("HOME"),Lx+120,Y,15,C,Strong,-1,.06f);Y-=25;continue;
        }
        const bool Out=I->Fading>0;const float Life=float(I->Hp)/FMath::Max(1,I->Maximum),Then=FMath::Min(1.f,float(I->Hp+I->HpDue)/FMath::Max(1,I->Maximum));
        const FLinearColor C=Out?Tone(I->Recovery>0?Verdigris:I->Steady?Amber:Red,.75f+.25f*FMath::Sin(float(Face.Last)*6)):Tone(Bone,.92f);
        if(Out)Sign(Lx+5,Y,8,C,true,1);else if(M.Pinned)Badge::Draw(Pen,M.Look,Lx+4,Y,8.5f,.95f);else Pen.Disc(Lx+5,Y,3.6f,Tone(Amber));
        Pen.Say(M.Name,Lx+18,Y,18,C,Plain);
        if(Out)Pen.Say(I->Recovery>0?FString(TEXT("GETTING UP")):FString::Printf(TEXT("DOWN  %d"),FMath::CeilToInt32(I->Fading)),Lx+120,Y,17,C,Strong);
        else{Pen.Bar(Lx+120,Y-2,84,4,Tone(Dark,.6f));if(Then>Life)Pen.Bar(Lx+120,Y-2,84*Then,4,Tone(Verdigris,.6f));Pen.Bar(Lx+120,Y-2,84*Life,4,Tone(Life<.36f?Red:Bone,.92f));if(I->Buffer>0)Pen.Bar(Lx+120,Y-6,84*FMath::Min(1.f,I->Buffer/float(Arsenal::Plate(I->Coat).Charge)),2,Tone(Plated,.95f));if(I->Tending)Cure(I->Tending-1,Lx+218,Y,7,.95f,true);}
        Y-=25;
    }
    if(Me->Talk||Me->RadioLamp>0||Me->Muted){
        const FLinearColor C=Tone(Me->Muted?Muted:Verdigris);Pen.Bar(Lx+3,Y-6,4,8,C);Pen.Ring(Lx+5,Y-1,5,6.6f,PI*.5f,PI*1.5f,C);
        Pen.Say(Me->Muted?TEXT("VOICES OFF"):Me->Talk?TEXT("YOU ARE HEARD"):TEXT("SOMEBODY IS TALKING"),Lx+18,Y,16,C,Plain);
    }
}
void FSheet::Gun(){
    const int32 Id=R->GunId()*8+R->Tune();if(Id!=Face.Tool){Face.Tool=Id;Face.Gun=5;}
    Face.Gun-=D;const float Named=FMath::Clamp(Face.Gun,0.f,1.f);
    const int32 Size=FMath::Max(1,R->MagSize());const bool Low=R->Magazine*4<=Size;
    // How much is left is the biggest thing on the glass. Everything else about the gun is on the gun.
    Pen.Smudge(Rx-128,By-104,128,112,34,Tone(Dark,.40f));                         // white tiles lie under it in half of the rooms
    const float Back=Pen.Say(FString::FromInt(R->Reserve),Rx,By-10,24,Tone(R->Reserve?Muted:Red),Plain,1);
    Pen.Count(FString::FromInt(R->Magazine),Rx-FMath::Max(Back,34.f)-12,By-17,54,Tone(R->Magazine?Low?Amber:Bone:Red),Strong,1);
    const float Long=150,Cell=Long/Size;
    for(int32 i=0;i<Size;i++)Pen.Bar(Rx-Long+i*Cell,By+8,FMath::Max(1.f,Cell-1.6f),3.4f,i<R->Magazine?Tone(Low?Amber:Bone,.95f):Tone(Dark,.62f));
    const float Y=By-58;
    if(R->GunId()==Arsenal::Hammer){
        // The five glasses on its barrel, for whoever has no time to look down.
        for(int32 k=0;k<5;k++){const float U=Rx-Long+k*Long/5,Wide_=Long/5-3,Part=FMath::Clamp(R->Boil*5-k,0.f,1.f);Pen.Bar(U,By+15,Wide_,3.4f,Tone(Dark,.62f));Pen.Bar(U,By+15,Wide_*Part,3.4f,Tone(R->Shriek>0?Red:0x52FF9C));}
        if(R->Shriek>0)Pen.Say(TEXT("IT BOILS"),Rx-Long-12,By+16,15,Tone(Red),Strong,1,.08f);
    }
    if(R->Timmy()){
        const int32 Tier=R->AnimalStage();
        for(int32 k=0;k<4;k++){const float U=Rx-78+k*21,Part=FMath::Clamp((R->ChargeHits-k*8)/8.f+(k==3&&Tier==3?1.f:0.f),0.f,1.f);Pen.Bar(U,Y+12,18,3,Tone(Dark,.6f));Pen.Bar(U,Y+12,18*Part,3,Tone(Red));}
        if(Tier==3)Pen.Say(TEXT("ANIMAL"),Rx,Y-2,17,Tone(Red),Strong,1,.05f);
        else if(R->RelayDrive)Pen.Say(TEXT("SPINE LIVE"),Rx,Y-2,17,Tone(0x7CDDE8),Strong,1,.05f);
        else if(Named>0)Pen.Say(TEXT("TIMMY II"),Rx,Y-2,17,Tone(Bone,Named),Plain,1,.05f);
    }else if(Named>0||R->Slung.Num()==2){
        const float Name=Named<=0?0:Pen.Say(Arsenal::Name(R->GunId()),Rx,Y,18,Tone(Bone,Named),Plain,1,.05f);
        if(Named>0&&(R->Kit==1||R->Kit==2))for(int32 k=0;k<3;k++)Pen.Diamond(Rx-Name-14-k*12,Y,4.4f,2-k<R->Tune()?0:1.3f,Tone(Amber,Named));
    }
    // The one on the back, and what is left in it.
    Face.Over=0;
    if(R->Slung.Num()==2){
        const int32 Other=Smith::FBuild::Of(R->Slung[Smith::FBuild::Of(R->Slung[0]).Gun==R->GunId()?1:0]).Gun;const float Yo=Y-(R->Timmy()?27:2+22*FMath::SmoothStep(-.4f,0.f,Face.Gun));      // it moves up when the other name has gone, not through it
        Face.Over=By-Yo+24;
        const float Left=Pen.Say(FString::FromInt(R->Rounds[Other]),Rx,Yo,15,Tone(R->Rounds[Other]?Muted:Red,.9f),Plain,1);Pen.Say(Arsenal::Name(Other),Rx-Left-8,Yo,15,Tone(Muted,.9f),Strong,1,.05f);
    }
}
// What the last hits on the range did, and to whom.
void FSheet::Drill(){
    const auto& L=R->Drill;const double Now=R->GetWorld()->GetTimeSeconds();const float A=L.Hits?1-FMath::SmoothStep(2.4f,3.4f,float(Now-L.Last)):0.f;
    if(A>.01f){
        const float Y=H*.5f+(Thumbs?74:96),X=W*.5f;
        if(L.Down)Pen.Say(TEXT("DOWN"),X,Y,26,Tone(Verdigris,A),Heavy,0,.10f);
        Pen.Say(FString::Printf(TEXT("%d %s    %.0f damage    %.2f s    %.0f m"),L.Hits,L.Hits==1?TEXT("hit"):TEXT("hits"),L.Dealt,float(L.Last-L.First),L.Far),X,Y+(L.Down?27:4),18,Tone(Bone,A),Strong,0,.03f);
    }
    // The rack, the way the keys have it.
    static constexpr int32 Order[]={3,1,2,0,4,5,6,7,8,9,10,11,12,13};const float X=Thumbs?W*.5f-5*92:44;
    if(!Thumbs)for(int32 i=0;i<Arsenal::Count;i++){
        const int32 g=Order[i];const bool On=R->GunId()==g;const float Y=By-(Arsenal::Count-1-i)*24-24;
        if(On)Pen.Fade(X-8,Y-11,170,22,Tone(Amber,.40f),Tone(Amber,0));Pen.Say(i>9?FString(i==10?TEXT("-"):i==11?TEXT("="):i==12?TEXT("<"):TEXT("\\")):FString::FromInt((i+1)%10),X+6,Y,15,Tone(On?Amber:Muted),Strong,0);Pen.Say(Arsenal::Name(g),X+24,Y,17,Tone(Bone,On?1.f:.62f),Strong,-1,.03f);
    }
    Pen.Say(TEXT("SHOOTING RANGE"),W*.5f,Thumbs?26:40,17,Tone(Amber),Strong,0,.14f);Pen.Say(Thumbs?TEXT("Nobody here shoots back."):TEXT("Nobody here shoots back. ESC takes you to the bench."),W*.5f,(Thumbs?26:40)+23,16,Tone(Bone,.8f),Typed,0);
}
void FSheet::Found(){
    // The pack, and what just went into it.
    const bool Packed=R->Cargo>=R->Capacity;const float Y=By-FMath::Max(88.f,Face.Over);Face.Full=Packed?Face.Full+D:0;
    const FLinearColor C=Tone(Packed?Amber:Bone,.92f);
    const float Worth=Pen.Say(FString::FromInt(R->Value),Rx,Y,18,Tone(Amber,.95f),Strong,1);
    const float Many=Pen.Say(FString::Printf(TEXT("%d / %d"),R->Cargo,R->Capacity),Rx-Worth-14,Y,18,C,Plain,1);
    const float U=Rx-Worth-Many-30;Pen.Frame(U-6,Y-5,12,11,1.5f,C);Pen.Ring(U,Y-5,2.6f,4,-PI*.5f,PI*.5f,C);
    float V=Y-30;
    for(int32 i=0;i<Me->Feed.Num()&&i<5;i++){
        const auto& N=Me->Feed[i];const float A=1-FMath::SmoothStep(3.6f,4.5f,N.Age);if(A<=0)break;
        if(N.How==0){continue;}                             // seen, not taken. The list next to the hands shows it
        const float X=Rx+26*(1-Ease(N.Age*4.5f));const bool Things=Haul::Real(N.Id);const int32 Rank=Things?Haul::Colour(Haul::Thing(N.Id).Rank):Physic::Is(N.Id)?Red:Bone;
        const FString Name=Things?FString(Haul::Thing(N.Id).Name):FString(Physic::Is(N.Id)?Physic::Of(N.Id-Physic::Found).Name:TEXT("Ammunition"));
        const float Long=Wide(Name,18,Plain)+(Things?52.f:12.f)+(N.How>1?80.f:0.f);Pen.Smudge(X-Long,V-8,Long,16,18,Tone(Dark,.52f*A));
        Pen.Bar(X-3,V-9,3,18,Tone(Rank,A));
        float T=X-12;if(Things){T-=Pen.Say(FString::Printf(TEXT("%s%d"),N.How==3?TEXT("-"):TEXT(""),Haul::Worth(N.Id)),T,V,17,Tone(Rank,A),Strong,1)+10;}
        Pen.Say(N.How==2?Name+TEXT("   (no room)"):N.How==3?Name+TEXT("   (put back)"):Name,T,V,18,Tone(N.How==1?Bone:Muted,A),Plain,1);
        V-=25;
    }
}
void FSheet::Search(){
    auto* C=R->Digging.Get();
    if(!C){Face.Dug=99;return;}
    if(Face.Dug>90)Face.Dug=0;Face.Dug+=D;
    const float In=Ease(Face.Dug*7),Long=286,X=FMath::Min(W*.5f+150,Rx-Long)+18*(1-In);float Y=H*.5f-104;
    const float Row=31;TArray<FHaulNote> Got;
    for(const auto& N:Me->Feed)if(N.How==1&&N.Age<Face.Dug)Got.Insert(N,0);
    const int32 Rows=Got.Num()+C->Open.Num()+C->Left+int32(C->Rounds>0)+C->Meds.Num();
    Pen.Smudge(X-8,Y-14,Long+16,58+Row*FMath::Max(1,Rows)+16,26,Tone(Dark,.80f*In));      // it has to be read in front of a bright window too
    Pen.Say(C->Label(),X,Y,20,Tone(Bone,In),Strong,-1,.05f);
    const bool Packed=R->Cargo>=R->Capacity;Pen.Say(FString::Printf(TEXT("%d / %d"),R->Cargo,R->Capacity),X+Long,Y,18,Tone(Packed?Amber:Muted,In),Plain,1);
    Y+=16;Pen.Bar(X,Y,Long,1.4f,Tone(Bone,.5f*In));Y+=22;
    auto Thing=[&](uint8 Id,bool Mine){
        const bool Real=Haul::Real(Id);const int32 Rank=Real?Haul::Colour(Haul::Thing(Id).Rank):Physic::Is(Id)?Red:Bone;const float A=In*(Mine?.62f:1.f);
        Pen.Bar(X,Y-11,Long,22,Tone(Rank,.10f*A));Pen.Bar(X,Y-11,3,22,Tone(Rank,A));
        if(Physic::Is(Id))Cure(Id-Physic::Found,X+18,Y,8,A,true);Pen.Say(Real?Haul::Thing(Id).Name:Physic::Is(Id)?Physic::Of(Id-Physic::Found).Name:TEXT("Ammunition"),X+(Physic::Is(Id)?34:13),Y,18,Tone(Mine?Muted:Bone,A),Plain);
        if(Mine){Pen.Line(X+Long-17,Y+1,X+Long-13,Y+5,2,Tone(Amber,A));Pen.Line(X+Long-13,Y+5,X+Long-6,Y-5,2,Tone(Amber,A));}
        else if(Real)Pen.Say(FString::FromInt(Haul::Worth(Id)),X+Long-6,Y,17,Tone(Rank,A),Strong,1);
        Y+=Row;
    };
    for(const auto& N:Got)Thing(N.Id,true);
    for(uint8 Id:C->Open)Thing(Id,false);
    if(C->Rounds>0)Thing(Haul::RoundsFound,false);
    for(uint8 K:C->Meds)Thing(uint8(Physic::Found+K),false);
    // Nobody knows yet what the rest is. Only the hand says how long it takes, and good things take longer.
    for(int32 i=0;i<C->Left;i++){
        Pen.Bar(X,Y-11,Long,22,Tone(Dark,.45f*In));
        for(float U=X+4;U<X+Long-10;U+=11)Pen.Line(U,Y+8,U+9,Y-8,1,Tone(Bone,.16f*In));
        if(i==0){Pen.Bar(X,Y+9,Long,2.4f,Tone(Bone,.14f*In));Pen.Bar(X,Y+9,Long*FMath::Clamp(R->Dig,0.f,1.f),2.4f,Tone(Amber,In));}
        Y+=Row;
    }
    if(!C->Left&&!C->Open.Num()&&!Got.Num()){Pen.Bar(X,Y-2,Long,3,Tone(Dark,.5f*In));Pen.Bar(X,Y-2,Long*FMath::Clamp(R->Dig,0.f,1.f),3,Tone(Amber,In));}
}
void FSheet::Prompt(){
    FString Button,Verb,What;float Part=-1;int32 C=Bone;
    const FString E=Key(TEXT("E"),TEXT("SQUARE"));auto* Box=R->Near();
    auto Room=[&](const FString& Name){return Name.Left(1).ToUpper()+Name.Mid(1).ToLower();};
    if(R->Fading>0)return;
    if(R->Recovery>0){
        const bool Quick=R->Has(Physic::Spike)>0;Verb=Quick?TEXT("HEART SPIKE"):R->Recovery*Physic::ByHand<Physic::Stops?TEXT("STOPPING THE BLEEDING"):TEXT("GETTING THEM UP");Part=R->Recovery;C=Quick?Red:Amber;
    }
    else if(const auto* Low=R->CanReach()){
        const bool Own=R->CrewId&&Low->CrewId==R->CrewId;Button=E;Verb=Own?TEXT("HOLD TO HELP THEM UP"):TEXT("HOLD TO HELP A STRANGER UP");What=R->Has(Physic::Spike)?TEXT("heart spike"):TEXT("by hand, five seconds");C=Amber;
    }
    else if(R->HookReady&&R->HookKind==Claw::Friend&&!R->Roped()&&R->ReelCooldown<=0){Button=Key(TEXT("X"),TEXT("LEFT"));Verb=TEXT("PULL THEM TO YOU");C=Amber;}
    else if(const auto* Load=R->Carries();Load&&Load->State==ALoose::Held){Button=Key(TEXT("LMB"),TEXT("R2"));Verb=TEXT("HURL IT");What=Room(Load->Sort().Name);C=Red;}
    else if(R->Clings()){
        Button=Key(TEXT("SPACE"),TEXT("A"));Verb=TEXT("LEAP OFF");What=R->Magazine>0?TEXT("open the hand and you drop"):TEXT("no hand free to load");Part=R->Stamina/100;C=R->Stamina<30?Red:Amber;
    }
    else if(R->ChainKind==Claw::Wall){Button=Key(TEXT("X"),TEXT("LEFT"));Verb=TEXT("KEEP HOLDING IT AND YOU HANG THERE");C=Amber;}
    else if(R->Lift>0&&DW::Hatch(R->LiftHere())){Verb=Out(R->LiftHere()).Runs;What=TEXT("stay on your knees");Part=1-R->Lift/4;C=Amber;}
    else if(R->Lift>0){Verb=Out(R->LiftHere()).Runs;What=FString::Printf(TEXT("%.1f"),R->Lift);Part=1-R->Lift/10;C=Amber;}
    else if(R->Digging)return;
    else if(auto* Host=R->Disconnectable()){Button=E;Verb=TEXT("CUT THE WIRE");What=Room(Reclaim::Identity(Host->Mind));C=Verdigris;}
    else if(R->PostHere()>=0){Button=E;Verb=TEXT("TUNE THE DISTRESS CALL");What=TEXT("1 coil");}
    else if(R->TaleHere()){const auto& L=Tale::Of(R->ContractId);if(R->Reading>0)Part=R->Reading;else Button=E;Verb=L.Verb;What=L.Thing;C=Amber;}
    else if(R->LiftFirst(Box)){
        const int32 i=R->LiftHere();
        if(DW::Hatch(i)&&!R->HasKey()){Verb=TEXT("LOCKED");What=TEXT("it takes a porter's key");C=Muted;}
        else if(DW::Hatch(i)){Button=E;Verb=Out(i).Call;What=TEXT("four seconds, one key, no noise");C=Amber;}
        else if(State&&!State->Open(i)){Verb=TEXT("NO POWER");What=Clock(State->OpensIn(i));C=Muted;}
        else{Button=E;Verb=Out(i).Call;What=TEXT("ten seconds, and loud");C=Amber;}
    }
    else if(Box&&Eye.Pitch<40&&!R->Zoom&&!R->Tending&&R->Inspect<.1f&&R->Reload<=0&&R->RecentShot<=0){
        const FString Name=Room(Box->Label());
        if(Box->Person()){Button=E;Verb=TEXT("TAKE THEM WITH YOU");What=Room(Reclaim::Identity(Box->Tier-6));C=Verdigris;}
        else if(!R->Fits(Box)){Verb=TEXT("PACK FULL");What=Name;C=Muted;}
        else{Button=E;Verb=!Box->Left&&!R->Room()?TEXT("SWAP"):TEXT("SEARCH");What=Name;}
    }
    if(Verb.IsEmpty()&&R->Calls){Button=Key(TEXT("N"),TEXT("RIGHT"));Verb=TEXT("RING BACK");What=TEXT("and nobody shoots first");C=Verdigris;}
    // Nothing within reach of the hand. But the chain has longer arms.
    if(Verb.IsEmpty()&&R->HookReady&&R->HookKind>=Claw::Goods&&!R->Roped()&&R->ReelCooldown<=0&&!R->Zoom&&!R->Tending&&R->RecentShot<=0){
        Button=Key(TEXT("X"),TEXT("LEFT"));C=Red;
        if(R->HookKind==Claw::Goods)Verb=TEXT("TEAR IT OPEN");else if(R->HookThing>=0){Verb=TEXT("PULL");What=Room(Loose::Kind(R->HookThing).Name);}
    }
    const float X=W*.5f,Y=H*.5f+(Thumbs?92:126);
    if(!Verb.IsEmpty()){
        const float Cap1=Button.IsEmpty()||Thumbs?0:FMath::Max(24.f,Wide(Button,16,Strong)+12)+10,A=Wide(Verb,20,Strong,.03f),B=What.IsEmpty()?0:Wide(What,19,Plain)+12,Long=Cap1+A+B;float U=X-Long*.5f;
        Pen.Smudge(U-4,Y-13,Long+8,26,24,Tone(Dark,.52f));
        if(Cap1>0){Cap(Button,U,Y);U+=Cap1;}
        Pen.Say(Verb,U,Y,20,Tone(C),Strong,-1,.03f);if(B>0)Pen.Say(What,U+A+12,Y,19,Tone(Bone,.88f),Plain);
        if(Box&&Box->Medals.Num()&&B>0&&What==Room(Box->Label())){const auto Coin=Badge::FBadge::Of(Box->Medals[0]);if(Coin.Real())Badge::Draw(Pen,Coin.Look,U+A+B+16,Y,11);}
        if(Part>=0){Pen.Bar(X-120,Y+22,240,4,Tone(Dark,.6f));Pen.Bar(X-120,Y+22,240*FMath::Clamp(Part,0.f,1.f),4,Tone(C));}
    }
    if(Me->NoticeTime>0&&!Me->Notice.IsEmpty()){
        const float A=FMath::Min(1.f,Me->NoticeTime*2.5f),Long=Wide(Me->Notice,19,Typed),V=Y+(Verb.IsEmpty()?0:Part>=0?52:38);
        Pen.Smudge(X-Long*.5f-4,V-11,Long+8,22,22,Tone(Dark,.60f*A));Pen.Say(Me->Notice,X,V,19,Tone(Bone,A),Typed,0);
    }
}
// A badge has been picked up. It gets a moment of its own: nothing else in a pack belongs to somebody by name.
void FSheet::Medal(){
    const auto B=Me->MedalTime>0?Badge::FBadge::Of(Me->Medal):Badge::FBadge();if(!B.Real()||!Me->Profile)return;
    const float T=4.6f-Me->MedalTime,A=Ease(T*3.5f)*FMath::Min(1.f,Me->MedalTime*1.6f),Q=Thumbs?34.f:42.f,Y=H*.215f+(Face.Banner<6.2f&&!Face.Head.IsEmpty()?92.f:0.f);
    const auto Mine=Me->Profile->Own();const bool Own=B.Kin(Mine)&&B.Number==Mine.Number,Kin=B.Kin(Badge::FBadge::Of(Me->Profile->Founded));
    const FString Head=Own?FString(TEXT("YOUR BADGE")):B.Owner.IsEmpty()?B.Name:B.Owner,Line=Own?FString(TEXT("It is back on your coat.")):Kin?FString(TEXT("One of yours. Bring it home.")):B.Seal<=6?FString(TEXT("Bring it back to them, or keep it.")):FString(TEXT("Somebody is missing it."));
    const float Long=FMath::Max3(Wide(Head,28,Heavy,.02f),Wide(B.Name,16,Strong,.06f),Wide(Line,17,Typed)),X=W*.5f-(2*Q+18+Long)*.5f,U=X+2*Q+18;
    Pen.Smudge(X-6,Y-Q-4,2*Q+Long+36,2*Q+8,40,Tone(Dark,.66f*A));Badge::Draw(Pen,B.Look,X+Q,Y,Q*(1+.22f*FMath::Exp(-7*T)),A,true,FVector2D(-1.1+T*.62,.5));
    Pen.Say(Head,U,Y-22,28,Tone(Bone,A),Heavy,-1,.02f);Pen.Say(B.Name,U,Y+4,16,Tone(Kin||Own?Amber:Muted,A),Strong,-1,.06f);Pen.Say(Line.Left(int32(FMath::Max(0.f,T-.4f)*46)),U,Y+27,17,Tone(Bone,.9f*A),Typed);
}
#include "FieldMend.inl"
#include "FieldStory.inl"
void FSheet::Telegram(){
    Face.Banner+=D;const float T=Face.Banner;if(T>6.2f||Face.Head.IsEmpty())return;
    // It comes in the way a typewriter writes.
    const float A=1-FMath::SmoothStep(5.4f,6.2f,T),X=W*.5f,Y=H*.215f;const int32 n=FMath::FloorToInt32(T*24),m=FMath::FloorToInt32((T-.7f)*34);
    const float Head=Wide(Face.Head,34,TypedStrong),Line=Wide(Face.Line,19,Typed),Long=FMath::Max(Head,Line);
    Pen.Smudge(X-Long*.5f-6,Y-22,Long+12,68,60,Tone(Dark,.66f*A*Ease(T*3)));
    Pen.Say(Face.Head.Left(n),X-Head*.5f,Y,34,Tone(Bone,A),TypedStrong);
    if(m>0)Pen.Say(Face.Line.Left(m),X-Line*.5f,Y+34,19,Tone(Amber,A),Typed);
}
void FSheet::Boss(){
    // Six strings instead of a bar. What is torn hangs down, and while she winds the way to her crank is open.
    for(TActorIterator<AVielle> I(R->GetWorld());I;++I){
        if(I->Hull<=0||I->Act==AVielle::Asleep||FVector::Dist2D(I->GetActorLocation(),At)>3600||!(I->Chasing||I->Jam>0||I->Hull<AVielle::Whole))continue;
        const float X=W*.5f,Y=98,Long=300,Part=FMath::Clamp(I->Hull/AVielle::Whole,0.f,1.f);const bool Open=I->Jam>0||I->Act==AVielle::Wind;
        Pen.Smudge(X-Long*.5f,Y-12,Long,52,30,Tone(Dark,.42f));Pen.Say(TEXT("THE VIELLE"),X-Long*.5f,Y,19,Tone(Bone),Strong,-1,.06f);
        Pen.Say(I->Jam>0?TEXT("UNWOUND"):Open?TEXT("SHOOT THE CRANK"):TEXT(""),X+Long*.5f,Y,18,Tone(Verdigris),Strong,1);
        for(int32 k=0;k<6;k++){
            const float V=Y+17+k*4.2f;const bool Taut=I->Holding>>k&1;const float Shiver=Taut&&I->Chasing?.7f*FMath::Sin(float(Face.Last)*(61+7*k)):0;
            if(Taut)Pen.Line(X-Long*.5f,V+Shiver,X+Long*.5f,V-Shiver,1.1f,Tone(Red,.55f+.45f*Part));
            else{Pen.Line(X-Long*.5f,V,X-Long*.5f+26,V+5,1.1f,Tone(Muted,.6f));Pen.Line(X+Long*.5f,V,X+Long*.5f-34,V+4,1.1f,Tone(Muted,.6f));}
        }
        return;
    }
    for(TActorIterator<ASentry> I(R->GetWorld());I;++I){
        if(I->Hull<=0||I->Grade!=3||FVector::Dist2D(I->GetActorLocation(),At)>4850||!(I->Chasing||I->Hull<1070))continue;
        const float Part=FMath::Clamp(I->Hull/1080.f,0.f,1.f),X=W*.5f,Y=98,Long=390;const bool Jammed=I->Jam>0;
        Pen.Smudge(X-Long*.5f,Y-12,Long,34,30,Tone(Dark,.42f));
        Pen.Say(TEXT("THE BELLMOTHER"),X-Long*.5f,Y,19,Tone(Bone),Strong,-1,.06f);
        Pen.Say(Jammed?TEXT("JAMMED"):I->Plume>0?TEXT("FIRE"):I->Charge>0?(I->Mode?TEXT("JUMP"):TEXT("MOVE")):I->Hull<540?TEXT("FURIOUS"):TEXT(""),X+Long*.5f,Y,18,Tone(Jammed?Verdigris:Amber),Strong,1);
        Pen.Bar(X-Long*.5f,Y+16,Long,4,Tone(Dark,.7f));Pen.Bar(X-Long*.5f,Y+16,Long*Part,4,Tone(Jammed?Verdigris:Red));break;
    }
}
void FSheet::Hints(){
    // Only at the very beginning, and only for people who are new.
    if(Thumbs||Me->Profile->Runs>3||(Face.Hints-=D)<=0||R->Digging||R->Zoom||R->RecentShot>0||R->Fading>0||Face.Banner<5)return;
    static const TCHAR* Board[][2]={{TEXT("SHIFT"),TEXT("sprint")},{TEXT("C"),TEXT("slide")},{TEXT("ALT"),TEXT("roll")},{TEXT("E"),TEXT("search")},{TEXT("F"),TEXT("mend, held: pick")},{TEXT("L"),TEXT("lamp")},{TEXT("H"),TEXT("gun away")},{TEXT("X"),TEXT("chain")},{TEXT("N"),TEXT("bell: no harm")},{TEXT("M"),TEXT("plan")},{TEXT("TAB"),TEXT("pack")}};
    static const TCHAR* Stick[][2]={{TEXT("L3"),TEXT("sprint")},{TEXT("R3"),TEXT("slide")},{TEXT("CIRCLE"),TEXT("roll")},{TEXT("SQUARE"),TEXT("search")},{TEXT("UP"),TEXT("mend, held: pick")},{TEXT("RIGHT"),TEXT("lamp")},{TEXT("TRIANGLE"),TEXT("held: gun away")},{TEXT("LEFT"),TEXT("chain")},{TEXT("RIGHT"),TEXT("held: bell")},{TEXT("SELECT"),TEXT("plan")},{TEXT("DOWN"),TEXT("view")}};
    constexpr int32 Num=int32(UE_ARRAY_COUNT(Board));
    const auto& List=Me->Pad?Stick:Board;const float A=FMath::Min(1.f,Face.Hints/2);
    auto Long=[&](int32 From,int32 To){float All=0;for(int32 i=From;i<To;i++)All+=FMath::Max(21.f,Wide(List[i][0],14,Strong)+10.5f)+7+Wide(List[i][1],16,Plain)+20;return All;};
    // One line between the health and the gun, two where the screen is too narrow for that.
    const int32 Each=Long(0,Num)>Rx-Lx-736?(Num+1)/2:Num;
    for(int32 From=0;From<Num;From+=Each){
        const int32 To=FMath::Min(Num,From+Each);const float V=H-26-(To<Num?25:0);float U=(Lx+566+Rx-170-Long(From,To))*.5f+10;
        for(int32 i=From;i<To;i++){U+=Cap(List[i][0],U,V,.85f*A,14)+7;U+=Pen.Say(List[i][1],U,V,16,Tone(Bone,.75f*A),Plain)+20;}
    }
}
void FSheet::Bag(){
    const int32 n=R->Things.Num(),Rows=FMath::Max(R->Capacity,n);const float Row=FMath::Min(44.f,(H-372)/FMath::Max(1,Rows)),Long=600,X=W*.5f-Long*.5f,Tall=Row*Rows+228;float Y=FMath::Max(96.f,(H-Tall)*.5f);
    Pen.Bar(X-26,Y-34,Long+52,Tall+16,Tone(Dark,.86f));Pen.Frame(X-26,Y-34,Long+52,Tall+16,1.4f,Tone(Bone,.28f));
    Pen.Say(TEXT("PACK"),X,Y,28,Tone(Bone),Strong,-1,.05f);Pen.Say(FString::Printf(TEXT("%d / %d"),R->Cargo,R->Capacity),X+84,Y,24,Tone(R->Cargo>=R->Capacity?Amber:Muted),Plain);
    const float Sum=Pen.Say(FString::Printf(TEXT("%d SCRIP"),R->Value),X+Long,Y,24,Tone(Amber),Strong,1);
    // What it weighs. Up to the first mark nobody feels it.
    {
        const float Kilos=R->Load(),Bw=150,U=X+Long-Sum-24-Bw,Part=FMath::Clamp(Kilos/Strain::Heavy,0.f,1.f),First=Strain::Light/Strain::Heavy;const bool Drags=Kilos>Strain::Light;
        Pen.Bar(U,Y+7,Bw,4,Tone(Bone,.14f));Pen.Bar(U,Y+7,Bw*Part,4,Tone(!Drags?Bone:R->Burden()>.6f?Red:Amber));Pen.Bar(U+Bw*First-.8f,Y+4,1.6f,10,Tone(Bone,.7f));
        Pen.Say(FString::Printf(TEXT("%.1f KG"),Kilos),U,Y-6,17,Tone(Drags?Amber:Bone),Strong,-1,.03f);if(Drags)Pen.Say(FString::Printf(TEXT("%.0f%% slower"),16*R->Burden()),U+Bw,Y-6,14,Tone(Amber),Typed,1);
    }
    Y+=24;Pen.Bar(X,Y,Long,1.4f,Tone(Bone,.45f));Y+=8+Row*.5f;const int32 Safe=Strain::Pocket(R->Things);
    for(int32 i=0;i<Rows;i++,Y+=Row){
        if(i>=n){Pen.Frame(X,Y-Row*.5f+3,Long,Row-6,1,Tone(Bone,.10f));continue;}
        const auto& T=Haul::Thing(R->Things[i]);const int32 C=Haul::Colour(T.Rank);const bool Two=Row>36;
        Pen.Fade(X,Y-Row*.5f+3,Long*.6f,Row-6,Tone(C,.16f),Tone(C,0));Pen.Bar(X,Y-Row*.5f+3,3,Row-6,Tone(C));
        const float Said=Pen.Say(T.Name,X+16,Two?Y-8:Y,20,Tone(Bone),Plain);if(i==Safe)Pen.Say(TEXT("SEWN IN"),X+16+Said+12,(Two?Y-8:Y)+1,14,Tone(Verdigris),Strong,-1,.08f);if(Two)Pen.Say(T.Line,X+16,Y+10,14,Tone(Muted,.95f),Typed);
        const float Worth=Pen.Say(FString::FromInt(T.Worth),X+Long-8,Y,20,Tone(C),Strong,1),Name=Pen.Say(Haul::Rank(T.Rank),X+Long-22-FMath::Max(Worth,30.f),Y,14,Tone(C,.75f),Plain,1,.08f);
        const float Kilos=Strain::Weight(R->Things[i]);Pen.Say(FString::Printf(TEXT("%.1f kg"),Kilos),X+Long-36-FMath::Max(Worth,30.f)-FMath::Max(Name,56.f),Y,14,Tone(Kilos>=2?Amber:Muted,.9f),Plain,1);
    }
    Y+=6-Row*.5f;Pen.Bar(X,Y,Long,1.4f,Tone(Bone,.45f));Y+=24;
    const bool Met=R->MetGoal();Pen.Say(Front::Task(R->ContractId),X,Y,17,Tone(Met?Verdigris:Bone),Typed);Pen.Say(Met?TEXT("DONE"):FString::Printf(TEXT("%d DOWN"),R->Kills),X+Long,Y,17,Tone(Met?Verdigris:Muted),Strong,1);Y+=25;
    Pen.Say(R->Carried?FString::Printf(TEXT("With you: %s"),*Reclaim::Names(R->Carried)):FString::Printf(TEXT("%d of the nine are home."),Reclaim::Count(Me->Profile->Freed)),X,Y,17,Tone(R->Carried?Verdigris:Muted),Typed);
    Satchel(X,Y+42,Long);
}
void FSheet::Plan(){
    Pen.Bar(0,0,W,H,Tone(Dark,.86f));
    const bool Upper=Site::Hospital&&At.Z>400;
    double X0=-11500,Y0=-11500,X1=11500,Y1=11500;
    if(Site::Hospital){X0=Y0=1e9;X1=Y1=-1e9;for(const auto& Q:Site::Rooms){X0=FMath::Min(X0,Q.X0);Y0=FMath::Min(Y0,Q.Y0);X1=FMath::Max(X1,Q.X1);Y1=FMath::Max(Y1,Q.Y1);}}
    // In the hospital the long side lies across the sheet and north is up. The street has north along X.
    const double Long=Site::Hospital?X1-X0:Y1-Y0,Tall=Site::Hospital?Y1-Y0:X1-X0,K=FMath::Min((W-150)/Long,(H-206)/Tall);
    const double Cx=W*.5,Cy=H*.5+14;
    auto P=[&](const FVector& V){return Site::Hospital?FVector2D(Cx+(V.X-(X0+X1)*.5)*K,Cy+(V.Y-(Y0+Y1)*.5)*K):FVector2D(Cx+V.Y*K,Cy-V.X*K);};
    Pen.Say(Site::Hospital?TEXT("SAINT CECILIA"):TEXT("CHOIR DISTRICT"),Thumbs?330:75,40,26,Tone(Bone),Strong,-1,.06f);
    Pen.Say(!Site::Hospital?TEXT("street level"):Upper?TEXT("upper floor"):TEXT("ground floor"),Thumbs?330:75,66,18,Tone(Amber),Typed);
    if(Site::Hospital){
        auto Floor=[&](const Site::FRoom& Q){return Upper?Q.Z1>520&&(Q.Z0>300||Q.Z1>620):Q.Z0<300;};
        // The other floor lies faintly under this one, so nobody has to remember where the stairs come out.
        for(const auto& Q:Site::Rooms)if(!Floor(Q)){const auto A=P(FVector(Q.X0,Q.Y0,0)),B=P(FVector(Q.X1,Q.Y1,0));Pen.Frame(float(A.X),float(A.Y),float(B.X-A.X),float(B.Y-A.Y),1,Tone(Bone,.07f));}
        for(const auto& Q:Site::Rooms)if(Floor(Q)){
            const auto A=P(FVector(Q.X0,Q.Y0,0)),B=P(FVector(Q.X1,Q.Y1,0));const float U=float(A.X),V=float(A.Y),Dx=float(B.X-A.X),Dy=float(B.Y-A.Y);
            const bool Here=&Q==Face.Room;
            Pen.Bar(U,V,Dx,Dy,Tone(Here?Amber:Bone,Here?.20f:Q.Kind==4?.13f:Q.Kind==0?.035f:.075f));Pen.Frame(U,V,Dx,Dy,1.3f,Tone(Bone,Q.Kind==0?.28f:.5f));
        }
        if(const auto* Map=UWalkMap::Of(R);Map&&Map->Ready())for(const auto& Gap:Map->Doorways()){
            if(FMath::Abs(Gap.At.Z-(Upper?540:60))>(Upper?220:240)||Gap.A>=UE_ARRAY_COUNT(Site::Rooms)||Gap.B>=UE_ARRAY_COUNT(Site::Rooms))continue;
            const auto &A=Site::Rooms[Gap.A],&B=Site::Rooms[Gap.B];const auto O=P(Gap.At);
            const bool Along=Gap.At.X>A.X0&&Gap.At.X<A.X1&&Gap.At.X>B.X0&&Gap.At.X<B.X1;                 // the wall runs along X, so the opening is wide there
            const float Dx=float((Along?150:96)*K),Dy=float((Along?96:150)*K);Pen.Bar(float(O.X)-Dx*.5f,float(O.Y)-Dy*.5f,Dx,Dy,Tone(0xB8B2A4,.92f));
        }
        for(const auto& Q:Site::Rooms)if(Floor(Q)){
            const FString Name=Nice(Q.Name);auto O=P(FVector((Q.X0+Q.X1)*.5,(Q.Y0+Q.Y1)*.5,0));const float Dx=float((Q.X1-Q.X0)*K)-6,Dy=float((Q.Y1-Q.Y0)*K);
            // A sign in the same room pushes the name to the side that is free.
            for(int32 i=0,n=DW::Exits();i<n+3;i++){const FVector T=i<n?DW::Exit(i+1):Airwave::Tower(i-n);if(T.X<Q.X0||T.X>Q.X1||T.Y<Q.Y0||T.Y>Q.Y1||(i>=n&&(R->Stations&(1<<(i-n)))))continue;const auto Z=P(T);if(FMath::Abs(Z.Y-O.Y)<30&&FMath::Abs(Z.X-O.X)<90)O.Y+=(Z.Y<O.Y?1:-1)*FMath::Min(Dy*.5-12,34.);}
            for(float Size:{15.f,13.f,11.f})if(Wide(Name,Size,Plain)<Dx&&Dy>Size+2){Pen.Say(Name,float(O.X),float(O.Y),Size,Tone(Bone,&Q==Face.Room?.95f:.55f),Plain,0);break;}
        }
    }else for(int32 i=-5;i<=5;i++){const double C=i*2100*K,E=10500*K;Pen.Line(float(Cx+C),float(Cy-E),float(Cx+C),float(Cy+E),1,Tone(Bone,.14f));Pen.Line(float(Cx-E),float(Cy+C),float(Cx+E),float(Cy+C),1,Tone(Bone,.14f));}
    for(int32 i=0;i<3;i++)if(!(R->Stations&(1<<i))){const auto O=P(Airwave::Tower(i));Pen.Ring(float(O.X),float(O.Y),3.4f,5,0,2*PI,Tone(Bone,.85f));Pen.Disc(float(O.X),float(O.Y),1.7f,Tone(Bone,.85f));}
    if(!Site::Hospital){
        for(TActorIterator<ABoxCache> I(R->GetWorld());I;++I)if(!I->Bare){const auto O=P(I->GetActorLocation());Pen.Diamond(float(O.X),float(O.Y),3.2f,0,Tone(Amber,.8f));}
        for(TActorIterator<ASentry> I(R->GetWorld());I;++I)if(I->Hull>0&&(R->Scan>0||I->Grade==2||I->Grade==3)){const auto O=P(I->GetActorLocation());Pen.Disc(float(O.X),float(O.Y),I->Grade==3?7.f:4.f,Tone(Red));}
    }
    for(int32 i=1;i<=DW::Louds();i++){
        const auto O=P(DW::Exit(i));const bool Up=!State||State->Open(i);
        Lift(i,float(O.X),float(O.Y),17,1);Pen.Say(Way(i),float(O.X)+16,float(O.Y)-6,17,Tone(Up?Amber:Bone,Up?1.f:.7f),Strong);
        Pen.Say(Up?FString(TEXT("has power")):FString(TEXT("wakes in "))+Clock(State->OpensIn(i)),float(O.X)+16,float(O.Y)+11,15,Tone(Up?Amber:Muted),Typed);
    }
    for(int32 i=DW::Louds()+1;i<=DW::Exits();i++){
        const auto O=P(DW::Exit(i));const bool Can=R->HasKey();Lift(i,float(O.X),float(O.Y),13,Upper?.45f:1.f);
        Pen.Say(Way(i),float(O.X)+14,float(O.Y)-(Can?6:0),14,Tone(Can?Amber:Bone,(Can?1.f:.55f)*(Upper?.5f:1.f)),Strong);if(Can)Pen.Say(TEXT("you have the key"),float(O.X)+14,float(O.Y)+9,14,Tone(Amber,Upper?.5f:1.f),Typed);
    }
    if(FVector Told;!R->Learned&&R->TaleSpot(Told)){
        const bool Same=(Told.Z>400)==Upper;const auto O=P(Told);const FString Name=FString(Tale::Of(R->ContractId).Thing).ToUpper();
        Pen.Diamond(float(O.X),float(O.Y),8,Same?0:1.8f,Tone(Amber));Pen.Say(Name,float(O.X)+14,float(O.Y)-(Same?0:6),16,Tone(Amber),Strong);if(!Same)Pen.Say(Upper?TEXT("one floor down"):TEXT("one floor up"),float(O.X)+14,float(O.Y)+10,14,Tone(Muted),Typed);
    }
    if(Me->PingTime>0){const auto O=P(Me->PingPoint);Pen.Diamond(float(O.X),float(O.Y),8,2,Tone(Verdigris));}
    auto Person=[&](const FVector& V,double Yaw,const FLinearColor& C,float Size){
        const auto O=P(V);const double T=FMath::DegreesToRadians(Site::Hospital?Yaw:Yaw-90);const FVector2D F(FMath::Cos(T),FMath::Sin(T)),N(-F.Y,F.X);
        const FVector2D B[4]={O+F*(Size*1.25+2),O+N*(Size*.8+2)-F*(Size*.8+2),O-F*(Size*.4+1),O-N*(Size*.8+2)-F*(Size*.8+2)};for(int32 i:{0,2}){const FVector2D T3[3]={B[0],i?B[2]:B[1],i?B[3]:B[2]};Pen.Shape(T3,3,Tone(Dark,.9f));}
        const FVector2D A[4]={O+F*(Size*1.25),O+N*(Size*.8)-F*(Size*.8),O-F*(Size*.4),O-N*(Size*.8)-F*(Size*.8)};for(int32 i:{0,2}){const FVector2D T3[3]={A[0],i?A[2]:A[1],i?A[3]:A[2]};Pen.Shape(T3,3,C);}
    };
    TArray<FVector2D,TInlineAllocator<4>> Said;
    for(TActorIterator<ARunner> I(R->GetWorld());I;++I)if(*I!=R&&I->Active&&R->CrewId&&I->CrewId==R->CrewId){
        const auto O=P(I->GetActorLocation());const FLinearColor C=Tone(I->Fading>0?Red:Amber);Person(I->GetActorLocation(),I->GetActorRotation().Yaw,C,7);
        FVector2D N(O.X,O.Y-18);for(const auto& T:Said)if(FMath::Abs(T.X-N.X)<70&&FMath::Abs(T.Y-N.Y)<16)N.Y=T.Y-17;Said.Add(N);
        Pen.Say(Named(*I,TEXT("Mate")),float(N.X),float(N.Y),15,C,Strong,0);
    }
    Person(At,Eye.Yaw,Tone(0xFFFFFF),10);
}
// Before the run: the crew in front of the camera. Who they are, what they carry, whether they are ready, and where they are about to go.
void FSheet::Line(){
    const float Left=Lineup::Left(R),Age=R->Standing,Out=FMath::Clamp(Left/Lineup::Dims,0.f,1.f),A=Ease((Age-.55f)/.8f)*Out;
    Pen.Bar(0,0,W,H,Tone(0x020303,FMath::Max(1-Ease((Age-.1f)/1.1f),1-Out)));
    Pen.Fade(0,0,W,H*.24f,Tone(Dark,.84f*A),Tone(Dark,0),true);Pen.Fade(0,H*.70f,W,H*.30f,Tone(Dark,0),Tone(Dark,.94f*A),true);
    // Under whose badge one goes in: one's own, a friend's, or that of the crew. Whoever has lost theirs stands there with a tin disc.
    const float Top=54,Coin=Thumbs?30.f:36.f;const bool Lent=!R->Emblem.Real()&&Me->Profile;const auto Ours=Lent?Me->Profile->Own():R->Emblem;const auto& Old=Post::Of(R->CrewId);const float Nx=44+2*Coin+18;
    if(R->Emblem.Real())Badge::Draw(Pen,Ours.Look,44+Coin,Top+15,Coin,A,true,FVector2D(-.9+Age*.12,.55));else Badge::Blank(Pen,44+Coin,Top+15,Coin,A);
    {const FString Whose=Ours.Real()?Ours.Name:FString(Old.Name);float Z=38;while(Z>18&&Wide(Whose,Z,Heavy,.03f)>W*.5f-Nx-90)Z-=1;Pen.Say(Whose,Nx,Top,Z,Tone(Bone,A),Heavy,-1,.03f);Pen.Say(R->Emblem.Real()||!Ours.Real()?Ours.Real()?Ours.Motto:FString(Old.Motto):FString(TEXT("Your badge is still in there.")),Nx,Top+36,18,Tone(R->Emblem.Real()?Muted:Red,A),Typed);}
    const auto* In=Site::Hospital?Site::RoomAt(At):nullptr;
    Pen.Say(In?Nice(In->Name).ToUpper():FString(TEXT("THE DISTRICT")),Rx,Top,30,Tone(Amber,A),Strong,1,.06f);
    const float B=A*Ease((Age-1.6f)/.8f);
    Pen.Say(Site::Hospital?TEXT("Six crews go in tonight."):TEXT("Six crews go out tonight."),Rx,Top+34,17,Tone(Bone,B),Typed,1);
    Pen.Wrap(Front::Task(R->ContractId),Rx,Top+62,17,22,270,Tone(Muted,B),Typed,1);
    // Everybody under their own feet. The computer is called what it is.
    const float Unit=W*.5f/Lens,Y=H-(Thumbs?150:128);int32 Here=0;bool All=true;
    for(TActorIterator<ARunner> I(R->GetWorld());I;++I){
        if(!I->Active||I->CrewId!=R->CrewId)continue;
        Here++;const bool Self=*I==R;if(!Self)All&=I->SaidReady;
        const FVector To=Eye.UnrotateVector(I->GetActorLocation()-Cam);if(To.X<40)continue;
        const float U=W*.5f+float(To.Y/To.X)*Unit,C=A*(1-FMath::SmoothStep(W*.40f,W*.48f,FMath::Abs(U-W*.5f)));if(C<=.01f)continue;
        const FString Name=Self?FString(TEXT("YOU")):Named(*I,I->GetPlayerState()?I->GetPlayerState()->GetPlayerName().ToUpper():FString(TEXT("MATE")));
        if(I->Emblem.Real())Badge::Draw(Pen,I->Emblem.Look,U-Wide(Name,28,Strong,.04f)*.5f-20,Y,13,C);
        Pen.Say(Name,U,Y,28,Tone(Self?Amber:Bone,C),Strong,0,.04f);Pen.Say(Arsenal::Name(I->GunId()),U,Y+25,17,Tone(Bone,.72f*C),Plain,0,.06f);
        if(I->Alias)Pen.Say(I->Emblem.Seal>6?FString::Printf(TEXT("COMPUTER   NUMBER %d"),I->Emblem.Number):FString(TEXT("COMPUTER")),U,Y-27,13,Tone(Muted,.85f*C),Plain,0,.16f);
        const bool Set=I->SaidReady;const FString Word=Set?TEXT("READY"):I->Alias?TEXT("COMING IN"):TEXT("NOT READY");const float Long=Wide(Word,16,Strong,.10f);
        Pen.Diamond(U-Long*.5f-13,Y+50,5,Set?0:1.4f,Tone(Set?Verdigris:Muted,C));Pen.Say(Word,U+3,Y+50,16,Tone(Set?Verdigris:Muted,C),Strong,0,.10f);
    }
    // The clock in the middle, and what one can do until it has run down.
    const int32 Many=FMath::CeilToInt32(Left);const float Beat=Many-Left,Big=Left<3.5f?1+.18f*FMath::Square(1-FMath::Min(1.f,Beat*2.6f)):1;
    Pen.Say(TEXT("SETTING OFF IN"),W*.5f,Top-14,15,Tone(Muted,A),Strong,0,.16f);Pen.Say(FString::FromInt(Many),W*.5f,Top+22,46*Big,Tone(Left<3.5f?Amber:Bone,A),Heavy,0);
    if(!Thumbs){
        float X=W*.5f-(R->SaidReady?150:200);const float V=H-30;
        if(!R->SaidReady){X+=Cap(Key(TEXT("E"),TEXT("A")),X,V,A)+9;X+=Pen.Say(TEXT("READY"),X,V,17,Tone(Bone,A),Plain,-1,.05f)+30;}
        else if(!All||Here<ARaidState::Full)X+=Pen.Say(TEXT("WAITING FOR THE OTHERS"),X,V,16,Tone(Verdigris,A),Plain,-1,.05f)+30;
        X+=Cap(Key(TEXT("1 - 7"),TEXT("Y")),X,V,A)+9;X+=Pen.Say(TEXT("ANOTHER GUN"),X,V,17,Tone(Bone,A),Plain,-1,.05f)+30;
        X+=Cap(Key(TEXT("ESC"),TEXT("B")),X,V,A)+9;Pen.Say(TEXT("GO HOME"),X,V,17,Tone(Bone,A),Plain,-1,.05f);
    }
    else if(!R->SaidReady)Pen.Say(TEXT("TAP WHEN YOU ARE READY"),W*.5f,H-30,18,Tone(Bone,A),Strong,0,.05f);
    else if(!All||Here<ARaidState::Full)Pen.Say(TEXT("WAITING FOR THE OTHERS"),W*.5f,H-30,17,Tone(Verdigris,A),Plain,0,.05f);
    Pen.Flush();
}
void FSheet::Draw(){
    if(R->Practises()){Edges();Aim();Gun();Drill();Pen.Flush();return;}
    Start();
    if(Me->ShowMap&&R->Fading<=0){Plan();Compass(1);Times();Vital(1);Pen.Flush();return;}
    // The first seconds: out of the dark, and then one thing after the other instead of everything at once.
    const float Since=R->Landed;auto From=[Since](float When){return Since>7?1.f:Ease((Since-When)/.9f);};
    if(Since<1.8f)Pen.Bar(0,0,W,H,Tone(0x020303,1-Ease((Since-.12f)/1.6f)));
    Edges();Blows();if(!Me->ShowMap&&!Me->ShowBag&&R->Fading<=0)Watched();
    if(Me->ShowBag&&R->Fading<=0){Compass(1);Times();Bag();Pen.Flush();return;}
    const bool Down=R->Fading>0;
    Pen.Dim=From(1.f);World();Aim();
    Pen.Dim=From(2.6f);Compass(R->Zoom?.45f:1);Times();Pen.Dim=1;Boss();
    if(!Down){Pen.Dim=From(3.2f);Contract();Pen.Dim=From(1.7f);Vital(1);Gun();Pen.Dim=1;Found();Search();}
    Pen.Dim=From(2.1f);Crew();Pen.Dim=1;if(Face.Wheel<=0)Prompt();Fallen();Busy();Wheel();Telegram();Medal();Paper();Whisper();Pen.Dim=From(4.f);Hints();Pen.Dim=1;
    Pen.Flush();
}
}
void ARelayHUD::Field(ARunner* R){
    if(!Face.IsValid())Face=MakeShared<FFieldFace>();
    const double Now=GetWorld()->GetTimeSeconds();const float Step=Face->Last<0?0.f:float(FMath::Clamp(Now-Face->Last,0.,.1));
    auto* Camera=Pilot->PlayerCameraManager.Get();if(!Camera)return;
    const bool Thumbs=Pilot->Thumbs;
    FSheet Sheet{Pilot,R,*Face,ARaidState::Of(this)};
    Sheet.Pen.Canvas=Canvas;Sheet.Pen.Base=FontDW;Sheet.Pen.S=S;Sheet.W=W;Sheet.H=H;Sheet.D=Step;Sheet.Thumbs=Thumbs;
    Sheet.Lx=Thumbs?W*.30f:44;Sheet.Rx=W-44;Sheet.By=H-(Thumbs?26:40);
    Sheet.Cam=Camera->GetCameraLocation();Sheet.Eye=Camera->GetCameraRotation();Sheet.Lens=FMath::Tan(FMath::DegreesToRadians(.5f*Camera->GetFOVAngle()));Sheet.At=R->GetActorLocation();
    // The long rifle's tube lies under everything else.
    if(R->GunId()==2&&!R->ThirdPerson&&R->Feel.ViewAim>.86f&&!R->IsRolling()&&!Pilot->ShowMap)Scope(FMath::SmoothStep(.86f,.98f,R->Feel.ViewAim));
    if(R->Waits())Sheet.Line();
    else if(R->Rides){
        // On the way out there is nothing left to read. One looks back, and then it gets dark.
        const float Black=Ferry::Dark(R->Rides&7,R->Rides>>3,R->RideAge);if(Black>.001f)Sheet.Pen.Bar(0,0,W,H,Tone(0x020303,Black));Sheet.Pen.Flush();
    }else Sheet.Draw();
    Face->Last=Now;
}
