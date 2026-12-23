#include "Palette.h"
#include "WrenTrack.h"
#include "Airwave.h"
#include "Reclaim.h"
#include "Envelope.inl"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "Engine/Font.h"
#include "CanvasItem.h"
#include "Styling/CoreStyle.h"

namespace Ink {
    static const FLinearColor White=DW::C(0xFFF2DD),Gold=DW::C(0xFFC066),Mint=DW::C(0x81FFE5),Red=DW::C(0xFF6334),Muted=DW::C(0xBAC5C6),Panel=DW::C(0x080E15,.83f);
}
void ARelayHUD::Plate(float X,float Y,float Width,float Height,FLinearColor Color){DrawRect(Color,X*S,Y*S,Width*S,Height*S);}
void ARelayHUD::Stroke(float X,float Y,float U,float V,FLinearColor Color,float T){DrawLine(X*S,Y*S,U*S,V*S,Color,T*S);}
// The street through the long rifle's brass tube, and nothing around it.
void ARelayHUD::Scope(float Weight){
    const float X=W*.5f*S,Y=H*.5f*S,R=H*.462f*S,Far=FVector2f(X,Y).Size()*1.06f;
    TArray<FCanvasUVTri> Tube;
    auto Ring=[&](float In,float Out,FLinearColor A,FLinearColor B){
        constexpr int N=96;
        for(int i=0;i<N;i++){
            const float P=2*PI*i/N,Q=2*PI*(i+1)/N;
            const FVector2D C(X,Y),U(FMath::Cos(P),FMath::Sin(P)),V(FMath::Cos(Q),FMath::Sin(Q));
            FCanvasUVTri T;
            T.V0_Color=A;T.V1_Color=B;T.V2_Color=B;T.V0_Pos=C+U*In;T.V1_Pos=C+U*Out;T.V2_Pos=C+V*Out;Tube.Add(T);
            T.V0_Color=A;T.V1_Color=B;T.V2_Color=A;T.V0_Pos=C+U*In;T.V1_Pos=C+V*Out;T.V2_Pos=C+V*In;Tube.Add(T);
        }
    };
    const FLinearColor Night(.004f,.005f,.006f,Weight),Clear(.004f,.005f,.006f,0),Brass(.42f,.25f,.09f,Weight),Dull(.06f,.034f,.013f,Weight);
    Ring(R*.80f,R,Clear,FLinearColor(.004f,.005f,.006f,.78f*Weight)); // the edge of the glass falls off
    Ring(R,R*1.012f,Dull,Brass);Ring(R*1.012f,R*1.034f,Brass,Dull);Ring(R*1.034f,Far,Night,Night);
    FCanvasTriangleItem Item(Tube,GWhiteTexture);
    Item.BlendMode=SE_BLEND_Translucent;Canvas->DrawItem(Item);
    const FLinearColor Hair(.01f,.008f,.006f,.88f*Weight),Post(.01f,.008f,.006f,.94f*Weight);
    auto Bar=[&](float A,float B,float C,float D,FLinearColor Ink){DrawRect(Ink,X+A,Y+B,C,D);};
    const float G=5*S,Fine=FMath::Max(1.f,1.2f*S),Fat=5.5f*S;
    Bar(-R,-Fine*.5f,R-G,Fine,Hair);Bar(G,-Fine*.5f,R-G,Fine,Hair);Bar(-Fine*.5f,G,Fine,R-G,Hair);
    Bar(-R,-Fat*.5f,R*.56f,Fat,Post);Bar(R*.44f,-Fat*.5f,R*.56f,Fat,Post);Bar(-Fat*.5f,R*.44f,Fat,R*.56f,Post);
    for(int i=1;i<5;i++)Bar(-(i%2?7:11)*S,i*R*.088f,(i%2?14:22)*S,Fine,Hair); // hold-over marks
    Bar(-1.6f*S,-1.6f*S,3.2f*S,3.2f*S,FLinearColor(1,.33f,.06f,Weight));
}
void ARelayHUD::Label(const FString& Text,float X,float Y,float Size,FLinearColor Color,bool Center){
    const auto Style=FCoreStyle::GetDefaultFontStyle(Size>=22?TEXT("Bold"):TEXT("Regular"),FMath::Max(8,FMath::RoundToInt(S*Size*.62f)));
    FCanvasTextItem Item(FVector2D(FMath::RoundToFloat(X*S),FMath::RoundToFloat(Y*S)),FText::FromString(Text),Style,Color);
    Item.Font=FontDW;
    Item.bCentreX=Center;Item.bCentreY=true;
    Item.EnableShadow(FLinearColor(0,0,0,.53f),FVector2D(1,1));
    Canvas->DrawItem(Item);
}
void ARelayHUD::Button(int32 Id,const FString& Text,float X,float Y,float Width,bool Hot){
    float MX=0,MY=0;
    const bool Hover=Pilot->GetMousePosition(MX,MY)&&MX>=X*S&&MX<=(X+Width)*S&&MY>Y*S&&MY<(Y+48)*S;
    if(Hover)Pilot->FocusMenu=Id;
    if(Pilot->Pad)Hot=Pilot->ItemFocus==Id;
    Plate(X,Y,Width,48,Hover?DW::C(0xCB5527):Hot?DW::C(0xCB411C):DW::C(0x12212C,.92f));
    Plate(X,Y,4,48,Hot||Hover?Ink::Gold:DW::C(0x607174));
    Label(Text,X+18,Y+24,22,Ink::White);
    Label(TEXT(">"),X+Width-28,Y+23,22,Hot?Ink::White:Ink::Gold);
}
void ARelayHUD::DrawHUD(){
    Super::DrawHUD();
#if !UE_BUILD_SHIPPING
    if(FParse::Param(FCommandLine::Get(),TEXT("CheckHands"))&&FParse::Param(FCommandLine::Get(),TEXT("DistrictLine")))return;
#endif
    Pilot=Cast<ARelayPilot>(PlayerOwner);if(!Pilot||!Pilot->Profile||!Canvas)return;
    if(!FontDW)FontDW=GEngine->GetLargeFont();
    S=FMath::Min(Canvas->SizeX/1440.f,Canvas->SizeY/810.f);
    if(S<=0)return;
    W=Canvas->SizeX/S;H=Canvas->SizeY/S;
    Pilot->FocusMenu=-1;
    if(Pilot->Screen==7){FDWDesk::Paint(this);return;}
    if(Pilot->Screen)Lobby();
    else if(auto* R=Cast<ARunner>(Pilot->GetPawn()))Field(R);
}
void ARelayHUD::Lobby(){
    using namespace Ink;
    const int Screen=Pilot->Screen;
    auto* P=Pilot->Profile.Get();
    if(!TitleArt)TitleArt=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Relay/courier.courier"));
    if(TitleArt){
        const float Span=FMath::Max(W,H*1.778f);
        DrawTexture(TitleArt,(W-Span)*S*.5f,(H-Span/1.778f)*S*.5f,Span*S,Span*S/1.778f,0,0,1,1,FLinearColor::White,BLEND_Opaque);
    }
    for(int i=0;i<256;i++){
        const float A=FMath::RoundToFloat(i*W*S*.00365f),B=FMath::RoundToFloat((i+1)*W*S*.00365f);
        DrawRect(DW::C(0x030810,.82f*FMath::Pow(1-i/256.f,1.5f)),A,0,B-A,H*S);
    }
    if(Screen==6){FDWDesk::Paint(this);return;}
    if(Screen!=1)Plate(0,0,W,H,DW::C(0x040B12,.49));
    const float X=W*.062f,Top=(H-810)/2;
    for(int i=0;i<3;i++)Stroke(X+14*i,Top+81,X+14*i+20,Top+46,Red,8);
    Label(TEXT("RELAY  07     /     COURIER NETWORK"),X+69,Top+64,19,White);
    Label(FString::Printf(TEXT("%d  SC      /      %d  EXITS"),P->Scrip,P->Exits),W-337,Top+64,21,White);
    FString Net=GetNetMode()==NM_Standalone?TEXT("SOLO"):GetNetMode()==NM_ListenServer?TEXT("HOST"):TEXT("CONNECTED");
    if(Screen==1){
        const int K=Pilot->BenchGun,T=FMath::Clamp(K==1?P->RushLevel:P->OxideLevel,0,3);
        const float L=W-453,B=Top+435;
        Plate(L,B,388,259,Ink::Panel);Plate(L,B,388,3,Mint);
        Plate(L,B-101,388,97,Ink::Panel);
        Label(TEXT("The grid seized every city."),L+21,B-75,19,White);
        Label(TEXT("It uses our brains to think."),L+21,B-47,19,White);
        Label(TEXT("Get their minds onto the last train."),L+21,B-20,17,Gold);
        Label(FString::Printf(TEXT("THE BORROWED     /     %d OF 9 HOME"),Reclaim::Count(P->Freed)),L+21,B+28,18,Mint);
        Label(P->Freed==511?TEXT("Last train out. Nine seats filled."):TEXT("Q   Jam     E   Free     Lift   Extract"),L+21,B+60,20,White);
        Label(TEXT("Green flare? Take the core. Expect pursuit."),L+21,B+87,16,Muted);
        Plate(L+21,B+111,346,1,DW::C(0xADBABC,.45f));
        Label(TEXT("6   RUSH-9        7   OXIDE"),L+21,B+135,17,White);
        Label(FString::Printf(TEXT("%d COILS"),P->Coils),L+283,B+135,16,Gold);
        Label(FString::Printf(TEXT("%s   /   %s"),Airwave::Model(K),Airwave::Rank(T)),L+21,B+168,25,T==3?Red:Mint);
        Label(FString::Printf(TEXT("%d rpm     %d rounds     %s"),FMath::RoundToInt(60.f/Airwave::Period(K,T)),Airwave::Capacity(K,T),K==1?TEXT("SMG"):TEXT("CARBINE")),L+21,B+197,17,White);
        Label(T==3?FString(TEXT("A    /    ANIMAL")):FString::Printf(TEXT("U    Upgrade   /   %d coil%s"),T+1,T?TEXT("s"):TEXT("")),L+21,B+231,18,P->Coils>T?Gold:Muted);
        Label(TEXT("DUSTWAKE"),X-6,Top+199,116,White);
        Label(TEXT("THE CHOIR DISTRICT     /     ")+Net,X+2,Top+282,24,Gold);
        Plate(X,Top+321,3,45,Red);
        Label(DW::Job(P->Story),X+18,Top+344,23,White);
        Button(0,TEXT("DEPLOY          [ ENTER ]"),X,Top+399,377,true);
        Button(2,TEXT("COURIER  /  STASH"),X,Top+459,377);
        Button(50,TEXT("AUDIO STUDIO         [ L ]"),X,Top+519,377);
        Button(20,TEXT("MULTIPLAYER  /  CONTROLS"),X,Top+579,377);
        Button(5,TEXT("QUIT"),X,Top+639,377);
        if(Pilot->SaveTrouble||!Pilot->SaveNote.IsEmpty())Label(Pilot->SaveTrouble?FString(TEXT("Your progress is not being saved. Check the free space on your disk.")):Pilot->SaveNote,X,Top+716,18,Red);
        if(GetNetMode()==NM_Standalone){
            Button(36,Pilot->Pad?TEXT("HUNT    /    TRIANGLE"):TEXT("HUNT    /    H"),X+396,Top+399,246);
            Label(TEXT("BELLMOTHER     /     BOSS DROP"),X+396,Top+474,17,Gold);
            Label(TEXT("TIMMY II"),X+396,Top+535,26,White);
            Label(TEXT("1    2    3    A     /    ANIMAL"),X+396,Top+565,17,DW::C(0xFF5345));
            Label(TEXT("J     FLUX SPINE"),X+396,Top+596,16,Mint);
        }
    }else{
        Plate(X-28,Top+126,Screen==3?1295:795,580,Ink::Panel);
        Plate(X-28,Top+125,Screen==3?1295:795,4,Red);
        if(Screen==2){
            Label(TEXT("FIELD LOCKER"),X,Top+189,50,White);
            Label(FString::Printf(TEXT("%d SC in storage     /     %d successful extractions"),P->Bank,P->Exits),X,Top+244,21,Mint);
            Button(9,TEXT("SELL ALL SALVAGE"),X,Top+280,350,true);
            Button(7,FString(TEXT("SUIT     /     "))+(P->Dye==0?TEXT("EMBER"):P->Dye==1?TEXT("TIDAL"):TEXT("SULFUR")),X+365,Top+280,346);
            Button(10,FString::Printf(TEXT("ARMOR   %d/3     155 SC"),P->Armor),X,Top+345,350);
            Button(11,FString::Printf(TEXT("PACK   %d/3     100 SC"),P->Pockets),X+365,Top+345,346);
            Button(8,FString(TEXT("SIGHT    /    "))+DW::Optic(P->Optic),X,Top+410,350);
            Button(12,P->First?TEXT("FIRST PERSON"):TEXT("THIRD PERSON"),X+365,Top+410,346);
            int BaseTier=Pilot->Deck.Rank;
            Button(51,BaseTier==3?TEXT("TIMMY II     /     ANIMAL"):FString::Printf(TEXT("TIMMY   >   %s      %d SC"),BaseTier==2?TEXT("A"):BaseTier?TEXT("3"):TEXT("2"),75*(BaseTier+1)),X,Top+475,350);
            Button(52,TEXT("COURIER FITTING"),X+365,Top+475,346);
            Label(TEXT("Upgrade your starting tier. Every 8 host hits add a tier in the field."),X,Top+560,18,Muted);
            if(Pilot->Deck.Dirty)Label(TEXT("Save failed"),X,Top+588,18,Red);
        }else if(Screen==3){
            Label(TEXT("LISTENING ROOM"),X,Top+178,47,White);
            Label(TEXT("Select a take to hear it. Your choices carry into the raid."),X,Top+225,20,Muted);
            const int Values[]={P->GunTone,P->BootTone,P->SignalTone};
            const TCHAR* Titles[]={TEXT("GUNFIRE"),TEXT("FOOTSTEPS"),TEXT("FLARES")};
            const TCHAR* Names[]={TEXT("SNAP"),TEXT("ANVIL"),TEXT("VEIL"),TEXT("SCOUT"),TEXT("RANGER"),TEXT("HAULER"),TEXT("SIGNAL"),TEXT("THUNDER"),TEXT("TWINS")};
            const TCHAR* Hints[]={TEXT("Close crack with a bright outdoor tail"),TEXT("Heavy report with a metal catch"),TEXT("Soft report with a short tail"),TEXT("Light heel on pavement"),TEXT("Firm boot with cloth movement"),TEXT("Heavy sole and a second heel impact"),TEXT("One sharp pop at the top of the arc"),TEXT("Low launch with a rolling boom"),TEXT("Two quick reports overhead")};
            for(int i=0;i<3;i++){
                const float Y=Top+270+i*110;
                Label(FString::Printf(TEXT("0%d    /    %s"),i+1,Titles[i]),X,Y,19,Gold);
                Label(FString::Printf(TEXT("F%d   CYCLE"),i+5),X+597,Y,16,Muted);
                for(int j=0;j<3;j++){
                    float A=X+239*j;
                    Button(40+i*3+j,Names[i*3+j],A,Y+19,226,false);
                    if(Values[i]==j){Plate(A,Y+65,226,3,Mint);Plate(A+174,Y+40,7,7,Mint);}
                }
            }
            Plate(X+741,Top+156,1,505,DW::C(0x42545A));
            const float E=X+777;
            const int Group=FMath::Clamp(Pilot->FieldGroup,0,2),Take=3*Group+Values[Group];
            bool Ready=Pilot->CloseTrack&&Pilot->CloseTrack->HasField();
            Label(Ready?(Pilot->DemoVoice>0?TEXT("PLAYING"):TEXT("SELECTED")):TEXT("AUDIO DEVICE OR TAKES UNAVAILABLE"),E,Top+172,17,Ready?Mint:Red);
            Label(Group==0&&Pilot->OldTake?TEXT("LEGACY WREN"):Names[Take],E,Top+209,38,White);
            Label(Hints[Take],E,Top+245,18,Muted);
            for(int i=0;i<107;i++){
                float Amp=1+Envelope8[Take][i]*.353f;
                Plate(E+i*4,Top+309-Amp,2.3f,2*Amp,Gold);
            }
            Plate(E,Top+357,426,2,DW::C(0x334751));
            if(Pilot->DemoVoice>0&&Pilot->PreviewLength>0)Plate(E,Top+357,426*FMath::Clamp(1.f-Pilot->DemoVoice/Pilot->PreviewLength,0.f,1.f),2,Mint);
            Label(TEXT("WEAPON    /    1   2   3   4"),E,Top+397,17,Gold);
            const int V=Pilot->SelectedVoice;
            const int Devices[]={3,1,2,0};
            for(int j=0;j<4;j++){
                const int K=Devices[j];
                const TCHAR* Name=K!=3||Pilot->Bench==0||Pilot->OldTake?DW::Device(K):Pilot->Bench==2?TEXT("ANIMAL"):TEXT("TIMMY II");
                Button(K==3?35:14+K,Name,E+218*(j%2),Top+419+57*(j/2),208,K==V&&Group==0);
            }
            const TCHAR* Rooms[]={TEXT("YARD"),TEXT("KILN"),TEXT("48 M"),TEXT("WALL"),V==3?TEXT("SINGLE"):TEXT("ARCHIVE")};
            Button(13,FString(TEXT("SPACE    /    "))+Rooms[FMath::Clamp(P->Mix,0,4)],E,Top+548,426);
            Button(19,P->Music?TEXT("SCORE ON"):TEXT("SCORE OFF"),E,Top+618,200);
            Button(17,TEXT("I"),E+218,Top+618,97);
            Button(18,TEXT("II"),E+329,Top+618,97);
            Button(49,Pilot->Pad?TEXT("REPLAY     /    TRIANGLE"):TEXT("REPLAY     /    ENTER"),X+360,Top+618,344);
            Label(Group==0?TEXT("1   TIMMY II       J   ANIMAL + FLUX       5   WREN       F8   LEGACY"):Group==1?TEXT("Pavement     /     gravel     /     steel     /     tile"):TEXT("Launch     /     rising trail     /     overhead burst"),X,Top+585,17,Muted);
        }else if(Screen==4){
            Label(Pilot->Success?TEXT("EXTRACTED"):TEXT("SIGNAL LOST"),X,Top+210,59,Pilot->Success?Mint:Red);
            Label(FString::Printf(TEXT("Hosts down     %d           Items     %d"),Pilot->Fragged,Pilot->Recovered),X,Top+291,25,White);
            Label(FString::Printf(TEXT("%s    /    %d SC"),Pilot->Success?TEXT("ADDED TO STASH"):TEXT("LOST"),Pilot->Earned),X,Top+352,22,Gold);
            Label(P->Freed==511?TEXT("Last train departed. All nine minds are free."):Pilot->Completed?TEXT("Contract paid. Your next signal is waiting."):TEXT("Contract remains active."),X,Top+419,21,Muted);
            if(auto* Body=Cast<ARunner>(Pilot->GetPawn()))Label(Body->Carried?(FString(Pilot->Success?TEXT("HOME    /    "):TEXT("LOST    /    "))+Reclaim::Names(Body->Carried)):FString::Printf(TEXT("DEAD AIR    /    %d COILS %s"),Airwave::Count(Body->Stations),Pilot->Success?TEXT("BANKED"):TEXT("LOST")),X,Top+456,18,Mint);
            Button(2,TEXT("OPEN STASH"),X,Top+495,380,true);
        }else if(Screen==5){
            Label(TEXT("FIELD RADIO"),X,Top+205,51,White);
            Label(TEXT("The raid keeps running. Return to the lift to keep your pack."),X,Top+287,20,Gold);
            Button(0,TEXT("RESUME"),X,Top+326,410,true);
            Button(19,P->Music?TEXT("SCORE   /   ON"):TEXT("SCORE   /   OFF"),X,Top+389,410);
            Button(21,Pilot->Muted?TEXT("VOICE   /   MUTED"):TEXT("VOICE   /   ON"),X,Top+452,410);
            Button(6,TEXT("ABANDON RAID"),X,Top+515,410);
        }else{
            Label(TEXT("COURIER MANUAL"),X,Top+176,46,White);
            Label(Pilot->Pad?TEXT("L3   Sprint      R3   Slide / crouch      Circle   Roll      Cross   Jump"):TEXT("WASD   Move     Shift   Sprint     C   Slide     Alt   Roll     Space   Jump"),X,Top+238,20,White);
            Label(Pilot->Pad?TEXT("L2   Aim      R2   Fire      Square   Loot / reload      Triangle   Swap"):TEXT("Mouse   Look / fire / focus       1 2 3 4   Relics       R   Reload"),X,Top+275,20,White);
            Label(Pilot->Pad?TEXT("L1   Pulse     R1   Shoulder     Up   Patch     Down   View     Select   Map"):TEXT("E   Loot or call lift       Q   Pulse       F   Heal       M   Map"),X,Top+312,20,White);
            Label(TEXT("V   View     B   Shoulder     G   Sight     Hold I   Inspect     Z   Mark"),X,Top+349,20,White);
            Label(TEXT("Hold T   Nearby voice    /    Y   Mute incoming voice"),X,Top+386,20,Mint);
            Label(TEXT("Join by host IP using Join.cmd. Choose the same crew to team up."),X,Top+431,19,Gold);
            Button(4,Pilot->Crew==0?TEXT("CREW  /  RIVAL"):Pilot->Crew==1?TEXT("CREW  /  AMBER"):TEXT("CREW  /  TIDE"),X,Top+463,342);
            if(GetNetMode()==NM_Standalone)Button(22,TEXT("HOST A LAN RAID"),X+359,Top+463,349,true);
            Label(TEXT("Hold E to revive a crewmate. Hold F to recover with one patch."),X,Top+561,18,Muted);
        }
        if(Screen!=5)Button(1,TEXT("BACK TO RELAY"),X,Top+618,331);
    }
    Label(TEXT("DUSTWAKE    /    WORKSHOP      +      CHOIR DISTRICT"),X,Top+756,16,Muted);
    Label(TEXT("SCORE    /    SCOTT BUCKLEY    CC BY 4.0"),W-397,Top+756,16,White);
    Label(TEXT("PACK   /   BERK GEDIK      +      POLY HAVEN"),W-397,Top+777,14,Muted);
}
void ARelayHUD::Field(ARunner* R){
    using namespace Ink;
    const FVector P=R->GetActorLocation();
    const float X=W/2,Y=H/2;
    const int Sec=FMath::Max(0,int(R->TimeLeft));
    auto EdgeFade=[&](bool Below){
        const float Height=Below?172.f:148.f;
        for(int j=0;j<35;j++){
            const float A=FMath::RoundToFloat(j*Height*S/35),B=FMath::RoundToFloat((j+1)*Height*S/35);
            DrawRect(DW::C(0x060C0F,(Below?.59f:.69f)*FMath::Pow(1.f-j/35.f,1.56f)),0,Below?H*S-B:A,W*S,B-A);
        }
    };
    EdgeFade(false);EdgeFade(true);
    const auto Paper=DW::C(0xF4F2E9),Amber=DW::C(0xF3BF67),Aqua=DW::C(0x9DD8BE),Dark=DW::C(0x050A0C,.68f);
    const auto Goal=R->MetGoal()?Aqua:Amber;
    for(int i=0;i<3;++i)Stroke(39+i*8,60,50+i*8,39,Goal,4.3f);
    Label(R->MetGoal()?TEXT("RETURN TO A LIFT"):TEXT("COURIER   /   07"),85,40,15,Goal);
    Label(DW::Job(R->ContractId),85,64,21,Paper);
    Label(FString::Printf(TEXT("%02d:%02d"),Sec/60,Sec%60),W-84,54,32,Sec<60?Red:Paper,true);
    for(int j=0;j<23;++j){
        float U=(j+1)*.248f,V=U+.22f;
        Stroke(W-145+11*FMath::Cos(U),54+11*FMath::Sin(U),W-145+11*FMath::Cos(V),54+11*FMath::Sin(V),Sec>15*j?Amber:Dark,2);
    }
    Stroke(W-145,54,W-145,47,Paper,1.5);Stroke(W-145,54,W-139,56,Paper,1.5);
    auto Rot=Pilot->GetControlRotation();
    for(int i=-12;i<=12;i++){
        float Rel=FRotator::NormalizeAxis(i*15-Rot.Yaw);
        if(FMath::Abs(Rel)>47||i==12)continue;
        float U=X+Rel*4.4;
        Stroke(U,46,U,i%3?51:58,White,1);
        if(i%3==0){
            const TCHAR* Directions[]={TEXT("N"),TEXT("NE"),TEXT("E"),TEXT("SE"),TEXT("S"),TEXT("SW"),TEXT("W"),TEXT("NW")};
            Label(Directions[(i/3+8)%8],U,30,19,White,true);
        }
    }
    Stroke(X,56,X,63,Red,3);
    TArray<FVector2D,TInlineAllocator<16>> Markers;
    auto Mark=[&](FVector Where,const FString& Name,FLinearColor Color,bool Edge=false){
        FVector2D Point=FVector2D::ZeroVector;
        bool Front=Pilot->ProjectWorldLocationToScreen(Where,Point);
        float U=Point.X/S,V=Point.Y/S;
        if(R->Zoom&&(Where-P).Size()>1100)return;
        if(!Front||U<76||U>W-76||V<93||V>H-96){
            if(!Edge)return;
            float Angle=FRotator::NormalizeAxis((Where-P).Rotation().Yaw-Rot.Yaw);
            U=Angle>0?W-87:87;V=Y+(Where.Y>0?50:-50);
        }
        if(Name.IsEmpty()){
            if(FMath::Square(U-X)+FMath::Square(V-Y)<42.f*42.f)return;
            for(const auto& Other:Markers)if(FMath::Abs(Other.X-U)<64&&FMath::Abs(Other.Y-V)<39)return;
        }
        Markers.Emplace(U,V);
        Stroke(U,V-7,U+7,V,Color);Stroke(U,V-7,U-7,V,Color);
        Stroke(U,V+7,U+7,V,Color);Stroke(U,V+7,U-7,V,Color);
        if(!Name.IsEmpty()){
            const float Width=12+Name.Len()*9.5f;
            Plate(U-Width/2,V-34,Width,21,Ink::Panel);
            Label(Name,U,V-24,16,Color,true);
        }
    };
    const int Heard=Airwave::Count(R->Stations);
    if(!R->Zoom&&!R->Checking&&R->Inspect<.06f&&R->RecentShot<=0){
        Label(Reclaim::Mission(R->Carried,Pilot->Profile->Freed),85,94,16,Aqua);
        if(Heard)Label(FString::Printf(TEXT("Rooftop calls     %d / 3"),Heard),85,141,15,Gold);
        else if(R->Carried)Label(Reclaim::Names(R->Carried),85,141,15,Gold);
        else if(R->Pulse<=0)Label(Pilot->Pad?TEXT("L1   Jam     /     Square   Rescue"):TEXT("Q   Jam     /     E   Rescue"),85,141,15,Paper);
        const TCHAR* Key=Pilot->Pad?TEXT("LEFT"):TEXT("X");
        Label(R->CableOut?FString::Printf(TEXT("[%s]   RELEASE"),Key):R->ReelCooldown>0?FString::Printf(TEXT("C STRING   %.1fs"),R->ReelCooldown):FString::Printf(TEXT("[%s]   C STRING"),Key),85,117,15,R->HookReady?Mint:Muted);
        if(R->HookReady&&!R->ReelTime)Mark(R->HookSpot+FVector(0,0,101),FString::Printf(TEXT("[%s]  %dm"),Key,int(FVector::Distance(R->HookSpot,P)/100)),Mint);
        else if(!R->ReelTime){
            double Best=3600;int Id=-1;
            for(int i=0;i<3;i++){
                const double Dist=FVector::Distance(Airwave::Tower(i),P);
                if(!(R->Stations&(1<<i))&&Dist>245&&Dist<Best){Id=i;Best=Dist;}
            }
            if(Id>=0)Mark(Airwave::Tower(Id)+FVector(0,0,184),TEXT("DEAD AIR"),Aqua);
        }
    }
    if(R->Zoom&&R->HookReady&&!R->ReelTime&&R->RecentShot<=0)
        Mark(R->HookSpot+FVector(0,0,101),Pilot->Pad?TEXT("LEFT"):TEXT("X"),Mint);
    if(Pilot->PingTime>0)Mark(Pilot->PingPoint+FVector(0,0,48),FString::Printf(TEXT("MARK   %d m"),int(FVector::Distance(Pilot->PingPoint,P)/100)),Mint,true);
    for(int i:{1,2}){
        int Dis=int(DW::Flat(R,DW::Exit(i))/100);
        if(Dis>5&&(R->Scan>0||Dis<50||R->MetGoal()))Mark(DW::Exit(i)+FVector(0,0,907),FString::Printf(TEXT("%s   %d m"),i==1?TEXT("EAST"):TEXT("WEST"),Dis),Mint,true);
    }
    for(TActorIterator<ABoxCache> It(GetWorld());It;++It){
        float D=DW::Flat(*It,P);
        if(It->Tier>=6){
            if(D<4500&&D>230)Mark(It->GetActorLocation()+FVector(0,0,98),It->Label(),Mint,true);
            continue;
        }
        if((R->Scan>0&&D<3900)||(D<1850&&D>280)||It->Tier==5&&R->ContractId==4){
            Mark(It->GetActorLocation()+FVector(0,0,139),It->Tier==5?TEXT("ARCHIVE"):D<1150?FString::Printf(TEXT("%d m"),int(D/100)):FString(),Gold);
        }
    }
    for(TActorIterator<ASentry> B(GetWorld());B;++B){
        if(B->Hull<=0||DW::Flat(*B,P)>6000&&R->ContractId!=6)continue;
        if(B->Grade==3){
            const float Dist=DW::Flat(*B,P);
            if(Dist<4850&&!Pilot->ShowMap&&!R->Fading){
                const float LifeRatio=FMath::Clamp(B->Hull/1080.f,0.f,1.f);
                Plate(X-189,86,378,39,DW::C(0x090F12,.74f));
                Label(TEXT("BELLMOTHER"),X-176,102,18,Paper);
                const TCHAR* State=B->Jam?TEXT("JAMMED"):B->Plume>0?TEXT("FIRE SWEEP"):B->Charge>0?(B->Mode?TEXT("JUMP"):TEXT("DODGE")):B->Hull<540?TEXT("ENRAGED"):TEXT("HUNTING");
                Label(State,X+111,102,16,B->Jam?Mint:Amber,true);
                Plate(X-189,122,378*LifeRatio,3,B->Jam?Mint:Red);
            }
        }
        if(B->Grade<2&&B->Jam&&DW::Flat(*B,P)<1050){
            if(DW::Flat(*B,P)>255)Mark(B->GetActorLocation()+FVector(0,0,139),FString::Printf(TEXT("%s   %.1fs"),Reclaim::Identity(B->Mind),B->Jam),Mint,true);
            continue;
        }
        if(B->Charge||B->Jam||(R->Scan&&DW::Flat(*B,P)<4400)||(B->Grade>=2&&R->ContractId==3)||(B->Grade==3&&R->ContractId==6)){
            auto Tag=B->Jam>0?TEXT("JAMMED"):B->Charge>0?(R->Pulse<=0?(Pilot->Pad?TEXT("L1  /  JAM"):TEXT("Q  /  JAM")):B->Mode?TEXT("JUMP"):B->Grade==1?TEXT("FLAME"):TEXT("DODGE")):B->Grade==3?TEXT("BELLMOTHER"):B->Grade==2?TEXT("CARILLON"):TEXT("");
            Mark(B->GetActorLocation()+FVector(0,0,B->Grade==3?420:B->Grade==2?270:132),Tag,B->Jam?Mint:Red);
        }
    }
    for(TActorIterator<ARunner> I(GetWorld());I;++I)if(*I!=R&&I->Active&&R->CrewId&&I->CrewId==R->CrewId)
        Mark(I->GetActorLocation()+FVector(0,0,141),I->Fading>0?TEXT("DOWN"):TEXT("CREW"),I->Fading>0?Red:Mint,I->Fading>0);
    const int Sight=Pilot->Profile->Optic;
    const FLinearColor Struck=R->HitKind==2?Red:R->HitKind==1?Gold:White;
    const FLinearColor Aim=R->FlashHit>0?Struck:R->Zoom?Gold:White;
    // The gap is the real cone, seen through the lens the player has at this moment.
    const float Gap=4.f+R->Spread()*W*.5f/FMath::Tan(FMath::DegreesToRadians(.5f*Pilot->PlayerCameraManager->GetFOVAngle()))+R->Kick*3.f;
    const bool Scoped=R->GunId()==2&&!R->ThirdPerson&&R->Feel.ViewAim>.86f;
    if(Scoped)Scope(FMath::SmoothStep(.86f,.98f,R->Feel.ViewAim));
    if(!R->IsRolling()&&!Scoped){
    if(R->Tool!=3&&!R->ThirdPerson&&R->AimEase>.72f&&Sight==0){
        // Leave the irons readable. Only a fine zeroing dot follows the actual ray.
        const float Weight=FMath::SmoothStep(.72f,.96f,R->AimEase);
        Plate(X-2,Y-2,4,4,DW::C(0x061515,.6f*Weight));
        Plate(X-1.35f,Y-1.35f,2.7f,2.7f,DW::C(R->Tool==2?0x98FFF2:0xFFD484,Weight));
    }else if(R->Tool==3&&!R->ThirdPerson&&R->AimEase>.78f&&Sight==0){
        // Centre pip stays on the sight line while the housing moves independently.
        Plate(X-3,Y-3,6,6,DW::C(0x2F0E02,.44f));
        Plate(X-2,Y-2,4,4,DW::C(0xFF6036));Plate(X-1,Y-1,2,2,Paper);
        for(int D:{-1,1})Stroke(X+D*11,Y,X+D*19,Y,Amber,1.4);
        Stroke(X,Y+10,X,Y+14,Amber,1.4);
    }else{
    Plate(X-1.5,Y-1.5,3,3,Aim);
    if(Sight==0||Sight==2)for(int i=0;i<4;i++){
        float A=i*PI*.5f,U=FMath::Cos(A),V=FMath::Sin(A);
        Stroke(X+U*Gap,Y+V*Gap,X+U*(Gap+(Sight==2?19:7)),Y+V*(Gap+(Sight==2?19:7)),Aim,1.7);
    }
    if(Sight==0&&R->Zoom)for(int i=0;i<28;i++){
        float a=i*PI/14,b=(i+1)*PI/14;
        Stroke(X+18*FMath::Cos(a),Y+18*FMath::Sin(a),X+18*FMath::Cos(b),Y+18*FMath::Sin(b),Aim,1);
    }
    if(Sight==1)for(int s:{-1,1})for(int j:{-1,1})Stroke(X+s*Gap,Y,X+s*(Gap+9),Y+12*j,Aim,2);
    }
    }
    if(R->FlashHit>0){
        // White: it landed. Gold: it hurt. Red: it is finished. The mark jumps out and settles back.
        const float Out=(R->HitKind==2?9.f:R->HitKind==1?6.f:3.5f)*FMath::Clamp(R->FlashHit/.16f,0.f,1.f),In=7+Out,Long=R->HitKind==2?12.f:R->HitKind==1?10.f:8.f;
        for(int s:{-1,1})for(int j:{-1,1})Stroke(X+s*In,Y+j*In,X+s*(In+Long),Y+j*(In+Long),Struck,R->HitKind?3.2f:2.4f);
    }
    if(R->DamageGlow>0)for(int j=0;j<13;j++){
        auto Bleed=DW::C(0xD71A05,R->DamageGlow*(1-j/13.f)*.75f);
        Plate(j*5,0,5,H,Bleed);Plate(W-5-j*5,0,5,H,Bleed);Plate(0,j*5,W,5,Bleed);Plate(0,H-5-j*5,W,5,Bleed);
    }
    const auto Life=R->Hp<36?Red:Paper;
    Stroke(42,H-78,62,H-78,Dark,7);Stroke(52,H-88,52,H-68,Dark,7);
    Stroke(42,H-79,62,H-79,Life,5);Stroke(52,H-89,52,H-69,Life,5);
    Label(FString::FromInt(R->Hp),74,H-79,28,Life);
    Label(FString::Printf(TEXT("F    %d PATCH      Q    %s"),R->Packs,R->Pulse>0?*FString::FromInt(FMath::CeilToInt(R->Pulse)):TEXT("PULSE")),143,H-78,16,Paper);
    for(int j=0;j<5;j++){
        float U=42+j*52;
        Plate(U,H-55,50,7,Dark);
        Plate(U,H-55,50*FMath::Clamp(5.f*R->Hp/R->Maximum-j,0.f,1.f),7,Life);
    }
    Plate(42,H-42,258,2.5,Dark);Plate(42,H-42,258*R->Stamina/100.f,2.5,Aqua);
    const float AX=W-105;
    if(R->Timmy()){
        for(int j=0;j<16;++j)Plate(W-255+14*j,H-149,14.2,120,DW::C(0x080E13,.53f*FMath::SmoothStep(0.f,6.f,float(j))));
        Plate(W-35,H-149,2,119,R->RelayDrive?DW::C(0x48EAF7):DW::C(0xD23730));
    }
    Label(FString::Printf(TEXT("%02d"),R->Magazine),AX-25,H-70,53,R->Magazine<3?Red:Paper,true);
    Stroke(AX+7,H-50,AX+15,H-87,Muted,1.3);
    Label(FString::FromInt(R->Reserve),AX+23,H-63,22,Paper);
    if(R->Timmy()){
        const int Tier=R->AnimalStage();
        const FLinearColor Ruby=DW::C(0xFF423D),Ice=DW::C(0x48EAF7);
        const float Glow=.18f+.10f*FMath::Sin(GetWorld()->GetTimeSeconds()*6.f);
        Label(TEXT("TIMMY II"),AX-93,H-77,18,Paper,true);
        for(int k=0;k<4;k++){
            const float U=AX-107+k*23;
            const bool Selected=k==Tier;
            const FString Tag=k==3?TEXT("A"):FString::FromInt(k+1);
            if(Selected&&k==3){
                for(int m=1;m<=4;m++)Plate(U-10-m,H-117-m,20+m*2,22+m*2,DW::C(0xFF0E17,Glow*.51f));
            }
            if(Selected)Plate(U-9,H-116,18,20,DW::C(0xC61721));
            Label(Tag,U,H-106,Selected?20:16,Selected?Paper:Ruby,true);
            Plate(U-9,H-93,18,2,Dark);
            Plate(U-9,H-93,18*FMath::Clamp((R->ChargeHits-k*8)/8.f+(k==3&&Tier==3?1.f:0.f),0.f,1.f),2,Ruby);
        }
        Label(Tier==3?TEXT("ANIMAL"):FString::Printf(TEXT("%d / 8"),R->ChargeHits%8),AX+17,H-106,15,Tier==3?Ruby:Paper,true);
        Label(R->RelayDrive?TEXT("J   FLUX SPINE   ON"):TEXT("J   FLUX SPINE   OFF"),AX-48,H-135,16,R->RelayDrive?Ice:Muted,true);
    }else if(R->Kit)Label(FString::Printf(TEXT("%s  /  %s"),Airwave::Model(R->Kit),Airwave::Rank(R->Tune())),AX-132,H-78,18,R->Tune()==3?Red:R->Kit==1?Mint:Gold,true);
    else Label(DW::Device(R->Tool),AX-121,H-78,19,Paper,true);
    Label(FString::Printf(TEXT("%d / %d     %d SC"),R->Cargo,R->Capacity,R->Value),AX-(R->Timmy()?93:121),H-54,15,Amber,true);
    for(int j=0;j<R->MagSize();j++){
        const float Dx=115.f/R->MagSize();
        Plate(AX-53+j*Dx,H-42,Dx-1.7f,3.4f,j<R->Magazine?Amber:Dark);
    }
    if(R->Buffer>0){
        for(int i=0;i<2;++i)Plate(42+i*72,H-105,FMath::Clamp((R->Buffer-11*i)/11.f,0.f,1.f)*68,3.5f,Mint);
    }
    if(R->Fracture>.01f){
        const auto Shard=DW::C(0x8CE1F9,FMath::Clamp(R->Fracture*1.88f,0.f,1.f));
        if(!R->Fading)Label(TEXT("SHIELD LOST"),X,Y+68,15,Shard,true);
    }
    FString Prompt;
    if(R->Fading>0){
        Label(FString::Printf(TEXT("DISTRESS    /    %02d s"),FMath::CeilToInt(R->Fading)),X,Y+67,24,Red,true);
        Prompt=R->Recovery>0?TEXT("RECOVERING"):R->Packs>0?TEXT("HOLD F    /    USE ONE PATCH"):TEXT("WAIT FOR YOUR CREW");
    }else if(R->Recovery>0)Prompt=TEXT("RESTORING CREW");
    else if(R->CrewId&&R->CanReach())Prompt=TEXT("HOLD E    /    REVIVE");
    else if(R->Lift>0)Prompt=FString::Printf(TEXT("HOLD THE LIFT    %.1f"),R->Lift)+(R->Fits(R->Near())?TEXT("      [E]    ")+R->Near()->Label():FString());
    else if(auto* Host=R->Disconnectable())Prompt=FString::Printf(TEXT("[%s]   DISCONNECT   /   %s"),Pilot->Pad?TEXT("SQUARE"):TEXT("E"),Reclaim::Identity(Host->Mind));
    else if(R->PostHere()>=0)Prompt=TEXT("[E]   TUNE DISTRESS CALL   /   +1 COIL");
    else if(R->LiftFirst(R->Near()))Prompt=TEXT("[E]   CALL THE LIFT    /    10s");
    else if(auto* C=R->Near();C&&Rot.Pitch<40&&Rot.Pitch>-90&&!R->Zoom&&R->Inspect<.1f&&R->Reload<=0&&R->RecentShot<=0)Prompt=C->Person()?TEXT("[E]    ")+C->Label():R->Digging==C?FString(TEXT("SEARCHING")):!R->Fits(C)?TEXT("PACK FULL    /    ")+C->Label():(!C->Left&&!R->Room()?TEXT("[E]    SWAP    /    "):TEXT("[E]    SEARCH    /    "))+C->Label();
    if(!Prompt.IsEmpty()){
        float PromptY=R->Fading>0?Y+106:H-117;
        Plate(X-197,PromptY-20,394,40,Ink::Panel);Label(Prompt,X,PromptY,20,Mint,true);
    }
    if(R->Recovery>0)Plate(X-223,Y+128,446*R->Recovery,4,Mint);
    if(R->Reload||R->Heal)Label(R->Heal?TEXT("HEALING"):TEXT("RELOADING"),X,Y+51,18,White,true);
    if(Pilot->NoticeTime>0&&Prompt.IsEmpty())Label(Pilot->Notice,X,H-113,21,Mint,true);
    if(R->ReelTime<=0&&Rot.Pitch<40&&R->TimeLeft>350&&R->SpeedBlend<18.f&&R->RecentShot<=0&&!R->Zoom&&!R->Fading&&R->Inspect<.05f&&R->Reload<=0)Label(Pilot->Pad?TEXT("L3   Sprint     R3   Slide     Circle   Roll     Square   Loot / reload     Down   View"):TEXT("SHIFT   Sprint     C   Slide     ALT   Roll     V   View     E   Loot     M   Map"),X,H-44,16,Paper,true);
    if(Pilot->Talk||Pilot->RadioLamp>0||Pilot->Muted)Label(Pilot->Talk?TEXT("LIVE MIC   /   26 m"):Pilot->Muted?TEXT("VOICE MUTED"):TEXT("LOCAL VOICE"),W-215,115,18,Mint);
    if(Pilot->ShowMap){
        Plate(X-332,Y-341,664,682,Ink::Panel);
        Label(TEXT("CHOIR DISTRICT      /      NORTH"),X,Y-315,21,White,true);
        for(int i=-5;i<=5;i++){Stroke(X+i*55,Y-275,X+i*55,Y+275,Muted,1);Stroke(X-275,Y+i*55,X+275,Y+i*55,Muted,1);}
        auto Dot=[&](FVector V,FLinearColor Col,int Size){Plate(X+V.Y*.024f-Size*.5f,Y-V.X*.024f-Size*.5f,Size,Size,Col);};
        for(int i=0;i<3;i++)if(!(R->Stations&(1<<i)))Dot(Airwave::Tower(i),DW::C(0x8DC7FF),13);
        for(int i:{1,2})Dot(DW::Exit(i),Mint,17);
        for(TActorIterator<ABoxCache> I(GetWorld());I;++I)Dot(I->GetActorLocation(),Gold,6);
        for(TActorIterator<ASentry> I(GetWorld());I;++I)if(I->Hull>0&&(R->Scan||I->Grade>=2))Dot(I->GetActorLocation(),I->Grade==3?DW::C(0xFF6633):Red,I->Grade==3?17:9);
        if(W>1120){
            Plate(X-553,Y-222,208,444,Ink::Panel);
            Label(TEXT("LAST TRAIN"),X-532,Y-193,18,Gold);
            for(int j=0;j<9;j++){
                const bool Home=(Pilot->Profile->Freed&(1<<j))!=0,Safe=(R->Carried&(1<<j))!=0;
                const float Row=Y-151+39*j;
                Label(Reclaim::Identity(j),X-532,Row,17,Paper);
                Label(Home?TEXT("HOME"):Safe?TEXT("CARRY"):TEXT("LINKED"),X-445,Row,16,Home?Mint:Safe?Gold:Muted);
            }
            Label(TEXT("VENA   /   BELLMOTHER"),X-532,Y+192,14,Muted);
        }
        Dot(P,White,12);Stroke(X+P.Y*.024,Y-P.X*.024,X+P.Y*.024+Rot.Vector().Y*25,Y-P.X*.024-Rot.Vector().X*25,White,3);
        Label(TEXT("WHITE   You       GOLD   Salvage       BLUE   Relay      MINT   Lift       RED   Hosts"),X,Y+308,17,White,true);
    }else if(Pilot->ShowBag){
        Plate(X-240,Y-86,480,172,Ink::Panel);
        Label(FString::Printf(TEXT("FIELD PACK    %d / %d"),R->Cargo,R->Capacity),X,Y-39,26,Gold,true);
        Label(FString::Printf(TEXT("%d SC at risk    /    %d hosts down"),R->Value,R->Kills),X,Y+4,20,White,true);
        Label(DW::Job(R->ContractId),X,Y+42,18,Mint,true);
        Label(Reclaim::Names(R->Carried),X,Y+74,17,Gold,true);
    }
}


#include "StudioView.inl"
