#pragma once
#include "CoreMinimal.h"
struct FPen;
class UStaticMesh;
class UStaticMeshComponent;
class USceneComponent;
// A community is a Post, and a Post is its badge: a die-struck piece of metal with enamel in it, as wide as two fingers.
// Whoever founds one draws it, wears number 1 and gives the others out. Badge.cpp knows what a badge is and draws it, Enamel.cpp makes the thing
// one wears, Founder.cpp keeps the book. The dies are cut by Art/Milestone1/badges.py.
namespace Badge {
constexpr int32 Shapes=12,Signs=24,Fields=10,Metals=4,Paints=16;
constexpr int32 Bare=16;                                // the sign is left in metal
constexpr int32 NameLeast=3,NameMost=16,MottoMost=30,OwnerMost=16;
struct FLook
{
    uint8 Shape=0,Field=0,Sign=0,Metal=0,Ground=1,Second=0,Figure=Bare;
    uint32 Code() const;
    static FLook Of(uint32 Code);                       // every number is a badge
    bool operator==(const FLook& O) const{return Code()==O.Code();}
};
struct FBadge
{
    FLook Look;
    int32 Seal=0;                                       // which Post it is: 1 to 6 the crews that were always there, everybody else has a long number of their own
    int32 Number=0;                                     // 1 is the founder. 0 a guest
    FString Name,Motto,Owner;
    bool Real() const{return Seal>0&&Name.Len()>=NameLeast;}
    bool Kin(const FBadge& O) const{return Real()&&O.Seal==Seal;}
    FString Text() const;                               // what travels and what is kept: look|seal|number|NAME|motto|OWNER
    static FBadge Of(const FString& Text);              // cleans whatever comes. Nothing usable: a badge without a name
};
// Somebody who wears the badge of one's own Post.
struct FMember
{
    enum EState:uint8{Along,Stays,Taken,Free};          // goes into the next raid too, stays at home, was taken in there, is a person with a game of their own
    int32 Number=0,Alias=0,Raids=0;uint8 State=Stays;   // Alias: the call sign of a computer courier, 0 for a person
    FString Name;
    FString Text() const;
    static FMember Of(const FString& Text);             // Number 0: that was nobody
};
// A badge in letters, to send to a friend. A slip of the finger is noticed. It does not prove who sent it: for that the online locker is needed.
FString Spell(const FBadge& B);
FBadge Unspell(const FString& Code);
// Loud: a name, in capitals. The rest is dropped: no bars, nothing one cannot print, no more than fits.
FString Clean(const FString& Text,int32 Most,bool Loud);
const FBadge& OfCrew(int32 Crew);                       // the six that were there before you. 0: none
bool Reads(const FLook& L);                             // one can tell the sign from what is behind it, also from afar
FLook Roll(FRandomStream& Dice);
FString RollName(FRandomStream& Dice);
FString RollMotto(FRandomStream& Dice);
const TCHAR* ShapeName(int32 i);
const TCHAR* SignName(int32 i);
const TCHAR* FieldName(int32 i);
const TCHAR* MetalName(int32 i);
const TCHAR* PaintName(int32 i);
FLinearColor Metal(int32 i);
FLinearColor Paint(int32 i);                            // Bare has no paint: ask the metal
// What is seen of it: little faces with a height and a direction. The radius is 1, z looks at whoever looks. The same for the screen and for the thing itself.
struct FCorner{FVector3f At,Normal;};
struct FFace{FCorner C[3];uint8 Part=0;};               // 0 metal, 1 the ground, 2 the second colour, 3 the sign
struct FBevel{FVector2D P,Q,MP,MQ,NP,NQ;};               // from P to Q; where one step outwards leads from both; how both are lit
struct FRelief{TArray<FFace> Faces;TArray<FBevel> Rim,Mark;};
TSharedRef<const FRelief> Relief(const FLook& L,bool Fine);
TSharedRef<const FRelief> Disc();                       // a badge that nobody has struck yet: tin, with a hole in it
constexpr float Low=.050f,High=.108f;                   // how high the enamel lies, and the metal round it
// Light: from where, -1 to 1 to the right and up. Fine: every edge is struck, for the large picture. Otherwise a flat one that is still sharp at the size of a letter.
void Draw(FPen& Pen,const FLook& L,float X,float Y,float R,float Alpha=1,bool Fine=false,const FVector2D& Light=FVector2D(-.45,.6));
// The empty place where one could be: a plain tin disc.
void Blank(FPen& Pen,float X,float Y,float R,float Alpha=1);
// Enamel.cpp. The thing itself, looking along x, z upwards, as large as it is on a coat. Null: the plain disc. It may answer nothing: one is struck per frame, ask again.
constexpr float WornRadius=2.7f;
UStaticMesh* Minted(const FLook* L,bool Now=false);
UStaticMeshComponent* Pinned(USceneComponent* On,const FLook* L,const FTransform& At);
}
