// Badges: what one says, what it looks like, and that nobody can smuggle anything in with one.
#include "stage.h"
#include "Badge.h"
#include "Front.h"
#include "Press.h"
#include <set>
using namespace Stage;
namespace {
struct FPaper{
    static constexpr int K=3;                            // three by three points in every pixel, the way a good graphics card smooths an edge
    int W,H;std::vector<float> P;                        // red, green, blue, in the light of a screen
    FPaper(int w,int h,float Tone=.055f):W(w*K),H(h*K),P(size_t(W)*H*3,Tone){}
    static float Eye(float x){return x<=0?0.f:x>=1?1.f:std::pow(x,1/2.2f);}
    void Lay(const TArray<FCanvasUVTri>& Tris){
        for(const auto& T:Tris){
            const double ax=T.V0_Pos.X*K,ay=T.V0_Pos.Y*K,bx=T.V1_Pos.X*K-ax,by=T.V1_Pos.Y*K-ay,cx=T.V2_Pos.X*K-ax,cy=T.V2_Pos.Y*K-ay,D=bx*cy-cx*by;if(std::abs(D)<1e-9)continue;
            const double X0=ax+std::min({0.,bx,cx}),X1=ax+std::max({0.,bx,cx}),Y0=ay+std::min({0.,by,cy}),Y1=ay+std::max({0.,by,cy});
            const float r0=Eye(T.V0_Color.R),r1=Eye(T.V1_Color.R),r2=Eye(T.V2_Color.R),g0=Eye(T.V0_Color.G),g1=Eye(T.V1_Color.G),g2=Eye(T.V2_Color.G),b0=Eye(T.V0_Color.B),b1=Eye(T.V1_Color.B),b2=Eye(T.V2_Color.B);
            for(int y=std::max(0,int(Y0));y<=std::min(H-1,int(Y1));y++)for(int x=std::max(0,int(X0));x<=std::min(W-1,int(X1));x++){
                const double px=x+.5-ax,py=y+.5-ay,u=(px*cy-cx*py)/D,v=(bx*py-px*by)/D;if(u<0||v<0||u+v>1)continue;
                const float a=float(1-u-v),b=float(u),c=float(v),o=T.V0_Color.A*a+T.V1_Color.A*b+T.V2_Color.A*c;float* q=&P[(size_t(y)*W+x)*3];
                q[0]+=(r0*a+r1*b+r2*c-q[0])*o;q[1]+=(g0*a+g1*b+g2*c-q[1])*o;q[2]+=(b0*a+b1*b+b2*c-q[2])*o;
            }
        }
    }
    std::vector<float> Seen()const{std::vector<float> Q(P.size()/(K*K),0.f);for(int y=0;y<H;y++)for(int x=0;x<W;x++)for(int k=0;k<3;k++)Q[(size_t(y/K)*(W/K)+x/K)*3+k]+=P[(size_t(y)*W+x)*3+k]/(K*K);return Q;}
    void Keep(const char* File)const{if(FILE* F=std::fopen(File,"wb")){std::fprintf(F,"P6 %d %d 255\n",W/K,H/K);for(float v:Seen())std::fputc(int(std::min(1.f,std::max(0.f,v))*255+.5f),F);std::fclose(F);}}
};
FPaper Small(const Badge::FLook& L,float R){const int N=int(R*2+4);FPaper P(N,N);FPen Pen;Badge::Draw(Pen,L,N*.5f,N*.5f,R);P.Lay(Pen.Tris);return P;}
double Apart(const FPaper& A,const FPaper& B){const auto a=A.Seen(),b=B.Seen();double S=0;for(size_t i=0;i<a.size();i++)S+=std::abs(a[i]-b[i]);return S/a.size();}
}
TEST(badge_says_who_you_are_in_one_line){
    Badge::FBadge B;B.Look=Badge::OfCrew(3).Look;B.Look.Figure=Badge::Bare;B.Seal=812345678;B.Number=17;B.Name=TEXT("NIGHT KITCHEN");B.Motto=TEXT("The soup is still warm.");B.Owner=TEXT("MARLOW");
    const auto C=Badge::FBadge::Of(B.Text());
    EXPECT(C.Real()&&C.Kin(B)&&C.Look==B.Look&&C.Number==17&&C.Name==B.Name&&C.Motto==B.Motto&&C.Owner==B.Owner);
    EXPECT(C.Text()==B.Text());
    // every look survives the way into a number and back, and every number is a look
    FRandomStream Dice(5);for(int i=0;i<4000;i++){const auto L=Badge::Roll(Dice);EXPECT(Badge::FLook::Of(L.Code())==L);const auto X=Badge::FLook::Of(uint32(Dice.RandRange(0,MAX_int32))*2u+uint32(i&1));EXPECT(X.Shape<Badge::Shapes&&X.Field<Badge::Fields&&X.Sign<Badge::Signs&&X.Metal<Badge::Metals&&X.Ground<Badge::Paints&&X.Second<Badge::Paints&&X.Figure<=Badge::Bare);EXPECT(Badge::FLook::Of(X.Code())==X);}
}
TEST(badge_lets_nothing_in_that_does_not_belong){
    using Badge::FBadge;using Badge::Clean;
    EXPECT(Clean(TEXT("  night   kitchen  "),16,true)==TEXT("NIGHT KITCHEN"));
    EXPECT(Clean(TEXT("a|b\nc\td%s<x>"),16,true)==TEXT("ABCDSX"));
    EXPECT(Clean(TEXT("ABCDEFGHIJKLMNOPQRSTUVWXYZ"),16,true).Len()==16);
    EXPECT(Clean(FString::ChrN(4000,'x'),30,false).Len()==30);
    EXPECT(Clean(TEXT("\x202E" "evil \x4E2D\x6587"),16,true)==TEXT("EVIL"));
    for(const TCHAR* Bad:{TEXT(""),TEXT("|"),TEXT("1|2|3"),TEXT("1|7|3|AB|x|Y"),TEXT("1|0|1|NIGHT KITCHEN|x|Y"),TEXT("1|-5|1|NIGHT KITCHEN|x|Y"),TEXT("1|2|3|4|5|6|7"),TEXT("|||||")})EXPECT(!FBadge::Of(Bad).Real());
    EXPECT(!FBadge::Of(FString::ChrN(500,'|')).Real());
    const auto Long=FBadge::Of(TEXT("4294967295|2147483647|99999999|A VERY LONG NAME INDEED FOR A POST|And a motto that goes on and on and on and never stops|SOMEBODY WITH A LONG NAME"));
    EXPECT(Long.Real()&&Long.Name.Len()<=Badge::NameMost&&Long.Motto.Len()<=Badge::MottoMost&&Long.Owner.Len()<=Badge::OwnerMost&&Long.Number<=99999);
    EXPECT(Long.Text().Len()<120);
    // nobody comes as the Lamplighters with another face
    const auto Fake=FBadge::Of(TEXT("77777|1|1|EVIL TWIN|We take all.|X"));EXPECT(Fake.Name==Post::Made[1].Name&&Fake.Look==Badge::OfCrew(1).Look);
}
TEST(badges_of_the_six_crews_are_there_and_all_different){
    EXPECT(!Badge::OfCrew(0).Real());
    double Least=9;FPaper Sheet(6*250,250+60+40);
    for(int i=1;i<=6;i++){
        const auto& B=Badge::OfCrew(i);EXPECT(B.Real()&&B.Seal==i&&B.Name==Post::Of(i).Name&&Badge::Reads(B.Look));
        for(int k=1;k<i;k++)Least=std::min(Least,Apart(Small(B.Look,11),Small(Badge::OfCrew(k).Look,11)));
        FPen Pen;Badge::Draw(Pen,B.Look,i*250-125.f,125,105,1,true);Badge::Draw(Pen,B.Look,i*250-170.f,280,22);Badge::Draw(Pen,B.Look,i*250-115.f,280,12);Badge::Draw(Pen,B.Look,i*250-80.f,280,8);Sheet.Lay(Pen.Tris);
    }
    Sheet.Keep("Saved/Bench/badges_crews.ppm");
    Note=Text("the two that look most alike differ by %.3f at the size of a letter",Least);EXPECT(Least>.09);
}
TEST(badge_shows_every_die_field_metal_and_paint){
    FPaper Sheet(12*100,6*100);int Most=0,MostSmall=0,AllSmall=0;
    for(int i=0;i<72;i++){
        Badge::FLook L;L.Shape=uint8(i%12);L.Sign=uint8(i%24);L.Field=uint8(i%10);L.Metal=uint8(i/3%4);L.Ground=uint8((i*5+1)%16);L.Second=uint8((i*7+3)%16);L.Figure=uint8(i%3==0?Badge::Bare:0);
        FPen Pen,Icon;Badge::Draw(Pen,L,(i%12)*100+50.f,(i/12)*100+50.f,44,1,true);Badge::Draw(Icon,L,0,0,12);Sheet.Lay(Pen.Tris);
        Most=std::max(Most,Pen.Tris.Num());MostSmall=std::max(MostSmall,Icon.Tris.Num());AllSmall+=Icon.Tris.Num();
        for(const auto* P:{&Pen,&Icon})for(const auto& T:P->Tris)EXPECT(std::isfinite(T.V0_Pos.X+T.V1_Pos.Y+T.V2_Pos.X)&&T.V0_Color.A>=0&&T.V0_Color.A<=1.001f&&T.V1_Color.R>=0&&T.V1_Color.R<4);
    }
    Sheet.Keep("Saved/Bench/badges_all.ppm");
    for(int i=0;i<Badge::Shapes;i++)EXPECT(FString(Badge::ShapeName(i)).Len()>1);for(int i=0;i<Badge::Signs;i++)EXPECT(FString(Badge::SignName(i)).Len()>1);for(int i=0;i<=Badge::Paints;i++)EXPECT(FString(Badge::PaintName(i)).Len()>1);
    Note=Text("large: up to %d triangles, small: %d, up to %d",Most,AllSmall/72,MostSmall);EXPECT(Most<9000&&MostSmall<1100&&AllSmall/72<600);
}
TEST(badge_dice_give_something_one_can_read){
    FRandomStream Dice(11);FPaper Sheet(8*100,3*100);std::set<uint32> Seen;std::set<std::wstring> Names;double Least=9;
    for(int i=0;i<24;i++){const auto L=Badge::Roll(Dice);FPen Pen;Badge::Draw(Pen,L,(i%8)*100+50.f,(i/8)*100+50.f,44,1,true);Sheet.Lay(Pen.Tris);}
    Sheet.Keep("Saved/Bench/badges_dice.ppm");
    for(int i=0;i<400;i++){
        const auto L=Badge::Roll(Dice);Seen.insert(L.Code());EXPECT(Badge::Reads(L));
        const FString N=Badge::RollName(Dice),M=Badge::RollMotto(Dice);Names.insert(*N);
        EXPECT(N.Len()>=Badge::NameLeast&&N.Len()<=Badge::NameMost&&Badge::Clean(N,Badge::NameMost,true)==N);EXPECT(M.Len()<=Badge::MottoMost&&Badge::Clean(M,Badge::MottoMost,false)==M);
        for(int c=1;c<=6;c++)EXPECT(N!=Post::Of(c).Name);
    }
    Note=Text("%d different looks and %d names in 400 throws",int(Seen.size()),int(Names.size()));EXPECT(Seen.size()>380&&Names.size()>200);
}
