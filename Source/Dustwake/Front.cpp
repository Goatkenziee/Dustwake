#include "Palette.h"
#include "Front.h"
#include "Press.h"
#include "Raid.h"
#include "Haul.h"
#include "Airwave.h"
#include "Reclaim.h"
#include "Earshot.h"
#include "WrenTrack.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "Engine/Font.h"
#include "Misc/PackageName.h"
// Home, locker, results, pause and crew. The words lie straight on the picture, like the signs in the building:
// no boxes, one amber bar that follows the hand, and a typed line at the bottom that says what a thing does.
using namespace Press;
struct FFrontFace
{
    double Last=-1;
    int32 Page=-1,Hot=-1;
    float Age=0,HotAge=0,Purse=-1;                          // seconds on this page, seconds on this word, and the money that counts up
    TMap<int32,float> Glow;
    TArray<float> Line;double Drawn=0;int32 Held=-1;       // what has just been heard, as a line of bars, and the slider in the hand
};
namespace {
FLinearColor Tone(int32 Hex,float Alpha=1){return DW::C(uint32(Hex),FMath::Clamp(Alpha,0.f,1.f));}
float Ease(float X){X=FMath::Clamp(X,0.f,1.f);return 1-(1-X)*(1-X)*(1-X);}
FString Clock(float Seconds){const int32 T=FMath::Max(0,FMath::CeilToInt32(Seconds));return FString::Printf(TEXT("%d:%02d"),T/60,T%60);}
FString Money(int32 N){FString Text=FString::FromInt(FMath::Abs(N));for(int32 i=Text.Len()-3;i>0;i-=3)Text=Text.Left(i)+TEXT(",")+Text.Mid(i);return N<0?TEXT("-")+Text:Text;}
struct FView{float X,Y,Z,Yaw,Pitch,Side,Ahead,Up;};         // and how far the camera glides while we look
const FView Views[]={
    {-9260,190,176,-4,8,-150,60,0},                         // admissions, the stairs
    {-6500,40,150,1,2.5f,0,260,0},                          // the long corridor
    {-3180,-520,150,200,10,120,0,20},                       // the courtyard in the snow
    {2700,-160,150,2,8,190,0,0},                            // the jars
    {-5220,1940,660,-90,-18,-140,0,0},                      // the theatre from the last row
    {-4380,-2760,160,196,1,0,190,0},                        // a ward
    {-9150,-1060,650,28,-6,0,150,0},                        // the gallery
};
constexpr float Hold=11.f;
}
// In the hospital the contracts are about the hospital, on the street about the street. The numbers behind them are the same.
FString Front::Task(int32 Id){
    if(!Site::Hospital)return DW::Job(Id);
    switch(Id){
        case 0:return TEXT("Bring somebody out, or three things worth carrying.");
        case 1:return TEXT("Silence four of the Choir and get out.");
        case 2:return TEXT("Carry out 350 in scrip.");
        case 3:return TEXT("Silence one of the walking bells.");
        case 4:return TEXT("Find the black archive.");
        case 6:return TEXT("Destroy the Bellmother and get out.");
        default:return TEXT("Five things in the pack, five machines on the floor.");
    }
}
bool Front::InPage(){static const bool On=FParse::Param(FCommandLine::Get(),TEXT("InPage"));return On;}
FString Front::Elsewhere(){
    const FString There=Site::Hospital?TEXT("/Game/Choir"):TEXT("/Game/Cecilia/Cecilia");
    return !InPage()&&FPackageName::DoesPackageExist(There)?There:FString();
}
bool Front::Shot(double Time,FVector& At,FRotator& Turn,float& Lens,float& Dim){
    if(!Site::Hospital)return false;
    constexpr int32 N=UE_ARRAY_COUNT(Views);
    const int32 i=int32(FMath::Fmod(Time/Hold,double(N)));const float T=float(FMath::Fmod(Time,double(Hold)))/Hold;const auto& V=Views[i];
    const float Go=T-.5f;const FRotator Flat(0,V.Yaw,0);
    At=FVector(V.X,V.Y,V.Z)+Flat.RotateVector(FVector(V.Ahead*Go,V.Side*Go,V.Up*Go));
    Turn=FRotator(V.Pitch+.5f*FMath::Sin(T*3.1f),V.Yaw+1.6f*Go,.25f*FMath::Sin(T*2.3f));Lens=72;
    Dim=FMath::Max(1-FMath::SmoothStep(0.f,.09f,T),FMath::SmoothStep(.93f,1.f,T));
    return true;
}
namespace {
struct FFront
{
    ARelayHUD* U;ARelayPilot* Me;URelayProfile* P;FFrontFace& Face;const ARaidState* State;
    FPen Pen;
    float W,H,D,M;                                          // the sheet, the time that passed, and the margin
    float MX=-1,MY=-1;
    bool Tall;                                              // room for everything. On a phone the sheet is only 600 high
    int32 Hot=-1;FString Note;

    float In(int32 i)const{return Ease((Face.Age-.035f*i)/.30f);}
    // Something that can be picked. True while the hand is on it.
    bool Over(int32 Id,float X,float Y,float Wide,float High,const FString& Says=FString()){
        Me->Shown.Add(Id);
        const bool On=Me->Pad?Me->ItemFocus==Id:MX>=X&&MX<=X+Wide&&MY>=Y&&MY<Y+High;
        if(On){Hot=Id;Note=Says;if(!Me->Pad)Me->FocusMenu=Id;}
        return On;
    }
    float Glow(int32 Id,bool On){float& G=Face.Glow.FindOrAdd(Id);G=FMath::FInterpTo(G,On?1.f:0.f,D,On?20.f:9.f);return G;}
    // A word one can pick, as large as a sign.
    void Word(int32 Id,const FString& Text,float X,float Y,float Size,const FString& Says,int32 Step,bool Main=false){
        const float High=Size*1.5f,Wide=430,A=In(Step),G=Glow(Id,Over(Id,X-14,Y-High*.5f,Wide,High,Says));
        X-=(1-A)*26;
        if(G>.01f){Pen.Bar(X-14,Y-High*.5f,5,High,Tone(Amber,G));Pen.Fade(X-9,Y-High*.5f,Wide*(.35f+.65f*G),High,Tone(Amber,.30f*G*A),Tone(Amber,0));}
        Pen.Say(Text,X+10*G,Y,Size,Main?Tone(Amber,A):FMath::Lerp(Tone(Bone,.86f*A),Tone(Bone,A),G),Main?Heavy:Strong,-1,.02f);
    }
    // A plate with a price on it.
    void Plate(int32 Id,const FString& Text,const FString& Price,float X,float Y,float Wide,const FString& Says,int32 Step,bool Can=true,bool Main=false,float High=46){
        const float A=In(Step),G=Glow(Id,Over(Id,X,Y-High*.5f,Wide,High,Says));X+=(1-A)*18;
        Pen.Bar(X,Y-High*.5f,Wide,High,Tone(Dark,.58f*A));
        if(Main)Pen.Bar(X,Y-High*.5f,Wide,High,Tone(Amber,(.80f+.20f*G)*A));else if(G>.01f)Pen.Fade(X,Y-High*.5f,Wide,High,Tone(Amber,.42f*G*A),Tone(Amber,.12f*G*A));
        Pen.Frame(X,Y-High*.5f,Wide,High,1.2f,Main?Tone(Amber,A):FMath::Lerp(Tone(Bone,.24f*A),Tone(Amber,.9f*A),G));
        const FLinearColor C=Main?Tone(Dark,A):Tone(Can?Bone:Muted,(Can?1.f:.6f)*A);
        Pen.Say(Text,X+16,Y,21,C,Strong,-1,.03f);if(!Price.IsEmpty())Pen.Say(Price,X+Wide-16,Y,20,Main?C:Tone(Can?Amber:Muted,(Can?1.f:.6f)*A),Plain,1);
    }
    void Pips(int32 Have,int32 Most,float X,float Y,float Alpha){for(int32 i=0;i<Most;i++){const float A=X+i*15;if(i<Have)Pen.Bar(A,Y-5,11,10,Tone(Verdigris,Alpha));else Pen.Frame(A,Y-5,11,10,1.2f,Tone(Bone,.35f*Alpha));}}
    void Rule(float X,float Y,float Wide,float Alpha=1){Pen.Fade(X,Y,Wide,1.2f,Tone(Bone,.42f*Alpha),Tone(Bone,0));}
    float Head(const TCHAR* Text,float X,float Y,float Alpha=1){return Pen.Say(Text,X,Y,17,Tone(Amber,Alpha),Strong,-1,.12f);}
    void Title(const FString& Text,const FLinearColor& C,const FString& Under);
    void Ground();
    void Purse();
    void Foot();
    void Home();
    void Locker();
    void Results();
    void Pause();
    void Sounds();
    void Settings();
    // A value one can drag. With a gamepad, left and right do it.
    void Slide(int32 Id,const TCHAR* Name,float& Value,float Least,float Most,const FString& Figure,float X,float Y,float Wide,const FString& Says,int32 Step,float High){
        const float A=In(Step),G=Glow(Id,Over(Id,X,Y-High*.5f,Wide,High,Says)||Face.Held==Id);
        const float Track=X+Wide*.47f,Span=Wide*.53f-82;float New=Value;
        const bool Down=!Me->Pad&&Me->IsInputKeyDown(EKeys::LeftMouseButton);
        if(!Down&&Face.Held==Id)Face.Held=-1;
        if(Down&&Face.Held<0&&Hot==Id&&MX>Track-14&&Face.Age>.2f)Face.Held=Id;
        if(Down&&Face.Held==Id)New=Least+(Most-Least)*FMath::Clamp((MX-Track)/Span,0.f,1.f);
        if(Me->Pad&&Me->Nudge&&Me->ItemFocus==Id)New=FMath::Clamp(Value+float(Me->Nudge)*(Most-Least)/20,Least,Most);
        New=FMath::RoundToFloat(New*(Most>10?1:100))/(Most>10?1:100);
        if(New!=Value){Value=New;Me->PendingViewSave=.5f;Ear::Ui(Me,Ear::Over);}
        const float To=FMath::Clamp((Value-Least)/(Most-Least),0.f,1.f);
        Pen.Bar(X,Y-High*.5f,Wide,High,Tone(Dark,.58f*A));if(G>.01f)Pen.Fade(X,Y-High*.5f,Wide,High,Tone(Amber,.30f*G*A),Tone(Amber,.08f*G*A));
        Pen.Frame(X,Y-High*.5f,Wide,High,1.2f,FMath::Lerp(Tone(Bone,.24f*A),Tone(Amber,.9f*A),G));
        Pen.Say(Name,X+16,Y,21,Tone(Bone,A),Strong,-1,.03f);Pen.Say(Figure,X+Wide-16,Y,20,Tone(Amber,A),Plain,1);
        Pen.Bar(Track,Y-1.5f,Span,3,Tone(Bone,.28f*A));Pen.Bar(Track,Y-1.5f,Span*To*A,3,Tone(Amber,A));Pen.Bar(Track+Span*To*A-3,Y-9,6,18,FMath::Lerp(Tone(Bone,A),Tone(Amber,A),G));
    }
    void Crew();
    void Things(const TArray<FIntVector>& List,float X,float Y,float Wide,int32 Columns,int32 Rows,int32 Step);
    void Draw();
};
void FFront::Ground(){
    const auto* R=Cast<ARunner>(Me->GetPawn());const bool Out=R&&R->Active;                 // in the middle of a run the building stays behind the page
    const int32 Page=Me->Screen;const bool Live=Site::Hospital||Out;
    if(!Live){
        if(!U->TitleArt)U->TitleArt=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Relay/courier.courier"));
        if(U->TitleArt){const float Span=FMath::Max(W,H*1.778f),K=Pen.S;U->DrawTexture(U->TitleArt,(W-Span)*K*.5f,(H-Span/1.778f)*K*.5f,Span*K,Span*K/1.778f,0,0,1,1,FLinearColor::White,BLEND_Opaque);}
    }
    FVector At;FRotator Turn;float Lens,Dim=0;
    if(!Out&&Site::Hospital)Front::Shot(U->GetWorld()->GetTimeSeconds(),At,Turn,Lens,Dim);
    if(Dim>.003f)Pen.Bar(0,0,W,H,FLinearColor(.0015f,.0022f,.002f,Dim));
    // Home leaves the picture alone on the right, the other pages need the room.
    const float Full=Page==1?0:Out?.46f:.62f;
    if(Full>0)Pen.Bar(0,0,W,H,Tone(Dark,Full*Ease(Face.Age/.25f)));
    Pen.Fade(0,0,W*.30f,H,Tone(Dark,.90f),Tone(Dark,.66f));Pen.Fade(W*.30f,0,W*.34f,H,Tone(Dark,.66f),Tone(Dark,0));
    if(Page==1){Pen.Fade(W-640,0,230,H,Tone(Dark,0),Tone(Dark,.74f));Pen.Fade(W-410,0,410,H,Tone(Dark,.74f),Tone(Dark,.90f));}
    Pen.Fade(0,0,W,130,Tone(Dark,.66f),Tone(Dark,0),true);Pen.Fade(0,H-170,W,170,Tone(Dark,0),Tone(Dark,.82f),true);
}
void FFront::Purse(){
    const float Y=44;float X=W-M;
    Face.Purse=Face.Purse<0?P->Scrip:FMath::Abs(Face.Purse-P->Scrip)<1?P->Scrip:FMath::FInterpTo(Face.Purse,float(P->Scrip),D,5.f);
    auto Part=[&](const FString& Figure,const TCHAR* Name,int32 C){X-=Pen.Say(Name,X,Y,17,Tone(Muted),Plain,1)+7;X-=Pen.Say(Figure,X,Y-.5f,23,Tone(C),Strong,1)+26;};
    Part(FString::FromInt(P->Exits),P->Exits==1?TEXT("time home"):TEXT("times home"),Bone);
    Part(FString::FromInt(P->Coils),P->Coils==1?TEXT("coil"):TEXT("coils"),Verdigris);
    Part(Money(FMath::RoundToInt(Face.Purse)),TEXT("scrip"),Amber);
}
// Painted through a stencil, and a long time ago.
void FFront::Title(const FString& Text,const FLinearColor& C,const FString& Under){
    const float A=Ease(Face.Age/.4f),Size=Tall?78:62;
    Pen.Say(Text,M-(1-A)*20,Tall?128:106,Size,C*FLinearColor(1,1,1,A),Heavy,-1,.01f);
    if(!Under.IsEmpty())Pen.Wrap(Under.Left(int32(Face.Age*90)),M+2,Tall?180:148,Tall?20:18,Tall?26:23,W*.52f,Tone(Bone,.9f),Typed);
}
void FFront::Foot(){
    // What the thing under the hand does. It is typed, so it arrives letter by letter.
    if(Hot!=Face.Hot){Face.Hot=Hot;Face.HotAge=0;if(Hot>=0&&Face.Age>.25f&&(Hot<130||Hot>=170)&&Face.Held<0)Ear::Ui(Me,Ear::Over);}else Face.HotAge+=D;
    const float Y=H-34;
    if(Me->SaveTrouble||!Me->SaveNote.IsEmpty())Pen.Say(Me->SaveTrouble?FString(TEXT("Your progress is not being saved. Check the free space on your disk.")):Me->SaveNote,M,Y,18,Tone(Red),Typed);
    else if(Me->NoticeTime>0&&!Me->Notice.IsEmpty())Pen.Say(Me->Notice,M,Y,19,Tone(Amber),Typed);
    else if(!Note.IsEmpty())Pen.Say(Note.Left(int32(Face.HotAge*110)+1),M,Y,18,Tone(Bone,.92f),Typed);
    else Pen.Say(TEXT("DUSTWAKE"),M,Y,15,Tone(Muted,.7f),Strong,-1,.16f);
    Pen.Say(TEXT("Score: Scott Buckley, CC BY 4.0.  Pack: Berk Gedik.  Poly Haven."),W-M,Y,14,Tone(Muted,.62f),Plain,1);
}
void FFront::Home(){
    const float Ty=H*.235f,High=Tall?118:88,A=Ease(Face.Age/.6f);
    Pen.Say(TEXT("RELAY 07"),M,44,20,Tone(Amber,A),Strong,-1,.14f);
    Pen.Say(Site::Hospital?TEXT("Saint Cecilia"):TEXT("The Choir District"),M+Wide(TEXT("RELAY 07"),20,Strong,.14f)+16,44,18,Tone(Bone,.8f*A),Typed);
    const double Beat=FMath::Fmod(Face.Last,7.3);Press::Wordmark(Pen,M,Ty,High,A,Beat<.62?float(Beat/.62):0,Face.Last);
    Pen.Say(TEXT("The Choir thinks with the people it took."),M,Ty+High*.5f+34,Tall?20:18,Tone(Bone,.92f*A),Typed);
    Pen.Say(TEXT("Go in there. Carry them out."),M,Ty+High*.5f+(Tall?61:57),Tall?20:18,Tone(Bone,.92f*A),Typed);

    const bool Late=State&&State->Shut(),Solo=U->GetNetMode()==NM_Standalone;
    // The list gets closer together the longer it is.
    const bool Street=Solo&&!Front::Elsewhere().IsEmpty(),Hunt=Solo&&!Site::Hospital;const int32 Lines=5+int32(Street)+int32(Hunt)+int32(!Front::InPage());
    float Y=H*.52f;const float Step=FMath::Min(FMath::Clamp(H*.072f,46.f,58.f),(H-74-Y)/(float(Lines)-.78f+.5f)),Small=FMath::Min(Tall?33.f:29.f,Step*.66f);int32 i=2;
    Word(0,TEXT("GO IN"),M,Y,Tall?52:44,Late?FString::Printf(TEXT("The doors are shut. The next run starts in %s."),*Clock(State->Left())):Site::Hospital?FString(TEXT("Saint Cecilia. Twenty minutes, six crews, two lifts.")):FString(TEXT("The Choir District. The street, and whatever still walks on it.")),i++,true);Y+=Step*1.22f;
    Word(2,TEXT("LOCKER"),M,Y,Small,TEXT("What you carried home, and what it buys."),i++);Y+=Step;
    Word(20,TEXT("CREW"),M,Y,Small,TEXT("Who you go in with. Open your door to friends."),i++);Y+=Step;
    if(Hunt){Word(36,TEXT("HUNT"),M,Y,Small,TEXT("Straight to the Bellmother, alone."),i++);Y+=Step;}
    if(Street){Word(112,Site::Hospital?TEXT("THE STREET"):TEXT("SAINT CECILIA"),M,Y,Small,Site::Hospital?TEXT("The Choir District, where the trams still run by themselves."):TEXT("The hospital on the hill, and the warehouse behind it."),i++);Y+=Step;}
    Word(120,TEXT("SOUND ROOM"),M,Y,Small,TEXT("Every shot, every step, and everything that walks in there."),i++);Y+=Step;
    Word(121,TEXT("SETTINGS"),M,Y,Small,TEXT("Hands, eyes and ears."),i++);Y+=Step;
    if(!Front::InPage())Word(5,TEXT("QUIT"),M,Y,Small,TEXT("The building will still be there."),i++);

    // Tonight.
    const float Rw=372,X=W-M-Rw;Y=Tall?150:112;const float B=In(5);
    Head(TEXT("TONIGHT"),X,Y,B);Rule(X,Y+16,Rw,B);Y+=42;
    Y+=24*Pen.Wrap(Front::Task(P->Story),X,Y,18,24,Rw,Tone(Bone,B));
    if(State&&State->Running()){int32 Men=0;for(uint8 n:State->Inside)Men+=n;Pen.Say(FString::Printf(TEXT("A run is on: %s left, %d inside."),*Clock(State->Left()),Men),X,Y,17,Tone(Muted,B),Typed);}
    else Pen.Say(TEXT("Nobody has gone in yet."),X,Y,17,Tone(Muted,B),Typed);
    Y+=Tall?66:46;
    // The nine who sit in jars, by name.
    Head(TEXT("THE BORROWED"),X,Y,B);Pen.Say(FString::Printf(TEXT("%d of 9 home"),Reclaim::Count(P->Freed)),X+Rw,Y,17,Tone(Verdigris,B),Plain,1);Rule(X,Y+16,Rw,B);Y+=Tall?62:54;
    for(int32 k=0;k<9;k++){
        const bool Free=P->Freed>>k&1;const float V=X+20.5f+k*41.4f,G=Free?1:.0f,Blink=.86f+.14f*FMath::Sin(float(Face.Last)*1.7f+k*1.3f);const FLinearColor C=Free?Tone(Verdigris,Blink*B):Tone(Bone,.34f*B);
        Pen.Bar(V-8,Y-21,16,5,C);Pen.Frame(V-10.5f,Y-15,21,30,1.4f,C);if(G>0){Pen.Fade(V-8,Y-12,16,24,Tone(Verdigris,.18f*B),Tone(Verdigris,.72f*Blink*B),true);Pen.Disc(V,Y+1,4.4f,Tone(0xE8FFF4,Blink*B));}
        Pen.Say(Reclaim::Identity(k),V,Y+28,13,Tone(Free?Verdigris:Muted,(Free?1.f:.75f)*B),Strong,0,.02f);
    }
    Y+=Tall?84:66;
    // Two guns that only grow with coils out of dead radios.
    Head(TEXT("WORKBENCH"),X,Y,B);Pen.Say(FString::Printf(TEXT("%d %s"),P->Coils,P->Coils==1?TEXT("coil"):TEXT("coils")),X+Rw,Y,17,Tone(Verdigris,B),Plain,1);Rule(X,Y+16,Rw,B);Y+=46;
    for(int32 K:{1,2}){
        const int32 T=FMath::Clamp(K==1?P->RushLevel:P->OxideLevel,0,3);const bool Full=T==3;
        Plate(109+K,Airwave::Model(K),Full?FString(TEXT("ANIMAL")):FString::Printf(TEXT("%d %s"),T+1,T?TEXT("coils"):TEXT("coil")),X,Y,Rw,Full?FString(TEXT("Nothing left to add.")):FString::Printf(TEXT("%d rounds, %d a minute. The next step takes %d %s out of dead radios."),Airwave::Capacity(K,T),FMath::RoundToInt(60.f/Airwave::Period(K,T)),T+1,T?TEXT("coils"):TEXT("coil")),6+K,P->Coils>T&&!Full,false,42);
        Pips(T,3,X+Rw*.5f-14,Y,B);Y+=50;
    }
}
// Id, how many, and whether nobody had ever seen one before.
void FFront::Things(const TArray<FIntVector>& List,float X,float Y,float Wide,int32 Columns,int32 Rows,int32 Step){
    const float Gap=28,C=(Wide-Gap*(Columns-1))/Columns;const int32 Room=Columns*Rows,Shown=List.Num()>Room?Room-1:List.Num();
    for(int32 i=0;i<Shown;i++){
        const auto& T=List[i];const float U_=X+(i/Rows)*(C+Gap),V=Y+(i%Rows)*31,A=In(Step+i/3);const auto& Thing=Haul::Thing(T.X);
        const FLinearColor K=Tone(Haul::Colour(Thing.Rank),A);
        Pen.Bar(U_,V-9,3.4f,18,K);Pen.Say(Thing.Name,U_+13,V,19,Tone(Bone,A),Plain);
        const float Long=Press::Wide(Thing.Name,19)+22;if(T.Y>1)Pen.Say(FString::Printf(TEXT("x%d"),T.Y),U_+Long,V,17,Tone(Muted,A),Plain);
        if(T.Z)Pen.Say(TEXT("NEW"),U_+Long+(T.Y>1?26:0),V,14,Tone(Verdigris,A),Strong,-1,.08f);
        Pen.Say(Money(Thing.Worth*FMath::Max(1,T.Y)),U_+C,V,18,K,Plain,1);
    }
    if(Shown<List.Num())Pen.Say(FString::Printf(TEXT("and %d more kinds"),List.Num()-Shown),X+(Columns-1)*(C+Gap)+13,Y+(Rows-1)*31,17,Tone(Muted),Typed);
}
void FFront::Locker(){
    TArray<FIntVector> List;int32 All=0,Seen=0;
    for(int32 i=0;i<P->Store.Num()&&i<Haul::Count;i++)if(P->Store[i]>0){List.Add(FIntVector(i,P->Store[i],0));All+=P->Store[i];}
    List.Sort([](const FIntVector& A,const FIntVector& B){const auto &a=Haul::Thing(A.X),&b=Haul::Thing(B.X);return a.Rank!=b.Rank?a.Rank>b.Rank:a.Worth!=b.Worth?a.Worth>b.Worth:A.X<B.X;});
    for(int32 i=0;i<Haul::Count;i++)Seen+=int32(P->Shelf>>i&1);
    Title(TEXT("LOCKER"),Tone(Bone),All?FString::Printf(TEXT("%d %s, good for %s scrip."),All,All==1?TEXT("thing"):TEXT("things"),*Money(P->Bank)):P->Bank?FString::Printf(TEXT("%s scrip from the radios, and nothing else."),*Money(P->Bank)):FString(TEXT("Empty. What you carry out of there ends up here.")));
    const float Rw=412,X=W-M-Rw,Lw=X-M-56;const float Top=Tall?236:192,Low=H-128;
    Things(List,M,Top,Lw,Lw>600?2:1,FMath::Max(3,int32((Low-28-Top)/31)),1);
    // The shelf: one of everything, for whoever wants to have seen it all.
    const float Sy=H-86;Head(TEXT("SHELF"),M,Sy);Pen.Say(FString::Printf(TEXT("%d of %d. The first of its kind pays extra."),Seen,Haul::Count),M+74,Sy,16,Tone(Muted),Typed);
    const float Tw=FMath::Min(Lw,620.f)/Haul::Count;for(int32 i=0;i<Haul::Count;i++)Pen.Bar(M+i*Tw,Sy+15,Tw-3,6,P->Shelf>>i&1?Tone(Haul::Colour(Haul::Thing(i).Rank)):Tone(Bone,.16f));

    float Y=Tall?128:106;const float St=Tall?54:47;int32 n=1;
    Plate(9,TEXT("SELL EVERYTHING"),Money(P->Bank),X,Y,Rw,P->Bank?TEXT("The shelf keeps its own. Only the pile goes."):TEXT("There is nothing to sell."),n++,P->Bank>0,P->Bank>0,Tall?50:44);Y+=St+(Tall?26:16);
    Head(TEXT("GEAR"),X,Y);Rule(X,Y+15,Rw);Y+=Tall?46:40;
    auto Buy=[&](int32 Id,const TCHAR* Name,int32 Have,int32 Cost,const TCHAR* Says){const bool Full=Have>=3;Plate(Id,Name,Full?FString(TEXT("FULL")):Money(Cost),X,Y,Rw,Full?FString(TEXT("Nothing left to add.")):FString(Says),n++,!Full&&P->Scrip>=Cost,false,Tall?44:40);Pips(Have,3,X+Rw*.5f-14,Y,In(n));Y+=St;};
    Buy(10,TEXT("COAT"),P->Armor,155,TEXT("Another layer. Twenty more to lose before it is you."));
    Buy(11,TEXT("PACK"),P->Pockets,100,TEXT("Room for more."));
    const int32 Tier=FMath::Clamp(int32(Me->Deck.Rank),0,3);Buy(51,TEXT("TIMMY II"),Tier,75*(Tier+1),TEXT("Starts one step further. Eight hits add another one in there."));
    Plate(8,TEXT("SIGHT"),DW::Optic(P->Optic),X,Y,Rw,TEXT("Halo, split or needle. All three are the same glass."),n++,true,false,Tall?44:40);Y+=St;
    Plate(12,TEXT("VIEW"),P->First?TEXT("FIRST PERSON"):TEXT("OVER THE SHOULDER"),X,Y,Rw,TEXT("V changes it in there as well."),n++,true,false,Tall?44:40);Y+=St;
    Plate(52,TEXT("COAT AND COLOURS"),TEXT(""),X,Y,Rw,TEXT("Turn around in front of the mirror."),n++,true,false,Tall?44:40);Y+=St;
    Plate(1,TEXT("BACK"),TEXT(""),X,Y,Rw,TEXT(""),n++,true,false,Tall?44:40);
}
void FFront::Results(){
    auto* R=Cast<ARunner>(Me->GetPawn());const bool Won=Me->Success;
    TMap<int32,int32> Heap;for(uint8 T:Me->Brought)Heap.FindOrAdd(T)++;
    TArray<FIntVector> List;for(const auto& K:Heap)List.Add(FIntVector(K.Key,K.Value,Won&&(Me->New>>K.Key&1)?1:0));
    List.Sort([](const FIntVector& A,const FIntVector& B){const int32 a=Haul::Thing(A.X).Worth*A.Y,b=Haul::Thing(B.X).Worth*B.Y;return a!=b?a>b:A.X<B.X;});
    const int32 n=Me->Brought.Num();
    Title(Won?TEXT("HOME"):TEXT("LOST"),Tone(Won?Verdigris:Red),Won?n?FString::Printf(TEXT("%d %s in the locker, good for %s scrip."),n,n==1?TEXT("thing"):TEXT("things"),*Money(Me->Earned)):FString(TEXT("Empty hands, but they are yours.")):n?FString(TEXT("Your pack is still in there. So is whoever found it.")):FString(TEXT("The building keeps you. There was nothing in your pack.")));
    const float Top=Tall?252:206,Rw=372,X=W-M-Rw,Lw=FMath::Min(X-M-56,470.f);
    if(List.Num())Things(List,M,Top,Lw,1,FMath::Max(3,int32((H-150-Top)/31)),2);
    if(!Won&&List.Num())Pen.Bar(M-8,Top-20,Lw+16,FMath::Min(List.Num(),FMath::Max(3,int32((H-150-Top)/31)))*31+8,Tone(Dark,.45f));
    float Y=Tall?170:128;const float B=In(3);
    auto Line=[&](const TCHAR* Name,const FString& Figure,int32 C){Pen.Say(Name,X,Y,18,Tone(Muted,B),Plain);Pen.Say(Figure,X+Rw,Y,24,Tone(C,B),Strong,1);Rule(X,Y+17,Rw,.6f*B);Y+=Tall?42:36;};
    Head(TEXT("THE RUN"),X,Y,B);Y+=Tall?40:34;
    Line(TEXT("Things carried"),FString::FromInt(n),Bone);Line(Won?TEXT("Worth"):TEXT("Left behind"),Money(Me->Earned),Won?Amber:Red);Line(TEXT("Machines stopped"),FString::FromInt(Me->Fragged),Bone);
    if(R&&R->Carried)Line(Won?TEXT("Carried out"):TEXT("Lost again"),Reclaim::Names(R->Carried),Won?Verdigris:Red);
    if(R&&R->Stations)Line(TEXT("Coils"),FString::FromInt(Airwave::Count(R->Stations)),Won?Verdigris:Red);
    Pen.Wrap(P->Freed==511?TEXT("All nine are home. The last train has left."):Me->Completed?TEXT("The contract is paid. The next one is on the wire."):TEXT("The contract stays open."),X,Y+6,18,24,Rw,Tone(Me->Completed?Verdigris:Bone,.92f*B));
    Y=H-(Tall?250:206);const bool Late=State&&State->Shut();
    Plate(0,TEXT("GO IN AGAIN"),Late?Clock(State->Left()):FString(),X,Y,Rw,Late?TEXT("The doors are shut. Wait for the next run."):TEXT("Six crews, twenty minutes."),4,true,!Late,Tall?52:46);Y+=Tall?62:52;
    Plate(2,TEXT("LOCKER"),TEXT(""),X,Y,Rw,TEXT("What you carried home, and what it buys."),5);Y+=Tall?56:50;
    Plate(1,TEXT("HOME"),TEXT(""),X,Y,Rw,TEXT(""),6);
}
void FFront::Pause(){
    auto* R=Cast<ARunner>(Me->GetPawn());const float Left=State&&State->Running()&&Site::Hospital?State->Left():R?R->TimeLeft:0;
    Title(TEXT("NOBODY WAITS"),Tone(Bone),FString::Printf(TEXT("The run goes on around you. %s left."),*Clock(Left)));
    float Y=H*(Tall?.40f:.42f);const float St=Tall?58:50;int32 n=1;
    Word(0,TEXT("BACK"),M,Y,Tall?44:38,TEXT("Eyes open."),n++,true);Y+=St*1.15f;
    Word(121,TEXT("SETTINGS"),M,Y,Tall?31:28,TEXT("Hands, eyes and ears."),n++);Y+=St;
    Word(21,Me->Muted?TEXT("VOICES OFF"):TEXT("VOICES ON"),M,Y,Tall?31:28,TEXT("Whether you hear other people talk."),n++);Y+=St;
    Word(12,P->First?TEXT("FIRST PERSON"):TEXT("OVER THE SHOULDER"),M,Y,Tall?31:28,TEXT("How you see yourself."),n++);Y+=St;
    Word(6,TEXT("GIVE UP"),M,Y,Tall?31:28,R&&R->Things.Num()?FString::Printf(TEXT("You stay in there, and so do the %d things you carry."),R->Things.Num()):FString(TEXT("You stay in there.")),n++);
}
// Everything that has a voice in this game, and five places to hear it in.
void FFront::Sounds(){
    const bool Works=Ear::Of(Me)!=nullptr,Has=Me->CloseTrack&&Me->CloseTrack->HasStudio();
    Title(TEXT("SOUND ROOM"),Tone(Bone),Works?FString(TEXT("Pick something and listen. Then stand somewhere else and listen again.")):P->OldSound?FString(TEXT("You hear the recordings from before.")):FString(TEXT("The sounds are still on their way.")));
    const auto List=Ear::Shelf();const float Wide_=W-2*M,Gap=Tall?16:12,C=(Wide_-Gap*(Ear::Rows-1))/Ear::Rows;
    float Y=Tall?226:184;
    // Where one stands.
    const float Cw=(Wide_-96-4*10)/5,Ch=Tall?38:30;Head(TEXT("WHERE"),M,Y,In(1));
    for(int32 i=0;i<Ear::Places;i++){
        const float X=M+96+i*(Cw+10),A=In(1+i),G=Glow(125+i,Over(125+i,X,Y-Ch*.5f,Cw,Ch,TEXT("Every room answers in its own way.")));const bool Here=Me->Booth==i;
        Pen.Bar(X,Y-Ch*.5f,Cw,Ch,Here?Tone(Amber,(.82f+.18f*G)*A):Tone(Dark,.58f*A));if(!Here&&G>.01f)Pen.Fade(X,Y-Ch*.5f,Cw,Ch,Tone(Amber,.40f*G*A),Tone(Amber,.12f*G*A));
        Pen.Frame(X,Y-Ch*.5f,Cw,Ch,1.2f,Here?Tone(Amber,A):FMath::Lerp(Tone(Bone,.24f*A),Tone(Amber,.9f*A),G));
        Pen.Say(Ear::Place(i),X+Cw*.5f,Y,FMath::Min(19.f,19*(Cw-14)/FMath::Max(1.f,Wide(Ear::Place(i),19,Strong,.03f))),Here?Tone(Dark,A):Tone(Bone,A),Strong,0,.03f);
    }
    Y+=Tall?56:42;
    const float Foot_=H-(Tall?126:96),Meter=Tall?54:0;                    // where the last line of buttons lies
    const float Top=Y+(Tall?30:25),St=FMath::Min(Tall?44.f:33.f,(Foot_-(Tall?40:26)-Meter-Top)/8),Ph=St-6;
    const double Now=U->GetWorld()->GetRealTimeSeconds();int32 Line[Ear::Rows]={};
    for(int32 k=0;k<Ear::Rows;k++){const float X=M+k*(C+Gap);Head(Ear::Row(k),X,Y,In(2+k));Rule(X,Y+(Tall?14:12),C,In(2+k));}
    for(int32 i=0;i<List.Num();i++){
        const int32 k=List[i].Row,n=Line[k]++;const float X=M+k*(C+Gap),V=Top+n*St+Ph*.5f,A=In(2+k+n/2)*(Works?1.f:.4f);
        const bool On=Works&&Me->Playing==i&&Now<Me->PlayedTo;const float G=Glow(130+i,Over(130+i,X,V-Ph*.5f,C,Ph,List[i].Says)||On);
        Pen.Bar(X,V-Ph*.5f,C,Ph,Tone(Dark,.55f*A));if(G>.01f)Pen.Fade(X,V-Ph*.5f,C,Ph,Tone(On?Verdigris:Amber,.42f*G*A),Tone(On?Verdigris:Amber,.10f*G*A));
        Pen.Bar(X,V-Ph*.5f,3,Ph,FMath::Lerp(Tone(Bone,.35f*A),Tone(On?Verdigris:Amber,A),G));
        Pen.Say(List[i].Name,X+14,V,Tall?20:18,Tone(Bone,A),Strong,-1,.03f);
        // While it plays, a small triangle turns into three bars that go up and down.
        const float Px=X+C-24;if(On)for(int32 b=0;b<3;b++){const float L=4+7*FMath::Abs(FMath::Sin(float(Now)*(6.1f+b*1.7f)+b));Pen.Bar(Px+b*6,V+6-L,4,L,Tone(Verdigris,A));}
        else{const FVector2D Arrow[]={FVector2D(Px+2,V-6),FVector2D(Px+13,V),FVector2D(Px+2,V+6)};Pen.Shape(Arrow,3,Tone(Bone,(.35f+.6f*G)*A));}
    }
    // What has just been heard, from right to left.
    if(Face.Line.Num()!=150)Face.Line.Init(0,150);
    if(Works&&Now-Face.Drawn>1/32.){Face.Drawn=Now;Face.Line.RemoveAt(0);Face.Line.Add(FMath::Min(1.f,Me->Hearing->Peak()));}
    if(Meter>0){const float My=Foot_-34-Meter*.5f,B=Wide_/150;for(int32 i=0;i<150;i++){const float L=1.2f+FMath::Pow(Face.Line[i],.62f)*Meter*.5f,E=float(i)/150;Pen.Bar(M+i*B,My-L,B*.62f,2*L,Tone(Face.Line[i]>.8f?Red:Amber,.18f+.72f*E*E));}}
    float X=M;const float Bw=(Wide_-2*14)/3;const int32 n=9;
    if(Has||P->OldSound)Plate(122,TEXT("SOUND"),P->OldSound?TEXT("RECORDINGS"):TEXT("OUR OWN"),X,Foot_,Bw,TEXT("The game's own sounds, or the recordings it had before."),n,true,false,Tall?46:38);
    else Plate(19,P->Music?TEXT("SCORE ON"):TEXT("SCORE OFF"),TEXT(""),X,Foot_,Bw,TEXT("The music. The building keeps its own noises."),n,true,false,Tall?46:38);
    X+=Bw+14;
    if(P->OldSound&&Has)Plate(123,TEXT("CHOOSE RECORDINGS"),TEXT(""),X,Foot_,Bw,TEXT("The old listening room."),n+1,true,false,Tall?46:38);
    else Plate(121,TEXT("SETTINGS"),TEXT(""),X,Foot_,Bw,TEXT("Hands, eyes and ears."),n+1,true,false,Tall?46:38);
    X+=Bw+14;
    Plate(1,TEXT("BACK"),TEXT(""),X,Foot_,Bw,TEXT(""),n+2,true,false,Tall?46:38);
}
void FFront::Settings(){
    const auto* R=Cast<ARunner>(Me->GetPawn());const bool Out=R&&R->Active;
    Title(TEXT("SETTINGS"),Tone(Bone),Out?FString(TEXT("The run goes on around you.")):FString(TEXT("Everything is kept with your locker.")));
    const float Gap=48,C=(W-2*M-Gap)/2,High=Tall?48:40,St=High+(Tall?10:7),Top=Tall?262:206;float X=M,Y=Top;int32 n=1;
    auto Share=[](float V){return FString::FromInt(FMath::RoundToInt(V*100));};
    Head(TEXT("HANDS"),X,Y-(Tall?48:38),In(1));Rule(X,Y-(Tall?33:26),C,In(1));
    Slide(170,TEXT("MOUSE"),P->Hand,.2f,3,FString::Printf(TEXT("%.2f"),P->Hand),X,Y,C,TEXT("How fast the view follows your hand."),n++,High);Y+=St;
    Slide(171,TEXT("WHILE AIMING"),P->Steady,.2f,3,FString::Printf(TEXT("%.2f"),P->Steady),X,Y,C,TEXT("The same with the gun at your eye."),n++,High);Y+=St;
    Slide(172,TEXT("WIDTH OF VIEW"),P->Lens,70,110,FString::Printf(TEXT("%.0f"),P->Lens),X,Y,C,TEXT("How much you see to the sides. A wide view costs a little speed."),n++,High);Y+=St;
    Plate(124,TEXT("UP IS DOWN"),P->Flip?TEXT("YES"):TEXT("NO"),X,Y,C,TEXT("For whoever learned it in an aeroplane."),n++,true,false,High);Y+=St;
    Plate(12,TEXT("VIEW"),P->First?TEXT("FIRST PERSON"):TEXT("OVER THE SHOULDER"),X,Y,C,TEXT("V changes it in there as well."),n++,true,false,High);
    X+=C+Gap;Y=Top;
    Head(TEXT("EARS"),X,Y-(Tall?48:38),In(2));Rule(X,Y-(Tall?33:26),C,In(2));
    Slide(173,TEXT("EVERYTHING"),P->Loud,0,1,Share(P->Loud),X,Y,C,TEXT("How loud all of it is together."),n++,High);Y+=St;
    Slide(174,TEXT("SCORE"),P->Score,0,1,Share(P->Score),X,Y,C,TEXT("The music. The building keeps its own noises."),n++,High);Y+=St;
    Slide(175,TEXT("VOICES"),P->Voices,0,1,Share(P->Voices),X,Y,C,TEXT("How loud other people are."),n++,High);Y+=St;
    if(!Out)Plate(120,TEXT("SOUND ROOM"),TEXT(""),X,Y,C,TEXT("Every shot, every step, and everything that walks in there."),n++,true,false,High);
    Y=Top+4*St;Plate(1,TEXT("BACK"),TEXT(""),X,Y,C,TEXT(""),n++,true,true,High);
}
void FFront::Crew(){
    Title(TEXT("CREW"),Tone(Bone),TEXT("Up to four go in as one. They see each other through walls and pull each other up."));
    const float Rw=420,X=W-M-Rw;const int32 Columns=2;const float Lw=FMath::Min(X-M-64,640.f),C=(Lw-18)/Columns,St=Tall?92:76,High=St-14;float Y=Tall?290:236;
    for(int32 i=1;i<=6;i++){
        const auto& T=Post::Of(i);const float U_=M+((i-1)%Columns)*(C+18),V=Y+((i-1)/Columns)*St,A=In(1+i);const bool Mine=Me->Crew==i;
        const float G=Glow(100+i,Over(100+i,U_,V-High*.5f,C,High,T.Motto));
        Pen.Bar(U_,V-High*.5f,C,High,Tone(Dark,.55f*A));if(Mine||G>.01f)Pen.Fade(U_,V-High*.5f,C,High,Tone(T.Color,(Mine?.42f:.24f*G)*A),Tone(T.Color,0));
        Pen.Bar(U_,V-High*.5f,Mine?7:4,High,Tone(T.Color,A));Pen.Frame(U_,V-High*.5f,C,High,1.2f,Tone(Mine?T.Color:Bone,(Mine?.9f:.2f+.4f*G)*A));
        Pen.Say(T.Name,U_+22,V-9,24,Tone(Bone,A),Strong,-1,.03f);Pen.Say(T.Motto,U_+22,V+15,15,Tone(Muted,A),Typed);
        int32 In_=0;if(State&&State->People.IsValidIndex(i-1))In_=State->People[i-1];if(In_)Pen.Say(FString::Printf(TEXT("%d in there"),In_),U_+C-14,V-9,16,Tone(Amber,A),Plain,1);
    }
    Y+=3*St+6;
    Plate(100,TEXT("ALONE"),Me->Crew?TEXT(""):TEXT("CHOSEN"),M,Y,C,TEXT("You go in with nobody and owe nobody."),8,true,false,46);
    if(Front::InPage())Pen.Say(TEXT("In here you play with the computer."),M+C+18,Y,18,Tone(Muted),Typed);
    else if(U->GetNetMode()==NM_Standalone)Plate(22,TEXT("OPEN YOUR DOOR"),TEXT(""),M+C+18,Y,C,TEXT("Friends in your network start Join.cmd and type the address of this machine."),9,true,true,46);
    else Pen.Say(U->GetNetMode()==NM_ListenServer?TEXT("Your door is open."):TEXT("You are a guest here."),M+C+18,Y,18,Tone(Verdigris),Typed);
    Plate(1,TEXT("BACK"),TEXT(""),M,Y+58,C,TEXT(""),10);

    if(Me->Thumbs)return;
    // The whole keyboard, once.
    static const TCHAR* Desk[][2]={{TEXT("W A S D"),TEXT("walk")},{TEXT("SHIFT"),TEXT("run")},{TEXT("C"),TEXT("crouch, and slide out of a run")},{TEXT("ALT"),TEXT("roll")},{TEXT("SPACE"),TEXT("jump")},{TEXT("E"),TEXT("search, lift, pull somebody up")},{TEXT("X"),TEXT("chain")},{TEXT("L"),TEXT("lamp")},{TEXT("Q"),TEXT("echo")},{TEXT("F"),TEXT("patch")},{TEXT("R"),TEXT("reload")},{TEXT("1 - 7"),TEXT("guns")},{TEXT("M"),TEXT("plan")},{TEXT("TAB"),TEXT("pack")},{TEXT("T"),TEXT("talk to whoever is near")},{TEXT("Z"),TEXT("point at something")}};
    static const TCHAR* Stick[][2]={{TEXT("L3"),TEXT("run")},{TEXT("R3"),TEXT("crouch, and slide out of a run")},{TEXT("CIRCLE"),TEXT("roll")},{TEXT("CROSS"),TEXT("jump")},{TEXT("SQUARE"),TEXT("search, reload")},{TEXT("TRIANGLE"),TEXT("next gun")},{TEXT("L1"),TEXT("echo")},{TEXT("R1"),TEXT("other shoulder")},{TEXT("LEFT"),TEXT("chain")},{TEXT("RIGHT"),TEXT("lamp")},{TEXT("UP"),TEXT("patch")},{TEXT("DOWN"),TEXT("view")},{TEXT("SELECT"),TEXT("plan")}};
    const int32 N=Me->Pad?UE_ARRAY_COUNT(Stick):UE_ARRAY_COUNT(Desk);const float Top=Tall?128:104,Sk=FMath::Min(Tall?35.f:28.f,(H-90-Top)/N);const float B=In(4);
    Head(TEXT("HANDS"),X,Top-8,B);Rule(X,Top+8,Rw,B);
    for(int32 i=0;i<N;i++){const auto& K=Me->Pad?Stick[i]:Desk[i];const float V=Top+32+i*Sk,Size=Tall?17:15,Long=FMath::Max(Size*1.6f,Wide(K[0],Size,Strong)+Size*.8f);
        Pen.Bar(X,V-Size*.75f,Long,Size*1.5f,Tone(Dark,.6f*B));Pen.Frame(X,V-Size*.75f,Long,Size*1.5f,1.2f,Tone(Bone,.5f*B));Pen.Say(K[0],X+Long*.5f,V,Size,Tone(Bone,B),Strong,0);Pen.Say(K[1],X+118,V,Tall?19:17,Tone(Bone,.88f*B),Plain);}
}
void FFront::Draw(){
    Ground();if(Me->Screen!=5)Purse();
    switch(Me->Screen){case 1:Home();break;case 2:Locker();break;case 4:Results();break;case 5:Pause();break;case 9:Sounds();break;case 10:Settings();break;default:Crew();break;}
    Foot();Pen.Flush();
}
}
void ARelayHUD::Pages(){
    if(!FrontFace)FrontFace=MakeShared<FFrontFace>();
    auto& Mem=*FrontFace;const double Now=GetWorld()->GetRealTimeSeconds();const float D=Mem.Last<0?0:FMath::Clamp(float(Now-Mem.Last),0.f,.1f);Mem.Last=Now;
    if(Mem.Page!=Pilot->Screen){Mem.Page=Pilot->Screen;Mem.Age=0;Mem.Glow.Reset();Mem.Hot=-1;}else Mem.Age+=D;
    FFront F{this,Pilot,Pilot->Profile.Get(),Mem,ARaidState::Of(this)};
    F.Pen.Canvas=Canvas;F.Pen.Base=FontDW;F.Pen.S=S;F.W=W;F.H=H;F.D=D;F.M=FMath::Max(44.f,W*.05f);F.Tall=H>700;
    float MX=0,MY=0;if(Pilot->GetMousePosition(MX,MY)){F.MX=MX/S;F.MY=MY/S;}
    Pilot->Shown.Reset();F.Draw();
}
