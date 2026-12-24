// The plate under the coat, and what the screen says about a hit.
#include "stage.h"
#include "Raid.h"
#include "Arsenal.h"
#include "Rounds.h"
#include "Press.h"
#include "Engine/Canvas.h"
#include "GameFramework/CharacterMovementComponent.h"
using namespace Stage;
namespace {
struct Two{
    Raid R{NM_ListenServer,false,TEXT("?Bots=0")};ARelayPilot* P=nullptr;ARunner* A=nullptr;ARunner* B=nullptr;
    explicit Two(int Coat=0,int Mine=0){P=R.Join(true);R.Join(false);R.Run(.6);A=R.Man(0);B=R.Man(1);A->Enter(Mine,0,0,1,0,false);R.Run(.2);B->Enter(Coat,0,0,2,0,false);R.Run(.3);P->Page(0);for(auto* S:R.Find<ASentry>())S->Destroy();A->Invulnerable=B->Invulnerable=0;}
};
}
// The numbers written out by hand: charge 40, 70, 90, 90, and what it holds back. Blow by blow, to the hundredth of a point.
TEST(plates_hold_back_a_share){
    static constexpr double Charge[]={40,70,90,90},Share[]={.40,.425,.525,.525};std::string All;
    for(int c=0;c<4;c++)for(double Blow:{1.,2.37,5.005,31.,63.}){
        Two T(c);EXPECT(T.B->Hp==100);EXPECT(T.B->Buffer==Charge[c]);EXPECT(T.B->Maximum==100);
        double Plate=Charge[c],Health=100;int n=0;
        while(T.B->Fading<=0&&T.B->Active&&n<400){
            const double Met=FMath::Min(Blow,Plate);Health-=Met*(1-Share[c])+Blow-Met;Plate-=Met;n++;const auto Took=T.B->TakeHit(float(Blow),T.A);EXPECT(!Took.Why);
            EXPECT_NEAR(Took.Met,Met,.06);if(T.B->Fading<=0){EXPECT(FMath::Abs(T.B->Hp-Health)<1.08);EXPECT(FMath::Abs(T.B->Buffer-Plate)<1.08);}
        }
        EXPECT(FMath::Abs(Health)<Blow+1.1);if(Blow==1)All+=Text("%s: %d points in all; ",TCHAR_TO_UTF8(Arsenal::Plate(c).Name),n);
        // The light one is worth 116 points, the middle one 129.75, the heavy one 147.25.
        if(Blow==1)EXPECT_NEAR(n,100+Charge[c]*Share[c],1.01);
    }
    Note=All;
}
// Whoever shoots is told what they hit, and whoever is hit is told as well.
TEST(plates_say_what_happened){
    Two T(0);std::string All;auto Hit=[&](float Points,bool Head){T.A->FlashHit=0;T.A->HitKind=-1;T.A->HitSkull=false;T.B->Invulnerable=0;
        T.B->SetActorLocation(T.A->GetActorLocation()+FVector(900,0,0));T.B->SetActorRotation(FRotator(0,180,0));T.R.Run(1/30.);if(!T.A->Flight)T.A->Flight=MakeShared<FFlight>();const auto S=Flesh::Of(*T.B);const FVector Eye=T.A->ViewOrigin(),Feet=T.B->GetActorLocation()-FVector(0,0,96);
        const FVector To=Feet+FRotator(0,180,0).RotateVector(Head?S.Skull:FMath::Lerp(S.Hips,S.Neck,.62));T.A->Tool=3;T.A->Kit=0;T.A->Flight->Fire(*T.A,Eye,(To-Eye).GetSafeNormal(),Points/Arsenal::Get(3).Flesh,-1,0,0);T.R.Run(.06,1/60.);All+=Text("%d%s ",T.A->HitKind,T.A->HitSkull?"h":"");return T.A->HitKind;};
    EXPECT(Hit(12,false)==4);EXPECT(!T.A->HitSkull);EXPECT(T.B->Buffer>0);EXPECT(Hit(8,true)==4);EXPECT(T.A->HitSkull);EXPECT(Hit(30,false)==3);EXPECT(T.B->Buffer==0);EXPECT(T.B->Hp>0);
    EXPECT(Hit(10,false)==5);EXPECT(Hit(8,true)==5);EXPECT(T.A->HitSkull);EXPECT(Hit(90,false)==2);EXPECT(T.B->Fading>0||!T.B->Active);
    Note="kinds: "+All;
}
// The heavier the plate, the slower the legs.
TEST(plates_weigh){
    std::string All;static constexpr double Want[]={636,604.2,572.4,604.2};
    for(int c=0;c<4;c++){
        Raid R(NM_Standalone,false,TEXT("?Bots=0"));auto* P=R.Join(true);R.Run(.6);P->Profile->Armor=c;P->Pick(0);R.Run(.8);auto* M=R.Man(0);for(auto* S:R.Find<ASentry>())S->Destroy();
        auto* F=R.W->SpawnActor<AStaticMeshActor>(FVector(0,0,49900),FRotator::ZeroRotator);F->GetStaticMeshComponent()->SetStaticMesh(DW::Shape(0));F->GetStaticMeshComponent()->SetRelativeScale3D(FVector(200,60,2));M->SetActorLocation(FVector(-4000,0,50096));P->SetControlRotation(FRotator::ZeroRotator);R.Run(.2);
        R.Press(P,EKeys::W);R.Press(P,EKeys::LeftShift);double Top=0;for(int k=0;k<70;k++){R.Run(1/30.);Top=FMath::Max(Top,M->GetVelocity().Size2D());}All+=Text("%.0f ",Top);EXPECT_NEAR(Top,Want[c],4);EXPECT(M->Coat==c);
    }
    Note="fastest: "+All;
}
// The red arc lies on the side the blow came from, far out, and a heavy blow makes a wider and thicker one.
TEST(plates_the_arc_points_home){
    auto Arc=[&](Two& T,double Turn,uint8 Weight,double& Mean,double& Wide,double& Thick){
        T.A->Blows.Reset();T.P->SetControlRotation(FRotator(0,30,0));T.R.Run(.05,1/60.);T.A->Struck(T.A->GetActorLocation()+FRotator(0,30+Turn,0).Vector()*1500,Weight);T.R.Run(.15,1/60.);
        auto* U=T.P->MyHUD.Get();if(!U->Canvas)U->Canvas=NewObject<UCanvas>();auto* C=U->Canvas.Get();Bench::Wide=1600;Bench::High=900;C->ClipX=C->SizeX=1600;C->ClipY=C->SizeY=900;U->DrawHUD();T.R.Run(.1,1/60.);C->Ink_.clear();U->DrawHUD();       // twice: a fresh arc is still white
        double X=0,Y=0,n=0,Lo=1e9,Hi=0,A0=1e9,A1=-1e9;
        for(auto& i:C->Ink_){if(i.K!=3)continue;for(const FVector2D& P:{i.A,i.B,i.C}){const double x=P.X-800,y=P.Y-450,r=std::hypot(x,y);if(r<300||r>460||i.Tint.R<.6||i.Tint.G>.35||i.Tint.A<.3)continue;X+=x;Y+=y;n++;Lo=FMath::Min(Lo,r);Hi=FMath::Max(Hi,r);const double a=FRotator::NormalizeAxis(FMath::RadiansToDegrees(std::atan2(x,-y))-Turn);A0=FMath::Min(A0,a);A1=FMath::Max(A1,a);}}
        Mean=n?FMath::RadiansToDegrees(std::atan2(X,-Y)):999;Wide=A1-A0;Thick=Hi-Lo;return n>0;
    };
    Two T(1);std::string All;double Light=0,LightT=0;
    for(double Turn:{0.,90.,-90.,145.}){double M=0,W=0,H=0;EXPECT(Arc(T,Turn,10,M,W,H));All+=Text("%.0f: at %.0f, %.0f wide, %.0f thick; ",Turn,M,W,H);EXPECT(FMath::Abs(FRotator::NormalizeAxis(M-Turn))<4);Light=W;LightT=H;}
    double M=0,W=0,H=0;EXPECT(Arc(T,90,50,M,W,H));All+=Text("heavy: %.0f wide, %.0f thick",W,H);EXPECT(W>Light*1.6);EXPECT(H>LightT*1.4);Note=All;
}
// Somebody who goes down sends up the red light again, and a plate that breaks throws its splinters. Both had been forgotten when the new sounds came.
TEST(plates_flare_and_splinters){
    Two T(0);T.B->TakeHit(45,T.A);T.R.Run(.05,1/60.);EXPECT(T.B->Buffer==0);EXPECT(T.B->Fracture>.5f);ADistrict* D=nullptr;for(auto* I:T.R.Find<ADistrict>())D=I;EXPECT(D&&D->Cinders.Num()>20);
    T.B->TakeHit(300,T.A);T.R.Run(.2,1/60.);EXPECT(T.B->Fading>0);EXPECT(T.B->BeaconTime>5);Note=Text("%d pieces in the air",D?D->Cinders.Num():0);
}
