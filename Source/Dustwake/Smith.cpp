#include "Smith.h"
#include "Airwave.h"

namespace Smith {
// All: every gun the bench has ever had in pieces. Nobody has found out how to open the PRISM, so nothing fits onto it and there is nothing to learn.
constexpr int32 Ci=1,Ve=2,Kn=4,Ti=8,Wr=16,Ru=32,Ox=64,Sh=128,To=256,Li=512,Vi=2048,Ha=4096,Co=8192,All=1023|Vi|Ha|Co;
const FPiece& Piece(int32 i){
    static const FPiece List[Pieces]={
        //                                                                                                         climb  side  cone  grow  sway  aim   load rounds rate  fast  noise first
        {TEXT("FELT SLEEVE"),TEXT("Heard half as far. The rounds fly a little slower."),Muzzle,All&~(Ox|Vi|Ha|Co),              1.f,  1.f,  1.f,  1.f,  1.f,  1.f,  1.f,  1.f,  1.f, .92f, .45f, 1.f},
        {TEXT("SLOTTED COLLAR"),TEXT("The gas goes up, the gun does not."),Muzzle,All&~(Ox|Vi|Ha|Co),                           .80f, .94f, 1.f,  1.f,  1.f,  1.f,  1.f,  1.f,  1.f,  1.f, 1.12f, 1.f},
        {TEXT("CHOKE RING"),TEXT("Keeps the shot together. On a rifle it steadies the hip."),Muzzle,All&~(Ox|Co),         1.f,  1.f, .74f, .90f,  1.f,  1.f,  1.f,  1.f,  1.f,  1.f,  1.f,  1.f},
        {TEXT("LONG MAGAZINE"),TEXT("Two more for every five. It takes a little longer to seat."),Feed,Ci|Ti|Wr|Ru|Sh|To|Vi|Co, 1.f,1.f,1.f,1.f,1.f,1.f,1.12f,1.4f,1.f, 1.f,  1.f,  1.f},
        {TEXT("TAPED PAIR"),TEXT("Two magazines, one strip of tape. Turn it over and go on."),Feed,Ci|Kn|Wr|Sh|To|Vi|Co,   1.f,  1.f,  1.f,  1.f,  1.f,  1.f, .76f,  1.f,  1.f,  1.f,  1.f,  1.f},
        {TEXT("PEG GRIP"),TEXT("Something to hold on to. It stops wandering to the sides."),Fore,Ci|Ti|Wr|Ru|Sh|To|Ha,  1.f, .62f,  1.f, .94f,  1.f,  1.f,  1.f,  1.f,  1.f,  1.f,  1.f,  1.f},
        {TEXT("WRAPPED FORE-END"),TEXT("Linen and tar. The gun climbs less and comes up a little slower."),Fore,All&~(Vi|Co), .82f,  1.f,  1.f,  1.f, .92f, .92f,  1.f,  1.f,  1.f,  1.f,  1.f,  1.f},
        {TEXT("BROKEN GOVERNOR"),TEXT("It used to hold the gun back. Faster, and harder to hold."),Works,Ci|Ti|Wr|Ru|Sh|To|Li|Vi|Ha, 1.20f,1.20f,1.f,1.f,1.f,1.f, 1.f,  1.f, 1.15f, 1.f,  1.f,  1.f},
        {TEXT("HARD SPRING"),TEXT("The rounds fly a quarter faster. The gun takes its time."),Works,All&~Ox,         1.f,  1.f,  1.f,  1.f,  1.f,  1.f,  1.f,  1.f, .94f, 1.25f, 1.f,  1.f},
        {TEXT("WATCHMAKER'S SEAR"),TEXT("No jolt with the first round."),Works,All&~(Ve|Li),                         1.f,  1.f,  1.f, .90f,  1.f,  1.f,  1.f,  1.f,  1.f,  1.f,  1.f, .69f},
        {TEXT("FELT PAD"),TEXT("Lies softly at the shoulder. The cone opens later and less."),Butt,All&~Co,              .96f, 1.f,  1.f, .68f, .80f,  1.f,  1.f,  1.f,  1.f,  1.f,  1.f,  1.f},
        {TEXT("SAWN STOCK"),TEXT("Up in an instant. It kicks for it."),Butt,All&~(Sh|Kn|Ha|Co),                            1.14f, 1.f, 1.f,  1.f, 1.05f, 1.35f, 1.f,  1.f,  1.f,  1.f,  1.f,  1.f}};
    return List[FMath::Clamp(i,0,Pieces-1)];
}
const TCHAR* PlaceName(int32 P){static const TCHAR* const N[]={TEXT("MUZZLE"),TEXT("MAGAZINE"),TEXT("FORE-END"),TEXT("WORKS"),TEXT("STOCK")};return N[FMath::Clamp(P,0,Places-1)];}
const TCHAR* Stage(int32 L){static const TCHAR* const N[]={TEXT("I"),TEXT("II"),TEXT("III"),TEXT("IV")};return N[FMath::Clamp(L,0,3)];}
bool Takes(int32 Gun,int32 i){return i>=0&&i<Pieces&&(Piece(i).Fits>>Gun&1);}
bool Lent(int32 Gun){return Gun==3||Gun==4;}
int32 Price(int32 Gun){static constexpr int32 P[]={300,260,420,0,0,360,520,340,400,380,640,480,560,440};return P[FMath::Clamp(Gun,0,Arsenal::Count-1)];}
int32 Lesson(int32 Gun,int32 Level){if(Level<0||Level>2||Gun==Arsenal::Lamp)return 0;static constexpr int32 Step[]={120,220,360};return Step[Level]+(Lent(Gun)?0:Price(Gun)/8);}
// Four bits for the gun, two for the level, four for each of the five places.
int32 FBuild::Code() const{int32 C=(Gun&15)|(Level&3)<<4;for(int32 p=0;p<Places;p++)C|=int32(Part[p]&15)<<(6+4*p);return C;}
FBuild FBuild::Of(int32 C){
    FBuild B;B.Gun=C&15;if(C<0||B.Gun>=Arsenal::Count){B.Gun=Arsenal::Animal;return B;}
    B.Level=B.Gun==Arsenal::Lamp?0:C>>4&3;
    // Whatever does not belong there is left at home.
    for(int32 p=0;p<Places;p++){const int32 k=C>>(6+4*p)&15;if(k&&k<=Pieces&&Piece(k-1).Place==p&&Takes(B.Gun,k-1)&&Open(B.Level,p))B.Part[p]=uint8(k);}
    return B;
}
FTuned Tune(const FBuild& B){
    FTuned T;T.Gun=Arsenal::Get(B.Gun);T.Hand=Arsenal::Handle(B.Gun);auto& H=T.Hand;
    // Every lesson makes the gun a little calmer and the hand a little quicker. TIMMY II and the two copper guns learn their own way (Airwave.h, AnimalStage).
    const float L=float(B.Level);H.Most*=1-.09f*L;H.Top*=1-.09f*L;H.Side*=1-.12f*L;H.Up*=1-.05f*L;
    // The RIPSAW-9 has the slowest magazine of them all to begin with, and the most to learn about it: 3.4, 2.9, 2.5 and 2.1 seconds.
    static constexpr float Quick[]={1.f,.86f,.74f,.62f};T.Gun.Load*=B.Gun==7?Quick[FMath::Clamp(B.Level,0,3)]:1-.045f*L;
    for(int32 p=0;p<Places;p++)if(B.Part[p]){
        const auto& P=Piece(B.Part[p]-1);const bool Shell=B.Gun==1||B.Gun==9;
        H.Up*=P.Climb;H.Side*=P.Side;H.Hip*=Shell?P.Cone:FMath::Lerp(1.f,P.Cone,.5f);if(Shell)H.Sight*=P.Cone;H.Most*=P.Grow;H.Top*=P.Grow;H.Step*=P.Sway;H.Sway*=P.Sway;H.Speed*=P.Fast;
        T.Gun.Weight/=P.Aim;T.Gun.Load*=P.Load;T.Rounds*=B.Gun==7&&P.Rounds>1?1.75f:P.Rounds;T.Rate*=P.Rate;T.Noise*=P.Noise;T.First=FMath::Max(1.f,T.First*P.First);
    }
    return T;
}
const TCHAR* Tale(int32 Gun){
    static const TCHAR* const T[]={
        TEXT("A field rifle somebody painted white for the winter. Three at a time."),
        TEXT("A trench gun from before the trenches were filled in. Nine balls, one pump."),
        TEXT("One round, one bolt, one chance. It was made for deer."),
        TEXT("The bench lends it to everybody. The guards in there carry its older brother."),
        TEXT("Folded out of railing and roof sheet. The bench lends it to everybody."),
        TEXT("Copper coils in the shell of a telephone. It hurries."),
        TEXT("Nobody knows who built the first one. The glass is green for a reason."),
        TEXT("It was a sewing machine in the linen store. Now it takes seams apart."),
        TEXT("The works of the tower clock, with a barrel on them. One stroke, one round."),
        TEXT("Six chambers and the end of a church pew. It says the same thing six times."),
        TEXT("The signal lamp from the coal quay. Tap, and the whole room hears it. Hold, and it speaks to one."),
        TEXT("It let trains in for forty years. Pull the lever, wait for the lamp. Green means go."),
        TEXT("A pile hammer from the quay. It steadies while it speaks. Watch the glass: when all five are green, it screams."),
        TEXT("A carrier of the tube post, packed with felt. The slip inside says where to: night ward, hush.")};
    return T[FMath::Clamp(Gun,0,Arsenal::Count-1)];
}
const TCHAR* BarName(int32 i){
    static const TCHAR* const N[]={TEXT("STOPS A COURIER IN"),TEXT("FULL FORCE UP TO"),TEXT("ROUNDS FLY AT"),TEXT("ROUNDS"),TEXT("FRESH MAGAZINE"),TEXT("KICKS IN A SECOND"),TEXT("HIP, AT TEN METRES"),TEXT("AT THE EYE IN"),TEXT("HEARD UP TO")};
    return N[FMath::Clamp(i,0,Bars-1)];
}
FString Figure(int32 i,float V){
    switch(i){
        case Stops:case Loads:case Eye:return FString::Printf(TEXT("%.2f s"),V);
        case Reach:case Heard:return FString::Printf(TEXT("%.0f m"),V);
        case Flies:return FString::Printf(TEXT("%.0f m/s"),V);
        case Kicks:return FString::Printf(TEXT("%.1f deg"),V);
        case Hip:return FString::Printf(TEXT("%.0f cm"),V);
        default:return FString::Printf(TEXT("%.0f"),V);
    }
}
namespace {
// Seconds between two shots, the way the courier's hand has it (ARunner::FireGap), and what one magazine holds.
float Gap(const FBuild& B,float Rate){return (B.Gun==5?Airwave::Period(1,B.Level):B.Gun==6?Airwave::Period(2,B.Level):B.Gun==3?Arsenal::Fury(B.Level):Arsenal::Beat(B.Gun))/Rate;}
void Measure(const FBuild& B,float* F){
    const auto T=Tune(B);const float Beat=Gap(B,T.Rate);const bool Shell=Arsenal::ToolOf(B.Gun)==1,Threes=B.Gun==0;
    // Somebody with the light plate, which nobody goes in without: 116 points in all. Every round hits, the first one at once.
    const int32 Need=FMath::Max(1,FMath::CeilToInt32(116/(T.Gun.Power*T.Gun.Flesh*(Shell?9:1))));
    F[Stops]=Threes?float((Need-1)/3)*Beat+float((Need-1)%3)*.058f:float(Need-1)*Beat;
    F[Reach]=Arsenal::Fall(B.Gun,B.Gun==Arsenal::Lamp?1.f:0.f).Near/100;F[Flies]=T.Hand.Speed;
    F[Holds]=float(FMath::RoundToInt32((B.Gun==5?Airwave::Capacity(1,B.Level):B.Gun==6?Airwave::Capacity(2,B.Level):Arsenal::Rounds(B.Gun))*T.Rounds));F[Loads]=T.Gun.Load;
    // Up and to the sides, everything one second of shooting does to the view if no hand holds it.
    float All=0;const int32 Many=FMath::Max(1,FMath::RoundToInt32(Threes?3/Beat:1/Beat));for(int32 n=0;n<Many;n++){const auto K=Arsenal::Climb(T.Hand,B.Gun,Threes?n%3:n,T.First);All+=K.Up+FMath::Abs(K.Side);}
    F[Kicks]=All*FMath::Min(1.f,(Threes?3/Beat:1/Beat)/float(Many));
    F[Hip]=2000*FMath::Tan(FMath::DegreesToRadians(T.Hand.Hip+.5f*T.Hand.Most));F[Eye]=.19f*T.Gun.Weight;
    F[Heard]=Arsenal::Loud(B.Gun)/100*T.Noise;
}
}
FRead Read(const FBuild& B){
    static float Low[Bars],High[Bars];static bool Known=false;
    if(!Known){Known=true;for(int32 g=0;g<Arsenal::Count;g++){FBuild P;P.Gun=g;float F[Bars];Measure(P,F);for(int32 i=0;i<Bars;i++){Low[i]=g?FMath::Min(Low[i],F[i]):F[i];High[i]=g?FMath::Max(High[i],F[i]):F[i];}}}
    FRead R;Measure(B,R.Figure);
    for(int32 i=0;i<Bars;i++){
        // Reach and speed count in steps of double, everything else plainly. Of some things less is better.
        const bool Steps=i==Reach||i==Flies,Less=i==Stops||i==Loads||i==Kicks||i==Hip||i==Eye||i==Heard;
        auto V=[&](float X){return Steps?FMath::Loge(FMath::Max(.1f,X)):X;};
        const float At=(V(R.Figure[i])-V(Low[i]))/FMath::Max(1e-4f,V(High[i])-V(Low[i]));
        R.Of[i]=FMath::Clamp(.10f+.80f*(Less?1-At:At),.02f,1.f);
    }
    return R;
}
}
