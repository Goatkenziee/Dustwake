#pragma once
// Where each group of takes lies in Content/FieldTakes/Foundry.dwr. Written by Art/Milestone1/Sound; build the bank again instead of editing this.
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
constexpr FSet TimmyShot{70,6};
constexpr FSet TimmyAir{76,2};
constexpr FSet TimmyHall{78,2};
constexpr FSet TimmyNave{80,2};
constexpr FSet TimmyFar{82,2};
constexpr FSet OxideShot{84,6};
constexpr FSet OxideAir{90,2};
constexpr FSet OxideHall{92,2};
constexpr FSet OxideNave{94,2};
constexpr FSet OxideFar{96,2};
constexpr FSet OxideCharge{98,2};
constexpr FSet OxideVent{100,3};
constexpr FSet OxideTrail{103,3};
constexpr FSet GreenHit{106,4};
constexpr FSet ReedShot{110,6};
constexpr FSet ReedAir{116,2};
constexpr FSet ReedHall{118,2};
constexpr FSet ReedNave{120,2};
constexpr FSet ReedFar{122,2};
constexpr FSet FarShot{124,6};
constexpr FSet MagOut{130,4};
constexpr FSet MagIn{134,5};
constexpr FSet MagTap{139,2};
constexpr FSet BoltBack{141,3};
constexpr FSet BoltHome{144,3};
constexpr FSet PumpBack{147,3};
constexpr FSet PumpHome{150,3};
constexpr FSet ShellIn{153,5};
constexpr FSet RifleUp{158,2};
constexpr FSet RifleBack{160,2};
constexpr FSet RifleHome{162,2};
constexpr FSet RifleDown{164,2};
constexpr FSet DryClick{166,4};
constexpr FSet Raise{170,3};
constexpr FSet Lower{173,3};
constexpr FSet Rattle{176,4};
constexpr FSet Tick{180,4};
constexpr FSet CaseStone{184,8};
constexpr FSet CaseMetal{192,4};
constexpr FSet ShellStone{196,4};
constexpr FSet HitStone{200,8};
constexpr FSet HitBrick{208,6};
constexpr FSet HitMetal{214,9};
constexpr FSet HitSheet{223,6};
constexpr FSet HitWood{229,7};
constexpr FSet HitSand{236,4};
constexpr FSet HitGlass{240,5};
constexpr FSet HitCloth{245,5};
constexpr FSet HitMachine{250,8};
constexpr FSet WeakBell{258,4};
constexpr FSet Ricochet{262,5};
constexpr FSet Whizz{267,6};
constexpr FSet KillKnock{273,2};
constexpr FSet HitTick{275,3};
constexpr FSet ChainFire{278,3};
constexpr FSet ChainRun{281,1}; // loop
constexpr FSet ChainBite{282,4};
constexpr FSet ChainVolt{286,1}; // loop
constexpr FSet ChainWinch{287,1}; // loop
constexpr FSet ChainLand{288,3};
constexpr FSet ChainSlack{291,3};
constexpr FSet ChainDrop{294,2};
constexpr FSet ChainReady{296,1};
constexpr FSet VielleNote{297,14};
constexpr FSet VielleDrone{311,1}; // loop
constexpr FSet VielleString{312,6}; // loop
constexpr FSet VielleRise{318,2};
constexpr FSet VielleStop{320,3};
constexpr FSet VielleCreak{323,6};
constexpr FSet VielleStep{329,8};
constexpr FSet VielleGallop{337,4};
constexpr FSet VielleShred{341,1}; // loop
constexpr FSet VielleSpit{342,3};
constexpr FSet VielleSnap{345,6};
constexpr FSet VielleJam{351,3};
constexpr FSet VielleHum{354,3};
constexpr FSet VielleDeath{357,1};
constexpr FSet HostSing{358,4};
constexpr FSet HostTurn{362,3};
constexpr FSet HostCall{365,3};
constexpr FSet HostHurt{368,4};
constexpr FSet HostFall{372,3};
constexpr FSet BellStep{375,5};
constexpr FSet BellServo{380,4};
constexpr FSet BellToll{384,3};
constexpr FSet BellFall{387,1};
constexpr FSet BellowsIn{388,2};
constexpr FSet BellowsOut{390,2};
constexpr FSet TorchStart{392,2};
constexpr FSet TorchRun{394,1}; // loop
constexpr FSet StepStone{395,6};
constexpr FSet StepSand{401,8};
constexpr FSet StepMetal{409,6};
constexpr FSet StepTile{415,6};
constexpr FSet StepGlass{421,8};
constexpr FSet StepWater{429,4};
constexpr FSet StepSnow{433,8};
constexpr FSet StepGrate{441,8};
constexpr FSet Scuff{449,4};
constexpr FSet Gear{453,6};
constexpr FSet Slide{459,2};
constexpr FSet Roll{461,2};
constexpr FSet Jump{463,2};
constexpr FSet Land{465,3};
constexpr FSet Mantle{468,3};
constexpr FSet Breath{471,4};
constexpr FSet Hurt{475,6};
constexpr FSet Heart{481,1}; // loop
constexpr FSet Wind{482,2}; // loop
constexpr FSet WardTone{484,1}; // loop
constexpr FSet NaveTone{485,1}; // loop
constexpr FSet Creak{486,5};
constexpr FSet Crow{491,4};
constexpr FSet FarBell{495,3};
constexpr FSet TubePass{498,4};
constexpr FSet TubeArrive{502,2};
constexpr FSet Drip{504,8};
constexpr FSet DoorSwing{512,4};
constexpr FSet Fluoro{516,1}; // loop
constexpr FSet FluoroPop{517,3};
constexpr FSet Whisper{520,6};
constexpr FSet Wheelchair{526,2};
constexpr FSet PianoNote{528,4};
constexpr FSet LiftRun{532,1}; // loop
constexpr FSet LiftStop{533,1};
constexpr FSet LiftHorn{534,2};
constexpr FSet JarHum{536,1}; // loop
constexpr FSet Loot{537,5};
constexpr FSet Coin{542,5};
constexpr FSet BadgeDrop{547,2};
constexpr FSet BadgeTake{549,2};
constexpr FSet BadgeStamp{551,2};
constexpr FSet RadioOpen{553,2};
constexpr FSet RadioClose{555,2};
constexpr FSet RadioBed{557,1}; // loop
constexpr FSet UiMove{558,2};
constexpr FSet UiPick{560,2};
constexpr FSet UiBack{562,1};
constexpr FSet UiDeny{563,1};
constexpr FSet UiMoney{564,2};
constexpr int Total=566;
// The ms after its beginning in which a take hits hardest.
constexpr unsigned char Lands[Total]={
    2,2,2,2,2,2,71,52,134,204,255,255,255,255,2,2,2,2,2,2,174,222,73,146,213,215,2,2,3,2,3,2,
    12,3,179,193,48,159,255,255,255,255,2,2,2,2,2,2,53,57,18,206,255,255,121,255,3,2,3,2,2,2,29,178,
    89,184,255,255,255,255,2,2,2,2,2,2,255,159,110,134,255,255,3,3,3,2,2,2,2,2,191,133,80,94,255,255,
    244,172,255,255,35,91,58,43,73,13,7,5,3,3,2,2,2,2,3,2,215,193,37,255,213,255,245,7,91,255,27,6,
    255,130,25,7,6,55,113,22,32,26,84,39,4,92,55,2,122,27,97,86,63,87,159,57,125,252,249,241,2,2,1,1,
    107,71,179,42,41,41,15,8,8,14,235,220,224,142,114,29,76,76,1,65,1,1,1,1,2,2,166,2,128,2,101,3,
    2,2,150,1,2,1,224,1,5,2,3,2,1,1,7,2,9,2,5,2,1,1,2,52,2,58,2,57,2,56,2,3,
    43,70,7,2,9,28,5,6,2,2,2,78,6,6,5,14,6,2,6,255,2,2,15,2,58,4,3,4,12,2,10,1,
    3,7,1,2,2,1,3,1,2,2,1,1,1,1,4,9,14,5,8,1,1,1,6,3,4,0,2,31,48,34,0,0,
    21,25,21,122,125,167,255,255,130,255,147,155,74,58,137,35,255,255,255,255,255,106,27,0,0,0,0,0,0,0,255,255,
    255,140,255,231,255,88,80,255,146,3,3,3,2,2,2,3,4,179,4,192,172,0,10,4,1,1,2,2,2,2,2,255,
    255,255,255,255,255,255,255,255,255,255,221,255,255,255,255,255,7,19,17,16,255,255,255,63,28,13,37,6,255,255,255,255,
    13,7,12,255,255,255,255,255,100,93,0,2,3,2,2,3,4,19,146,43,145,142,18,146,78,51,2,16,34,2,69,3,
    2,2,5,4,5,9,3,74,7,7,6,15,4,2,7,3,5,99,6,45,5,23,55,154,39,2,2,2,1,2,25,2,
    19,4,4,4,3,67,32,119,77,22,34,2,3,243,242,6,3,4,16,2,255,255,255,255,255,255,255,195,142,43,116,122,
    47,0,0,0,0,0,255,255,255,184,250,102,255,41,49,255,7,255,255,255,255,255,255,255,11,8,1,17,1,9,1,11,
    172,255,255,255,0,130,255,189,255,255,255,255,255,255,255,189,4,6,3,3,0,255,255,255,0,236,15,59,40,60,9,110,
    2,29,34,1,7,9,3,253,255,33,32,146,171,0,1,1,1,2,46,113,3,1};
}
