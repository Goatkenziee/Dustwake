#pragma once
// Where each group of takes lies in Content/FieldTakes/Foundry.dwpcm. Written by Art/Milestone1/Sound; build the bank again instead of editing this.
namespace Foundry {
struct FSet{int First,Count;};
constexpr FSet CinderShot{0,6};
constexpr FSet CinderAir{6,2};
constexpr FSet CinderHall{8,2};
constexpr FSet CinderNave{10,2};
constexpr FSet CinderFar{12,2};
constexpr FSet VespersShot{14,6};
constexpr FSet VespersAir{20,2};
constexpr FSet VespersHall{22,2};
constexpr FSet VespersNave{24,2};
constexpr FSet VespersFar{26,2};
constexpr FSet KnellShot{28,6};
constexpr FSet KnellAir{34,2};
constexpr FSet KnellHall{36,2};
constexpr FSet KnellNave{38,2};
constexpr FSet KnellFar{40,2};
constexpr FSet WrenShot{42,6};
constexpr FSet WrenAir{48,2};
constexpr FSet WrenHall{50,2};
constexpr FSet WrenNave{52,2};
constexpr FSet WrenFar{54,2};
constexpr FSet RushShot{56,6};
constexpr FSet RushAir{62,2};
constexpr FSet RushHall{64,2};
constexpr FSet RushNave{66,2};
constexpr FSet RushFar{68,2};
constexpr FSet OxideShot{70,6};
constexpr FSet OxideAir{76,2};
constexpr FSet OxideHall{78,2};
constexpr FSet OxideNave{80,2};
constexpr FSet OxideFar{82,2};
constexpr FSet OxideCharge{84,2};
constexpr FSet OxideVent{86,3};
constexpr FSet OxideTrail{89,3};
constexpr FSet GreenHit{92,4};
constexpr FSet ReedShot{96,6};
constexpr FSet ReedAir{102,2};
constexpr FSet ReedHall{104,2};
constexpr FSet ReedNave{106,2};
constexpr FSet ReedFar{108,2};
constexpr FSet FarShot{110,6};
constexpr FSet MagOut{116,3};
constexpr FSet MagIn{119,3};
constexpr FSet MagTap{122,2};
constexpr FSet BoltBack{124,3};
constexpr FSet BoltHome{127,3};
constexpr FSet PumpBack{130,3};
constexpr FSet PumpHome{133,3};
constexpr FSet ShellIn{136,5};
constexpr FSet RifleUp{141,2};
constexpr FSet RifleBack{143,2};
constexpr FSet RifleHome{145,2};
constexpr FSet RifleDown{147,2};
constexpr FSet DryClick{149,3};
constexpr FSet Raise{152,3};
constexpr FSet Lower{155,3};
constexpr FSet Rattle{158,4};
constexpr FSet Tick{162,4};
constexpr FSet CaseStone{166,5};
constexpr FSet CaseMetal{171,4};
constexpr FSet ShellStone{175,4};
constexpr FSet HitStone{179,6};
constexpr FSet HitBrick{185,4};
constexpr FSet HitMetal{189,6};
constexpr FSet HitSheet{195,4};
constexpr FSet HitWood{199,4};
constexpr FSet HitSand{203,4};
constexpr FSet HitGlass{207,3};
constexpr FSet HitCloth{210,4};
constexpr FSet HitMachine{214,5};
constexpr FSet WeakBell{219,4};
constexpr FSet Ricochet{223,5};
constexpr FSet Whizz{228,6};
constexpr FSet KillKnock{234,2};
constexpr FSet HitTick{236,3};
constexpr FSet ChainFire{239,3};
constexpr FSet ChainRun{242,1}; // loop
constexpr FSet ChainBite{243,4};
constexpr FSet ChainVolt{247,1}; // loop
constexpr FSet ChainWinch{248,1}; // loop
constexpr FSet ChainLand{249,3};
constexpr FSet ChainSlack{252,3};
constexpr FSet ChainDrop{255,2};
constexpr FSet ChainReady{257,1};
constexpr FSet VielleNote{258,14};
constexpr FSet VielleDrone{272,1}; // loop
constexpr FSet VielleString{273,6}; // loop
constexpr FSet VielleRise{279,2};
constexpr FSet VielleStop{281,3};
constexpr FSet VielleCreak{284,4};
constexpr FSet VielleStep{288,6};
constexpr FSet VielleGallop{294,4};
constexpr FSet VielleShred{298,1}; // loop
constexpr FSet VielleSpit{299,3};
constexpr FSet VielleSnap{302,6};
constexpr FSet VielleJam{308,3};
constexpr FSet VielleHum{311,3};
constexpr FSet VielleDeath{314,1};
constexpr FSet HostSing{315,4};
constexpr FSet HostTurn{319,3};
constexpr FSet HostCall{322,3};
constexpr FSet HostHurt{325,4};
constexpr FSet HostFall{329,3};
constexpr FSet BellStep{332,5};
constexpr FSet BellServo{337,4};
constexpr FSet BellToll{341,3};
constexpr FSet BellFall{344,1};
constexpr FSet BellowsIn{345,2};
constexpr FSet BellowsOut{347,2};
constexpr FSet TorchStart{349,2};
constexpr FSet TorchRun{351,1}; // loop
constexpr FSet StepStone{352,6};
constexpr FSet StepSand{358,6};
constexpr FSet StepMetal{364,6};
constexpr FSet StepTile{370,6};
constexpr FSet StepGlass{376,6};
constexpr FSet StepWater{382,4};
constexpr FSet StepSnow{386,6};
constexpr FSet StepGrate{392,6};
constexpr FSet Scuff{398,4};
constexpr FSet Gear{402,6};
constexpr FSet Slide{408,2};
constexpr FSet Roll{410,2};
constexpr FSet Jump{412,2};
constexpr FSet Land{414,3};
constexpr FSet Mantle{417,3};
constexpr FSet Breath{420,4};
constexpr FSet Hurt{424,4};
constexpr FSet Heart{428,1}; // loop
constexpr FSet Wind{429,2}; // loop
constexpr FSet WardTone{431,1}; // loop
constexpr FSet NaveTone{432,1}; // loop
constexpr FSet Creak{433,5};
constexpr FSet Crow{438,4};
constexpr FSet FarBell{442,3};
constexpr FSet TubePass{445,4};
constexpr FSet TubeArrive{449,2};
constexpr FSet Drip{451,8};
constexpr FSet DoorSwing{459,4};
constexpr FSet Fluoro{463,1}; // loop
constexpr FSet FluoroPop{464,3};
constexpr FSet Whisper{467,6};
constexpr FSet Wheelchair{473,2};
constexpr FSet PianoNote{475,4};
constexpr FSet LiftRun{479,1}; // loop
constexpr FSet LiftStop{480,1};
constexpr FSet LiftHorn{481,2};
constexpr FSet JarHum{483,1}; // loop
constexpr FSet Loot{484,5};
constexpr FSet Coin{489,3};
constexpr FSet BadgeDrop{492,2};
constexpr FSet BadgeTake{494,2};
constexpr FSet BadgeStamp{496,2};
constexpr FSet RadioOpen{498,2};
constexpr FSet RadioClose{500,2};
constexpr FSet RadioBed{502,1}; // loop
constexpr FSet UiMove{503,2};
constexpr FSet UiPick{505,2};
constexpr FSet UiBack{507,1};
constexpr FSet UiDeny{508,1};
constexpr FSet UiMoney{509,2};
constexpr int Total=511;
}
