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
constexpr FSet ShrikeShot{110,6};
constexpr FSet ShrikeAir{116,2};
constexpr FSet ShrikeHall{118,2};
constexpr FSet ShrikeNave{120,2};
constexpr FSet ShrikeFar{122,2};
constexpr FSet ShrikeRun{124,3};
constexpr FSet TocsinShot{127,6};
constexpr FSet TocsinAir{133,2};
constexpr FSet TocsinHall{135,2};
constexpr FSet TocsinNave{137,2};
constexpr FSet TocsinFar{139,2};
constexpr FSet TocsinTrain{141,4};
constexpr FSet LitanyShot{145,6};
constexpr FSet LitanyAir{151,2};
constexpr FSet LitanyHall{153,2};
constexpr FSet LitanyNave{155,2};
constexpr FSet LitanyFar{157,2};
constexpr FSet LitanyDrum{159,4};
constexpr FSet ReedShot{163,6};
constexpr FSet ReedAir{169,2};
constexpr FSet ReedHall{171,2};
constexpr FSet ReedNave{173,2};
constexpr FSet ReedFar{175,2};
constexpr FSet FarShot{177,6};
constexpr FSet MagOut{183,4};
constexpr FSet MagIn{187,5};
constexpr FSet MagTap{192,2};
constexpr FSet BoltBack{194,3};
constexpr FSet BoltHome{197,3};
constexpr FSet PumpBack{200,3};
constexpr FSet PumpHome{203,3};
constexpr FSet ShellIn{206,5};
constexpr FSet RifleUp{211,2};
constexpr FSet RifleBack{213,2};
constexpr FSet RifleHome{215,2};
constexpr FSet RifleDown{217,2};
constexpr FSet DryClick{219,4};
constexpr FSet Raise{223,3};
constexpr FSet Lower{226,3};
constexpr FSet Rattle{229,4};
constexpr FSet Tick{233,4};
constexpr FSet CaseStone{237,8};
constexpr FSet CaseMetal{245,4};
constexpr FSet ShellStone{249,4};
constexpr FSet HitStone{253,8};
constexpr FSet HitBrick{261,6};
constexpr FSet HitMetal{267,9};
constexpr FSet HitSheet{276,6};
constexpr FSet HitWood{282,7};
constexpr FSet HitSand{289,4};
constexpr FSet HitGlass{293,5};
constexpr FSet HitCloth{298,5};
constexpr FSet HitMachine{303,8};
constexpr FSet WeakBell{311,4};
constexpr FSet Ricochet{315,5};
constexpr FSet Whizz{320,6};
constexpr FSet KillKnock{326,2};
constexpr FSet HitTick{328,3};
constexpr FSet ChainFire{331,3};
constexpr FSet ChainRun{334,1}; // loop
constexpr FSet ChainBite{335,4};
constexpr FSet ChainVolt{339,1}; // loop
constexpr FSet ChainWinch{340,1}; // loop
constexpr FSet ChainLand{341,3};
constexpr FSet ChainSlack{344,3};
constexpr FSet ChainDrop{347,2};
constexpr FSet ChainReady{349,1};
constexpr FSet VielleNote{350,14};
constexpr FSet VielleDrone{364,1}; // loop
constexpr FSet VielleString{365,6}; // loop
constexpr FSet VielleRise{371,2};
constexpr FSet VielleStop{373,3};
constexpr FSet VielleCreak{376,6};
constexpr FSet VielleStep{382,8};
constexpr FSet VielleGallop{390,4};
constexpr FSet VielleShred{394,1}; // loop
constexpr FSet VielleSpit{395,3};
constexpr FSet VielleSnap{398,6};
constexpr FSet VielleJam{404,3};
constexpr FSet VielleHum{407,3};
constexpr FSet VielleDeath{410,1};
constexpr FSet HostSing{411,4};
constexpr FSet HostTurn{415,3};
constexpr FSet HostCall{418,3};
constexpr FSet HostHurt{421,4};
constexpr FSet HostFall{425,3};
constexpr FSet BellStep{428,5};
constexpr FSet BellServo{433,4};
constexpr FSet BellToll{437,3};
constexpr FSet BellFall{440,1};
constexpr FSet BellowsIn{441,2};
constexpr FSet BellowsOut{443,2};
constexpr FSet TorchStart{445,2};
constexpr FSet TorchRun{447,1}; // loop
constexpr FSet StepStone{448,6};
constexpr FSet StepSand{454,8};
constexpr FSet StepMetal{462,6};
constexpr FSet StepTile{468,6};
constexpr FSet StepGlass{474,8};
constexpr FSet StepWater{482,4};
constexpr FSet StepSnow{486,8};
constexpr FSet StepGrate{494,8};
constexpr FSet Scuff{502,4};
constexpr FSet Gear{506,6};
constexpr FSet Slide{512,2};
constexpr FSet Roll{514,2};
constexpr FSet Jump{516,2};
constexpr FSet Land{518,3};
constexpr FSet Mantle{521,3};
constexpr FSet Breath{524,4};
constexpr FSet Hurt{528,6};
constexpr FSet Heart{534,1}; // loop
constexpr FSet Wind{535,2}; // loop
constexpr FSet WardTone{537,1}; // loop
constexpr FSet NaveTone{538,1}; // loop
constexpr FSet Creak{539,5};
constexpr FSet Crow{544,4};
constexpr FSet FarBell{548,3};
constexpr FSet TubePass{551,4};
constexpr FSet TubeArrive{555,2};
constexpr FSet Drip{557,8};
constexpr FSet DoorSwing{565,4};
constexpr FSet Fluoro{569,1}; // loop
constexpr FSet FluoroPop{570,3};
constexpr FSet Whisper{573,6};
constexpr FSet Wheelchair{579,2};
constexpr FSet PianoNote{581,4};
constexpr FSet LiftRun{585,1}; // loop
constexpr FSet LiftStop{586,1};
constexpr FSet LiftHorn{587,2};
constexpr FSet JarHum{589,1}; // loop
constexpr FSet Loot{590,5};
constexpr FSet Coin{595,5};
constexpr FSet BadgeDrop{600,2};
constexpr FSet BadgeTake{602,2};
constexpr FSet BadgeStamp{604,2};
constexpr FSet RadioOpen{606,2};
constexpr FSet RadioClose{608,2};
constexpr FSet RadioBed{610,1}; // loop
constexpr FSet UiMove{611,2};
constexpr FSet UiPick{613,2};
constexpr FSet UiBack{615,1};
constexpr FSet UiDeny{616,1};
constexpr FSet UiMoney{617,2};
constexpr FSet MedOpen{619,3};
constexpr FSet MedTear{622,3};
constexpr FSet MedWrap{625,5};
constexpr FSet MedPull{630,2};
constexpr FSet StimCap{632,2};
constexpr FSet StimJab{634,2};
constexpr FSet SprayBall{636,2};
constexpr FSet SprayRun{638,1}; // loop
constexpr FSet CellIn{639,2};
constexpr FSet CellHum{641,1}; // loop
constexpr FSet SpikeWhine{642,1};
constexpr FSet SpikeHit{643,2};
constexpr FSet FlareStrike{645,1};
constexpr FSet FlareBurn{646,1}; // loop
constexpr int Total=647;
// The ms after its beginning in which a take hits hardest.
constexpr unsigned char Lands[Total]={
    2,2,2,2,2,2,71,52,134,204,255,255,255,255,2,2,2,2,2,2,56,224,72,128,214,255,2,2,3,2,3,2,
    12,3,179,193,48,159,255,255,255,255,2,2,2,2,2,2,53,57,18,206,255,255,121,255,3,2,3,2,2,2,29,178,
    89,184,255,255,255,255,2,2,2,2,2,2,255,159,110,134,255,255,3,3,3,2,2,2,2,2,191,133,80,94,255,255,
    244,172,255,255,35,91,58,43,73,13,7,5,3,3,2,2,2,2,2,2,75,53,96,188,255,255,100,134,255,124,70,3,
    3,2,2,2,2,21,97,255,31,255,255,255,197,4,13,5,2,2,2,2,2,2,2,194,51,108,73,255,225,2,2,234,
    161,255,233,2,2,2,2,3,2,215,193,37,255,213,255,245,7,91,255,27,6,255,130,25,7,6,55,113,22,32,26,84,
    39,4,92,55,2,122,27,97,86,63,87,159,57,125,252,249,241,2,2,1,1,107,71,179,42,41,41,15,8,8,14,235,
    220,224,142,114,29,76,76,1,65,1,1,1,1,2,2,166,2,128,2,101,3,2,2,150,1,2,1,224,1,5,2,3,
    2,1,1,7,2,9,2,5,2,1,1,2,52,2,58,2,57,2,56,2,3,43,70,7,2,9,28,5,6,2,2,2,
    78,6,6,5,14,6,2,6,255,2,2,15,2,58,4,3,4,12,2,10,1,3,7,1,2,2,1,3,1,2,2,1,
    1,1,1,4,9,14,5,8,1,1,1,6,3,4,0,2,31,48,34,0,0,21,25,21,122,125,167,255,255,130,255,147,
    155,74,58,137,35,255,255,255,255,255,106,27,0,0,0,0,0,0,0,255,255,255,140,255,231,255,88,80,255,146,3,3,
    3,2,2,2,3,4,179,4,192,172,0,10,4,1,1,2,2,2,2,2,255,255,255,255,255,255,255,255,255,255,255,221,
    255,255,255,255,255,7,19,17,16,255,255,255,63,28,13,37,6,255,255,255,255,13,7,12,255,255,255,255,255,100,93,0,
    2,3,2,2,3,4,19,146,43,145,142,18,146,78,51,2,16,34,2,69,3,2,2,5,4,5,9,3,74,7,7,6,
    15,4,2,7,3,5,99,6,45,5,23,55,154,39,2,2,2,1,2,25,2,19,4,4,4,3,67,32,119,77,22,34,
    2,3,243,242,6,3,4,16,2,255,255,255,255,255,255,255,195,142,43,116,122,47,0,0,0,0,0,255,255,255,184,250,
    102,255,41,49,255,7,255,255,255,255,255,255,255,11,8,1,17,1,9,1,11,172,255,255,255,0,130,255,189,255,255,255,
    255,255,255,255,189,4,6,3,3,0,255,255,255,0,236,15,59,40,60,9,110,2,29,34,1,7,9,3,253,255,33,32,
    146,171,0,1,1,1,2,46,113,3,1,215,191,206,105,255,114,228,180,32,255,32,2,255,2,9,5,2,181,189,0,9,
    16,0,255,7,7,255,0};
}
