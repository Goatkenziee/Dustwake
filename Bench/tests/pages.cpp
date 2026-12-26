// The pages between two runs: everything on them can be read at every size of window, and a click does what the word says.
#include "stage.h"
#include "Press.h"
#include "Front.h"
#include "Haul.h"
#include "Raid.h"
#include "Arsenal.h"
#include "Smith.h"
#include "Story.h"
using namespace Stage;
namespace {
struct FBox{float X0,Y0,X1,Y1;std::string T;};
// Draws the screen as the game does. The answer: the words, where they lie, in pixels.
std::vector<FBox> Paint(ARelayPilot* P,int W,int H){
    Bench::Wide=W;Bench::High=H;auto* U=P->MyHUD.Get();if(!U->Canvas)U->Canvas=NewObject<UCanvas>();auto* C=U->Canvas.Get();
    C->ClipX=C->SizeX=W;C->ClipY=C->SizeY=H;C->Ink_.clear();U->DrawHUD();
    static const wchar_t* Cuts[]={L"Regular",L"Medium",L"SemiBold",L"Bold",L"TypedRegular",L"TypedBold"};
    std::vector<FBox> All;bool Loose=false;
    for(auto& i:C->Ink_)if(i.K==0&&!i.Text.empty()&&i.Tint.A>.02f){
        int Cut=1;for(int k=0;k<6;k++)if(i.Face==Cuts[k])Cut=k;
        const float Long=Press::Wide(FString(i.Text.c_str()),i.Size,Cut),Mid=i.A.Y+i.Size*Press::Rise(Cut),X=i.A.X-(i.Mid?Long*.5f:0);
        const FBox Now{X,Mid-i.Size*.34f,X+Long,Mid+i.Size*.34f,Bench::Narrow(i.Text)};
        // Spaced words are drawn one letter at a time: put them together again.
        if(i.Text.size()==1&&!All.empty()&&Loose&&std::abs(All.back().Y0-Now.Y0)<.5f&&X>=All.back().X1-1&&X-All.back().X1<i.Size*.75f){auto& B=All.back();if(X-B.X1>i.Size*.3f)B.T+=' ';B.X1=Now.X1;B.T+=Now.T;}
        else All.push_back(Now);
        Loose=i.Text.size()==1;
    }
    return All;
}
void Rich(ARelayPilot* Me){
    auto* P=Me->Profile.Get();P->Scrip=123456;P->Coils=14;P->Exits=117;P->Freed=0b101010101;P->Armor=2;P->Pockets=3;P->RushLevel=3;P->OxideLevel=2;
    P->Store.Init(0,Haul::Count);P->Bank=0;P->Shelf=0;for(int i=0;i<Haul::Count;i++){P->Store[i]=1+i%12;P->Bank+=Haul::Worth(uint8(i))*P->Store[i];P->Shelf|=int64(1)<<i;}
    Me->Brought.Reset();for(int i=0;i<12;i++)Me->Brought.Add(uint8(i*3%Haul::Count));Me->Earned=2412;Me->New=0x555;Me->Fragged=21;
}
}
TEST(pages_fit_every_window){
    Raid R(NM_Standalone,true);auto* P=R.Join(true);R.Run(.6);
    int Bad=0,Seen=0;
    const int Size[][2]={{1920,1080},{1440,810},{1280,720},{2560,1080},{1024,768},{844,390},{3840,2160},{740,360}};
    for(int Money=0;Money<2;Money++){
        if(Money)Rich(P);
        for(int Page:{1,2,4,5,8,9,10,11,12,13})for(const auto& s:Size){
            if(Page==11)P->Looked=int32((&s-Size)%Arsenal::Count);
            // the letters: the first one alone, one in the middle, the longest, the question and the goodbye
            if(Page==12){const int k=int(&s-Size)+Money*4;P->Profile->Chapter=k%5==0?0:k%5==1?6:Tale::Count;P->Profile->Freed=k%5==4?3:511;P->Letter=k%5==2?9:-1;P->Profile->Opened=k%3?20:0;}
            // the counter: every slip once, a poor and a rich courier, and up to three guns of one's own
            if(Page==13||Page==2){auto* L=P->Profile.Get();const int k=int(&s-Size)+Money*8;L->Asked={k*3%36,(k*3+1)%36,k%4==3?-1:(k*3+2)%36};L->Luck=1000+k*77;L->Sold=k%5==1?0x15:0;L->Extra=k%3?(1+k%7)|(1+(k+3)%7)<<3:0;L->Kept.Reset();L->KeptFor.Reset();for(int g=0;g<k%4;g++){L->Kept.Add(L->Build(12-g)|(g?0:0x40));L->KeptFor.Add(1+g);}}
            if(Page==4)P->Answered=(&s-Size)%2?Tale::First+3+int(&s-Size)%8:0;
            P->Success=Money!=0;P->Page(Page);for(int k=0;k<50;k++){R.Run(1/30.);Paint(P,s[0],s[1]);}
            const auto All=Paint(P,s[0],s[1]);Seen+=int(All.size());EXPECT(All.size()>6);EXPECT(P->Shown.Num()>0);
            for(size_t i=0;i<All.size();i++){
                const auto& A=All[i];if(A.X0<0||A.Y0<0||A.X1>s[0]||A.Y1>s[1]){Bad++;std::printf("page %d, %d x %d: \"%s\" leaves the window (%.0f to %.0f, %.0f to %.0f)\n",Page,s[0],s[1],A.T.c_str(),A.X0,A.X1,A.Y0,A.Y1);}
                for(size_t k=i+1;k<All.size();k++){
                    const auto& B=All[k];const float U=std::min(A.X1,B.X1)-std::max(A.X0,B.X0),V=std::min(A.Y1,B.Y1)-std::max(A.Y0,B.Y0);
                    if(U>1.5f&&V>1.5f){Bad++;std::printf("page %d, %d x %d: \"%s\" lies on \"%s\"\n",Page,s[0],s[1],A.T.c_str(),B.T.c_str());}
                }
            }
        }
    }
    Note=Text("%d words, %d in the wrong place",Seen,Bad);EXPECT(Bad==0);
}
TEST(pages_do_what_they_say){
    Raid R(NM_Standalone,true);auto* P=R.Join(true);R.Run(.6);Rich(P);
    auto Click=[&](const char* Word){
        for(int k=0;k<20;k++){R.Run(1/30.);Paint(P,1440,810);}
        for(const auto& A:Paint(P,1440,810))if(A.T==Word){
            Bench::Wide=1440;Bench::High=810;P->SetMouseLocation(int((A.X0+A.X1)/2),int((A.Y0+A.Y1)/2));Paint(P,1440,810);
            P->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),EKeys::LeftMouseButton,IE_Pressed,1,false,0));R.Run(1/30.);
            P->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),EKeys::LeftMouseButton,IE_Released,0,false,0));R.Run(.3);return true;
        }
        std::printf("no word \"%s\" on page %d\n",Word,P->Screen);return false;
    };
    EXPECT(P->Screen==1);
    EXPECT(Click("LOCKER"));EXPECT(P->Screen==2);
    // The pieces for the bench and the porter's keys are not junk: they stay when everything else is sold. So does what a slip at the counter asks for, and here none does.
    P->Profile->Asked={-1,-1,-1};
    P->Profile->Store[Haul::Key]=FMath::Max(1,P->Profile->Store[Haul::Key]);{int32 All=0;for(int32 i=0;i<P->Profile->Store.Num();i++)All+=P->Profile->Store[i]*Haul::Worth(uint8(i));P->Profile->Bank=All;}
    int32 Kept=Haul::Worth(uint8(Haul::Key))*P->Profile->Store[Haul::Key];for(int32 i=0;i<Smith::Pieces;i++)Kept+=Haul::Worth(uint8(Smith::First+i))*P->Profile->Store[Smith::First+i];const int32 Had=P->Profile->Scrip,Pile=P->Profile->Bank-Kept;
    EXPECT(Click("SELL EVERYTHING"));EXPECT(P->Profile->Scrip==Had+Pile);EXPECT(P->Profile->Bank==Kept);EXPECT(Kept>0);
    {const bool Was=P->Profile->TakesKey;EXPECT(Click("PORTER'S KEY"));EXPECT(P->Profile->TakesKey!=Was);EXPECT(Click("PORTER'S KEY"));EXPECT(P->Profile->TakesKey==Was);}
    EXPECT(Click("HEAVY PLATE"));EXPECT(P->Profile->Armor==3);EXPECT(P->Profile->Scrip==Had+Pile-155);
    EXPECT(Click("BACK"));EXPECT(P->Screen==1);
    // The armoury: look at a gun, let the bench learn, screw something on, take it along.
    EXPECT(Click("ARMOURY"));EXPECT(P->Screen==11);const int32 Coils=P->Profile->Coils;EXPECT(Click("OXIDE"));EXPECT(P->Looked==6);
    EXPECT(Click("TO STAGE IV"));EXPECT(P->Profile->OxideLevel==3);EXPECT(P->Profile->Coils==Coils-3);
    const int32 Had2=P->Profile->Scrip;EXPECT(Click("SELL ONE"));EXPECT(P->Profile->Rack[6]==0);EXPECT(P->Profile->Scrip==Had2+Smith::Price(6)/2);
    EXPECT(Click("BUILD ONE"));EXPECT(P->Profile->Rack[6]==1);EXPECT(P->Profile->Scrip==Had2-Smith::Price(6)/2);
    EXPECT(Click("SECOND GUN"));EXPECT(P->Profile->GunTwo==6);EXPECT(Click("RIPSAW-9"));EXPECT(P->Looked==7);EXPECT(Click("FIRST GUN"));EXPECT(P->Profile->GunOne==7);EXPECT(P->Profile->GunTwo==6);
    EXPECT(Click("BACK"));EXPECT(P->Screen==1);
    EXPECT(Click("CREW"));EXPECT(P->Screen==8);
    EXPECT(Click("SALT ROAD"));EXPECT(P->Crew==2);EXPECT(Click("ALONE"));EXPECT(P->Crew==0);EXPECT(Click("NINTH BELL"));EXPECT(P->Crew==3);
    EXPECT(Click("BACK"));
    // Settings: a slider goes where the hand drags it and stops when the hand lets go.
    EXPECT(Click("SETTINGS"));EXPECT(P->Screen==10);
    for(const auto& A:Paint(P,1440,810))if(A.T=="MOUSE"){
        const float Was=P->Profile->Hand;const int Y=int((A.Y0+A.Y1)/2);
        auto Hand=[&](bool Down,int X){P->SetMouseLocation(X,Y);Paint(P,1440,810);P->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),EKeys::LeftMouseButton,Down?IE_Pressed:IE_Released,Down?1:0,false,0));R.Run(1/30.);Paint(P,1440,810);};
        Hand(true,int(A.X0)+300);const float Low=P->Profile->Hand;P->SetMouseLocation(int(A.X0)+520,Y+90);Paint(P,1440,810);const float Up=P->Profile->Hand;Hand(false,int(A.X0)+520);P->SetMouseLocation(int(A.X0)+280,Y);Paint(P,1440,810);
        EXPECT(Low!=Was);EXPECT(Up>Low+1);EXPECT(P->Profile->Hand==Up);break;
    }
    EXPECT(Click("UP IS DOWN"));EXPECT(P->Profile->Flip);EXPECT(Click("UP IS DOWN"));EXPECT(!P->Profile->Flip);
    EXPECT(Click("BACK"));EXPECT(P->Screen==1);EXPECT(Click("SOUND ROOM"));EXPECT(P->Screen==9);EXPECT(Click("BACK"));EXPECT(P->Screen==1);
    // A new letter comes first, then the door.
    EXPECT(Click("GO IN"));EXPECT(P->Screen==12);EXPECT(Click("GO IN"));EXPECT(P->Screen==0);auto* M=R.Man(0);EXPECT(M&&M->Active);EXPECT(M&&M->CrewId==3);
}
