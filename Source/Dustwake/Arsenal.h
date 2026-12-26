#pragma once
#include "CoreMinimal.h"
// The fourteen guns, sculpted in Art/Milestone1/Atelier. Gun space: origin in the right palm, x along the barrel,
// y to the right, z up, centimetres. They share one grip, one bore height and one magazine well.
namespace Arsenal {
constexpr double Bore=6.4;
constexpr int Count=14,Animal=3,Lamp=10,Box=11,Hammer=12,Felt=13;                       // Animal: TIMMY II, the one everybody starts with. Lamp: the PRISM, which speaks when the finger lets go. Box: the VIGIL out of a signal box, worked with a lever. Hammer: the HARROW, which boils. Felt: the COMPLINE, which hardly anybody hears
// The hand works the next round in: seconds after the shot. The picture (Works.cpp) and the sound (Earshot.cpp) both read them here.
struct FHandwork{float Up,Upped,Back,Backed,Home,Homed,Down,Downed;};
constexpr FHandwork Bolt{.24f,.33f,.33f,.45f,.54f,.66f,.66f,.76f},Pump{0,0,.22f,.34f,.40f,.54f,0,0};
// And the same for a magazine, as parts of the time it takes: catch, out, in, home, the palm that makes sure, the knob back and home.
struct FReload{float Catch,Out,In,Home,Palm,Back,Shut;};
constexpr FReload Reload{.150f,.172f,.455f,.478f,.535f,.700f,.742f};
inline const FVector Well(16.6,0,1.6),Knob(14.3,2.2,7.3),Coil(43,0,1.4);
struct FGun{
    const TCHAR* Body; const TCHAR* Mag;
    double Muzzle,SightX,SightZ,Fore; // end of the barrel, the sight and its height, the left wrist
    float Load,Zoom,Weight;           // seconds to change the magazine, field of view over the sights, how slowly it swings
    float Power;                      // one round or pellet, up close
    float Punch,Snap;                 // how hard the gun jumps back, how fast that jump is over
    float Flesh;                      // the share of it that goes through a courier's coat. Every gun needs about a second and a half of hits to bring somebody down
};
// What is left of a round after so many centimetres: all of it up to Near, the share At at Mid, the share Floor from Far on, evenly in between. Behind End there is no round any more.
struct FFall{float Near,Mid,At,Far,Floor,End;};
inline const FFall& Fall(int Slot){
    static const FFall T[]={
        { 6000,10000,.85f,15000,.70f,24000},      // CINDER
        {  900, 1700,.60f, 2600,.16f, 6000},      // VESPERS: nine balls that lose heart quickly
        {20000,20000,1.f, 20000,1.f, 25000},      // KNELL
        { 5000, 8000,.82f,11000,.65f,24000},      // TIMMY II: one drum brings somebody down at fifty metres
        { 4500, 7500,.80f,10500,.60f,24000},      // WREN
        { 2500, 4500,.72f, 7000,.50f,16000},      // RUSH-9
        { 7000,11000,.85f,15000,.70f,24000},      // OXIDE
        { 1200, 2500,.50f, 4500,.25f,12000},      // RIPSAW-9: a storm for a room
        { 6000,10000,.86f,14000,.72f,24000},      // TOCSIN
        {  800, 1550,.58f, 2300,.16f, 5500},      // LITANY
        {  700, 1300,.72f, 2000,.50f, 2600},      // PRISM with its shutter open: half of it at twenty metres, and behind that only light
        { 6500,10000,.90f,14000,.80f,24000},      // VIGIL: signals are made to be seen from afar
        { 5500, 9000,.80f,13000,.62f,24000},      // HARROW
        { 1500, 3500,.50f, 5000,.35f, 8000}};     // COMPLINE: for a room and the corridor behind it. A quiet round is a slow round
    return T[FMath::Clamp(Slot,0,Count-1)];
}
// ---- the shutter of the PRISM. It closes while the finger holds the trigger: a cone of nine shards becomes a single line that is as strong at a hundred metres as at one.
constexpr float Grace=.110f,Closes=.378f;                      // a finger that only taps does not close it. After that so many seconds until it is shut
inline float Shutter(float Held){return FMath::Clamp((Held-Grace)/Closes,0.f,1.f);}
constexpr float Shut=.97f;                                     // from here on it is one line
constexpr FFall Line{10000,10000,1.f,10000,1.f,10000};
inline FFall Fall(int Slot,float Focus){
    const FFall& F=Fall(Slot);if(Slot!=Lamp||Focus<=0)return F;if(Focus>=Shut)return Line;
    auto L=[&](float A,float B){return FMath::Lerp(A,B,Focus);};return {L(F.Near,Line.Near),L(F.Mid,Line.Mid),L(F.At,Line.At),L(F.Far,Line.Far),L(F.Floor,Line.Floor),L(F.End,Line.End)};
}
inline float Share(int Slot,float Went,float Focus=0){
    const FFall F=Fall(Slot,Focus);if(Went>F.End)return 0;if(Went<=F.Near)return 1;
    if(Went<F.Mid)return FMath::Lerp(1.f,F.At,(Went-F.Near)/(F.Mid-F.Near));
    if(Went<F.Far)return FMath::Lerp(F.At,F.Floor,(Went-F.Mid)/(F.Far-F.Mid));
    return F.Floor;
}
// What a place on a body is worth: 1 the head, 2 the trunk, 3 an arm, 4 a leg.
inline float Part(int Slot,int Place){static constexpr float Head[]={1.5f,1.5f,2.f,1.5f,1.5f,1.5f,1.5f,2.f,1.7f,1.5f,1.f,1.9f,1.4f,1.9f};return Place==1?Head[FMath::Clamp(Slot,0,Count-1)]:Place==3?.9f:Place==4?.8f:1.f;}
// And what gets through the shell of a walking bell. A swarm of needles hardly does, light does best.
inline float Steel(int Slot){static constexpr float S[]={1,1,1.25f,1,1,.8f,1.25f,.2f,1.15f,1,1.5f,1.27f,1.3f,.6f};return S[FMath::Clamp(Slot,0,Count-1)];}
// ---- the plate under the coat. The whole weight of a blow wears it away, and it holds back a share of that blow. It is no second life: what it lets through is felt at once.
struct FPlate{const TCHAR* Name;int32 Charge;float Share,Slow;const TCHAR* Says;};
inline const FPlate& Plate(int32 Coat){
    static const FPlate T[]={
        {TEXT("LIGHT PLATE"), 40,.40f, 0.f, TEXT("The lead apron of an X-ray nurse. Forty points. Two of every five stay in it.")},
        {TEXT("MIDDLE PLATE"),70,.425f,.05f,TEXT("The enamel sign of Ward 2. Seventy points, and a twentieth slower.")},
        {TEXT("HEAVY PLATE"), 90,.525f,.10f,TEXT("The door of a boiler called Agnes. Ninety points, and a tenth slower.")},
        {TEXT("BELL PLATE"),  90,.525f,.05f,TEXT("Sawn from a cracked bell. As thick as the heavy one, at half the weight.")}};
    return T[FMath::Clamp(Coat,0,3)];
}
// Where the rounds go. A cone is given as its half angle in degrees, and the crosshair draws exactly this cone. Over the sights the first round of
// somebody who stands goes where the dot is. Everything else has a price one can see before one pulls the trigger.
struct FHandle{
    float Hip,Step,Most;              // from the hip: standing, added at a walk, added by the time the cone is fully open
    float Sight,Sway,Top;             // the same over the sights
    float Open;                       // rounds until it is fully open
    float Up,Side;                    // degrees one round throws the view up, and how far it swings to the sides in a long burst
    float Speed;                      // metres a second the round flies
    float Calm=0;                     // so many rounds of a burst leave before the cone begins to open at all
    float Wide(float Heat) const{return FMath::Max(0.f,(Heat*(Open+Calm)-Calm)/Open);}      // Heat: 0..1, a whole burst. How far the cone is open
};
inline const FHandle& Handle(int Slot){
    static const FHandle Hands[]={
        {1.9f,1.2f,2.3f,  .04f,.26f,.45f,  7, .42f,.10f,880},     // CINDER: three at a time, on one spot
        {3.9f, .4f, 0.f, 2.10f,.20f, 0.f,  1, 3.4f,.60f,480},     // VESPERS: the cone of its nine pellets. Walking hardly matters to it
        {4.6f,3.0f,2.0f,  0.f ,.24f,.50f,  2, 3.8f,.50f,1100},     // KNELL: one round, from somebody who stands still
        {1.4f, .8f,1.9f,  .07f,.27f,.48f,  9, .46f,.20f,560},     // TIMMY II: heavy and slow, every round a push
        {1.5f, .8f,2.0f,  .06f,.27f,.50f, 13, .28f,.21f,690},     // WREN: light, and it wanders
        {1.2f, .4f,1.5f,  .10f,.18f,.55f, 19, .15f,.13f,980},     // RUSH-9: the one for the run. Current has hardly any weight
        {2.4f,1.5f,2.2f,  .04f,.28f,.55f,  3, 1.4f,.35f,800},     // OXIDE: give it time
        {2.1f, .5f,3.3f,  .12f,.22f,1.30f, 12, .17f,.24f,620, 6},  // RIPSAW-9: a storm for the length of a corridor. Six rounds stay together, then it opens like a tap
        {2.2f,1.3f,1.9f,  .03f,.25f,.42f,  5, .95f,.22f,900},     // TOCSIN: slow, and every stroke counts
        {4.4f, .6f, 0.f, 2.50f,.25f, 0.f,  1, 3.0f,.55f,460},     // LITANY: six times the same thing
        {5.2f, .4f, 0.f, 3.60f,.20f, 0.f,  1, 3.4f,.60f,2400},    // PRISM: light does not take its time. This is the open shutter, ARunner::Spread closes it
        {2.8f,1.7f,2.0f,  .0f ,.24f,.45f,  2, 2.3f,.38f,940},     // VIGIL: one stroke, and it rings
        {1.5f,2.4f,3.2f,  .10f,.90f,.85f, 14, .50f,.30f,760},     // HARROW: the other way round. It begins wide and closes while it speaks, see Settles
        {1.2f, .4f,1.7f,  .03f,.14f,.50f,  4, 1.05f,.22f,330}};   // COMPLINE: light in the hand and slower than sound. Aim a little ahead
    return Hands[FMath::Clamp(Slot,0,Count-1)];
}
// The climb of a gun is its own and always the same, so that a hand can learn it: a jolt, straight up, and after a dozen rounds more to the sides than up.
struct FClimb{float Up,Side;};
inline FClimb Climb(const FHandle& H,int Slot,int Round,float Jolt=1.45f){
    static constexpr float Turn[]={.9f,2.1f,1.7f,.40f,.52f,.61f,1.1f,.47f,.83f,1.9f,1.4f,1.3f,.33f,.71f},Lead[]={.4f,.9f,2.6f,0.f,2.9f,.8f,.2f,1.7f,1.3f,2.2f,.6f,.7f,1.1f,1.9f};
    const int i=FMath::Clamp(Slot,0,Count-1);const float n=float(Round);
    const float Late=FMath::SmoothStep(2.f,9.f,n);
    // The threes of the CINDER are out of the barrel before the shoulder feels them: all of the kick comes with the last one.
    if(i==0){const int k=Round%3;return {H.Up*(k<2?.10f:3.0f+.25f*Jolt/1.45f),k<2?0.f:H.Side*1.6f*FMath::Sin(n*Turn[i]+Lead[i])};}
    return {H.Up*(Round==0?Jolt:FMath::Lerp(1.f,.42f,FMath::SmoothStep(8.f,20.f,n))),H.Side*(H.Open>6?.25f+.75f*Late:1.f)*FMath::Sin(n*Turn[i]+Lead[i])};
}
// The same guns by the names the new workshop uses (Forged.h).
inline const TCHAR* Set(int Slot){static const TCHAR* Names[]={TEXT("Cinder"),TEXT("Vespers"),TEXT("Knell"),TEXT("Timmy"),TEXT("Wren"),TEXT("Rush"),TEXT("Oxide"),TEXT("Shrike"),TEXT("Tocsin"),TEXT("Litany"),TEXT("Prism"),TEXT("Vigil"),TEXT("Harrow"),TEXT("Compline")};return Names[FMath::Clamp(Slot,0,Count-1)];}
// And by the names that are stamped on them.
inline const TCHAR* Name(int Slot){static const TCHAR* Names[]={TEXT("CINDER"),TEXT("VESPERS"),TEXT("KNELL"),TEXT("TIMMY II"),TEXT("WREN"),TEXT("RUSH-9"),TEXT("OXIDE"),TEXT("RIPSAW-9"),TEXT("TOCSIN"),TEXT("LITANY"),TEXT("PRISM"),TEXT("VIGIL"),TEXT("HARROW"),TEXT("COMPLINE")};return Names[FMath::Clamp(Slot,0,Count-1)];}
// A courier holds a gun as a Kit and a Tool: the Tool says how it shoots (0 threes, 1 shells, 2 one by one, 3 for as long as one wants), the Kit whose it is.
inline int KitOf(int Slot){return Slot>4?Slot-4:0;}
inline int ToolOf(int Slot){static constexpr int T[]={0,1,2,3,3,3,2,3,3,1,1,2,3,2};return T[FMath::Clamp(Slot,0,Count-1)];}
inline int Rounds(int Slot){static constexpr int N[]={24,6,8,30,30,42,12,20,14,6,8,8,60,10};return N[FMath::Clamp(Slot,0,Count-1)];}      // what a magazine holds
inline float Beat(int Slot){static constexpr float P[]={.386f,.74f,1.05f,.097f,.072f,.052f,.236f,.0612f,.182f,.40f,1.09f,.66f,.112f,.25f};return P[FMath::Clamp(Slot,0,Count-1)];}      // seconds from one shot to the next
// TIMMY II wakes up. It starts like an old engine, and every eight hits it beats faster.
inline float Fury(int Stage){return .097f-.0093f*FMath::Clamp(Stage,0,3);}
// Copper burns green. 0 powder, 1 a small flame, 2 one that lights a room, 3 the one that hangs in the air behind the shot.
inline int Burns(int Slot){return Slot==5?1:Slot==6?3:Slot==Box||Slot==Hammer?2:0;}
// How far away a shot is heard, in centimetres, by those who listen for it.
inline float Loud(int Slot){static constexpr float L[]={3600,4900,3600,3600,3600,3600,3600,3600,4300,4900,6200,4200,5200,1000};return L[FMath::Clamp(Slot,0,Count-1)];}
// ---- the lever of the VIGIL. The left hand pulls it down and lets it come up again: seconds after the shot. The sound has the same clock (guns.cpp, VigilLever).
struct FLever{float Down,Downed,Up,Upped;};
constexpr FLever Lever{.070f,.235f,.300f,.375f};
// ---- the boiler of the HARROW. So many rounds without a pause until it is full, how much of it cools off in a second, and how long it stands there and screams.
constexpr float Boils=46,Cools=.24f,Steams=1.75f;
// A flywheel is a stubborn thing: while it runs it holds the gun where it points. Every other gun opens its cone in a long burst, this one closes it.
inline bool Settles(int Slot){return Slot==Hammer;}
// The drum of the LITANY turns about its own axis, above the place where a magazine would sit.
inline const FVector Axle(0,0,2.5);
inline const FGun& Get(int Slot){
    static const FGun Guns[]={
        {TEXT("GunCinder"), TEXT("MagSlab"),70.6,19.6,14.6,28, 2.00f,55,1.15f,  28, 34,31,   .345f},
        {TEXT("GunVespers"),TEXT("MagDrum"),60.3,56.6, 9.9,28, 2.30f,64,1.25f,  18, 46,15,   .33f},
        {TEXT("GunKnell"),  TEXT("MagBox"), 87.0,-4.1,12.6,28, 2.40f,30,1.40f, 112,  48,12.5f,.40f},
        {TEXT("GunTimmy"),  TEXT("MagDrum"),54.0, 9.6,13.2,28, 1.90f,57,1.00f,  20, 44,29,   .38f},
        {TEXT("GunWren"),   TEXT("MagWren"),54.0, 9.6,13.2,28, 1.75f,57,1.00f,15.5f,33,38,   .37f},
        {TEXT("GunRush"),   TEXT("MagWren"),45.6, 7.6,12.9,24, 1.55f,62, .80f, 8.5f,22,54,   .474f},
        {TEXT("GunOxide"),  TEXT("MagBox"), 74.2, 9.0,13.4,24, 2.15f,52,1.20f,  63, 42,20,   .30f},
        {TEXT("GunWren"),   TEXT("MagWren"),43.4, 6.0,12.2,28, 3.40f,60, .85f,   8, 27,42,   .75f},
        {TEXT("GunCinder"), TEXT("MagSlab"),79.8, 8.2,13.0,31, 2.05f,50,1.25f,  34, 44,24,   .40f},
        {TEXT("GunVespers"),TEXT("MagDrum"),61.7,10.4,10.45,31,2.60f,64,1.30f,  13, 44,17,   .27f},
        {TEXT("GunOxide"),  TEXT("MagBox"), 56.4, 9.6,13.5,29, 3.20f,58,1.35f,  17, 52,15,   .3268f},
        {TEXT("GunOxide"),  TEXT("MagBox"), 75.2, 8.4,13.3,28, 2.70f,50,1.22f,  62, 50,17,   .47f},
        {TEXT("GunCinder"), TEXT("MagSlab"),77.0,10.2,14.3,31, 4.60f,55,1.70f,  26, 46,22,   .34f},
        {TEXT("GunWren"),   TEXT("MagWren"),38.9, 7.6,11.4,24, 1.45f,62, .62f,  46, 26,30,   .413f}};
    return Guns[FMath::Clamp(Slot,0,Count-1)];
}
}
