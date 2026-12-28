#pragma once
#include "CoreMinimal.h"
#include "CanvasItem.h"
#include "Fonts/SlateFontInfo.h"
class UCanvas;
class UFont;
// What every screen of the game is made of: two typefaces and a pen with soft edges.
// Barlow Condensed is the voice of the signs in the building, Courier Prime the voice of whoever typed something.
namespace Press {
enum EFace:int32{Thin,Plain,Strong,Heavy,Typed,TypedStrong,Faces};
inline constexpr int32 Bone=0xEDE6D6,Muted=0xA3A79E,Amber=0xF0B04C,Verdigris=0x74C7A4,Red=0xF04A2E,Plated=0x7FDDF6,Shatter=0xFF8A2E,Dark=0x070B0A;
// How wide a line will be, in the units Size is given in. Known without the engine, so a layout is the same everywhere.
int32 RowsOf(const FString& Text,float Size,float Width,int32 Face=Typed);                     // how many lines Wrap will take
float Wide(const FString& Text,float Size,int32 Face=Plain,float Air=0);   // Air: extra room between the letters, in parts of the size
// The size in real pixels.
FSlateFontInfo Font(int32 Face,float Pixels);
// How far the middle of a capital letter lies below the top of its line, in parts of the size.
float Rise(int32 Face);
// "NorthWay" on a door becomes "North Way" for people.
FString Nice(const TCHAR* Name);
}
struct FPen;
namespace Press {
// The name of the game, cut like the stencil on a freight crate. High: the height of the letters; the answer is how long it is.
// Spark: 0 to 1, a red arc that runs through it.
float Wordmark(FPen& Pen,float X,float Y,float High,float Alpha,float Spark,double Time);
}
// Collects a whole layer, first the shapes and then the words on top of them, and hands it over in one go.
// Angles start at the top and run clockwise. All numbers are in the units of the screen layout, S real pixels each.
struct FPen
{
    struct FWord{FString Text;float X,Y,Size,Air;int32 Face;FLinearColor Color;};
    UCanvas* Canvas=nullptr;
    UFont* Base=nullptr;                                // what the engine falls back on
    float S=1;
    float Dim=1;                                        // how much of everything that follows is there already
    TArray<FCanvasUVTri> Tris;
    TArray<FWord> Words;
    // Y is the middle of the capital letters. Side: -1 the line starts at X, 0 X is its middle, 1 it ends there. The answer is its width.
    float Say(const FString& Text,float X,float Y,float Size,const FLinearColor& C,int32 Face=Press::Plain,int32 Side=-1,float Air=0);
    int32 Wrap(const FString& Text,float X,float Y,float Size,float Step,float Width,const FLinearColor& C,int32 Face=Press::Typed,int32 Side=-1,int32 Upto=1<<20);        // the answer is how many lines it takes in the end. Upto: so many letters are typed by now
    float Count(const FString& Text,float X,float Y,float Size,const FLinearColor& C,int32 Face=Press::Strong,int32 Side=1);   // figures that do not dance when they change
    void Quad(const FVector2D& A,const FVector2D& B,const FVector2D& C,const FVector2D& D,const FLinearColor& a,const FLinearColor& b,const FLinearColor& c,const FLinearColor& d);
    void Bar(float X,float Y,float W,float H,const FLinearColor& C);                                             // on whole pixels, so thin ones stay sharp
    void Fade(float X,float Y,float W,float H,const FLinearColor& A,const FLinearColor& B,bool Down=false);      // from A to B
    void Smudge(float X,float Y,float W,float H,float Edge,const FLinearColor& C);                               // a dark breath behind letters: solid inside, gone at Edge outside
    void Line(float X,float Y,float U,float V,float T,const FLinearColor& C);
    void Frame(float X,float Y,float W,float H,float T,const FLinearColor& C);
    void Ring(float X,float Y,float In,float Out,float From,float To,const FLinearColor& C);
    void Shape(const FVector2D* P,int32 N,const FLinearColor& C);                                                // convex, clockwise or not
    void Disc(float X,float Y,float R,const FLinearColor& C);
    void Diamond(float X,float Y,float R,float T,const FLinearColor& C);
    void Flush();
};
