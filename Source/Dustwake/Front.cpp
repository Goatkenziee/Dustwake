#include "Front.h"
#include "Palette.h"
#include "Press.h"
#include "Raid.h"
#include "Haul.h"
#include "Counter.h"
#include "Physic.h"
#include "Story.h"
#include "Smith.h"
#include "Airwave.h"
#include "Reclaim.h"
#include "Earshot.h"
#include "WrenTrack.h"
#include "Badge.h"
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
    float Bar[Smith::Bars]={};                             // the figures of a gun slide from one to the next
    int32 Sheet=-2;float SheetAge=0;                       // the letter that lies open, and for how long
    FVector2D Shine=FVector2D(-.45,.6);                    // where the light on the large badge comes from
    TArray<float> Line;double Drawn=0;int32 Held=-1;       // what has just been heard, as a line of bars, and the slider in the hand
};
namespace {
FLinearColor Tone(int32 Hex,float Alpha=1){return DW::C(uint32(Hex),FMath::Clamp(Alpha,0.f,1.f));}
float Ease(float X){X=FMath::Clamp(X,0.f,1.f);return 1-(1-X)*(1-X)*(1-X);}
FString Clock(float Seconds){const int32 T=FMath::Max(0,FMath::CeilToInt32(Seconds));return FString::Printf(TEXT("%d:%02d"),T/60,T%60);}
FString Money(int32 N){FString Text=FString::FromInt(FMath::Abs(N));for(int32 i=Text.Len()-3;i>0;i-=3)Text=Text.Left(i)+TEXT(",")+Text.Mid(i);return N<0?TEXT("-")+Text:Text;}
struct FView{float X,Y,Z,Yaw,Pitch,Side,Ahead,Up;};         // and how far the camera glides while we look
const FView Views[]={
    {-8690,205,126,-21,5,110,24,0},                         // admissions, the saint nobody unwrapped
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
    if(Tale::Is(Id))return Tale::Of(Id).Task;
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
    // The largest size, up to this one, at which a text has room.
    static float Fit(const FString& Text,float Size,float Room,int32 Cut,float Air=0){while(Size>9&&Press::Wide(Text,Size,Cut,Air)>Room)Size-=.5f;return Size;}
    void Rule(float X,float Y,float Wide,float Alpha=1){Pen.Fade(X,Y,Wide,1.2f,Tone(Bone,.42f*Alpha),Tone(Bone,0));}
    float Head(const TCHAR* Text,float X,float Y,float Alpha=1){return Pen.Say(Text,X,Y,17,Tone(Amber,Alpha),Strong,-1,.12f);}
    void Title(const FString& Text,const FLinearColor& C,const FString& Under);
    void Ground();
    void Purse();
    void Foot();
    void Home();
    void Locker();
    void Armoury();
    void Letters();
    void Office();
    int32 Mail()const{return FMath::Min(P->Chapter,Tale::Count-1)+1+int32(P->Chapter>=Tale::Count);}         // how many sheets have come. The thirteenth is a question
    bool News()const{return Site::Hospital&&P->Opened<Mail();}
    float Leaf(const FString& Text,float X,float Y,float Wide,float Size,float Step,float Age,int32 Ink,float Alpha);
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
    void Badges();
    void Medal(const FString& Text,float X,float Y,float R,float Alpha);
    void Field(int32 Id,int32 Kind,const TCHAR* Name,const FString& Text,float X,float Y,float Wide_,const FString& Says,int32 Step,float High);
    void Things(const TArray<FIntVector>& List,float X,float Y,float Wide,int32 Columns,int32 Rows,int32 Step);
    void Draw();
};
void FFront::Ground(){
    const auto* R=Cast<ARunner>(Me->GetPawn());const bool Out=R&&R->Active;                 // in the middle of a run the building stays behind the page
    const int32 Page=Me->Screen;const bool Bench=Page==11&&!Out,Live=Site::Hospital||Out||Bench;
    if(!Live){
        if(!U->TitleArt)U->TitleArt=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Relay/courier.courier"));
        if(U->TitleArt){const float Span=FMath::Max(W,H*1.778f),K=Pen.S;U->DrawTexture(U->TitleArt,(W-Span)*K*.5f,(H-Span/1.778f)*K*.5f,Span*K,Span*K/1.778f,0,0,1,1,FLinearColor::White,BLEND_Opaque);}
    }
    FVector At;FRotator Turn;float Lens,Dim=0;
    if(!Out&&!Bench&&Site::Hospital)Front::Shot(U->GetWorld()->GetTimeSeconds(),At,Turn,Lens,Dim);
    if(Dim>.003f)Pen.Bar(0,0,W,H,FLinearColor(.0015f,.0022f,.002f,Dim));
    // Home leaves the picture alone on the right, the other pages need the room.
    const float Full=Page==1||Bench?0:Out?.46f:.62f;
    if(Full>0)Pen.Bar(0,0,W,H,Tone(Dark,Full*Ease(Face.Age/.25f)));
    Pen.Fade(0,0,W*.30f,H,Tone(Dark,.90f),Tone(Dark,.66f));Pen.Fade(W*.30f,0,W*.34f,H,Tone(Dark,.66f),Tone(Dark,0));
    if(Bench){const float X=W*.56f;Pen.Fade(X,0,W*.16f,H,Tone(Dark,0),Tone(Dark,.80f));Pen.Bar(X+W*.16f,0,W*.28f,H,Tone(Dark,.80f));}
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
    if(Hot!=Face.Hot){Face.Hot=Hot;Face.HotAge=0;if(Hot>=0&&Face.Age>.25f&&Hot<Ear::Stands&&Face.Held<0)Ear::Ui(Me,Ear::Over);}else Face.HotAge+=D;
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
    const bool Street=Solo&&!Front::Elsewhere().IsEmpty(),Hunt=Solo&&!Site::Hospital;const bool Lost=Solo&&P->MayGoBack();const int32 Lines=7+2*int32(Lost)+int32(Site::Hospital)+int32(Solo)+int32(Street)+int32(Hunt)+int32(!Front::InPage());
    float Y=H*.52f;const float Step=FMath::Min(FMath::Clamp(H*.072f,46.f,58.f),(H-74-Y)/(float(Lines)-.78f+.5f)),Small=FMath::Min(Tall?33.f:29.f,Step*.66f);int32 i=2;
    // The line broke in the middle of a run: the courier is still in there, and the way back stands above everything else.
    if(Lost){
        const int64 Gone=FDateTime::UtcNow().ToUnixTimestamp()-P->Since;Pen.Diamond(M-20,Y,5.5f,0,Tone(Amber,(.62f+.38f*FMath::Sin(float(Face.Last)*3.4f))*A));
        Word(115,TEXT("GO BACK IN"),M,Y,Tall?52:44,FString::Printf(TEXT("Your line broke. Your courier is still in there with the crew, %s left at the most."),*Clock(float(int64(ARaidState::Span)-Gone))),i++,true);Y+=Step*1.22f;
        Word(116,TEXT("GIVE THEM UP"),M,Y,Small,FString(TEXT("What they carry stays in there. Their guns may turn up at the counter.")),i++);Y+=Step;
    }
    Word(News()&&!Late?330:0,TEXT("GO IN"),M,Y,Lost?Small:Tall?52:44,News()&&!Late?FString(TEXT("C. has written. The letter first, then the door.")):Late?FString::Printf(TEXT("The doors are shut. The next run starts in %s."),*Clock(State->Left())):Site::Hospital?P->TakesKey&&P->Store.IsValidIndex(Haul::Key)&&P->Store[Haul::Key]>0?FString(TEXT("Saint Cecilia. Six crews, four ways out, and you have the key to another one.")):FString(TEXT("Saint Cecilia. Twenty-six minutes, six crews, four ways out.")):FString(TEXT("The Choir District. The street, and whatever still walks on it.")),i++,true);Y+=Step*1.22f;
    if(Site::Hospital){
        if(News())Pen.Diamond(M-20,Y,5.5f,0,Tone(Amber,(.62f+.38f*FMath::Sin(float(Face.Last)*3.4f))*A));
        Word(300,TEXT("LETTERS"),M,Y,Small,News()?FString(TEXT("A new one has come.")):FString(TEXT("What C. wrote, and what you found.")),i++);Y+=Step;
    }
    Word(220,TEXT("ARMOURY"),M,Y,Small,TEXT("Fourteen guns, twelve pieces, and what the bench makes of them."),i++);Y+=Step;
    if(Solo){Word(221,TEXT("SHOOTING RANGE"),M,Y,Small,TEXT("All fourteen guns, and nobody who shoots back."),i++);Y+=Step;}
    const int32 Waits_=P->Calls();if(Waits_)Pen.Diamond(M-20,Y,4.5f,0,Tone(Amber,(.62f+.38f*FMath::Sin(float(Face.Last)*3.4f+1))*A));
    Word(2,TEXT("LOCKER"),M,Y,Small,Waits_?FString(TEXT("What you carried home. The lost property office has something for you.")):FString(TEXT("What you carried home, and what it buys.")),i++);Y+=Step;
    Word(20,TEXT("CREW"),M,Y,Small,TEXT("Who you go in with. Open your door to friends."),i++);Y+=Step;
    // One's own people, and whatever waits for a decision.
    if(P->Board.Num()||Me->Offers.Num())Pen.Diamond(M-20,Y,4.5f,0,Tone(Amber,(.62f+.38f*FMath::Sin(float(Face.Last)*3.4f+2))*A));
    {
        const auto Mine=P->Own();int32 Gone=P->TakenBy>0;for(const FString& T:P->Roster)Gone+=Badge::FMember::Of(T).State==Badge::FMember::Taken;
        Word(490,TEXT("YOUR POST"),M,Y,Small,!Mine.Real()?FString(TEXT("Found a community of your own: draw its badge, wear it, give it out.")):P->Board.Num()?FString(TEXT("Badges of others lie on your table.")):Gone?FString::Printf(TEXT("%s. %s still in there."),*Mine.Name,Gone==1?TEXT("One badge is"):*FString::Printf(TEXT("%d badges are"),Gone)):FString::Printf(TEXT("%s. %s"),*Mine.Name,*Mine.Motto),i++);
        if(Mine.Real())Medal(P->TakenBy?FString():Mine.Text(),M+Wide(TEXT("YOUR POST"),Small,Strong,.02f)+30,Y,Small*.46f,A);Y+=Step;
    }
    if(Hunt){Word(36,TEXT("HUNT"),M,Y,Small,TEXT("Straight to the Bellmother, alone."),i++);Y+=Step;}
    if(Street){Word(112,Site::Hospital?TEXT("THE STREET"):TEXT("SAINT CECILIA"),M,Y,Small,Site::Hospital?TEXT("The Choir District, where the trams still run by themselves."):TEXT("The hospital on the hill, and the warehouse behind it."),i++);Y+=Step;}
    Word(120,TEXT("SOUND ROOM"),M,Y,Small,TEXT("Every shot, every step, and everything that walks in there."),i++);Y+=Step;
    Word(121,TEXT("SETTINGS"),M,Y,Small,TEXT("Hands, eyes and ears."),i++);Y+=Step;
    if(!Front::InPage())Word(5,TEXT("QUIT"),M,Y,Small,TEXT("The building will still be there."),i++);

    // Tonight.
    const float Rw=372,X=W-M-Rw;Y=Tall?150:112;const float B=In(5);
    Head(TEXT("TONIGHT"),X,Y,B);Rule(X,Y+16,Rw,B);Y+=42;
    Y+=24*Pen.Wrap(Front::Task(Site::Hospital?Tale::Next(P->Chapter,P->Runs):P->Story),X,Y,18,24,Rw,Tone(Bone,B));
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
    // What goes in with you.
    Head(TEXT("YOUR TWO GUNS"),X,Y,B);Pen.Say(TEXT("what falls, stays there"),X+Rw,Y,16,Tone(Muted,B),Typed,1);Rule(X,Y+16,Rw,B);Y+=46;
    for(int32 k:{0,1}){
        const int32 G=k?P->GunTwo:P->GunOne;const auto B_=Smith::FBuild::Of(P->Build(G));int32 On=0;for(uint8 p:B_.Part)On+=p>0;
        Plate(200+G,FString::Printf(TEXT("%d  %s"),k+1,Arsenal::Name(G)),On?FString::Printf(TEXT("%s +%d"),Smith::Stage(B_.Level),On):FString(Smith::Stage(B_.Level)),X,Y,Rw,Smith::Tale(G),7+k,true,false,42);Y+=50;
    }
}
// The guns on the left, the one in question in the middle, what it can do on the right.
void FFront::Armoury(){
    const int32 G=FMath::Clamp(Me->Looked,0,Arsenal::Count-1);const auto Now=Smith::FBuild::Of(P->Build(G));const bool Mine=P->Has(G),Lent=Smith::Lent(G);
    const float Lw=FMath::Clamp(W*.205f,214.f,330.f),Rw=FMath::Clamp(W*.30f,340.f,470.f),X=W-M-Rw;int32 n=1;
    Pen.Say(TEXT("ARMOURY"),M,Tall?86:58,Tall?46:32,Tone(Bone,Ease(Face.Age/.4f)),Heavy,-1,.01f);
    // ---- the rack
    const float Top=Tall?150:96,St=FMath::Min(Tall?56.f:42.f,(H-(Tall?92:66)-Top)/Arsenal::Count),Rh=St-(Tall?7:4);static constexpr int32 Order[]={3,4,13,0,7,8,12,5,6,11,1,9,10,2};
    for(int32 i=0;i<Arsenal::Count;i++){
        const int32 g=Order[i];const float V=Top+i*St+Rh*.5f,A=In(1+i/2);const bool On=g==G,Have=P->Has(g);const int32 Which=P->GunOne==g?1:P->GunTwo==g?2:0;
        const float Gl=Glow(200+g,Over(200+g,M,V-Rh*.5f,Lw,Rh,Smith::Tale(g))||On);
        Pen.Bar(M,V-Rh*.5f,Lw,Rh,Tone(Dark,.52f*A));if(Gl>.01f)Pen.Fade(M,V-Rh*.5f,Lw,Rh,Tone(Amber,(On?.46f:.26f)*Gl*A),Tone(Amber,0));
        Pen.Bar(M,V-Rh*.5f,On?6:3,Rh,FMath::Lerp(Tone(Bone,.30f*A),Tone(Amber,A),Gl));
        Pen.Say(Arsenal::Name(g),M+18,V,Tall?22:18,Tone(Have?Bone:Muted,(Have?1.f:.62f)*A),Strong,-1,.03f);
        float U_=M+Lw-12;
        if(Which){Pen.Bar(U_-19,V-10,19,20,Tone(Amber,A));Pen.Say(FString::FromInt(Which),U_-9.5f,V,16,Tone(Dark,A),Heavy,0);U_-=30;}
        U_-=Pen.Say(Smith::Stage(P->Level(g)),U_,V,16,Tone(Have?Bone:Muted,.72f*A),Strong,1,.04f)+12;
        if(!Smith::Lent(g)&&P->Rack.IsValidIndex(g)&&P->Rack[g]!=1)Pen.Say(P->Rack[g]?FString::Printf(TEXT("x%d"),P->Rack[g]):FString(TEXT("gone")),U_,V,15,Tone(P->Rack[g]?Muted:Red,A),Plain,1);
    }
    // ---- the gun: its name, and nine figures one can check on the range
    float Y=Tall?96:64;const float B=In(2);
    Pen.Say(Arsenal::Name(G),X,Y,Tall?48:34,Tone(Bone,B),Heavy,-1,.02f);
    Pen.Say(!Mine?TEXT("LOST IN THERE"):Lent?TEXT("LENT TO YOU"):TEXT("ON YOUR RACK"),X+Rw,Y-(Tall?9:6),15,Tone(!Mine?Red:Muted,B),Strong,1,.10f);
    const bool Single=G==Arsenal::Lamp;Pen.Say(Single?FString(TEXT("ONE OF ITS KIND")):FString::Printf(TEXT("STAGE %s"),Smith::Stage(Now.Level)),X+Rw,Y+(Tall?13:11),17,Tone(Amber,B),Strong,1,.08f);
    Y+=Tall?42:27;
    // What the thing under the hand would change. The page is laid out from top to bottom, so it is what was under the hand a moment ago.
    auto Next=Now;const int32 Over_=Face.Hot;bool Maybe=false;
    if(Over_>=230&&Over_<230+Smith::Pieces&&Smith::Takes(G,Over_-230)){const auto& Q=Smith::Piece(Over_-230);uint8& Slot=Next.Part[Q.Place];Slot=Slot==Over_-229?0:uint8(Over_-229);Maybe=true;}
    if(Over_==215&&Now.Level<3){Next.Level++;Maybe=true;}
    const auto Is=Smith::Read(Now),Would=Maybe?Smith::Read(Next):Is;const float Bs=Tall?23.5f:15.6f,Bx=X+Rw*.47f,Bw=Rw*.53f-(Tall?78:66),Ts=Tall?15:12.5f;
    for(int32 i=0;i<Smith::Bars;i++){
        float& L=Face.Bar[i];L=FMath::FInterpTo(L,Is.Of[i],D,11.f);const float Will=Would.Of[i];const bool Changes=Maybe&&FMath::Abs(Would.Figure[i]-Is.Figure[i])>.0004f*FMath::Max(1.f,Is.Figure[i]);
        Pen.Say(Smith::BarName(i),X,Y,Ts,Tone(Changes?Bone:Muted,B),Strong,-1,.05f);
        Pen.Bar(Bx,Y-2.5f,Bw,5,Tone(Bone,.15f*B));Pen.Bar(Bx,Y-2.5f,Bw*FMath::Min(L,Changes?Will:L)*B,5,Tone(Bone,.86f*B));
        if(Changes){const float a=FMath::Min(L,Will),b=FMath::Max(L,Will);Pen.Bar(Bx+Bw*a,Y-3.5f,FMath::Max(2.f,Bw*(b-a)),7,Tone(Will>=Is.Of[i]?Verdigris:Red,B));}
        Pen.Say(Smith::Figure(i,Changes?Would.Figure[i]:Is.Figure[i]),X+Rw,Y,Tall?17:14,Tone(Changes?(Will>=Is.Of[i]?Verdigris:Red):Bone,B),Plain,1);Y+=Bs;
    }
    // ---- five places, and what fits there
    Y+=Tall?9:4;const float Ps=Tall?41:29,Ph=Ps-(Tall?6:4),Name=Tall?92:76,Cg=6,Cw=(Rw-Name-2*Cg)/3;
    if(Single)Pen.Wrap(TEXT("Nobody has found out how to take it apart. It needs nothing, and it learns nothing. Tap: fifty in a room. Hold: one line, as strong at a hundred metres as at one."),X,Y+(Tall?14:10),Tall?17:14,Tall?24:19,Rw,Tone(Bone,.85f*In(3)),Typed);
    for(int32 p=0;p<Smith::Places;p++){
        if(Single){Y+=Ps;continue;}
        const bool Open=Smith::Open(Now.Level,p);const float A=In(3+p),V=Y+Ph*.5f;static constexpr int32 From[]={0,0,1,2,3};
        Pen.Say(Smith::PlaceName(p),X,V,Tall?16:13.5f,Tone(Open?Bone:Muted,(Open?.9f:.6f)*A),Strong,-1,.05f);int32 c=0;
        for(int32 k=0;k<Smith::Pieces;k++){
            const auto& Q=Smith::Piece(k);if(Q.Place!=p||!Smith::Takes(G,k))continue;
            const int32 Id=Smith::First+k,Many=P->Store.IsValidIndex(Id)?P->Store[Id]:0;const bool On=Now.Part[p]==k+1,Can=Open&&Mine&&(On||Many>0);const float U_=X+Name+c++*(Cw+Cg);
            const FString Says=FString(Q.Does)+(!Open?FString::Printf(TEXT(" The bench has to reach stage %s first."),Smith::Stage(From[p])):On||Many?FString():FString(TEXT(" You have none. They lie in there, in cases and wardrobes.")));
            const float Gl=Glow(230+k,Over(230+k,U_,V-Ph*.5f,Cw,Ph,Says));
            Pen.Bar(U_,V-Ph*.5f,Cw,Ph,On?Tone(Amber,(.82f+.18f*Gl)*A):Tone(Dark,.60f*A));if(!On&&Gl>.01f)Pen.Fade(U_,V-Ph*.5f,Cw,Ph,Tone(Amber,.36f*Gl*A),Tone(Amber,.10f*Gl*A));
            Pen.Frame(U_,V-Ph*.5f,Cw,Ph,1.1f,On?Tone(Amber,A):FMath::Lerp(Tone(Bone,(Can?.42f:.14f)*A),Tone(Amber,.9f*A),Gl));
            const float Size=FMath::Min(Tall?14.5f:12.f,14.5f*(Cw-(Many>1&&!On?30:12))/FMath::Max(1.f,Wide(Q.Name,14.5f,Strong,.01f)));
            Pen.Say(Q.Name,U_+Cw*.5f-(Many>1&&!On?8:0),V,Size,On?Tone(Dark,A):Tone(Can?Bone:Muted,(Can?1.f:.5f)*A),Strong,0,.01f);if(Many>1&&!On)Pen.Say(FString::Printf(TEXT("x%d"),Many),U_+Cw-6,V,12,Tone(Amber,A),Plain,1);
        }
        Y+=Ps;
    }
    // ---- what the bench can do for it
    Y+=Tall?25:15;const float Hs=Tall?48:35,Hh=Tall?42:31,Half=(Rw-10)*.5f;const int32 Cost=P->Asks(G);const bool Coil=G==5||G==6;
    Plate(215,Cost?FString::Printf(TEXT("TO STAGE %s"),Smith::Stage(Now.Level+1)):FString(TEXT("NOTHING LEFT")),Cost?Coil?FString::Printf(TEXT("%d %s"),Cost,Cost==1?TEXT("coil"):TEXT("coils")):Money(Cost):FString(),X,Y,Half,
        !Cost?TEXT("The bench knows all there is to know about it."):Coil?TEXT("Coils come out of the dead radios in there. What the bench has learned stays learned."):TEXT("Calmer, quicker, and room for more pieces. What the bench has learned stays learned."),n++,Cost>0&&(Coil?P->Coils:P->Scrip)>=Cost,false,Hh);
    if(Lent)Plate(217,TEXT("NOT YOURS"),TEXT(""),X+Half+10,Y,Half,TEXT("It is lent to you, for ever. It cannot be lost either."),n++,false,false,Hh);
    else if(Mine)Plate(217,TEXT("SELL ONE"),Money(Smith::Price(G)/2),X+Half+10,Y,Half,P->Rack[G]>1?TEXT("There is another one on the rack."):TEXT("Your last one. What is screwed onto it stays with you."),n++,true,false,Hh);
    else Plate(216,TEXT("BUILD ONE"),Money(Smith::Price(G)),X+Half+10,Y,Half,TEXT("The bench still knows how it goes."),n++,P->Scrip>=Smith::Price(G),true,Hh);
    if(Mine&&!Lent){} Y+=Hs;
    Plate(218,TEXT("FIRST GUN"),P->GunOne==G?TEXT("CHOSEN"):TEXT(""),X,Y,Half,TEXT("Over the shoulder."),n++,Mine,P->GunOne==G,Hh);Plate(219,TEXT("SECOND GUN"),P->GunTwo==G?TEXT("CHOSEN"):TEXT(""),X+Half+10,Y,Half,TEXT("On the back."),n++,Mine,P->GunTwo==G,Hh);Y+=Hs;
    const bool Solo=U->GetNetMode()==NM_Standalone;
    if(Solo)Plate(221,TEXT("TRY IT"),TEXT(""),X,Y,Half,TEXT("The warehouse without anybody in it, the whole rack, and rounds without end."),n++,true,false,Hh);
    Plate(1,TEXT("BACK"),TEXT(""),Solo?X+Half+10:X,Y,Solo?Half:Rw,TEXT(""),n++,true,false,Hh);
    // Where it comes from, below the gun.
    const float Cx=M+Lw+46,Cr=X-46-Cx;if(Cr>220)Pen.Wrap(FString(Smith::Tale(G)).Left(int32(Face.Age*70)),Cx,H-(Tall?128:92),Tall?20:17,Tall?27:23,Cr,Tone(Bone,.92f),Typed);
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
    Buy(10,Arsenal::Plate(P->Armor).Name,P->Armor,155,*FString::Printf(TEXT("Next: %s. %s"),Arsenal::Plate(P->Armor+1).Name,Arsenal::Plate(P->Armor+1).Says));
    Buy(11,TEXT("PACK"),P->Pockets,100,TEXT("Room for more."));
    const int32 Tier=FMath::Clamp(int32(Me->Deck.Rank),0,3);Buy(51,TEXT("TIMMY II"),Tier,75*(Tier+1),TEXT("Starts one step further. Eight hits add another one in there."));
    {const int32 Waits_=P->Calls();Plate(140,TEXT("LOST PROPERTY"),Waits_?FString::Printf(TEXT("%d for you"),Waits_):FString(TEXT("the counter")),X,Y,Rw,TEXT("It sells what nobody came back for, and it asks for things. Sometimes it has your gun."),n++,true,Waits_>0,Tall?44:40);Y+=St;}
    Plate(8,TEXT("SIGHT"),DW::Optic(P->Optic),X,Y,Rw,TEXT("Halo, split or needle. All three are the same glass."),n++,true,false,Tall?44:40);Y+=St;
    Plate(12,TEXT("VIEW"),P->First?TEXT("FIRST PERSON"):TEXT("OVER THE SHOULDER"),X,Y,Rw,TEXT("V changes it in there as well."),n++,true,false,Tall?44:40);Y+=St;
    Plate(52,TEXT("COAT AND COLOURS"),TEXT(""),X,Y,Rw,TEXT("Turn around in front of the mirror."),n++,true,false,Tall?44:40);Y+=St;
    if(const int32 Keys=P->Store.IsValidIndex(Haul::Key)?P->Store[Haul::Key]:0;Keys>0){Plate(113,Keys>1?*FString::Printf(TEXT("PORTER'S KEY  x%d"),Keys):TEXT("PORTER'S KEY"),P->TakesKey?TEXT("ONE GOES WITH YOU"):TEXT("STAYS HERE"),X,Y,Rw,TEXT("Opens a hatch in the floor. No bell, no waiting, and nobody comes."),n++,true,false,Tall?44:40);Y+=St;}
    Plate(1,TEXT("BACK"),TEXT(""),X,Y,Rw,TEXT(""),n++,true,false,Tall?44:40);
}
void FFront::Results(){
    auto* R=Cast<ARunner>(Me->GetPawn());const bool Won=Me->Success;
    TMap<int32,int32> Heap;for(uint8 T:Me->Brought)Heap.FindOrAdd(T)++;
    TArray<FIntVector> List;for(const auto& K:Heap)List.Add(FIntVector(K.Key,K.Value,Won&&K.Key<Haul::Count&&(Me->New>>K.Key&1)?1:0));
    List.Sort([](const FIntVector& A,const FIntVector& B){const int32 a=Haul::Thing(A.X).Worth*A.Y,b=Haul::Thing(B.X).Worth*B.Y;return a!=b?a>b:A.X<B.X;});
    const int32 n=Me->Brought.Num();
    Title(Won?TEXT("HOME"):TEXT("LOST"),Tone(Won?Verdigris:Red),Won?n?FString::Printf(TEXT("%d %s in the locker, good for %s scrip."),n,n==1?TEXT("thing"):TEXT("things"),*Money(Me->Earned)):FString(TEXT("Empty hands, but they are yours.")):n?FString(TEXT("Your pack is still in there. So is whoever found it.")):FString(TEXT("The building keeps you. There was nothing in your pack.")));
    // Who walked out alongside, and what became of the badges. It stands at the bottom, and the things get the room above it.
    const float Top=Tall?252:206,Rw=372,X=W-M-Rw,Lw=FMath::Min(X-M-56,470.f),Lr=X-M-40,Ls=Tall?24.f:21.f;const bool Has=!P->Founded.IsEmpty();int32 Beside=0;for(const FString& T:Me->Mates)Beside+=!T.EndsWith(TEXT("|-1"));
    const bool Held=Me->Offers.Num()>0,Gives=Held||(Won&&Beside>0);const int32 Says=FMath::Min(Me->Told.Num(),Tall?5:3);const float Low=H-(Tall?84.f:70.f)-(Says?Ls*Says+(Tall?14.f:8.f):0.f)-(Gives?(Tall?84.f:70.f):0.f);const int32 Deep=FMath::Max(3,int32((Low-Top)/31));
    if(List.Num())Things(List,M,Top,Lw,1,Deep,2);
    if(!Won&&List.Num())Pen.Bar(M-8,Top-20,Lw+16,FMath::Min(List.Num(),Deep)*31+8,Tone(Dark,.45f));
    {
        float V=Low+(Tall?20.f:14.f);const float B=In(6);
        for(int32 k=0;k<Says;k++){Pen.Diamond(M+5,V,4,0,Tone(Amber,B));Pen.Say(Me->Told[k],M+20,V,Fit(Me->Told[k],Tall?18:16,Lr-24,Typed),Tone(Bone,B),Typed);V+=Ls;}
        if(Says)V+=Tall?14:8;
        if(Held){
            // Somebody who is still on the line holds one out.
            const auto O=Badge::FBadge::Of(Me->Offers[0]);const float Ph=Tall?42:36;Head(TEXT("A BADGE FOR YOU"),M,V,B);V+=Tall?36:30;
            Badge::Draw(Pen,O.Look,M+Ph*.5f,V,Ph*.52f,B);const FString Words=FString::Printf(TEXT("%s, number %d"),*O.Name,O.Number);const float U_=M+Ph+14+Pen.Say(Words,M+Ph+14,V,Fit(Words,20,Lr-Ph-240,Strong),Tone(Amber,B),Strong)+20;
            Plate(484,TEXT("TAKE IT"),FString(),U_,V,120,TEXT("You wear it from now on, and go in with their people."),7,true,true,Ph);Plate(485,TEXT("NO"),FString(),U_+130,V,70,TEXT("They will understand."),8,true,false,Ph);
        }else if(Gives){
            Head(TEXT("THEY WALKED OUT WITH YOU"),M,V,B);V+=Tall?36:30;float U_=M;const float Ph=Tall?42:36;
            if(!Has)Plate(490,TEXT("FOUND A POST"),FString(),M,V,FMath::Min(Lr,250.f),TEXT("Draw a badge of your own. Whoever got out with you can have the next number."),7,true,false,Ph);
            else for(int32 k=0;k<Me->Mates.Num()&&k<4;k++){
                TArray<FString> F;Me->Mates[k].ParseIntoArray(F,TEXT("|"),false);if(F.Num()!=4||F[3]==TEXT("-1"))continue;
                const bool Now=Me->Awarded.Contains(k),Kin=Now||F[3]!=TEXT("0");const FString Words=Kin?FString::Printf(TEXT("%s WEARS IT"),*F[2]):FString::Printf(TEXT("GIVE %s YOUR BADGE"),*F[2]);const float Need=FMath::Min(Wide(Words,21,Strong,.03f)+72,Lr);
                if(U_>M&&U_+Need>M+Lr)break;
                Plate(476+k,FString(),FString(),U_,V,Need,Kin?FString(TEXT("One of yours.")):FString(TEXT("The next number is theirs. They come along the next time, by name.")),7+k,!Kin,false,Ph);Medal(P->Founded,U_+24,V,Ph*.36f,B);Pen.Say(Words,U_+50,V,21,Tone(Kin?Verdigris:Bone,B),Strong,-1,.03f);U_+=Need+10;
            }
        }
    }
    float Y=Tall?170:128;const float B=In(3);
    auto Line=[&](const TCHAR* Name,const FString& Figure,int32 C){Pen.Say(Name,X,Y,18,Tone(Muted,B),Plain);Pen.Say(Figure,X+Rw,Y,24,Tone(C,B),Strong,1);Rule(X,Y+17,Rw,.6f*B);Y+=Tall?42:36;};
    Head(TEXT("THE RUN"),X,Y,B);Y+=Tall?40:34;
    Line(TEXT("Things carried"),FString::FromInt(n),Bone);Line(Won?TEXT("Worth"):TEXT("Left behind"),Money(Me->Earned),Won?Amber:Red);Line(TEXT("Machines stopped"),FString::FromInt(Me->Fragged),Bone);
    for(const int32 s:Me->Filled)Line(*Counter::Wants(Counter::Slip(s)),FString::Printf(TEXT("+%d"),Counter::Slip(s).Pays),Amber);
    if(R&&R->Carried)Line(Won?TEXT("Carried out"):TEXT("Lost again"),Reclaim::Names(R->Carried),Won?Verdigris:Red);
    if(!Won&&Me->Sewn>=0&&Me->Sewn<Haul::Count)Line(TEXT("Sewn into the lining"),FString(Haul::Things[Me->Sewn].Name),Verdigris);
    if(!Won&&Me->Gone.Num()){FString Names;for(uint8 g:Me->Gone)Names+=(Names.IsEmpty()?TEXT(""):TEXT(", "))+FString(Arsenal::Name(g));Line(Me->Gone.Num()==1?TEXT("Your gun"):TEXT("Your guns"),Names,Red);}
    if(R&&R->Stations)Line(TEXT("Coils"),FString::FromInt(Airwave::Count(R->Stations)),Won?Verdigris:Red);
    if(Tale::Is(Me->Answered)){
        // What she writes back is why one went in there.
        const auto& L=Tale::Of(Me->Answered);const float Up=Y-4,Room=H-(Tall?250.f:206.f)-40-Up;const float Size=Room>190?18.f:16.f,Next=Size*1.28f;const int32 Rows_=RowsOf(L.After,Size,Rw-28);const float High=Rows_*Next+22;
        Pen.Fade(X,Up,Rw,High,Tone(0xE4DAC2,.97f*B),Tone(0xCFC3A6,.97f*B),true);Pen.Bar(X,Up,3,High,Tone(0x9A3B22,B));Leaf(L.After,X+16,Up+20,Rw-28,Size,Next,Face.Age-.7f,0x231C13,B);Ear::Types(Me,FString(L.After),FMath::FloorToInt32((Face.Age-D-.7f)*62),FMath::FloorToInt32((Face.Age-.7f)*62),.8f);
        Pen.Say(FString::Printf(TEXT("+%d"),L.Pays),X+Rw-10,Up+High+16,19,Tone(Amber,B),Strong,1);
    }else Pen.Wrap(P->Freed==511?TEXT("All nine are home. The last train has left."):Me->Completed?TEXT("The contract is paid. The next one is on the wire."):TEXT("The contract stays open."),X,Y+6,18,24,Rw,Tone(Me->Completed?Verdigris:Bone,.92f*B));
    Y=H-(Tall?250:206);const bool Late=State&&State->Shut();
    Plate(0,TEXT("GO IN AGAIN"),Late?Clock(State->Left()):FString(),X,Y,Rw,Late?TEXT("The doors are shut. Wait for the next run."):TEXT("Six crews, twenty-six minutes."),4,true,!Late,Tall?52:46);Y+=Tall?62:52;
    if(!Won&&Me->Gone.Num())Plate(220,TEXT("ARMOURY"),TEXT(""),X,Y,Rw,TEXT("Two are lent to everybody, for ever. The others you can build again."),5);else Plate(2,TEXT("LOCKER"),TEXT(""),X,Y,Rw,TEXT("What you carried home, and what it buys."),5);Y+=Tall?56:50;
    Plate(1,TEXT("HOME"),TEXT(""),X,Y,Rw,TEXT(""),6);
}
void FFront::Pause(){
    auto* R=Cast<ARunner>(Me->GetPawn());const float Left=State&&State->Running()&&Site::Hospital?State->Left():R?R->TimeLeft:0;
    const bool Drill=R&&R->Practises();
    if(Drill)Title(TEXT("CEASE FIRE"),Tone(Bone),TEXT("They will still stand there."));
    else Title(TEXT("NOBODY WAITS"),Tone(Bone),FString::Printf(TEXT("The run goes on around you. %s left."),*Clock(Left)));
    float Y=H*(Tall?.40f:.42f);const float St=Tall?58:50;int32 n=1;
    Word(0,TEXT("BACK"),M,Y,Tall?44:38,TEXT("Eyes open."),n++,true);Y+=St*1.15f;
    Word(121,TEXT("SETTINGS"),M,Y,Tall?31:28,TEXT("Hands, eyes and ears."),n++);Y+=St;
    Word(21,Me->Muted?TEXT("VOICES OFF"):TEXT("VOICES ON"),M,Y,Tall?31:28,TEXT("Whether you hear other people talk."),n++);Y+=St;
    Word(12,P->First?TEXT("FIRST PERSON"):TEXT("OVER THE SHOULDER"),M,Y,Tall?31:28,TEXT("How you see yourself."),n++);Y+=St;
    if(Drill)Word(6,TEXT("LEAVE THE RANGE"),M,Y,Tall?31:28,TEXT("Back to the bench."),n++);
    else Word(6,TEXT("GIVE UP"),M,Y,Tall?31:28,R&&R->Things.Num()?FString::Printf(TEXT("You stay in there, and so do the %d things you carry."),R->Things.Num()):FString(TEXT("You stay in there.")),n++);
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
    const float Top=Y+(Tall?30:25),St=FMath::Min(Tall?44.f:33.f,(Foot_-(Tall?40:26)-Meter-Top)/(Arsenal::Count+1)),Ph=St-(Tall?6:4);      // the guns are the longest of the five lists
    const double Now=U->GetWorld()->GetRealTimeSeconds();int32 Line[Ear::Rows]={};
    for(int32 k=0;k<Ear::Rows;k++){const float X=M+k*(C+Gap);Head(Ear::Row(k),X,Y,In(2+k));Rule(X,Y+(Tall?14:12),C,In(2+k));}
    for(int32 i=0;i<List.Num();i++){
        const int32 k=List[i].Row,n=Line[k]++;const float X=M+k*(C+Gap),V=Top+n*St+Ph*.5f,A=In(2+k+n/2)*(Works?1.f:.4f);
        const bool On=Works&&Me->Playing==i&&Now<Me->PlayedTo;const float G=Glow(Ear::Stands+i,Over(Ear::Stands+i,X,V-Ph*.5f,C,Ph,List[i].Says)||On);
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
    const float Gap=48,C=(W-2*M-Gap)/2,High=Tall?48:40,St=High+(Tall?10:7),Top=Tall?300:234;float X=M,Y=Top;int32 n=1;
    auto Share=[](float V){return FString::FromInt(FMath::RoundToInt(V*100));};
    Head(TEXT("HANDS"),X,Y-(Tall?48:38),In(1));Rule(X,Y-(Tall?33:26),C,In(1));
    Slide(170,TEXT("MOUSE"),P->Hand,.2f,3,FString::Printf(TEXT("%.2f"),P->Hand),X,Y,C,TEXT("How fast the view follows your hand."),n++,High);Y+=St;
    Slide(171,TEXT("WHILE AIMING"),P->Steady,.2f,3,FString::Printf(TEXT("%.2f"),P->Steady),X,Y,C,TEXT("The same with the gun at your eye."),n++,High);Y+=St;
    Slide(172,TEXT("WIDTH OF VIEW"),P->Lens,70,110,FString::Printf(TEXT("%.0f"),P->Lens),X,Y,C,TEXT("How much you see to the sides. A wide view costs a little speed."),n++,High);Y+=St;
    Slide(176,TEXT("SHAKING"),P->Shake,0,1,Share(P->Shake),X,Y,C,TEXT("Steps, blows and blasts throw the picture about. As much as you like."),n++,High);Y+=St;
    Plate(124,TEXT("UP IS DOWN"),P->Flip?TEXT("YES"):TEXT("NO"),X,Y,C,TEXT("For whoever learned it in an aeroplane."),n++,true,false,High);Y+=St;
    Plate(12,TEXT("VIEW"),P->First?TEXT("FIRST PERSON"):TEXT("OVER THE SHOULDER"),X,Y,C,TEXT("V changes it in there as well."),n++,true,false,High);
    X+=C+Gap;Y=Top;
    Head(TEXT("EARS"),X,Y-(Tall?48:38),In(2));Rule(X,Y-(Tall?33:26),C,In(2));
    Slide(173,TEXT("EVERYTHING"),P->Loud,0,1,Share(P->Loud),X,Y,C,TEXT("How loud all of it is together."),n++,High);Y+=St;
    Slide(174,TEXT("SCORE"),P->Score,0,1,Share(P->Score),X,Y,C,TEXT("The music. The building keeps its own noises."),n++,High);Y+=St;
    Slide(175,TEXT("VOICES"),P->Voices,0,1,Share(P->Voices),X,Y,C,TEXT("How loud other people are."),n++,High);Y+=St;
    if(!Out)Plate(120,TEXT("SOUND ROOM"),TEXT(""),X,Y,C,TEXT("Every shot, every step, and everything that walks in there."),n++,true,false,High);
    Y=Top+5*St;Plate(1,TEXT("BACK"),TEXT(""),X,Y,C,TEXT(""),n++,true,true,High);
}
void FFront::Crew(){
    Title(TEXT("CREW"),Tone(Bone),TEXT("Up to four go in as one. They see each other through walls and pull each other up."));
    const float Rw=420,X=W-M-Rw;const int32 Columns=2;const float Lw=FMath::Min(X-M-64,640.f),C=(Lw-18)/Columns,St=Tall?92:76,High=St-14;float Y=Tall?290:236;
    for(int32 i=1;i<=6;i++){
        const auto& T=Post::Of(i);const float U_=M+((i-1)%Columns)*(C+18),V=Y+((i-1)/Columns)*St,A=In(1+i);const bool Mine=Me->Crew==i;
        const float G=Glow(100+i,Over(100+i,U_,V-High*.5f,C,High,T.Motto));
        Pen.Bar(U_,V-High*.5f,C,High,Tone(Dark,.55f*A));if(Mine||G>.01f)Pen.Fade(U_,V-High*.5f,C,High,Tone(T.Color,(Mine?.42f:.24f*G)*A),Tone(T.Color,0));
        Pen.Bar(U_,V-High*.5f,Mine?7:4,High,Tone(T.Color,A));Pen.Frame(U_,V-High*.5f,C,High,1.2f,Tone(Mine?T.Color:Bone,(Mine?.9f:.2f+.4f*G)*A));
        const float Mr=High*.36f;Badge::Draw(Pen,Badge::OfCrew(i).Look,U_+20+Mr,V,Mr,A);
        Pen.Say(T.Name,U_+32+2*Mr,V-9,24,Tone(Bone,A),Strong,-1,.03f);Pen.Say(T.Motto,U_+32+2*Mr,V+15,15,Tone(Muted,A),Typed);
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
    static const TCHAR* Desk[][2]={{TEXT("W A S D"),TEXT("walk")},{TEXT("SHIFT"),TEXT("run")},{TEXT("C"),TEXT("crouch, and slide out of a run")},{TEXT("ALT"),TEXT("roll")},{TEXT("SPACE"),TEXT("jump")},{TEXT("E"),TEXT("search, lift, pull somebody up")},{TEXT("X"),TEXT("chain")},{TEXT("L"),TEXT("lamp")},{TEXT("Q"),TEXT("echo")},{TEXT("F"),TEXT("patch")},{TEXT("R"),TEXT("reload")},{TEXT("1  2"),TEXT("your two guns")},{TEXT("M"),TEXT("plan")},{TEXT("TAB"),TEXT("pack")},{TEXT("T"),TEXT("talk to whoever is near")},{TEXT("Z"),TEXT("point at something")}};
    static const TCHAR* Stick[][2]={{TEXT("L3"),TEXT("run")},{TEXT("R3"),TEXT("crouch, and slide out of a run")},{TEXT("CIRCLE"),TEXT("roll")},{TEXT("CROSS"),TEXT("jump")},{TEXT("SQUARE"),TEXT("search, reload")},{TEXT("TRIANGLE"),TEXT("the other gun")},{TEXT("L1"),TEXT("echo")},{TEXT("R1"),TEXT("other shoulder")},{TEXT("LEFT"),TEXT("chain")},{TEXT("RIGHT"),TEXT("lamp")},{TEXT("UP"),TEXT("patch")},{TEXT("DOWN"),TEXT("view")},{TEXT("SELECT"),TEXT("plan")}};
    const int32 N=Me->Pad?UE_ARRAY_COUNT(Stick):UE_ARRAY_COUNT(Desk);const float Top=Tall?128:104,Sk=FMath::Min(Tall?35.f:28.f,(H-90-Top)/N);const float B=In(4);
    Head(TEXT("HANDS"),X,Top-8,B);Rule(X,Top+8,Rw,B);
    for(int32 i=0;i<N;i++){const auto& K=Me->Pad?Stick[i]:Desk[i];const float V=Top+32+i*Sk,Size=Tall?17:15,Long=FMath::Max(Size*1.6f,Wide(K[0],Size,Strong)+Size*.8f);
        Pen.Bar(X,V-Size*.75f,Long,Size*1.5f,Tone(Dark,.6f*B));Pen.Frame(X,V-Size*.75f,Long,Size*1.5f,1.2f,Tone(Bone,.5f*B));Pen.Say(K[0],X+Long*.5f,V,Size,Tone(Bone,B),Strong,0);Pen.Say(K[1],X+118,V,Tall?19:17,Tone(Bone,.88f*B),Plain);}
}
#include "FrontStory.inl"
#include "FrontCounter.inl"
#include "FrontPost.inl"
void FFront::Draw(){
    Ground();if(Me->Screen!=5)Purse();
    switch(Me->Screen){case 1:Home();break;case 2:Locker();break;case 4:Results();break;case 5:Pause();break;case 9:Sounds();break;case 10:Settings();break;case 11:Armoury();break;case 12:Letters();break;case 13:Office();break;case 14:Badges();break;default:Crew();break;}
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
