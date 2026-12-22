namespace StudioNames {
const TCHAR* Lane[] = { TEXT("TIMMY II"), TEXT("Footsteps"), TEXT("Shield break"), TEXT("Flare launch"), TEXT("Overhead burst"), TEXT("Machine call"), TEXT("Equipment"), TEXT("District air"), TEXT("Armor impacts") };
const TCHAR* Option[][6] = {
 {TEXT("Ramjet"),TEXT("Deep bore"),TEXT("Needle"),TEXT("Iron jaw"),TEXT("Undertow"),TEXT("Switchback")},
 {TEXT("Runner"),TEXT("Patrol"),TEXT("Iron heel"),TEXT("Rush"),TEXT("Trail"),TEXT("Deck boot")},
 {TEXT("Glassfall"),TEXT("Rupture"),TEXT("Resonator"),TEXT("Ceramic"),TEXT("Cave in"),TEXT("Buckled steel")},
 {TEXT("Torch"),TEXT("Mortar"),TEXT("Whistle"),TEXT("Long fuse"),TEXT("Low pressure"),TEXT("Quick strike")},
 {TEXT("White flash"),TEXT("Thunderhead"),TEXT("Double tap"),TEXT("Split charge"),TEXT("Aftershock"),TEXT("Cascade")},
 {TEXT("Bellmother"),TEXT("Stalker"),TEXT("Alarm horn"),TEXT("Rust gate"),TEXT("Siren"),TEXT("Furnace")},
 {TEXT("Waxed canvas"),TEXT("Loose tools"),TEXT("Hard case"),TEXT("Webbing"),TEXT("Rings"),TEXT("Latch")},
 {TEXT("Outside shift"),TEXT("Turbine hall"),TEXT("Air brakes"),TEXT("Freight lift"),TEXT("Burn pit"),TEXT("Generator")},
 {TEXT("Steel plate"),TEXT("Ricochet"),TEXT("Shatter"),TEXT("Hollow drum"),TEXT("Puncture"),TEXT("Crush")}
};
}
void FDWDesk::Paint(ARelayHUD* U){
    using namespace StudioNames;
    auto* P=U->Pilot;
    auto& D=P->Deck;
    const float X=(U->W-1440.f)/2,Y=(U->H-810.f)/2;
    const auto Pale=DW::C(0xF1EBDE),Mute=DW::C(0xADC1C3),Teal=DW::C(0x79F9DE),Hot=DW::C(0xFF6849),Gold=DW::C(0xFFBC62);
    auto L=[&](FString Txt,float A,float B,float H,FLinearColor Col){U->Label(Txt,X+A,Y+B,H,Col);};
    auto Box=[&](float A,float B,float W,float H,FLinearColor Col){U->Plate(X+A,Y+B,W,H,Col);};
    auto Btn=[&](int Id,FString Text,float A,float B,float W,bool Selected=false){U->Button(Id,Text,X+A,Y+B,W,Selected);};
    if(P->Screen==7){
        Box(46,44,426,725,DW::C(0x07101A,.93f));
        Box(46,44,4,725,Teal);
        L(TEXT("RELAY    /    07      +      WORKSHOP"),79,95,18,Teal);
        L(TEXT("Courier fitting"),77,165,48,Pale);
        L(TEXT("Rescue jacket     /     Field trousers"),80,216,19,Mute);
        Btn(90,D.Style==0?TEXT("OUTFIT     /     EMBER"):D.Style==1?TEXT("OUTFIT     /     TIDAL"):TEXT("OUTFIT     /     SULFUR"),80,267,351);
        Btn(91,D.Carry?TEXT("PACK     /     LIGHT"):TEXT("PACK     /     CARRIER"),80,330,351);
        Btn(92,TEXT("ROTATE     /     60 DEGREES"),80,396,351);
        Btn(93,D.Zoom?TEXT("FULL BODY"):TEXT("CLOSE UP"),80,462,351);
        Btn(94,TEXT("SAVE LOADOUT"),80,602,351,true);
        Btn(95,TEXT("CANCEL"),80,669,351);
        return;
    }
    Box(43,37,1354,734,DW::C(0x071118,.963f));
    Box(43,37,1354,4,Hot);
    L(TEXT("AUDIO STUDIO"),81,105,47,Pale);
    L(TEXT("DUSTWAKE      /      CHOIR DISTRICT"),487,107,19,Mute);
    const bool Live=P->CloseTrack&&P->CloseTrack->HasStudio();
    L(!Live?TEXT("BANK OFFLINE"):D.Dirty?TEXT("SAVE FAILED"):TEXT("48 kHz    /    STEREO"),1140,106,18,Live&&!D.Dirty?Teal:Hot);
    Box(81,154,1276,1,DW::C(0x39494A));
    L(TEXT("SOURCE"),82,193,16,Gold);
    L(TEXT("TAKES     /     SELECT TO LISTEN"),445,193,16,Gold);
    L(TEXT("COMPARE"),930,193,16,Gold);
    for(int k=0;k<9;k++)Btn(60+k,FString::Printf(TEXT("%02d     %s"),k+1,Lane[k]),81,221+k*55,314,k==D.Row);
    for(int k=0;k<6;k++){
        const int Item=D.Row*6+k;
        float Pos=221+66*k;
        Btn(70+k,Option[D.Row][k],444,Pos,431,k==D.Index);
        if(D.Fav[Item])L(TEXT("FAV"),652,Pos+24,15,Gold);
        if(D.Stars[Item])L(FString::Printf(TEXT("%d/5"),D.Stars[Item]),707,Pos+24,16,Pale);
        if(k==D.Track[D.Row]){Box(444,Pos+46,431,3,Teal);L(TEXT("LIVE"),764,Pos+24,15,Teal);}
    }
    const int Key=D.Row*6+D.Index;
    L(TEXT("RATE"),446,641,15,Mute);
    for(int k=0;k<5;k++){
        const float Q=504.f+k*47;
        Box(Q,619,41,44,k<D.Stars[Key]?DW::C(0x95522D):DW::C(0x21313B));
        if(P->Pad&&P->ItemFocus==81+k)Box(Q,662,41,3,Teal);
        float MX=0,MY=0;
        if(!P->Pad&&P->GetMousePosition(MX,MY)&&MX/U->S-X>=Q&&MX/U->S-X<Q+41&&MY/U->S-Y>619&&MY/U->S-Y<663){
            P->FocusMenu=81+k;Box(Q,662,41,3,Teal);
        }
        L(FString::FromInt(k+1),Q+15,641,18,Pale);
    }
    Btn(80,D.Fav[Key]?TEXT("SAVED"):TEXT("FAV"),741,618,133,D.Fav[Key]!=0);
    Btn(76,TEXT("PIN AS A"),930,221,415);
    Btn(77,FString(TEXT("A    /    "))+Option[D.Row][D.Pin<0?D.Track[D.Row]:D.Pin],930,286,415);
    Btn(78,FString(TEXT("B    /    "))+Option[D.Row][D.Index],930,346,415);
    L(D.Sounding>=0&&P->DemoVoice>0?FString(TEXT("PLAYING     /     "))+Option[D.Row][D.Sounding]:TEXT("READY"),931,438,19,Teal);
    Box(930,466,415,4,DW::C(0x273943));
    if(P->DemoVoice>0&&P->PreviewLength>0)Box(930,466,415*(1.f-P->DemoVoice/P->PreviewLength),4,Teal);
    if(D.Row<2){
        const TCHAR* Scene[2][4]={{TEXT("YARD"),TEXT("ANIMAL + FLUX"),TEXT("KILN"),TEXT("48 METRES")},{TEXT("PAVEMENT"),TEXT("GRAVEL"),TEXT("STEEL"),TEXT("TILE")}};
        Btn(86,FString(TEXT("TEST    /    "))+Scene[D.Row][D.Mode],930,505,415);
    }else L(TEXT("A / B to compare. Enter applies B."),931,531,19,Mute);
    Btn(79,TEXT("APPLY TO GAME     /     ENTER"),930,618,415,true);
    Btn(1,TEXT("BACK     /     ESC"),81,707,314);
    Btn(87,TEXT("MUSIC + LEGACY MIX"),445,707,430);
    Btn(88,TEXT("STOP    /    SPACE"),930,707,415);
}

