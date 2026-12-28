#include "Press.h"
#include "Palette.h"
#include "Engine/Canvas.h"
#include "Fonts/CompositeFont.h"
#include "Styling/CoreStyle.h"
#include "Misc/Paths.h"
namespace Press {
#include "PressWidths.inl"
float Wide(const FString& Text,float Size,int32 Face,float Air){
    const FCut& C=Cuts[FMath::Clamp(Face,0,Faces-1)];double Sum=0;
    for(int32 i=0;i<Text.Len();i++){const int32 k=int32(Text[i])-32;Sum+=k>=0&&k<95?C.Wide[k]:Face>=Typed?600:420;}
    return float(Sum*.001+Air*Text.Len())*Size;
}
float Rise(int32 Face){const FCut& C=Cuts[FMath::Clamp(Face,0,Faces-1)];return (C.Foot-C.Cap*.5f)*.001f;}
// The files lie beside the game as they are. If one is missing the engine's own typeface has to do.
static TSharedPtr<const FCompositeFont> Family(bool Type){
    static TSharedPtr<const FCompositeFont> Made[2];static bool Tried[2]={};
    const int32 k=Type?1:0;if(Tried[k])return Made[k];
    Tried[k]=true;
    TSharedRef<FStandaloneCompositeFont> New=MakeShared<FStandaloneCompositeFont>();
    for(int32 i=Type?int32(Typed):0;i<(Type?int32(Faces):int32(Typed));i++){
        const FString File=FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir()/TEXT("Type")/Cuts[i].File);
        if(!FPaths::FileExists(File)){UE_LOG(LogTemp,Warning,TEXT("PRESS typeface missing: %s"),Cuts[i].File);return nullptr;}
        New->DefaultTypeface.AppendFont(FName(Cuts[i].Name),File,EFontHinting::Default,EFontLoadingPolicy::LazyLoad);
    }
    Made[k]=New;return Made[k];
}
FSlateFontInfo Font(int32 Face,float Pixels){
    // The engine counts in points of 1/72 inch on a screen of 96 dots to the inch.
    const float Points=FMath::Max(5.f,Pixels*.75f);Face=FMath::Clamp(Face,0,Faces-1);
    const auto Set=Family(Face>=Typed);
    return Set.IsValid()?FSlateFontInfo(Set,Points,FName(Cuts[Face].Name)):FCoreStyle::GetDefaultFontStyle(Face>=Strong&&Face!=Typed?TEXT("Bold"):TEXT("Regular"),FMath::Max(5,FMath::RoundToInt(Points*.86f)));
}
FString Nice(const TCHAR* Name){
    const FString N(Name);
    if(N==TEXT("XRay"))return TEXT("X-ray room");
    if(N==TEXT("NorthUp"))return TEXT("North Gallery");
    if(N==TEXT("SouthUp"))return TEXT("South Gallery");
    if(N==TEXT("MiddleUp"))return TEXT("Main Gallery");
    if(N==TEXT("Bay"))return TEXT("Ambulance Bay");
    if(N==TEXT("Throat"))return TEXT("The Throat");
    if(N==TEXT("Stacks"))return TEXT("The Stacks");
    if(N==TEXT("Sorting"))return TEXT("Sorting Hall");
    if(N==TEXT("Court"))return TEXT("Courtyard");
    if(N.StartsWith(TEXT("Stair")))return TEXT("Staircase");
    if(N.StartsWith(TEXT("Link"))||N.StartsWith(TEXT("Pass")))return TEXT("Passage");
    if(N.StartsWith(TEXT("Ring")))return TEXT("Theatre Gallery");
    FString Out;
    for(int32 i=0;i<N.Len();i++){
        const TCHAR c=N[i];
        if(i&&((c>='A'&&c<='Z')||(c>='0'&&c<='9'&&!(N[i-1]>='0'&&N[i-1]<='9'))))Out+=TEXT(" ");
        Out+=FString::Chr(c);
    }
    return Out;
}
}
void FPen::Quad(const FVector2D& A,const FVector2D& B,const FVector2D& C,const FVector2D& D,const FLinearColor& a,const FLinearColor& b,const FLinearColor& c,const FLinearColor& d){
    if(Dim<=.002f)return;
    FCanvasUVTri T;T.V0_UV=T.V1_UV=T.V2_UV=FVector2D::ZeroVector;
    auto Now=[this](FLinearColor X){X.A*=Dim;return X;};
    T.V0_Pos=A*S;T.V1_Pos=B*S;T.V2_Pos=C*S;T.V0_Color=Now(a);T.V1_Color=Now(b);T.V2_Color=Now(c);Tris.Add(T);
    T.V1_Pos=C*S;T.V2_Pos=D*S;T.V1_Color=Now(c);T.V2_Color=Now(d);Tris.Add(T);
}
void FPen::Bar(float X,float Y,float W,float H,const FLinearColor& C){
    if(W<=0||H<=0||C.A<=.002f)return;
    const float x=FMath::RoundToFloat(X*S)/S,y=FMath::RoundToFloat(Y*S)/S,w=FMath::Max(1.f,FMath::RoundToFloat(W*S))/S,h=FMath::Max(1.f,FMath::RoundToFloat(H*S))/S;
    Quad({x,y},{x+w,y},{x+w,y+h},{x,y+h},C,C,C,C);
}
void FPen::Fade(float X,float Y,float W,float H,const FLinearColor& A,const FLinearColor& B,bool Down){
    Quad({X,Y},{X+W,Y},{X+W,Y+H},{X,Y+H},A,Down?A:B,B,Down?B:A);
}
void FPen::Smudge(float X,float Y,float W,float H,float Edge,const FLinearColor& C){
    if(C.A<=.002f)return;
    FLinearColor Z=C,M=C;Z.A=0;M.A=C.A*.55f;                                       // two steps, or the edge looks like a ramp
    const double E=Edge,x[6]={X-E,X-E*.45,double(X),double(X)+W,X+W+E*.45,X+W+E},y[6]={Y-E,Y-E*.45,double(Y),double(Y)+H,Y+H+E*.45,Y+H+E};
    auto At=[&](int32 i,int32 j){const int32 a=FMath::Min(i,5-i),b=FMath::Min(j,5-j);return a>=2&&b>=2?C:!a||!b?Z:a==1&&b==1?FLinearColor(C.R,C.G,C.B,C.A*.30f):M;};
    for(int32 j=0;j<5;j++)for(int32 i=0;i<5;i++)Quad({x[i],y[j]},{x[i+1],y[j]},{x[i+1],y[j+1]},{x[i],y[j+1]},At(i,j),At(i+1,j),At(i+1,j+1),At(i,j+1));
}
void FPen::Line(float X,float Y,float U,float V,float T,const FLinearColor& C){
    const FVector2D A(X,Y),B(U,V),D=(B-A).GetSafeNormal();if(D.IsNearlyZero()||C.A<=.002f)return;
    const FVector2D N(-D.Y,D.X);const double Half=FMath::Max(.5,T*S*.5)/S,Soft=.8/S;FLinearColor Z=C;Z.A=0;
    const double In=FMath::Max(0.,Half-Soft*.5),Out=Half+Soft*.5;
    Quad(A-N*In,A+N*In,B+N*In,B-N*In,C,C,C,C);
    for(int32 s:{-1,1})Quad(A+N*In*s,A+N*Out*s,B+N*Out*s,B+N*In*s,C,Z,Z,C);
}
void FPen::Frame(float X,float Y,float W,float H,float T,const FLinearColor& C){
    Bar(X,Y,W,T,C);Bar(X,Y+H-T,W,T,C);Bar(X,Y+T,T,H-2*T,C);Bar(X+W-T,Y+T,T,H-2*T,C);
}
void FPen::Ring(float X,float Y,float In,float Out,float From,float To,const FLinearColor& C){
    if(To<=From||C.A<=.002f)return;
    const int32 N=FMath::Clamp(FMath::CeilToInt((To-From)*FMath::Sqrt(Out*S)*1.3f),2,96);const double Soft=.8/S;FLinearColor Z=C;Z.A=0;const FVector2D O(X,Y);
    const double r[4]={FMath::Max(0.,In-Soft*.5),In+Soft*.5,FMath::Max(In+Soft*.5,Out-Soft*.5),Out+Soft*.5};
    for(int32 i=0;i<N;i++){
        const double a=From+(To-From)*i/N,b=From+(To-From)*(i+1)/N;const FVector2D P(FMath::Sin(a),-FMath::Cos(a)),Q(FMath::Sin(b),-FMath::Cos(b));
        if(In>0)Quad(O+P*r[0],O+P*r[1],O+Q*r[1],O+Q*r[0],Z,C,C,Z);
        Quad(O+P*(In>0?r[1]:0.),O+P*r[2],O+Q*r[2],O+Q*(In>0?r[1]:0.),C,C,C,C);
        Quad(O+P*r[2],O+P*r[3],O+Q*r[3],O+Q*r[2],C,Z,Z,C);
    }
}
void FPen::Shape(const FVector2D* P,int32 N,const FLinearColor& C){
    if(N<3||C.A<=.002f)return;
    FVector2D M(0,0);double Area=0;for(int32 i=0;i<N;i++){M+=P[i]/double(N);const FVector2D &a=P[i],&b=P[(i+1)%N];Area+=a.X*b.Y-a.Y*b.X;}
    FLinearColor Z=C;Z.A=0;const double Soft=.8/S,Side=Area>0?1:-1;
    for(int32 i=0;i<N;i++){
        const FVector2D &a=P[i],&b=P[(i+1)%N];FCanvasUVTri T;T.V0_UV=T.V1_UV=T.V2_UV=FVector2D::ZeroVector;
        T.V0_Pos=M*S;T.V1_Pos=a*S;T.V2_Pos=b*S;T.V0_Color=T.V1_Color=T.V2_Color=FLinearColor(C.R,C.G,C.B,C.A*Dim);Tris.Add(T);
        const FVector2D D=(b-a).GetSafeNormal(),O=FVector2D(D.Y,-D.X)*(Side*Soft);
        Quad(a,b,b+O,a+O,C,C,Z,Z);
    }
}
void FPen::Disc(float X,float Y,float R,const FLinearColor& C){Ring(X,Y,0,R,0,2*PI,C);}
void FPen::Diamond(float X,float Y,float R,float T,const FLinearColor& C){
    if(T<=0){const FVector2D P[4]={{X,Y-R},{X+R,Y},{X,Y+R},{X-R,Y}};Shape(P,4,C);return;}
    Line(X,Y-R,X+R,Y,T,C);Line(X+R,Y,X,Y+R,T,C);Line(X,Y+R,X-R,Y,T,C);Line(X-R,Y,X,Y-R,T,C);
}
float FPen::Say(const FString& Text,float X,float Y,float Size,const FLinearColor& C,int32 Face,int32 Side,float Air){
    const float Long=Press::Wide(Text,Size,Face,Air);
    if(!Text.IsEmpty()&&C.A*Dim>.02f)Words.Add(FWord{Text,Side<0?X:X-Long*(Side?1.f:.5f),Y,Size,Air,Face,FLinearColor(C.R,C.G,C.B,C.A*Dim)});
    return Long;
}
// Every letter is made of plates with a gap between them, so nothing falls out of the stencil. One letter is 100 high.
namespace {
struct FCrate{int32 N;FVector2D P[6];};
const FCrate Crate[]={
    {4,{{0,0},{15,0},{15,100},{0,100}}},
    {5,{{19,0},{36,0},{46,10},{46,14},{19,14}}},
    {4,{{31,14},{46,14},{46,86},{31,86}}},
    {5,{{19,86},{46,86},{46,90},{36,100},{19,100}}},
    {4,{{53,0},{68,0},{68,86},{53,86}}},
    {5,{{53,86},{74,86},{74,100},{63,100},{53,90}}},
    {5,{{78,86},{99,86},{99,90},{89,100},{78,100}}},
    {4,{{84,0},{99,0},{99,86},{84,86}}},
    {6,{{106,10},{116,0},{142,0},{152,10},{152,14},{106,14}}},
    {4,{{137,14},{152,14},{152,27},{137,27}}},
    {4,{{106,14},{121,14},{121,43},{106,43}}},
    {5,{{106,43},{127,43},{127,57},{116,57},{106,47}}},
    {5,{{131,43},{142,43},{152,53},{152,57},{131,57}}},
    {4,{{137,57},{152,57},{152,86},{137,86}}},
    {4,{{106,73},{121,73},{121,86},{106,86}}},
    {6,{{106,86},{152,86},{152,90},{142,100},{116,100},{106,90}}},
    {4,{{159,0},{205,0},{205,14},{159,14}}},
    {4,{{174.5,18},{189.5,18},{189.5,100},{174.5,100}}},
    {4,{{212,0},{227,0},{233,100},{220,100}}},
    {6,{{237,100},{233.6,43},{239.5,22},{247,22},{247,48},{241,100}}},
    {6,{{247,22},{254.5,22},{260.4,43},{257,100},{253,100},{247,48}}},
    {4,{{267,0},{282,0},{274,100},{261,100}}},
    {6,{{289,10},{299,0},{325,0},{335,10},{335,14},{289,14}}},
    {4,{{289,14},{304,14},{304,100},{289,100}}},
    {4,{{320,14},{335,14},{335,100},{320,100}}},
    {4,{{308,54},{316,54},{316,68},{308,68}}},
    {4,{{342,0},{357,0},{357,100},{342,100}}},
    {5,{{361,41},{372.5,0},{388.5,0},{374.5,50},{361,50}}},
    {5,{{361,50},{374.5,50},{389,100},{373,100},{361,59}}},
    {4,{{396,0},{411,0},{411,100},{396,100}}},
    {4,{{415,0},{439,0},{439,14},{415,14}}},
    {4,{{415,43},{434,43},{434,57},{415,57}}},
    {4,{{415,86},{439,86},{439,100},{415,100}}}
};
constexpr float CrateLong=439;
}
float Press::Wordmark(FPen& Pen,float X,float Y,float High,float Alpha,float Spark,double Time){
    const float K=High/100;Y-=High*.5f;
    auto Lay=[&](float U,float V,const FLinearColor& C){for(const auto& L:Crate){FVector2D P[6];for(int32 i=0;i<L.N;i++)P[i]=FVector2D(X+U+L.P[i].X*K,Y+V+L.P[i].Y*K);Pen.Shape(P,L.N,C);}};
    Lay(High*.018f,High*.022f,DW::C(0x050807,.62f*Alpha));
    Lay(0,0,DW::C(uint32(Bone),Alpha));
    // Thirty years on a crate: fine scratches, always the same ones.
    FRandomStream Dice(77);
    for(int32 i=0;i<64;i++){
        const float U=X+Dice.FRandRange(0.f,CrateLong)*K,V=Y+High*Dice.FRandRange(.06f,.98f),Long=High*Dice.FRandRange(.03f,.16f),Tilt=Dice.FRandRange(-.35f,.12f);
        Pen.Line(U,V,U+Long,V+Long*Tilt,High*.006f,DW::C(0x141917,Dice.FRandRange(.18f,.55f)*Alpha));
    }
    if(Spark>.01f){
        // It is never the same arc for longer than a moment.
        FRandomStream Jump(int32(Time*26)*7919);const float Head=CrateLong*FMath::Min(1.f,Spark*1.25f),Tail=FMath::Max(0.f,Head-170);
        FVector2D Old(X+Tail*K,Y+High*Jump.FRandRange(.35f,.65f));
        for(float U=Tail+13;U<=Head;U+=Jump.FRandRange(9.f,17.f)){
            const FVector2D Now(X+U*K,Y+High*(.5f+Jump.FRandRange(-.21f,.21f)));
            Pen.Line(float(Old.X),float(Old.Y),float(Now.X),float(Now.Y),High*.10f,DW::C(0xFF2410,.10f*Alpha));
            Pen.Line(float(Old.X),float(Old.Y),float(Now.X),float(Now.Y),High*.036f,DW::C(0xFF3418,.40f*Alpha));
            Pen.Line(float(Old.X),float(Old.Y),float(Now.X),float(Now.Y),High*.013f,DW::C(0xFFD9CC,Alpha));
            if(Jump.FRand()<.3f){const FVector2D Off=Now+FVector2D(Jump.FRandRange(-9.f,14.f)*K,Jump.FRandRange(-26.f,26.f)*K);Pen.Line(float(Now.X),float(Now.Y),float(Off.X),float(Off.Y),High*.012f,DW::C(0xFF5A3C,.8f*Alpha));}
            Old=Now;
        }
    }
    return CrateLong*K;
}
int32 Press::RowsOf(const FString& Text,float Size,float Width,int32 Face){
    TArray<FString> All;Text.ParseIntoArray(All,TEXT(" "));FString Line;int32 n=0;
    for(const auto& Word:All){
        const FString Next=Line.IsEmpty()?Word:Line+TEXT(" ")+Word;
        if(!Line.IsEmpty()&&Wide(Next,Size,Face)>Width){n++;Line=Word;}else Line=Next;
    }
    return n+int32(!Line.IsEmpty());
}
int32 FPen::Wrap(const FString& Text,float X,float Y,float Size,float Step,float Width,const FLinearColor& C,int32 Face,int32 Side,int32 Upto){
    TArray<FString> All;Text.ParseIntoArray(All,TEXT(" "));FString Line;int32 n=0;
    // Upto: only so many letters are there yet. The lines break where they will break in the end, so that no word jumps while somebody types.
    auto Out=[&](const FString& One){if(Upto>0)Say(Upto<One.Len()?One.Left(Upto):One,X,Y+Step*n,Size,C,Face,Side);Upto-=One.Len()+1;n++;};
    for(const auto& Word:All){
        const FString Next=Line.IsEmpty()?Word:Line+TEXT(" ")+Word;
        if(!Line.IsEmpty()&&Press::Wide(Next,Size,Face)>Width){Out(Line);Line=Word;}else Line=Next;
    }
    if(!Line.IsEmpty())Out(Line);
    return n;
}
float FPen::Count(const FString& Text,float X,float Y,float Size,const FLinearColor& C,int32 Face,int32 Side){
    const float Cell=Press::Wide(TEXT("0"),Size,Face);float Long=0;
    auto Step=[&](TCHAR c){return c>='0'&&c<='9'?Cell:Press::Wide(FString::Chr(c),Size,Face);};
    for(int32 i=0;i<Text.Len();i++)Long+=Step(Text[i]);
    if(C.A<=.02f)return Long;
    float U=Side<0?X:X-Long*(Side?1.f:.5f);
    for(int32 i=0;i<Text.Len();i++){const FString One=FString::Chr(Text[i]);const float Room=Step(Text[i]);if(Text[i]!=' ')Words.Add(FWord{One,U+(Room-Press::Wide(One,Size,Face))*.5f,Y,Size,0,Face,C});U+=Room;}
    return Long;
}
void FPen::Flush(){
    if(!Canvas)return;
    if(Tris.Num()){FCanvasTriangleItem Item(Tris,GWhiteTexture);Item.BlendMode=SE_BLEND_Translucent;Canvas->DrawItem(Item);}
    const float Low=FMath::Max(1.f,FMath::RoundToFloat(S));
    for(const FWord& N:Words){
        const FSlateFontInfo Info=Press::Font(N.Face,N.Size*S);
        const float Top=(N.Y-Press::Rise(N.Face)*N.Size)*S;
        auto Put=[&](const FString& Text,float X){
            FCanvasTextItem Item(FVector2D(FMath::RoundToFloat(X*S),FMath::RoundToFloat(Top)),FText::FromString(Text),Info,N.Color);
            Item.Font=Base;if(N.Color.R*.3f+N.Color.G*.59f+N.Color.B*.11f>.36f)Item.EnableShadow(FLinearColor(0,0,0,.62f*N.Color.A),FVector2D(Low,Low));   // dark ink on paper throws none
            Canvas->DrawItem(Item);
        };
        if(N.Air==0)Put(N.Text,N.X);
        else{float U=N.X;for(int32 i=0;i<N.Text.Len();i++){const FString One=FString::Chr(N.Text[i]);if(N.Text[i]!=' ')Put(One,U);U+=Press::Wide(One,N.Size,N.Face,N.Air);}}
    }
    Tris.Reset();Words.Reset();
}
