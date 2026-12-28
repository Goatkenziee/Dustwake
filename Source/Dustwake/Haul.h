#pragma once
#include "CoreMinimal.h"
#include "Arsenal.h"
// What lies in there, what it brings, and in which furniture it is found. One byte names a thing, so a full pack is a dozen bytes on the wire.
// The order must not change: saved games count by it. New things go to the end.
namespace Haul {
// What people search. The furniture belongs to the building and stands there anyway. Only the old street and bare rooms get a case of their own.
// marks.inl in the generator writes these numbers.
enum EKind:uint8{Case,Files,Medicine,Wardrobe,Desk,Crate,Tote,Trolley,Carton,Post,Morgue,Kinds,Bag=32,Hoard=33,Wreck=34};
struct FKind{const TCHAR* Name;float Open,Loud,Rounds,Patch;};   // seconds until it is open, how far that is heard, and the chance of ammunition and of a patch
inline const FKind& Kind(int32 K){
    static const FKind List[Kinds]={
        {TEXT("COURIER CASE"),1.5f,650,1.f,.25f},{TEXT("FILE CABINET"),1.9f,740,.25f,0},{TEXT("MEDICINE CABINET"),1.7f,620,0,.75f},{TEXT("WARDROBE"),2.1f,560,.30f,.10f},
        {TEXT("DESK"),1.6f,480,.55f,.05f},{TEXT("CRATE"),2.6f,900,1.f,.12f},{TEXT("TRANSIT TOTE"),1.7f,620,.80f,.10f},{TEXT("TROLLEY"),1.1f,560,.15f,.40f},
        {TEXT("CARTON"),1.2f,420,.35f,.08f},{TEXT("POST STATION"),2.3f,790,0,0},{TEXT("COLD DRAWER"),3.0f,990,0,0}};
    static const FKind Pack={TEXT("COURIER'S BAG"),.9f,380,1.f,0},Nest={TEXT("WHAT SHE KEPT"),2.2f,700,1.f,0},Scrap={TEXT("BROKEN MACHINE"),2.8f,980,.5f,0};
    return K==Bag?Pack:K==Hoard?Nest:K==Wreck?Scrap:List[FMath::Clamp(K,0,Kinds-1)];
}
struct FThing{const TCHAR* Name;const TCHAR* Line;uint16 Worth;uint8 Rank;uint16 In;};  // Rank 0 to 4, In: one bit for every kind of furniture
inline constexpr uint16 InCase=1<<Case,InFiles=1<<Files,InMeds=1<<Medicine,InWard=1<<Wardrobe,InDesk=1<<Desk,InCrate=1<<Crate,InTote=1<<Tote,InCart=1<<Trolley,InBox=1<<Carton,InPost=1<<Post,InCold=1<<Morgue;
inline constexpr FThing Things[]={
    // Paper
    {TEXT("Ration stamps"),TEXT("Nobody checks the date any more."),18,0,InFiles|InDesk|InPost|InWard},
    {TEXT("Typewriter ribbon"),TEXT("The last page is still on it, backwards."),20,0,InFiles|InDesk|InBox},
    {TEXT("Fountain pen"),TEXT("Writes. There is nobody left to write to."),24,0,InFiles|InDesk|InWard},
    {TEXT("RELEASED stamp"),TEXT("The pad is bone dry. It was never used."),30,0,InFiles|InDesk},
    {TEXT("Brass nameplate"),TEXT("Dr. Voss, Head of Listening."),38,1,InFiles|InDesk|InCase},
    {TEXT("Staff keys"),TEXT("Every door in here is already open."),48,1,InFiles|InDesk|InWard|InCold},
    {TEXT("Unsent letter"),TEXT("The post still owes somebody this one."),42,1,InDesk|InPost|InWard},
    {TEXT("Admission ledger"),TEXT("Nine hundred names, all in the same hand."),86,2,InFiles|InDesk},
    {TEXT("Theatre film reel"),TEXT("Take nine. Do not watch it alone."),112,2,InFiles|InBox|InCase},
    // Medicine
    {TEXT("Bandages"),TEXT("Boiled, folded, forgotten."),16,0,InMeds|InCart|InBox|InWard},
    {TEXT("Glass syringe"),TEXT("The scale is worn off where the thumb goes."),22,0,InMeds|InCart|InCold},
    {TEXT("X-ray plate"),TEXT("Something is sitting in the chest."),28,0,InMeds|InFiles|InCart},
    {TEXT("Throat mirror"),TEXT("They always looked for the voice first."),36,1,InMeds|InCart|InDesk},
    {TEXT("Ether bottle"),TEXT("Half full. Do not open it near a lamp."),40,1,InMeds|InCart|InCold},
    {TEXT("Morphine syrette"),TEXT("One dose of not minding."),46,1,InMeds|InCart|InCase},
    {TEXT("Bone saw"),TEXT("Sharpened more often than cleaned."),54,1,InMeds|InCart|InCold},
    {TEXT("Voice clamp"),TEXT("It holds the note while they cut."),94,2,InMeds|InCart|InCold},
    {TEXT("Radium tube"),TEXT("Warm, even through the glove."),185,3,InMeds|InCold|InCase},
    // What people had with them
    {TEXT("Child's shoe"),TEXT("The left one. It is always the left one."),12,0,InWard|InBox|InCold},
    {TEXT("Rosary"),TEXT("Forty beads. The rest were traded."),26,0,InWard|InCold|InDesk},
    {TEXT("Tinned peaches"),TEXT("Worth more than money on a cold night."),34,1,InWard|InBox|InCrate|InCart},
    {TEXT("Silver spoon"),TEXT("Bent by somebody who was not hungry."),44,1,InWard|InBox|InCold},
    {TEXT("Pocket radio"),TEXT("It only gets one station, and that one sings."),58,1,InWard|InDesk|InCase|InBox},
    {TEXT("Wedding ring"),TEXT("Cut off, not taken off."),76,2,InCold|InWard|InDesk},
    {TEXT("Porcelain eye"),TEXT("Painted to match somebody."),90,2,InCold|InWard|InMeds},
    {TEXT("Wind-up bird"),TEXT("It knows the first four notes of the tune."),124,2,InWard|InBox|InDesk|InCase},
    // Machine parts
    {TEXT("Ball bearings"),TEXT("They still roll towards the Stacks."),20,0,InCrate|InTote|InCart|InBox},
    {TEXT("Copper wire"),TEXT("Every courier buys copper."),26,0,InCrate|InTote|InBox|InCase},
    {TEXT("Pressure gauge"),TEXT("The needle is stuck on breathing in."),30,0,InCrate|InTote|InCart},
    {TEXT("Vacuum tube"),TEXT("Glows when somebody speaks near it."),34,1,InCrate|InTote|InBox|InCase},
    {TEXT("Relay coil"),TEXT("Click. Somebody, somewhere, answers."),60,1,InCrate|InTote|InCase},
    {TEXT("Red glass fuse"),TEXT("Fits the winch on your arm."),78,2,InCrate|InTote|InCase},
    {TEXT("Bronze worm gear"),TEXT("Cast for one machine. It is still hunting."),92,2,InCrate|InTote},
    {TEXT("Verdigris electrode"),TEXT("The heart of a copper gun."),225,3,InCrate|InTote|InCase},
    // What the Choir left
    {TEXT("Empty jar"),TEXT("Somebody was in here."),40,1,InCrate|InTote|InCase|InPost},
    {TEXT("Amber resin"),TEXT("It keeps a voice from drying out."),52,1,InCrate|InTote|InBox},
    {TEXT("Sealed capsule"),TEXT("Addressed to a street that burned."),66,1,InPost},
    {TEXT("Organ reed"),TEXT("Blow gently. Something will hear it."),80,2,InCrate|InTote|InPost|InCase},
    {TEXT("Voice wire"),TEXT("Forty minutes of one person breathing."),104,2,InPost|InFiles|InTote},
    {TEXT("Bell clapper"),TEXT("Carry it by the leather. Never let it swing."),170,3,InCrate|InTote},
    {TEXT("Choir mask"),TEXT("The inside is worn smooth."),210,3,InCold|InWard|InCrate|InCase|InPost},
    {TEXT("Black archive"),TEXT("What they did, and who signed for it."),260,3,0},
    // One of a kind
    {TEXT("Conductor's baton"),TEXT("Things turn towards it."),420,4,InWard|InDesk|InCase|InFiles},
    {TEXT("Cecilia's metronome"),TEXT("It keeps time when you stop it."),480,4,InWard|InDesk|InCase|InMeds},
    {TEXT("Founder's seal"),TEXT("The stamp behind every other stamp."),560,4,InFiles|InPost|InCold|InTote},
    {TEXT("The first jar"),TEXT("No label. It hums your name."),680,4,InCrate|InTote|InCold|InPost|InCart|InBox},
    // Only the Vielle has these
    {TEXT("Wheel tooth"),TEXT("It is still turning a little in the hand."),150,3,0},
    {TEXT("Nursery roll"),TEXT("Punched paper. The tune stops at bar nine."),390,4,0},
    {TEXT("Her porcelain face"),TEXT("It looks at you. It did not before."),640,4,0},
    // For the bench: the pieces of Smith.cpp, in the same order
    {TEXT("Felt sleeve"),TEXT("Cut from a piano. The gun lowers its voice."),128,2,InCrate|InTote|InCase|InWard},
    {TEXT("Slotted collar"),TEXT("The gas goes up, the gun does not."),96,2,InCrate|InTote|InCase},
    {TEXT("Choke ring"),TEXT("A tight collar for a wide mouth."),88,2,InCrate|InTote|InCase},
    {TEXT("Long magazine"),TEXT("Somebody could not stop."),136,2,InCrate|InCase|InWard},
    {TEXT("Taped pair"),TEXT("Two magazines, one strip of tape."),68,1,InCrate|InCase|InDesk},
    {TEXT("Peg grip"),TEXT("Turned from a coat peg. The coat is gone."),62,1,InWard|InCrate|InTote|InDesk},
    {TEXT("Tarred linen"),TEXT("For the fore-end. It smells of ships."),54,1,InMeds|InCart|InTote|InBox},
    {TEXT("Broken governor"),TEXT("It used to hold something back."),340,3,InCrate|InTote|InCase|InPost},
    {TEXT("Hard spring"),TEXT("Do not let go of it near your face."),118,2,InCrate|InTote|InBox},
    {TEXT("Watchmaker's sear"),TEXT("Filed under a glass, by somebody patient."),232,3,InDesk|InCase|InFiles},
    {TEXT("Felt pad"),TEXT("From the end of a prayer bench."),52,1,InWard|InBox|InCart},
    {TEXT("Saw and file"),TEXT("The stock was too long anyway."),70,1,InCrate|InTote|InCart},
    // Not worth much to anybody who does not know what it opens
    {TEXT("Porter's key"),TEXT("For the way out nobody was shown."),145,2,0}};            // its own dice, see Fill
inline constexpr int32 Count=UE_ARRAY_COUNT(Things),Reel=8,Copper=27,Gauge=28,Gear=32,Reed=37,Archive=41,Tooth=46,Roll=47,Face=48,Spring=57,Pad=59,Key=61;
static_assert(Count==62,"saved games count by this order, and the shelf has 63 bits");
inline constexpr uint8 RoundsFound=250;                            // not a thing: it goes straight into the pouches. 240 to 246 is medicine, Physic.h
inline constexpr int32 Guns=200;                                   // 200 to 213: a whole gun. What was screwed onto it lies beside it
inline bool IsGun(int32 Id){return Id>=Guns&&Id<Guns+Arsenal::Count;}
inline bool Real(int32 Id){return (Id>=0&&Id<Count)||IsGun(Id);}
inline const FThing& Thing(int32 Id){
    static const FThing Whole[Arsenal::Count]={
        {TEXT("CINDER"),TEXT("Three at a time. It never learned to count further."),180,3,0},{TEXT("VESPERS"),TEXT("Five shells in the loops. It prays loudly."),156,3,0},{TEXT("KNELL"),TEXT("One round. One name."),252,3,0},
        {TEXT("TIMMY II"),TEXT("Everybody gets one. Nobody gives it back."),40,1,0},{TEXT("WREN"),TEXT("A small bird. It sings all night."),44,1,0},{TEXT("RUSH-9"),TEXT("It hums before it bites."),216,3,0},{TEXT("OXIDE"),TEXT("The green does not wash off."),312,3,0},
        {TEXT("RIPSAW-9"),TEXT("It hems, it stitches, it goes through a coat."),204,3,0},{TEXT("TOCSIN"),TEXT("When it strikes, everybody knows the hour."),240,3,0},{TEXT("LITANY"),TEXT("The same thing, six times."),228,3,0},{TEXT("PRISM"),TEXT("It used to talk to ships. Nobody answered."),384,4,0},
        {TEXT("VIGIL"),TEXT("The last train is still out there."),288,3,0},{TEXT("HARROW"),TEXT("It breaks ground. It does not ask whose."),336,3,0},{TEXT("COMPLINE"),TEXT("Nobody heard it. That is what it is for."),264,3,0}};
    return IsGun(Id)?Whole[Id-Guns]:Things[FMath::Clamp(Id,0,Count-1)];
}
inline int32 Worth(int32 Id){return Real(Id)?Thing(Id).Worth:0;}
inline int32 Worth(const TArray<uint8>& All){int32 Sum=0;for(uint8 I:All)Sum+=Worth(I);return Sum;}
inline const TCHAR* Rank(int32 R){static const TCHAR* N[]={TEXT("COMMON"),TEXT("USEFUL"),TEXT("FINE"),TEXT("RARE"),TEXT("RELIC")};return N[FMath::Clamp(R,0,4)];}
// Bone, paper, amber, verdigris, and the red of a live wire for the few that exist only once.
inline int32 Colour(int32 R){static constexpr int32 C[]={0x9EA6A2,0xEFE6D2,0xF3B04F,0x74E2B6,0xFF5B3A};return C[FMath::Clamp(R,0,4)];}
// The more there is behind it, the longer the hand needs. A slow line on the screen is good news.
inline float Span(int32 Id){static constexpr float S[]={.75f,.95f,1.35f,1.9f,2.8f};return S[Thing(Id).Rank];}
// One thing that fits into this piece of furniture. The better the place, the better the odds.
inline uint8 Draw(FRandomStream& Dice,int32 K,int32 Tier){
    static constexpr float Odds[4][5]={{.68f,.27f,.05f,0,0},{.46f,.37f,.15f,.02f,0},{.26f,.38f,.27f,.08f,.01f},{.06f,.28f,.40f,.21f,.05f}};
    const auto& O=Odds[FMath::Clamp(Tier,1,4)-1];float Left=Dice.FRand();int32 R=0;
    while(R<4&&(Left-=O[R])>=0)R++;
    for(;R>=0;R--){
        uint8 Fit[Count];int32 N=0;
        for(int32 i=0;i<Count;i++)if(Things[i].Rank==R&&(Things[i].In>>K&1))Fit[N++]=uint8(i);
        if(N)return Fit[Dice.RandRange(0,N-1)];
    }
    return 0;
}
inline void Fill(FRandomStream& Dice,int32 K,int32 Tier,TArray<uint8>& Out){
    Out.Reset();
    if(Tier>=5)Out.Add(Archive);
    const float F=Dice.FRand();
    const int32 N=Tier>=5?1:Tier==4?3:Tier==3?(F<.45f?2:3):Tier==2?(F<.3f?1:F<.8f?2:3):F<.62f?1:2;
    for(int32 i=0;i<N;i++){
        uint8 Id=Draw(Dice,K,Tier>=5?3:Tier);
        for(int32 k=0;k<4&&Out.Contains(Id);k++)Id=Draw(Dice,K,Tier>=5?3:Tier);
        Out.Add(Id);
    }
    // Where people kept keys: one or two in the whole building.
    if((1<<K&(InFiles|InDesk|InWard|InPost))&&Tier<5&&Dice.FRand()<.04f)Out.Add(uint8(Key));
    // Now and then somebody left a whole gun behind.
    if((K==Case||K==Crate||K==Wardrobe)&&Tier>=2&&Tier<5&&Dice.FRand()<.022f*Tier){static constexpr uint8 Left[]={0,1,7,8,9,5,2,6};Out.Add(uint8(Guns+Left[FMath::Min(7,int32(FMath::Pow(Dice.FRand(),1.3f)*8))]));}
    // The good ones lie at the back.
    Out.Sort([](const uint8& A,const uint8& B){return Thing(A).Rank==Thing(B).Rank?A<B:Thing(A).Rank<Thing(B).Rank;});
}
}
