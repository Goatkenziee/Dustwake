#include "Earshot.h"
#include "Relay.h"
#include "Camera/PlayerCameraManager.h"
// The sound room. Everything that has a voice in this game stands on a shelf here and can be asked for a few words,
// in the open, in a corridor, in a ward, in the warehouse or in a padded cell.
using namespace Foundry;
namespace Ear {
static const FExhibit Things[]={
    {TEXT("CINDER"),TEXT("Four rounds and a fresh magazine."),0},{TEXT("VESPERS"),TEXT("Nine balls at once, and the pump."),0},{TEXT("KNELL"),TEXT("The long rifle. One round, one bolt."),0},
    {TEXT("TIMMY II"),TEXT("The guards carry its older brother."),0},{TEXT("WREN"),TEXT("Small, fast, and never far from you."),0},{TEXT("RUSH-9"),TEXT("Copper in the chamber: it hurries."),0},{TEXT("OXIDE"),TEXT("The green one. The line hangs in the air, then six vents open."),0},
    {TEXT("RIPSAW-9"),TEXT("It was a sewing machine. The wheel runs on when you stop."),0},{TEXT("TOCSIN"),TEXT("Every round lets the tower clock fall on by two teeth."),0},{TEXT("LITANY"),TEXT("Six chambers. The drum counts them for you."),0},{TEXT("PRISM"),TEXT("A signal lamp. One word for the room, then one down the street."),0},
    {TEXT("VIGIL"),TEXT("A lever out of a signal box. The bell says: line clear."),0},{TEXT("HARROW"),TEXT("A pile hammer. At the end it has boiled, and screams."),0},{TEXT("COMPLINE"),TEXT("The quiet one. You hear the bolt, not the shot."),0},
    {TEXT("THROW"),TEXT("Three claws, and forty links behind them."),1},{TEXT("LIVE"),TEXT("The red current that runs along it."),1},{TEXT("HAUL"),TEXT("The winch on your arm pulls you there."),1},
    {TEXT("HOST"),TEXT("It hums to itself until it hears you."),2},{TEXT("STOKER"),TEXT("Bellows, and what comes out of them."),2},{TEXT("CARILLON"),TEXT("Bells that walk."),2},{TEXT("BELLMOTHER"),TEXT("You feel her before you hear her."),2},{TEXT("VIELLE"),TEXT("If the music stops, do not move."),2},
    {TEXT("STONE"),TEXT("The court."),3},{TEXT("TILE"),TEXT("Clinics, laundry, the dead house."),3},{TEXT("METAL"),TEXT("Lifts and catwalks."),3},{TEXT("GRATE"),TEXT("The walks above the jars."),3},{TEXT("GLASS"),TEXT("Everybody hears you on this one."),3},{TEXT("WATER"),TEXT("Where the pipes gave up."),3},{TEXT("SNOW"),TEXT("Where the roof did."),3},{TEXT("SAND"),TEXT("Dust and plaster."),3},
    {TEXT("LIFT"),TEXT("The way home, and everybody knows it is moving."),4},{TEXT("JAR"),TEXT("Somebody is in there."),4},{TEXT("LAMP"),TEXT("A tube that is about to die."),4},{TEXT("TUBE POST"),TEXT("It still delivers."),4},{TEXT("PIANO"),TEXT("In the day room. Nobody sits there."),4},{TEXT("RADIO"),TEXT("A dead relay wakes up."),4},{TEXT("DARK"),TEXT("What a room without light has to say."),4},
    {TEXT("HITS"),TEXT("A plate that holds, a plate that breaks, the person behind it. Then the same from the other side."),0},
    {TEXT("KETTLE"),TEXT("It drums before it comes. Count, and step aside."),2},{TEXT("DIAPASON"),TEXT("It draws breath. Then comes one note."),2},
    {TEXT("ROPEWAY"),TEXT("The coal car, over the roofs."),4},{TEXT("PATERNOSTER"),TEXT("The cabins that never stop. Until you call them."),4},{TEXT("HATCH"),TEXT("A key, four seconds, and nobody has heard you."),4},{TEXT("THE BELL"),TEXT("I will not shoot, if you will not."),4},
};
static constexpr int32 Hits=Arsenal::Count+23;                // the seven that came later stand behind it
static_assert(UE_ARRAY_COUNT(Things)==Hits+7,"the sound room counts its stands");
TArrayView<const FExhibit> Shelf(){return MakeArrayView(Things,UE_ARRAY_COUNT(Things));}
const TCHAR* Row(int32 i){static const TCHAR* N[]={TEXT("GUNS"),TEXT("CHAIN"),TEXT("WHAT WALKS IN THERE"),TEXT("FLOORS"),TEXT("THE HOUSE")};return N[FMath::Clamp(i,0,4)];}
const TCHAR* Place(int32 i){static const TCHAR* N[]={TEXT("OUTSIDE"),TEXT("CORRIDOR"),TEXT("WARD"),TEXT("WAREHOUSE"),TEXT("PADDED CELL")};return N[FMath::Clamp(i,0,4)];}
void Stand(ARelayPilot* Me,int32 Where){
    if(!Me||!Me->Hearing)return;
    static const TCHAR* Rooms[]={TEXT("Court"),TEXT("Throat"),TEXT("Ward2"),TEXT("Stacks"),TEXT("QuietRoom")};
    const Site::FRoom* There=nullptr;if(Where>=0&&Where<Places)for(const auto& R:Site::Rooms)if(!FCString::Strcmp(R.Name,Rooms[Where]))There=&R;
    Me->Hearing->Pretend(There);
}
float Show(ARelayPilot* Me,int32 Which){
    auto* H=Of(Me);if(!H||Which<0||Which>=int32(UE_ARRAY_COUNT(Things))||!Me->PlayerCameraManager)return 0;
    H->Clear(.07f);
    const FRotator Face=Me->PlayerCameraManager->GetCameraRotation();const FVector Ahead=FRotator(0,Face.Yaw,0).Vector(),Right=FRotator(0,Face.Yaw,0).RotateVector(FVector::RightVector),E=H->Ear();
    auto At=[&](double Front,double Side,double Up=0){return E+Ahead*Front+Right*Side+FVector(0,0,Up);};
    auto Vary=[](float Much){return FMath::FRandRange(1-Much,1+Much);};
    // In one's own hands, and out there in the room.
    auto Hand=[&](const FSet& Set,float When,float Gain,float Pitch=1,float Wet=.5f){FTone T(Gain,900,Pitch,When);T.Wet=Wet;H->Any(Set,nullptr,T);};
    auto Out=[&](const FSet& Set,const FVector& P,float When,float Gain,float Reach=1500,float Pitch=1){H->Any(Set,&P,FTone(Gain,Reach,Pitch,When));};
    auto Loop=[&](int32 Take,const FVector* P,float When,float Long,float Gain,float Pitch=1,float In=.05f,float Reach=1500){FTone T(Gain,Reach,Pitch,When);T.Loop=true;T.Long=Long;T.In=In;H->Play(Take,P,T);};
    const bool Open=!H->Roofed();const auto* Room=H->Room();const bool Great=Room&&(Room->Kind==2||Room->Style==17);

    if(Which<Arsenal::Count){
        struct FAct{const FSet &Shot,&Air,&Hall,&Nave;float Loud,Tail,Gap;int32 Many;};
        static const FAct Guns[]={{CinderShot,CinderAir,CinderHall,CinderNave,.80f,.74f,.128f,4},{VespersShot,VespersAir,VespersHall,VespersNave,.97f,1.f,.74f,2},{KnellShot,KnellAir,KnellHall,KnellNave,1.f,1.f,1.2f,1},
            {TimmyShot,TimmyAir,TimmyHall,TimmyNave,.76f,.66f,.097f,8},{WrenShot,WrenAir,WrenHall,WrenNave,.76f,.62f,.072f,10},{RushShot,RushAir,RushHall,RushNave,.74f,.60f,.052f,15},{OxideShot,OxideAir,OxideHall,OxideNave,.96f,.95f,.62f,2},
            {ShrikeShot,ShrikeAir,ShrikeHall,ShrikeNave,.75f,.60f,.0612f,14},{TocsinShot,TocsinAir,TocsinHall,TocsinNave,.92f,.92f,.182f,4},{LitanyShot,LitanyAir,LitanyHall,LitanyNave,.96f,.95f,.42f,3},{PrismShot,PrismAir,PrismHall,PrismNave,1.05f,1.1f,1.09f,2},
            {VigilShot,VigilAir,VigilHall,VigilNave,.96f,1.f,.66f,3},{HarrowShot,HarrowAir,HarrowHall,HarrowNave,.86f,.82f,.112f,14},{ComplineShot,ComplineAir,ComplineHall,ComplineNave,.86f,.70f,.25f,5}};
        const auto& G=Guns[Which];
        for(int32 i=0;i<G.Many;i++){
            FTone T(G.Loud*Vary(.03f),900,Vary(.012f),.05f+i*G.Gap,FTone::Guns);T.Wet=.1f;H->Any(G.Shot,nullptr,T);
            const FVector Drop=At(-20,70+FMath::FRandRange(-20.f,30.f),-150);
            if(Which==1){Hand(PumpBack,.30f+i*G.Gap,.42f);Hand(PumpHome,.48f+i*G.Gap,.45f);Out(ShellStone,Drop,.74f+i*G.Gap,.62f,500);}
            else if(Which==6){const FVector Mid=At(700,0);Out(OxideTrail,Mid,.08f+i*G.Gap,1.15f,900);Hand(OxideVent,.22f+i*G.Gap,.72f);}
            else if(Which==9)Hand(LitanyDrum,.08f+i*G.Gap,.62f);
            else if(Which==Arsenal::Lamp)Hand(PrismVent,.16f+i*G.Gap,.60f);
            else Out(CaseStone,Drop,.45f+i*G.Gap+FMath::FRandRange(0.f,.12f),.5f,480,Which==2||Which==8?.8f:1.f);
            if(Which==8)Hand(TocsinTrain,.07f+i*G.Gap,.55f);
            if(Which==Arsenal::Box){Hand(VigilLever,.05f+Arsenal::Lever.Down+i*G.Gap,.56f);Hand(VigilGreen,.07f+Arsenal::Lever.Upped+i*G.Gap,.50f);}
        }
        float Last=.05f+(G.Many-1)*G.Gap;
        if(Which==Arsenal::Hammer){Loop(HarrowRun.First,nullptr,.10f,Last+1.6f,.42f,1.05f,.5f);Hand(HarrowVent,Last+.12f,.80f);Last+=1.3f;}
        // Twice the wide cone. Then the shutter closes, and what comes out is a line.
        if(Which==Arsenal::Lamp){
            for(int32 k=0;k<6;k++)Loop(PrismHum.First,nullptr,Last+1.09f+k*.063f,k<5?.063f:.17f,.62f*(.12f+.88f*FMath::Square((k+1)/6.f)),.52f+.08f*(k+1),.012f);
            Last+=1.58f;FTone T(1.05f,900,1,Last,FTone::Guns);T.Wet=.1f;H->Any(LanceShot,nullptr,T);Hand(PrismVent,Last+.11f,.60f);
        }
        FTone Tail(G.Tail*.58f,900,1,Last+.006f,FTone::Guns);Tail.Wet=.1f;H->Any(Open?G.Air:Great?G.Nave:G.Hall,nullptr,Tail);
        if(Which==2){Hand(RifleUp,Last+.26f,.32f);Hand(RifleBack,Last+.36f,.40f);Hand(RifleHome,Last+.54f,.43f);Hand(RifleDown,Last+.72f,.32f);}
        const float R=Last+1.6f;Hand(MagOut,R,.95f);Hand(Rattle,R+.05f,.35f);Hand(Which==Arsenal::Lamp?PrismCell:MagIn,R+.62f,1.f);Hand(MagTap,R+.80f,.9f);if(Which==Arsenal::Box){Hand(VigilLever,R+1.12f,.9f);Hand(VigilGreen,R+1.50f,.6f);}else{Hand(BoltBack,R+1.12f,.9f);Hand(BoltHome,R+1.21f,1.f);}
        if(Which==6)Hand(OxideCharge,R+1.24f,.42f,1.25f);
        if(Which==7)Hand(ShrikeRun,Last+.10f,.55f);if(Which==9)Hand(LitanyDrum,R+1.26f,.6f);
        return R+2.f;
    }
    if(Which==Hits){
        // As the game plays them: three rounds into the plate, the one that breaks it, two into the coat, the head, down. Then my own plate, twice held and once gone.
        auto* R=Cast<ARunner>(Me->GetPawn());if(!R)return 0;static constexpr int32 Say[]={13,13,13,12,14,14,14,17,11,15,15,16};static constexpr float When[]={.05f,.17f,.29f,.41f,.75f,.87f,.99f,.99f,1.35f,2.7f,3.1f,3.6f};
        // What the server tells a courier comes from the building, and the building is shut while one stands in here. For these twelve its door is open.
        const bool Was=H->Shut;H->Shut=false;for(int32 i=0;i<12;i++)Ear::Note(R,Say[i],When[i]);H->Shut=Was;
        return 5.2f;
    }
    switch(Which-Arsenal::Count){                              // what stands behind the guns
        case 0:{Hand(ChainFire,.05f,1.f);Loop(ChainRun.First,nullptr,.07f,.42f,.8f,1.f,.01f);const FVector P=At(1500,120,200);Out(ChainBite,P,.52f,1.6f,2600);Loop(ChainVolt.First,nullptr,.56f,1.5f,.5f,1,.03f);Hand(ChainSlack,2.1f,.7f);Hand(ChainDrop,2.5f,.7f);Hand(ChainReady,4.f,.6f);return 4.8f;}
        case 1:{Loop(ChainVolt.First,nullptr,.05f,3.6f,.9f,1.f,.2f);for(int i=0;i<5;i++){const FVector P=At(300+i*260,-160+i*70,40);Out(ChainBite,P,.3f+i*.62f,.5f,1200,1.4f);}return 4.f;}
        case 2:{Hand(ChainFire,.05f,1.f);Loop(ChainRun.First,nullptr,.07f,.3f,.8f,1.f,.01f);const FVector P=At(1100,0,250);Out(ChainBite,P,.40f,1.5f,2400);Loop(ChainVolt.First,nullptr,.42f,1.4f,.5f);
            Loop(ChainWinch.First,nullptr,.46f,1.25f,.85f,1.12f,.06f);Hand(ChainLand,1.72f,1.f);Hand(StepMetal,1.80f,.9f,.8f);Hand(ChainSlack,1.95f,.6f);return 3.f;}
        case 3:{ // It comes along the corridor from the left, humming. Then it hears somebody.
            for(int i=0;i<7;i++){const FVector P=At(560-i*18,-520+i*92,-150);Out(StepTile,P,.2f+i*.56f,1.25f,820,.82f*Vary(.04f));if(i%2)Out(Scuff,P,.29f+i*.56f,1.f,700,.8f);}
            Out(HostSing,At(540,-430),.4f,.75f,1050,.95f);const FVector P=At(450,60);Out(HostTurn,P,4.2f,1.8f,1700,.95f);Out(HostCall,P,4.75f,.78f,2400,.95f);
            for(int i=0;i<4;i++)Out(StepTile,At(400-i*70,60,-150),5.5f+i*.31f,1.9f,820,.80f*Vary(.05f));return 7.f;}
        case 4:{const FVector P=At(420,-90);for(int i=0;i<2;i++){Out(BellowsIn,P,.1f+i*2.2f,1.2f,900,.9f);Out(BellowsOut,P,1.35f+i*2.2f,.95f,1000,.9f);}Out(TorchStart,P,4.5f,1.02f,2300,.95f);Loop(TorchRun.First,&P,4.62f,1.9f,.95f,1,.12f,2200);return 7.f;}
        case 5:{for(int i=0;i<6;i++){const FVector P=At(1100-i*110,300-i*110,-120);Out(BellStep,P,.1f+i*.62f,.82f,1900,Vary(.04f));if(i%2)Out(BellServo,P,.28f+i*.62f,.45f,1300,Vary(.06f));}Out(BellToll,At(560,-240),4.f,.68f,4200,.96f);return 7.f;}
        case 6:{for(int i=0;i<5;i++){const FVector P=At(1500-i*180,-500+i*150,-120);Out(BellStep,P,.1f+i*.86f,1.f,2600,.84f*Vary(.03f));Out(BellServo,P,.30f+i*.86f,.45f,1300,.8f);}Out(BellToll,At(700,100),4.5f,.86f,4200,.80f);Out(BellToll,At(700,100),5.7f,.7f,4200,.80f);return 9.f;}
        case 7:{ // The nursery tune. It asks, it asks again, and then it stops.
            const auto Air=Ear::Tune();
            const FVector P=At(900,-120,0),Close=At(260,60,20);float T=.3f;Loop(VielleDrone.First,&P,.05f,.3f+17*.40f*.92f,.8f,1,.5f,2600);
            for(int32 i=0;i<11;i++){const auto& B=Air[i];FTone N(.58f,2600,1,T);H->Play(VielleNote.First+B.Key,&P,N);T+=B.Beats*.40f;}
            Out(VielleStop,P,T,.66f,2600);Out(VielleHum,At(800,-60),1.6f,.42f,1500);Out(VielleCreak,At(700,-40),T+1.9f,.9f,1700);
            T+=3.1f;Out(VielleRise,At(620,0),T,.84f,3200);T+=1.28f;
            for(int i=0;i<6;i++){FTone N(.33f,3200,2.02f*Vary(.02f),T);N.Loop=true;N.Long=i<2?1.6f:2.5f+.1f*i;N.In=.05f;H->Play(VielleString.First+i,&Close,N);}
            for(int i=0;i<6;i++)Out(VielleGallop,At(620-i*90,-60+i*20,-120),T+.1f+i*.34f,.8f+.1f*i,2400);
            Out(VielleSpit,Close,T+1.f,.9f,2600);Out(VielleSnap,Close,T+1.6f,.86f,2600);Out(VielleSnap,Close,T+1.63f,.7f,2600,.9f);Out(VielleJam,Close,T+2.5f,.72f,2600);
            return T+5.f;}
        case 16:{const FVector P=At(300,0,260);Out(LiftHorn,P,.05f,.86f,5200);Loop(LiftRun.First,&P,.5f,4.6f,1.1f,1,.9f,2400);Out(LiftStop,At(200,0,-100),5.1f,.9f,2600);return 7.f;}
        case 17:{const FVector P=At(70,30,-20);Loop(JarHum.First,&P,.05f,6.f,1.5f,1,.6f,300);Out(Whisper,At(-60,-50),2.4f,.8f,400);return 6.4f;}
        case 18:{const FVector P=At(160,40,190);Loop(Fluoro.First,&P,.05f,5.f,1.7f,1,.4f,420);for(float T:{.9f,1.15f,2.6f,3.9f,4.1f,4.2f})Out(FluoroPop,P,T,1.1f,420,Vary(.08f));return 5.4f;}
        case 19:{const FVector A=At(-900,-160,190),B=At(900,160,190);Out(TubePass,A,.1f,1.f,900);Out(TubePass,B,1.f,1.f,900,1.05f);Out(TubeArrive,B,2.3f,1.2f,1200);return 3.6f;}
        case 20:{const FVector P=At(620,-260,-60);static const float When[]={.1f,.62f,1.14f,1.6f,2.9f,3.5f},Pitch[]={1,1.122f,1.189f,1.498f,.749f,.707f};for(int i=0;i<6;i++)H->Play(PianoNote.First,&P,FTone(1.3f,1700,Pitch[i],When[i]));return 7.f;}
        case 21:{const FVector P=At(120,-20,-30);Out(RadioOpen,P,.05f,1.2f,700);Loop(RadioBed.First,&P,.3f,3.8f,1.1f,1,.2f,700);Out(RadioClose,P,4.2f,1.2f,700);return 5.f;}
        case 22:{Out(Creak,At(800,-700,200),.2f,.95f,1150);Out(Drip,At(360,280,-140),1.4f,1.7f,560);Out(Wheelchair,At(900,300,-120),2.3f,1.2f,1100);Out(Drip,At(360,280,-140),3.5f,1.6f,560,1.05f);Out(Whisper,At(-70,40),4.9f,1.f,420);Out(Creak,At(-500,400,200),6.6f,.8f,1150,.9f);return 8.5f;}
        case 24:{ // It rolls past far away. Then it has seen somebody: the sticks, the rush, the blow, and it lies there open.
            const FVector Far=At(1400,-900,-60),Mid=At(900,-200,-60),Close=At(230,40,-90);Loop(KettleRoll.First,&Far,.05f,2.6f,.9f,1,.4f,1700);
            Out(KettleTap,Far,.9f,.8f,1700);Out(KettleTap,Far,1.7f,.8f,1700,Vary(.05f));Out(KettleWind,Mid,2.9f,1.f,3400);Loop(KettleRush.First,&Close,4.05f,.95f,1.1f,1,.25f,2800);Out(KettleTip,Close,5.f,.8f,2200);Out(KettleBlow,Close,5.42f,1.f,4600);
            Out(KettleClonk,Close,7.6f,.6f,1400);return 9.4f;}
        case 25:{ // A lamp goes along the wall. It stops. One breath, half a second of nothing, and the note, and the room answers.
            const FVector P=At(1900,-120,20);Loop(PipeHum.First,&P,.05f,2.2f,.9f,1,.4f,1900);Out(PipeStep,At(1900,-120,-140),.7f,.9f,1300);Out(PipeFind,P,2.1f,1.f,3000);Out(PipeBreath,P,3.f,1.f,3600);
            Out(PipeNote,P,5.12f,1.f,6000);Out(Great?PipeNoteHall:PipeNoteFar,P,5.14f,.7f,7000);Out(PipeSag,P,6.4f,.8f,2000);return 9.f;}
        case 26:{const FVector P=At(420,-60,260);Out(RopeCall,P,.05f,1.f,5200);Loop(RopeRun.First,&P,1.2f,4.6f,1.f,1,.8f,2600);Out(RopeStop,At(260,0,40),5.6f,1.f,2800);return 9.6f;}
        case 27:{const FVector P=At(380,40,-20);Out(PaterCall,P,.05f,1.f,5000);Loop(PaterRun.First,&P,1.2f,4.6f,1.f,1,.8f,2400);Out(PaterStop,P,5.6f,1.f,2600);return 9.4f;}
        case 28:{const FVector P=At(120,20,-150);Out(HatchOpen,P,.05f,1.1f,700);Out(HatchShut,P,4.4f,1.1f,800);return 6.4f;}
        case 29:{Hand(BikeBell,.05f,.9f);Hand(BikeBell,.55f,.9f);Out(BikeBell,At(900,-500,0),2.2f,1.f,2600,1.06f);Out(BikeBell,At(900,-500,0),2.7f,1.f,2600,1.06f);return 5.f;}
        default:{                                             // eight steps, the last ones at a run
            static const FSet* Soles[]={&StepStone,&StepTile,&StepMetal,&StepGrate,&StepGlass,&StepWater,&StepSnow,&StepSand};const FSet& S=*Soles[FMath::Clamp(Which-Arsenal::Count-8,0,7)];
            float T=.05f;for(int i=0;i<9;i++){const FVector P=At(12,i%2?14:-14,-155);const bool Run=i>4;FTone N(Run?1.6f:1.1f,500,Vary(.035f),T);N.Wet=.8f;H->Any(S,&P,N);if(i%3==2)Hand(Gear,T+.02f,.35f,Vary(.05f));T+=Run?.31f:.5f;}
            return T+.6f;}
    }
}
}
