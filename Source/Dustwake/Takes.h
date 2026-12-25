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
constexpr FSet RushWhine{70,1}; // loop
constexpr FSet TimmyShot{71,6};
constexpr FSet TimmyAir{77,2};
constexpr FSet TimmyHall{79,2};
constexpr FSet TimmyNave{81,2};
constexpr FSet TimmyFar{83,2};
constexpr FSet OxideShot{85,6};
constexpr FSet OxideAir{91,2};
constexpr FSet OxideHall{93,2};
constexpr FSet OxideNave{95,2};
constexpr FSet OxideFar{97,2};
constexpr FSet OxideCharge{99,2};
constexpr FSet OxideVent{101,3};
constexpr FSet OxideTrail{104,3};
constexpr FSet GreenHit{107,4};
constexpr FSet ShrikeShot{111,6};
constexpr FSet ShrikeAir{117,2};
constexpr FSet ShrikeHall{119,2};
constexpr FSet ShrikeNave{121,2};
constexpr FSet ShrikeFar{123,2};
constexpr FSet ShrikeRun{125,3};
constexpr FSet TocsinShot{128,6};
constexpr FSet TocsinAir{134,2};
constexpr FSet TocsinHall{136,2};
constexpr FSet TocsinNave{138,2};
constexpr FSet TocsinFar{140,2};
constexpr FSet TocsinTrain{142,4};
constexpr FSet LitanyShot{146,6};
constexpr FSet LitanyAir{152,2};
constexpr FSet LitanyHall{154,2};
constexpr FSet LitanyNave{156,2};
constexpr FSet LitanyFar{158,2};
constexpr FSet LitanyDrum{160,4};
constexpr FSet PrismShot{164,6};
constexpr FSet PrismAir{170,2};
constexpr FSet PrismHall{172,2};
constexpr FSet PrismNave{174,2};
constexpr FSet PrismFar{176,2};
constexpr FSet LanceShot{178,4};
constexpr FSet PrismHum{182,1}; // loop
constexpr FSet PrismVent{183,3};
constexpr FSet PrismCell{186,2};
constexpr FSet VigilShot{188,6};
constexpr FSet VigilAir{194,2};
constexpr FSet VigilHall{196,2};
constexpr FSet VigilNave{198,2};
constexpr FSet VigilFar{200,2};
constexpr FSet VigilLever{202,3};
constexpr FSet VigilGreen{205,2};
constexpr FSet HarrowShot{207,6};
constexpr FSet HarrowAir{213,2};
constexpr FSet HarrowHall{215,2};
constexpr FSet HarrowNave{217,2};
constexpr FSet HarrowFar{219,2};
constexpr FSet HarrowRun{221,1}; // loop
constexpr FSet HarrowVent{222,2};
constexpr FSet ReedShot{224,6};
constexpr FSet ReedAir{230,2};
constexpr FSet ReedHall{232,2};
constexpr FSet ReedNave{234,2};
constexpr FSet ReedFar{236,2};
constexpr FSet FarShot{238,6};
constexpr FSet MagOut{244,4};
constexpr FSet MagIn{248,5};
constexpr FSet MagTap{253,2};
constexpr FSet BoltBack{255,3};
constexpr FSet BoltHome{258,3};
constexpr FSet PumpBack{261,3};
constexpr FSet PumpHome{264,3};
constexpr FSet ShellIn{267,5};
constexpr FSet RifleUp{272,2};
constexpr FSet RifleBack{274,2};
constexpr FSet RifleHome{276,2};
constexpr FSet RifleDown{278,2};
constexpr FSet DryClick{280,4};
constexpr FSet Raise{284,3};
constexpr FSet Lower{287,3};
constexpr FSet Rattle{290,4};
constexpr FSet Tick{294,4};
constexpr FSet CaseStone{298,8};
constexpr FSet CaseMetal{306,4};
constexpr FSet ShellStone{310,4};
constexpr FSet HitStone{314,8};
constexpr FSet HitBrick{322,6};
constexpr FSet HitMetal{328,9};
constexpr FSet HitSheet{337,6};
constexpr FSet HitWood{343,7};
constexpr FSet HitSand{350,4};
constexpr FSet HitGlass{354,5};
constexpr FSet HitCloth{359,5};
constexpr FSet HitMachine{364,8};
constexpr FSet WeakBell{372,4};
constexpr FSet Ricochet{376,5};
constexpr FSet Whizz{381,6};
constexpr FSet KillKnock{387,2};
constexpr FSet HitTick{389,3};
constexpr FSet ChainFire{392,3};
constexpr FSet ChainRun{395,1}; // loop
constexpr FSet ChainBite{396,4};
constexpr FSet ChainVolt{400,1}; // loop
constexpr FSet ChainWinch{401,1}; // loop
constexpr FSet ChainLand{402,3};
constexpr FSet ChainSlack{405,3};
constexpr FSet ChainDrop{408,2};
constexpr FSet ChainReady{410,1};
constexpr FSet VielleNote{411,14};
constexpr FSet VielleDrone{425,1}; // loop
constexpr FSet VielleString{426,6}; // loop
constexpr FSet VielleRise{432,2};
constexpr FSet VielleStop{434,3};
constexpr FSet VielleCreak{437,6};
constexpr FSet VielleStep{443,8};
constexpr FSet VielleGallop{451,4};
constexpr FSet VielleShred{455,1}; // loop
constexpr FSet VielleSpit{456,3};
constexpr FSet VielleSnap{459,6};
constexpr FSet VielleJam{465,3};
constexpr FSet VielleHum{468,3};
constexpr FSet VielleDeath{471,1};
constexpr FSet HostSing{472,4};
constexpr FSet HostTurn{476,3};
constexpr FSet HostCall{479,3};
constexpr FSet HostHurt{482,4};
constexpr FSet HostFall{486,3};
constexpr FSet BellStep{489,5};
constexpr FSet BellServo{494,4};
constexpr FSet BellToll{498,3};
constexpr FSet BellFall{501,1};
constexpr FSet BellowsIn{502,2};
constexpr FSet BellowsOut{504,2};
constexpr FSet TorchStart{506,2};
constexpr FSet TorchRun{508,1}; // loop
constexpr FSet StepStone{509,6};
constexpr FSet StepSand{515,8};
constexpr FSet StepMetal{523,6};
constexpr FSet StepTile{529,6};
constexpr FSet StepGlass{535,8};
constexpr FSet StepWater{543,4};
constexpr FSet StepSnow{547,8};
constexpr FSet StepGrate{555,8};
constexpr FSet Scuff{563,4};
constexpr FSet Gear{567,6};
constexpr FSet Slide{573,2};
constexpr FSet Roll{575,2};
constexpr FSet Jump{577,2};
constexpr FSet Land{579,3};
constexpr FSet Mantle{582,3};
constexpr FSet Breath{585,4};
constexpr FSet Hurt{589,6};
constexpr FSet Heart{595,1}; // loop
constexpr FSet Wind{596,2}; // loop
constexpr FSet WardTone{598,1}; // loop
constexpr FSet NaveTone{599,1}; // loop
constexpr FSet Creak{600,5};
constexpr FSet Crow{605,4};
constexpr FSet FarBell{609,3};
constexpr FSet TubePass{612,4};
constexpr FSet TubeArrive{616,2};
constexpr FSet Drip{618,8};
constexpr FSet DoorSwing{626,4};
constexpr FSet Fluoro{630,1}; // loop
constexpr FSet FluoroPop{631,3};
constexpr FSet Whisper{634,6};
constexpr FSet Wheelchair{640,2};
constexpr FSet PianoNote{642,4};
constexpr FSet LiftRun{646,1}; // loop
constexpr FSet LiftStop{647,1};
constexpr FSet LiftHorn{648,2};
constexpr FSet JarHum{650,1}; // loop
constexpr FSet Loot{651,5};
constexpr FSet Coin{656,5};
constexpr FSet BadgeDrop{661,2};
constexpr FSet BadgeTake{663,2};
constexpr FSet BadgeStamp{665,2};
constexpr FSet RadioOpen{667,2};
constexpr FSet RadioClose{669,2};
constexpr FSet RadioBed{671,1}; // loop
constexpr FSet UiMove{672,2};
constexpr FSet UiPick{674,2};
constexpr FSet UiBack{676,1};
constexpr FSet UiDeny{677,1};
constexpr FSet UiMoney{678,2};
constexpr FSet MedOpen{680,3};
constexpr FSet MedTear{683,3};
constexpr FSet MedWrap{686,5};
constexpr FSet MedPull{691,2};
constexpr FSet StimCap{693,2};
constexpr FSet StimJab{695,2};
constexpr FSet SprayBall{697,2};
constexpr FSet SprayRun{699,1}; // loop
constexpr FSet CellIn{700,2};
constexpr FSet CellHum{702,1}; // loop
constexpr FSet SpikeWhine{703,1};
constexpr FSet SpikeHit{704,2};
constexpr FSet FlareStrike{706,1};
constexpr FSet FlareBurn{707,1}; // loop
constexpr FSet TypeRun{708,6};
constexpr FSet TypeBell{714,1};
constexpr FSet Sheet{715,3};
constexpr FSet TapePlay{718,1};
constexpr FSet OrganPlay{719,1};
constexpr FSet CrashWood{720,5};
constexpr FSet CrashSteel{725,5};
constexpr FSet CrashDrum{730,4};
constexpr FSet CrashSoft{734,3};
constexpr FSet CrashFrail{737,4};
constexpr FSet Splinter{741,3};
constexpr FSet Tear{744,3};
constexpr FSet Heave{747,3};
constexpr FSet RollDrum{750,1}; // loop
constexpr FSet Blast{751,3};
constexpr FSet BlastFar{754,2};
constexpr FSet GasHiss{756,1}; // loop
constexpr FSet HatchOpen{757,2};
constexpr FSet HatchShut{759,2};
constexpr FSet BikeBell{761,3};
constexpr FSet RopeCall{764,2};
constexpr FSet RopeRun{766,1}; // loop
constexpr FSet RopeStop{767,2};
constexpr FSet PaterCall{769,2};
constexpr FSet PaterRun{771,1}; // loop
constexpr FSet PaterStop{772,2};
constexpr FSet KettleRoll{774,1}; // loop
constexpr FSet KettleTap{775,6};
constexpr FSet KettleWind{781,2};
constexpr FSet KettleRush{783,1}; // loop
constexpr FSet KettleBlow{784,3};
constexpr FSet KettleTip{787,2};
constexpr FSet KettleCrash{789,2};
constexpr FSet KettleRam{791,2};
constexpr FSet KettleRip{793,2};
constexpr FSet KettleClonk{795,2};
constexpr FSet KettleCold{797,1};
constexpr FSet PipeHum{798,1}; // loop
constexpr FSet PipeFind{799,2};
constexpr FSet PipeBreath{801,2};
constexpr FSet PipeNote{803,3};
constexpr FSet PipeNoteHall{806,2};
constexpr FSet PipeNoteFar{808,2};
constexpr FSet PipeSag{810,2};
constexpr FSet PipeStep{812,4};
constexpr FSet PipeBlind{816,1};
constexpr FSet PipeTorn{817,1};
constexpr FSet PipeFall{818,1};
constexpr int Total=819;
// The ms after its beginning in which a take hits hardest.
constexpr unsigned char Lands[Total]={
    2,2,2,2,2,2,100,72,78,17,99,115,255,255,9,3,10,3,4,3,76,185,37,75,236,255,2,2,2,2,2,3,
    2,2,255,82,11,11,83,115,136,121,2,2,2,2,2,2,24,106,17,16,120,116,255,99,3,2,7,2,2,2,82,132,
    17,17,114,17,188,255,0,3,3,3,3,5,3,137,156,46,23,144,215,4,3,3,4,2,2,2,2,191,26,35,21,28,
    98,148,172,255,255,35,91,58,43,73,13,7,5,3,3,2,2,2,2,2,2,110,70,16,14,236,114,100,208,255,124,70,
    3,2,2,2,3,2,24,146,24,17,24,43,28,20,4,13,5,2,4,3,3,28,4,4,104,150,107,68,68,255,2,2,
    234,161,255,233,9,2,8,2,9,2,62,53,17,26,20,22,2,97,13,9,12,11,0,77,1,1,23,33,2,2,2,2,
    2,2,144,104,19,26,103,59,255,8,255,14,255,193,191,3,12,2,2,2,3,79,77,16,29,222,255,255,255,0,255,246,
    3,2,2,3,3,2,19,57,26,31,255,54,246,7,255,255,25,5,255,255,25,7,6,55,113,22,32,26,84,39,4,92,
    55,2,118,27,97,86,63,87,165,57,127,252,249,241,2,2,1,1,107,71,174,42,41,41,15,8,8,14,235,220,224,142,
    114,29,76,76,1,65,1,1,1,1,2,2,166,2,128,2,101,3,2,2,150,1,2,1,224,1,5,2,3,2,1,1,
    7,2,9,2,5,2,1,1,2,52,2,58,2,57,2,56,2,3,43,70,7,2,9,28,5,6,2,2,2,78,6,6,
    5,14,6,2,6,255,2,2,15,2,58,4,3,4,12,2,10,1,3,7,11,2,2,1,3,1,2,2,1,1,1,1,
    4,9,14,5,8,1,1,1,6,3,4,0,2,31,48,34,0,0,21,25,21,122,125,167,255,255,130,255,147,155,74,58,
    137,35,255,255,255,255,255,106,27,0,0,0,0,0,0,0,255,255,255,140,255,231,255,88,80,255,146,3,3,3,2,2,
    2,3,4,179,4,192,172,0,10,4,1,1,2,2,2,2,2,255,255,255,255,255,255,255,255,255,255,255,221,255,255,255,
    255,255,7,19,17,16,255,255,255,63,28,13,37,6,255,255,255,255,13,7,12,255,255,255,255,255,100,93,0,2,3,2,
    2,3,4,19,146,43,145,142,18,146,78,51,2,16,34,2,69,3,2,2,5,4,5,9,3,74,7,7,6,15,4,2,
    7,3,5,99,6,45,5,23,55,154,39,2,2,2,1,2,23,2,19,4,4,4,3,67,32,119,77,22,34,2,3,243,
    242,6,3,4,16,2,255,255,255,255,255,255,255,195,142,43,116,122,47,0,0,0,0,0,255,255,255,184,255,102,255,41,
    49,255,7,255,255,255,255,255,255,255,11,8,1,17,1,9,1,11,172,255,255,255,0,130,255,189,255,255,255,255,255,255,
    255,189,4,6,3,3,0,255,255,255,0,236,15,59,40,60,9,109,2,29,34,1,7,9,3,253,255,33,32,146,171,0,
    1,1,1,2,46,113,3,1,215,191,206,105,255,114,228,180,32,255,32,2,255,2,9,5,2,181,189,0,9,16,0,255,
    7,7,255,0,42,63,156,53,30,22,2,147,28,174,255,255,6,2,2,5,2,9,5,2,6,2,6,58,24,14,22,14,
    2,6,255,2,4,6,5,31,2,106,86,43,63,36,0,41,46,4,18,18,0,255,255,255,255,124,99,202,140,118,0,255,
    255,255,255,0,255,255,0,12,8,13,6,14,11,14,255,0,72,52,85,255,255,28,35,5,5,7,9,3,42,6,0,123,
    119,255,255,6,16,26,255,103,24,11,255,255,2,10,11,5,4,243,255};
}
