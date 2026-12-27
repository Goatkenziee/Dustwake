#include "Badge.h"
#include "Front.h"
#include "Palette.h"
#include "Press.h"

namespace {
#include "BadgeMarks.inl"
static_assert(DieSigns==Badge::Signs&&DieShapes==Badge::Shapes,"run Art/Milestone1/badges.py again");
using namespace Badge;
struct FTint{const TCHAR* Name;uint32 Color;};
// Four metals, and sixteen enamels that have been out in the rain.
const FTint Struck[Metals]={{TEXT("BRASS"),0xC79A45},{TEXT("COPPER"),0xB9653C},{TEXT("TIN"),0xB9C0C0},{TEXT("IRON"),0x5C6166}};
const FTint Enamel[Paints]={{TEXT("BONE"),0xE4DAC2},{TEXT("COAL"),0x1B1D20},{TEXT("OXBLOOD"),0x6D1B1F},{TEXT("RED LEAD"),0xB9452B},{TEXT("AMBER"),0xD68F2C},{TEXT("STRAW"),0xC2B26A},{TEXT("BOTTLE"),0x1D4A38},{TEXT("VERDIGRIS"),0x4F9D86},
    {TEXT("SEA"),0x2B6A7C},{TEXT("INK"),0x1D2B4D},{TEXT("SMOKE"),0x7F9BB3},{TEXT("PLUM"),0x55305A},{TEXT("ROSE"),0xB87B7C},{TEXT("MOSS"),0x62703A},{TEXT("RUST"),0x7D4023},{TEXT("ASH"),0x85888A}};
const TCHAR* const Lay[Fields]={TEXT("PLAIN"),TEXT("HALVES"),TEXT("ACROSS"),TEXT("BEND"),TEXT("CHEVRON"),TEXT("QUARTERS"),TEXT("STRIPE"),TEXT("RAYS"),TEXT("CHECKS"),TEXT("ROUNDEL")};
const FDie& ShapeDie(int32 i,bool Fine=true){return Dies[(Fine?0:DieSigns+DieShapes)+DieSigns+FMath::Clamp(i,0,DieShapes-1)];}
const FDie& SignDie(int32 i,bool Fine=true){return Dies[(Fine?0:DieSigns+DieShapes)+FMath::Clamp(i,0,DieSigns-1)];}
double Light(const FLinearColor& C){return FMath::Sqrt(.2126*C.R+.7152*C.G+.0722*C.B);}

FVector2D Place(const FDie& D,int32 i){return FVector2D(DiePlaces[(D.Place+i)*2],DiePlaces[(D.Place+i)*2+1])*1e-4;}
// The outlines of a die, moved and scaled. The metal lies to the left of each edge, so to the right is always outwards, in the holes too.
TArray<FBevel> Edges(const FDie& D,const FVector2D& Off,double K){
    TArray<FBevel> Out;int32 At=0;
    for(int32 l=0;l<D.Loops;l++){
        const int32 N=DieLoops[D.Loop+l];
        auto Point=[&](int32 i){return Off+Place(D,At+(i+N)%N)*K;};
        auto Side=[&](int32 i){const FVector2D E=(Point(i+1)-Point(i)).GetSafeNormal();return FVector2D(E.Y,-E.X);};
        auto Miter=[](const FVector2D& a,const FVector2D& b){const FVector2D m=(a+b).GetSafeNormal();return m/FMath::Max(.5,m|b);};
        for(int32 i=0;i<N;i++){
            const FVector2D n0=Side(i-1),n1=Side(i),n2=Side(i+1);
            // A round edge is lit round, a corner stays a corner.
            Out.Add(FBevel{Point(i),Point(i+1),Miter(n0,n1),Miter(n1,n2),(n0|n1)>.80?(n0+n1).GetSafeNormal():n1,(n1|n2)>.80?(n1+n2).GetSafeNormal():n1});
        }
        At+=N;
    }
    return Out;
}
FCorner Corner(const FVector2D& P,double Z,const FVector& N){return FCorner{FVector3f(float(P.X),float(P.Y),float(Z)),FVector3f(float(N.X),float(N.Y),float(N.Z))};}
// A strip along an outline, from A outwards to B, and from one height to another.
void Band(TArray<FFace>& Out,const TArray<FBevel>& Of,double A,double B,double Za,double Zb,uint8 Part=0){
    const double W=B-A,Drop=Za-Zb,Long=FMath::Max(1e-6,FMath::Sqrt(W*W+Drop*Drop));
    for(const FBevel& e:Of){
        const FVector NP(e.NP.X*Drop/Long,e.NP.Y*Drop/Long,W/Long),NQ(e.NQ.X*Drop/Long,e.NQ.Y*Drop/Long,W/Long);
        const FCorner a=Corner(e.P+e.MP*A,Za,NP),b=Corner(e.Q+e.MQ*A,Za,NQ),c=Corner(e.Q+e.MQ*B,Zb,NQ),d=Corner(e.P+e.MP*B,Zb,NP);
        Out.Add(FFace{{a,b,c},Part});Out.Add(FFace{{a,c,d},Part});
    }
}
// Enamel is poured in and stands a little higher in the middle: that is what makes it shine.
FVector Poured(const FVector2D& P){return FVector(P.X*.22,P.Y*.22,1).GetSafeNormal();}
void Fill(TArray<FFace>& Out,const FDie& D,const FVector2D& Off,double K,double Z,uint8 Part,bool Flat=false){
    for(int32 t=0;t<D.Tris;t++){
        FFace F;F.Part=Part;
        for(int32 k=0;k<3;k++){const FVector2D P=Off+Place(D,DieTris[D.Tri+t*3+(k?3-k:0)])*K;F.C[k]=Corner(P,Z,Flat?FVector(0,0,1):Poured(P));}
        Out.Add(F);
    }
}
FVector2D Middle(const FFace& F){return FVector2D(double(F.C[0].At.X)+F.C[1].At.X+F.C[2].At.X,double(F.C[0].At.Y)+F.C[1].At.Y+F.C[2].At.Y)/3.;}
// Every face that lies across the line becomes two or three. Side: only what lies to the right of the middle (1) or to the left of it (-1).
void Cut(TArray<FFace>& All,const FVector2D& Heart,const FVector2D& N,double C,int32 Side=0){
    const int32 Was=All.Num();TArray<FFace> More;
    for(int32 i=0;i<Was;i++){
        const FFace F=All[i];if(Side&&(Middle(F).X-Heart.X)*Side<0)continue;
        double D[3];int32 Up=0;for(int32 k=0;k<3;k++){D[k]=(FVector2D(F.C[k].At.X,F.C[k].At.Y)-Heart|N)-C;if(FMath::Abs(D[k])<1e-6)D[k]=1e-6;Up+=D[k]>0;}
        if(Up==0||Up==3)continue;
        int32 a=0;while((D[a]>0)!=(Up==1))a++;                  // the corner that is alone on its side
        const int32 b=(a+1)%3,c=(a+2)%3;
        auto On=[&](int32 p,int32 q){const float T=float(D[p]/(D[p]-D[q]));return FCorner{FMath::Lerp(F.C[p].At,F.C[q].At,T),FMath::Lerp(F.C[p].Normal,F.C[q].Normal,T)};};
        const FCorner ab=On(a,b),ac=On(a,c);
        All[i]=FFace{{F.C[a],ab,ac},F.Part};More.Add(FFace{{ab,F.C[b],F.C[c]},F.Part});More.Add(FFace{{ab,F.C[c],ac},F.Part});
    }
    All.Append(More);
}
struct FLine{FVector2D N;double C;int32 Side=0;};
TArray<FLine> Lines(int32 Field){
    TArray<FLine> L;const FVector2D X(1,0),Y(0,1),D=FVector2D(1,1).GetSafeNormal(),E=FVector2D(1,-1).GetSafeNormal();
    switch(Field){
        case 1:L.Add({X,0});break;
        case 2:L.Add({Y,0});break;
        case 3:L.Add({D,-.30});L.Add({D,.30});break;
        case 4:for(int32 s:{1,-1})for(double c:{-.30,.14})L.Add({FVector2D(.8*s,1).GetSafeNormal(),c,s});break;
        case 5:L.Add({D,0});L.Add({E,0});break;
        case 6:L.Add({X,-.40});L.Add({X,.40});break;
        case 7:for(int32 k=0;k<6;k++){const double A=(k+.5)*PI/6;L.Add({FVector2D(FMath::Cos(A),FMath::Sin(A)),0});}break;
        case 8:for(double c:{-.5,0.,.5}){L.Add({X,c});L.Add({Y,c});}break;
        default:break;
    }
    return L;
}
bool Second(int32 Field,const FVector2D& P){
    const double D=(P.X+P.Y)*.70711;
    switch(Field){
        case 1:return P.X>0;
        case 2:return P.Y<0;
        case 3:return FMath::Abs(D)<.30;
        case 4:{const double V=(P.Y+.8*FMath::Abs(P.X))/FMath::Sqrt(1.64);return V>-.30&&V<.14;}
        case 5:return FMath::Abs(P.X)>FMath::Abs(P.Y);
        case 6:return FMath::Abs(P.X)<.40;
        case 7:return FMath::FloorToInt32(FMath::Atan2(P.Y,P.X)/(PI/6)+.5+24)&1;
        case 8:return (FMath::FloorToInt32(P.X*2+8)+FMath::FloorToInt32(P.Y*2+8))&1;
        default:return false;
    }
}
// Two colours, and a wire between them that keeps them apart. Wire 0: they touch.
void Divide(TArray<FFace>& All,const FVector2D& Heart,int32 Field,double Wire){
    const auto L=Lines(Field);if(Field==4)Cut(All,Heart,FVector2D(1,0),0);
    for(const FLine& l:L){if(Wire>0){Cut(All,Heart,l.N,l.C-Wire,l.Side);Cut(All,Heart,l.N,l.C+Wire,l.Side);}else Cut(All,Heart,l.N,l.C,l.Side);}
    for(FFace& F:All){
        const FVector2D P=Middle(F)-Heart;bool On=false;
        for(const FLine& l:L)On|=Wire>0&&(!l.Side||P.X*l.Side>0)&&FMath::Abs((P|l.N)-l.C)<Wire;
        F.Part=On?0:Second(Field,P)?2:1;if(On)for(FCorner& c:F.C)c.Normal=FVector3f(0,0,1);
    }
}
constexpr double Table=Low,Rise_=High;
}

uint32 FLook::Code() const{return uint32(Shape&15)|uint32(Field&15)<<4|uint32(Sign&63)<<8|uint32(Metal&7)<<14|uint32(Ground&15)<<17|uint32(Second&15)<<21|uint32(Figure&31)<<25;}
FLook FLook::Of(uint32 C){
    FLook L;L.Shape=uint8((C&15)%Shapes);L.Field=uint8((C>>4&15)%Fields);L.Sign=uint8((C>>8&63)%Signs);L.Metal=uint8((C>>14&7)%Metals);
    L.Ground=uint8(C>>17&15);L.Second=uint8(C>>21&15);L.Figure=uint8(FMath::Min(C>>25&31,uint32(Bare)));return L;
}
FString Badge::Clean(const FString& Text,int32 Most,bool Loud){
    FString Out;
    for(int32 i=0;i<Text.Len()&&i<256&&Out.Len()<Most;i++){
        TCHAR c=Text[i];if(Loud&&c>='a'&&c<='z')c=TCHAR(c-32);
        const bool Letter=(c>='A'&&c<='Z')||(c>='a'&&c<='z')||(c>='0'&&c<='9'),Mark=c=='\''||c=='-'||c=='.'||c=='&'||(!Loud&&(c==','||c=='!'||c=='?'||c==':'));
        if(c==' '?Out.Len()&&Out[Out.Len()-1]!=' ':Letter||Mark)Out.AppendChar(c);
    }
    return Out.TrimEnd();
}
FString FBadge::Text() const{return FString::Printf(TEXT("%u|%d|%d|%s|%s|%s"),Look.Code(),Seal,Number,*Name,*Motto,*Owner);}
FBadge FBadge::Of(const FString& Text){
    FBadge B;TArray<FString> P;if(Text.Len()>200)return B;
    Text.ParseIntoArray(P,TEXT("|"),false);if(P.Num()!=6)return B;
    B.Look=FLook::Of(uint32(FCString::Atoi64(*P[0])));B.Seal=int32(FMath::Clamp<int64>(FCString::Atoi64(*P[1]),0,MAX_int32));B.Number=int32(FMath::Clamp<int64>(FCString::Atoi64(*P[2]),0,99999));
    B.Name=Clean(P[3],NameMost,true);B.Motto=Clean(P[4],MottoMost,false);B.Owner=Clean(P[5],OwnerMost,true);
    // The six old crews look as they look. Nobody comes along with their number and another face.
    if(B.Seal>=1&&B.Seal<=6){const FBadge& True=OfCrew(B.Seal);B.Look=True.Look;B.Name=True.Name;B.Motto=True.Motto;}
    if(B.Name.Len()<NameLeast)B.Seal=0;
    return B;
}
const FBadge& Badge::OfCrew(int32 Crew){
    static const TArray<FBadge> All=[]{
        TArray<FBadge> A;A.SetNum(7);
        auto Set=[&A](int32 i,int32 Shape,int32 Field,int32 Sign,int32 Metal,int32 Ground,int32 Second,int32 Figure){
            FBadge& B=A[i];B.Look.Shape=uint8(Shape);B.Look.Field=uint8(Field);B.Look.Sign=uint8(Sign);B.Look.Metal=uint8(Metal);B.Look.Ground=uint8(Ground);B.Look.Second=uint8(Second);B.Look.Figure=uint8(Figure);
            B.Seal=i;B.Name=Post::Of(i).Name;B.Motto=Post::Of(i).Motto;
        };
        Set(1,0,7,0,0,1,14,4);           // the lantern, round, on rays of coal and rust
        Set(2,7,3,4,3,10,0,9);           // a boot sole on a parcel tag
        Set(3,8,4,1,1,2,3,0);            // the bell with the crack
        Set(4,10,2,2,2,8,13,0);          // a gull between sky and dump
        Set(5,4,2,3,1,7,6,0);            // the ferryman, on a drop of the river
        Set(6,1,5,5,2,11,1,0);           // the hand with an eye that sleeps
        return A;
    }();
    return All[FMath::Clamp(Crew,0,6)];
}
FLinearColor Badge::Metal(int32 i){return DW::C(Struck[FMath::Clamp(i,0,Metals-1)].Color);}
FLinearColor Badge::Paint(int32 i){return DW::C(Enamel[FMath::Clamp(i,0,Paints-1)].Color);}
const TCHAR* Badge::ShapeName(int32 i){return ShapeDie(i).Name;}
const TCHAR* Badge::SignName(int32 i){return SignDie(i).Name;}
const TCHAR* Badge::FieldName(int32 i){return Lay[FMath::Clamp(i,0,Fields-1)];}
const TCHAR* Badge::MetalName(int32 i){return Struck[FMath::Clamp(i,0,Metals-1)].Name;}
const TCHAR* Badge::PaintName(int32 i){return i==Bare?TEXT("BARE METAL"):Enamel[FMath::Clamp(i,0,Paints-1)].Name;}
bool Badge::Reads(const FLook& L){
    const double Mark=Light(L.Figure==Bare?Metal(L.Metal):Paint(L.Figure));
    return FMath::Abs(Mark-Light(Paint(L.Ground)))>.22&&(!L.Field||FMath::Abs(Mark-Light(Paint(L.Second)))>.22);
}
FLook Badge::Roll(FRandomStream& Dice){
    FLook L;
    for(int32 Try=0;Try<200;Try++){
        L.Shape=uint8(Dice.RandRange(0,Shapes-1));L.Field=uint8(Dice.RandRange(0,Fields-1));L.Sign=uint8(Dice.RandRange(0,Signs-1));L.Metal=uint8(Dice.RandRange(0,Metals-1));
        L.Ground=uint8(Dice.RandRange(0,Paints-1));L.Second=uint8(Dice.RandRange(0,Paints-1));L.Figure=uint8(Dice.FRand()<.4f?Bare:Dice.RandRange(0,Paints-1));
        // Two colours that are nearly the same look like a mistake.
        const double Apart=FMath::Abs(Light(Paint(L.Ground))-Light(Paint(L.Second)));
        if(Reads(L)&&(!L.Field||(L.Ground!=L.Second&&Apart>.05&&Apart<.42)))return L;
    }
    return OfCrew(1).Look;
}
FString Badge::RollName(FRandomStream& Dice){
    static const TCHAR* A[]={TEXT("NIGHT"),TEXT("COLD"),TEXT("LAST"),TEXT("LONG"),TEXT("BLACK"),TEXT("COPPER"),TEXT("SECOND"),TEXT("EVEN"),TEXT("LOW"),TEXT("WINTER"),TEXT("DRY"),TEXT("NORTH"),TEXT("PAPER"),TEXT("HOLLOW"),TEXT("LATE"),TEXT("SLOW"),TEXT("IRON"),TEXT("PALE"),TEXT("THIRD"),TEXT("LOST"),TEXT("RUSTY"),TEXT("GLASS"),TEXT("SILENT"),TEXT("SMALL")};
    static const TCHAR* B[]={TEXT("LANTERNS"),TEXT("BRIDGE"),TEXT("WATCH"),TEXT("HOUSE"),TEXT("WIRES"),TEXT("TRAM"),TEXT("STAIRS"),TEXT("KEYS"),TEXT("KITCHEN"),TEXT("HARBOUR"),TEXT("SIGNAL"),TEXT("COATS"),TEXT("BOOTS"),TEXT("CANDLES"),TEXT("SWITCH"),TEXT("PLATFORM"),TEXT("WINDOWS"),TEXT("LEDGER"),TEXT("RIVER"),TEXT("CHIMNEY"),TEXT("ORCHARD"),TEXT("THREAD"),TEXT("COMPANY"),TEXT("SHIFT")};
    const int32 a=Dice.RandRange(0,int32(UE_ARRAY_COUNT(A))-1),b=Dice.RandRange(0,int32(UE_ARRAY_COUNT(B))-1);return FString(A[a])+TEXT(" ")+B[b];
}
FString Badge::RollMotto(FRandomStream& Dice){
    static const TCHAR* M[]={TEXT("We count everybody twice."),TEXT("Nobody walks home alone."),TEXT("The soup is still warm."),TEXT("Knock, and we open."),TEXT("Somebody has to go back."),TEXT("Late, but with everyone."),TEXT("We know the way out."),TEXT("Not one jar more."),
        TEXT("Ask us in the morning."),TEXT("We left the door open."),TEXT("Two in front, two behind."),TEXT("Nobody stays in there."),TEXT("We carry what we can."),TEXT("You owe us nothing."),TEXT("The last train waits."),TEXT("Quiet feet, full packs."),
        TEXT("We were never here."),TEXT("One more, then home."),TEXT("Say the name. We go."),TEXT("It was open when we came."),TEXT("Bring it back, or bring us."),TEXT("We read every letter."),TEXT("Our bell still works."),TEXT("Cold hands, clear heads.")};
    return M[Dice.RandRange(0,int32(UE_ARRAY_COUNT(M))-1)];
}
TSharedRef<const FRelief> Badge::Relief(const FLook& L,bool Fine){
    // The colours do not change the metal, so they are not in the number it is kept under.
    static TMap<uint32,TSharedPtr<FRelief>> Known;
    const bool Metal_=L.Figure==Bare;const uint32 Key=uint32(L.Shape)|uint32(L.Field)<<4|uint32(L.Sign)<<8|uint32(Metal_)<<16|uint32(Fine)<<17;
    if(const auto* Old=Known.Find(Key))return Old->ToSharedRef();
    if(Known.Num()>120)Known.Reset();
    TSharedRef<FRelief> R=MakeShared<FRelief>();const FDie& Body=ShapeDie(L.Shape,Fine);const FDie& Mark=SignDie(L.Sign,Fine);const FVector2D O(0,0),Heart(Body.X,Body.Y);const double K=Body.Size;
    R->Rim=Edges(Body,O,1);R->Mark=Edges(Mark,Heart,Fine?K:K*1.05);auto& Out=R->Faces;
    if(!Fine){
        // Flat, as a rubber stamp sees it: metal, the two colours a little smaller on top, and the sign.
        Fill(Out,Body,O,1,Table,0,true);
        TArray<FFace> Top;
        if(L.Shape==6)Fill(Top,Body,Heart*.16,.84,Table+.01,1);       // the teeth of a stamp are too small to be moved one by one
        else{
            TArray<FVector2D> In;for(const FBevel& e:R->Rim)In.Add(e.P-e.MP*.12);
            for(int32 t=0;t<Body.Tris;t++){FFace F;F.Part=1;for(int32 k=0;k<3;k++){const FVector2D P=In[DieTris[Body.Tri+t*3+(k?3-k:0)]];F.C[k]=Corner(P,Table+.01,Poured(P));}Top.Add(F);}
        }
        Divide(Top,Heart,L.Field,0);Out.Append(Top);
        if(L.Field==9){for(int32 k=0;k<20;k++){FFace F;F.Part=2;const double a=k*PI/10,b=(k+1)*PI/10,W=K*1.20;const FVector2D P=Heart+FVector2D(FMath::Cos(b),FMath::Sin(b))*W,Q=Heart+FVector2D(FMath::Cos(a),FMath::Sin(a))*W;F.C[0]=Corner(Heart,Table+.02,Poured(Heart));F.C[1]=Corner(P,Table+.02,Poured(P));F.C[2]=Corner(Q,Table+.02,Poured(Q));Out.Add(F);}}
        Fill(Out,Mark,Heart,K*1.05,Table+.03,Metal_?0:3,Metal_);
    }else{
        TArray<FFace> Top;Fill(Top,Body,O,1,Table,1);Divide(Top,Heart,L.Field,.017);Out.Append(Top);
        if(L.Field==9){
            TArray<FBevel> Round;const double W=K*1.20;
            for(int32 k=0;k<36;k++){const double a=k*PI/18,b=(k+1)*PI/18;const FVector2D A(FMath::Cos(a),FMath::Sin(a)),B(FMath::Cos(b),FMath::Sin(b));Round.Add(FBevel{Heart+A*W,Heart+B*W,A,B,A,B});
                FFace F;F.Part=2;F.C[0]=Corner(Heart,Table+.004,Poured(Heart));F.C[1]=Corner(Heart+B*W,Table+.004,Poured(Heart+B*W));F.C[2]=Corner(Heart+A*W,Table+.004,Poured(Heart+A*W));Out.Add(F);}
            Band(Out,Round,-.018,0,Table,.085);Band(Out,Round,0,.018,.085,Table);
        }
        // The rim: up from the enamel, flat, and rounded off on the outside.
        Band(Out,R->Rim,-.108,-.078,Table,Rise_);Band(Out,R->Rim,-.078,-.030,Rise_,Rise_);Band(Out,R->Rim,-.030,0,Rise_,.070);
        // The sign: struck in relief if it is metal, a little pool with a wall round it if it is enamel.
        if(Metal_){Band(Out,R->Mark,0,.038,Rise_,Table);Fill(Out,Mark,Heart,K,Rise_,0,true);}
        else{Band(Out,R->Mark,.020,.044,Rise_-.008,Table);Band(Out,R->Mark,0,.020,.080,Rise_-.008);Fill(Out,Mark,Heart,K,.080,3);}
    }
    Known.Add(Key,R);return R;
}
TSharedRef<const FRelief> Badge::Disc(){
    static TSharedPtr<FRelief> Tin;if(Tin)return Tin.ToSharedRef();
    TSharedRef<FRelief> R=MakeShared<FRelief>();const FDie& Body=ShapeDie(0,false);R->Rim=Edges(Body,FVector2D(0,0),1);
    Fill(R->Faces,Body,FVector2D(0,0),1,Table,0,true);Band(R->Faces,R->Rim,-.108,-.078,Table,Rise_);Band(R->Faces,R->Rim,-.078,-.030,Rise_,Rise_);Band(R->Faces,R->Rim,-.030,0,Rise_,.070);
    for(int32 k=0;k<12;k++){FFace F;F.Part=1;const double a=k*PI/6,b=(k+1)*PI/6;F.C[0]=Corner(FVector2D(0,0),Table+.006,FVector(0,0,1));F.C[1]=Corner(FVector2D(FMath::Cos(b),FMath::Sin(b))*.13,Table+.006,FVector(0,0,1));F.C[2]=Corner(FVector2D(FMath::Cos(a),FMath::Sin(a))*.13,Table+.006,FVector(0,0,1));R->Faces.Add(F);}
    Tin=R;return R;
}
void Badge::Draw(FPen& Pen,const FLook& L,float X,float Y,float R,float Alpha,bool Fine,const FVector2D& Lamp){
    if(Alpha*Pen.Dim<=.01f||R<1)return;
    const auto Of=Relief(L,Fine);const float S=Pen.S;const FVector2D C(X,Y);
    const FLinearColor Tone[4]={Metal(L.Metal),Paint(L.Ground),Paint(L.Second),L.Figure==Bare?Metal(L.Metal):Paint(L.Figure)};
    const FVector Sun=FVector(Lamp.X,Lamp.Y,.85).GetSafeNormal(),Half=(Sun+FVector(0,0,1)).GetSafeNormal();
    auto At=[&](const FVector2D& P){return FVector2D(C.X+P.X*R,C.Y-P.Y*R)*S;};
    auto Clear=[&](FLinearColor c){c.A=Alpha*Pen.Dim;return c;};
    auto Shade=[&](const FVector3f& n,uint8 Part,double Gloss){
        const FVector N(n);const double D=FMath::Max(0.,N|Sun),H=FMath::Max(0.,N|Half);const FLinearColor& T=Tone[Part];
        double K,Shine;
        if(!Part){const double Sky=FMath::Clamp(.5+.62*N.Y-.25*N.X,0.,1.);K=.07+.62*D*D+.52*Sky*Sky;Shine=.85*FMath::Pow(H,26.);}
        else{K=.44+.62*D;Shine=.16*FMath::Pow(H,60.)+Gloss;}
        FLinearColor Out;Out.R=float(T.R*K+(Part?1.:.35+.65*T.R)*Shine);Out.G=float(T.G*K+(Part?1.:.35+.65*T.G)*Shine);Out.B=float(T.B*K+(Part?1.:.35+.65*T.B)*Shine);
        return Clear(Out);
    };
    FCanvasUVTri T;T.V0_UV=T.V1_UV=T.V2_UV=FVector2D::ZeroVector;
    auto Put=[&](const FFace& F,double g0,double g1,double g2){
        T.V0_Pos=At(FVector2D(F.C[0].At.X,F.C[0].At.Y));T.V1_Pos=At(FVector2D(F.C[1].At.X,F.C[1].At.Y));T.V2_Pos=At(FVector2D(F.C[2].At.X,F.C[2].At.Y));
        T.V0_Color=Shade(F.C[0].Normal,F.Part,g0);T.V1_Color=Shade(F.C[1].Normal,F.Part,g1);T.V2_Color=Shade(F.C[2].Normal,F.Part,g2);Pen.Tris.Add(T);
    };
    // A soft edge of one pixel, or it looks as if somebody had cut it out with a saw.
    auto Soften=[&](const TArray<FBevel>& All,const FLinearColor& c){
        const double Wide=1./(S*R);FLinearColor Z=c;Z.A=0;
        for(const FBevel& e:All){
            T.V0_Pos=At(e.P);T.V1_Pos=At(e.Q);T.V2_Pos=At(e.Q+e.MQ*Wide);T.V0_Color=T.V1_Color=c;T.V2_Color=Z;Pen.Tris.Add(T);
            T.V1_Pos=T.V2_Pos;T.V2_Pos=At(e.P+e.MP*Wide);T.V1_Color=Z;Pen.Tris.Add(T);
        }
    };
    const FLinearColor Edge=Clear(Tone[0]*(Fine?.30f:.62f));
    if(!Fine){
        Soften(Of->Rim,Edge);
        for(const FFace& F:Of->Faces)Put(F,0,0,0);
        Soften(Of->Mark,Shade(FVector3f(0,0,1),L.Figure==Bare?0:3,0));return;
    }
    // Its shadow, then the thing. Over the enamel runs one band of light, and it runs on when the light moves.
    {const auto& Body=ShapeDie(L.Shape);const FVector2D Off(.030-.03*Lamp.X,-.050);const FLinearColor Black(0,0,0,.42f*Alpha*Pen.Dim);
        for(int32 t=0;t<Body.Tris;t++){auto P=[&](int32 k){return At(Place(Body,DieTris[Body.Tri+t*3+k])*1.015+Off);};T.V0_Pos=P(0);T.V1_Pos=P(1);T.V2_Pos=P(2);T.V0_Color=T.V1_Color=T.V2_Color=Black;Pen.Tris.Add(T);}}
    Soften(Of->Rim,Edge);
    const FVector2D Way=FVector2D(.80,-.60);const double Mid=.95*Lamp.X+.25*Lamp.Y,Out_=.34,In_=.15;
    auto Gloss=[&](const FCorner& c){const double D=FMath::Abs((FVector2D(c.At.X,c.At.Y)|Way)-Mid);return .115*FMath::Clamp((Out_-D)/(Out_-In_),0.,1.);};
    TArray<FFace> Pool;
    for(int32 i=0;i<Of->Faces.Num();){
        if(!Of->Faces[i].Part){Put(Of->Faces[i++],0,0,0);continue;}
        Pool.Reset();while(i<Of->Faces.Num()&&Of->Faces[i].Part)Pool.Add(Of->Faces[i++]);
        for(double c:{Mid-Out_,Mid-In_,Mid+In_,Mid+Out_})Cut(Pool,FVector2D(0,0),Way,c);
        for(const FFace& F:Pool)Put(F,Gloss(F.C[0]),Gloss(F.C[1]),Gloss(F.C[2]));
    }
}
void Badge::Blank(FPen& Pen,float X,float Y,float R,float Alpha){
    const FLinearColor T=Metal(2);auto K=[&](float V){return FLinearColor(T.R*V,T.G*V,T.B*V,Alpha);};
    Pen.Disc(X,Y,R,K(.22f));Pen.Ring(X,Y,R*.86f,R*.97f,0,2*PI,K(.42f));Pen.Disc(X,Y,R*.14f,K(.10f));
}
