#include "Palette.h"
#include "WrenTrack.h"
#include "Airwave.h"
#include "Reclaim.h"
#include "Envelope.inl"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "Engine/Font.h"
#include "CanvasItem.h"
#include "Press.h"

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
    FPen Pen;Pen.Canvas=Canvas;Pen.Base=FontDW;Pen.S=S;
    Pen.Say(Text,X,Y,Size*1.04f,Color,Size>=22?Press::Strong:Press::Plain,Center?0:-1);Pen.Flush();
}
void ARelayHUD::Button(int32 Id,const FString& Text,float X,float Y,float Width,bool Hot){
    float MX=0,MY=0;
    const bool Hover=!Pilot->Pad&&Pilot->GetMousePosition(MX,MY)&&MX>=X*S&&MX<=(X+Width)*S&&MY>Y*S&&MY<(Y+48)*S;
    if(Hover)Pilot->FocusMenu=Id;
    const bool On=Hover||(Pilot->Pad&&Pilot->ItemFocus==Id);
    FPen Pen;Pen.Canvas=Canvas;Pen.Base=FontDW;Pen.S=S;
    const FLinearColor Amber=DW::C(uint32(Press::Amber)),Bone=DW::C(uint32(Press::Bone)),Dark=DW::C(uint32(Press::Dark));
    Pen.Bar(X,Y,Width,46,Hot?Amber:Dark*FLinearColor(1,1,1,.62f));
    if(On&&!Hot)Pen.Fade(X,Y,Width,46,Amber*FLinearColor(1,1,1,.42f),Amber*FLinearColor(1,1,1,.12f));
    Pen.Frame(X,Y,Width,46,On?2.f:1.2f,On&&Hot?Bone:Hot||On?Amber:Bone*FLinearColor(1,1,1,.24f));
    Pen.Say(Text,X+16,Y+23,21,Hot?Dark:Bone,Press::Strong,-1,.02f);Pen.Flush();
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
    auto* R=Cast<ARunner>(Pilot->GetPawn());
    if(Pilot->Screen==3||Pilot->Screen==6)Lobby();
    else if(Pilot->Screen||R){
        // Small screens get larger letters: a phone shows the same things on a sheet that is a quarter smaller.
        S=FMath::Min(Canvas->SizeY/FMath::GetMappedRangeValueClamped(FVector2f(480,760),FVector2f(600,810),float(Canvas->SizeY)),Canvas->SizeX/1180.f);
        W=Canvas->SizeX/S;H=Canvas->SizeY/S;
        if(Pilot->Screen)Pages();else Field(R);
    }
}
void ARelayHUD::Lobby(){
    using namespace Ink;
    const int Screen=Pilot->Screen;
    auto* P=Pilot->Profile.Get();
    if(!Site::Hospital){
        if(!TitleArt)TitleArt=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Relay/courier.courier"));
        if(TitleArt){const float Span=FMath::Max(W,H*1.778f);DrawTexture(TitleArt,(W-Span)*S*.5f,(H-Span/1.778f)*S*.5f,Span*S,Span*S/1.778f,0,0,1,1,FLinearColor::White,BLEND_Opaque);}
    }
    Plate(0,0,W,H,DW::C(0x070B0A,.62f));
    if(Screen==6){FDWDesk::Paint(this);return;}
    const float X=W*.062f,Top=(H-810)/2;
    Plate(X-28,Top+126,1295,580,Ink::Panel);Plate(X-28,Top+125,1295,3,Gold);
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
    Button(1,TEXT("BACK"),X,Top+618,331);
}
#include "StudioView.inl"
